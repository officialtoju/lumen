#!/usr/bin/env node
// Emails the download links to everyone who has paid on Stripe and hasn't been emailed yet.
//
// Runs from GitHub Actions every few minutes (.github/workflows/send-download-emails.yml).
// How it works:
//   1. Asks Stripe for recently completed, paid checkouts (optionally only from one Payment Link).
//   2. Skips anyone already marked as emailed (a flag stored on their Stripe payment) and fully refunded payments.
//   3. Sends each remaining buyer an email through Resend, with links that always point to the newest release.
//   4. Marks the payment as emailed in Stripe, so nobody gets two emails.
//
// Settings (GitHub: Settings > Secrets and variables > Actions):
//   secrets  STRIPE_API_KEY   restricted Stripe key: Checkout Sessions (read), PaymentIntents (write), Charges (read)
//            RESEND_API_KEY   from resend.com, with your sending domain verified
//   variables (optional)
//            LUMEN_PAYMENT_LINK_ID  plink_... only email buyers of this Payment Link
//            SITE_URL               e.g. https://lumenaudiovst.com
//            FROM_EMAIL             e.g. "Lumen <support@lumenaudiovst.com>"
//            REPLY_TO               e.g. support@lumenaudiovst.com
//            DAYS_BACK              how far back to look (default 14)
//   STATE_FILE  path of the saved list of free orders already emailed (the workflow keeps it on the email-state branch)
//   DRY_RUN=1  shows who would get an email, and sends nothing.

import crypto from "node:crypto";
import fs from "node:fs";

const STRIPE = "https://api.stripe.com/v1";
const RESEND = "https://api.resend.com/emails";
const RELEASES = "https://github.com/officialtoju/lumen/releases/latest/download";

export function buildEmail ({ siteUrl, name }) {
  const site = (siteUrl || "https://lumenaudiovst.com").replace(/\/$/, "");
  const hello = name ? `Hi ${name.split(" ")[0]},` : "Hi,";
  const mac = `${RELEASES}/Lumen-macOS.zip`, win = `${RELEASES}/Lumen-Windows.zip`;
  const text = [
    hello,
    "",
    "Thank you for buying Lumen! Here are your downloads. They always give you the newest version.",
    "",
    "Mac (Apple Silicon and Intel):",
    mac,
    "",
    "Windows 10/11 (64-bit):",
    win,
    "",
    "Or open your download page and pick your computer there:",
    `${site}/thanks.html`,
    "",
    "Install in a minute:",
    "1. Unzip the file.",
    "2. Copy Lumen.vst3 into your VST3 folder (Mac: ~/Library/Audio/Plug-Ins/VST3/, Windows: C:\\Program Files\\Common Files\\VST3\\).",
    "   Logic on Mac: copy Lumen.component to ~/Library/Audio/Plug-Ins/Components/.",
    "3. Rescan plugins in your DAW. In FL Studio: Options > Manage plugins > Find installed plugins.",
    "The zip also has a READ-ME-FIRST.txt with the same steps.",
    "",
    "Your licence works on up to 2 of your computers. You can ask for a refund within 4 days of buying:",
    `${site}/legal/refunds.html`,
    "",
    "Need help? Just reply to this email.",
    "",
    "Lumen Audio",
  ].join("\n");

  const html = `<div style="font-family:-apple-system,Segoe UI,Helvetica,Arial,sans-serif;color:#1e293b;line-height:1.55;max-width:560px">
<p>${hello}</p>
<p>Thank you for buying <strong>Lumen</strong>! Here are your downloads. They always give you the newest version.</p>
<p><a href="${mac}" style="display:inline-block;background:#2563eb;color:#fff;text-decoration:none;font-weight:600;padding:12px 22px;border-radius:999px">Download for Mac</a>
&nbsp; <a href="${win}" style="display:inline-block;background:#2563eb;color:#fff;text-decoration:none;font-weight:600;padding:12px 22px;border-radius:999px">Download for Windows</a></p>
<p>Prefer a page? <a href="${site}/thanks.html">Open your download page</a>.</p>
<p><strong>Install in a minute</strong></p>
<ol>
<li>Unzip the file.</li>
<li>Copy <code>Lumen.vst3</code> into your VST3 folder (Mac: <code>~/Library/Audio/Plug-Ins/VST3/</code>, Windows: <code>C:\\Program Files\\Common Files\\VST3\\</code>). Logic on Mac: copy <code>Lumen.component</code> to <code>~/Library/Audio/Plug-Ins/Components/</code>.</li>
<li>Rescan plugins in your DAW. In FL Studio: Options &rarr; Manage plugins &rarr; Find installed plugins.</li>
</ol>
<p>The zip also has a READ-ME-FIRST.txt with the same steps.</p>
<p>Your licence works on up to 2 of your computers. You can ask for a <a href="${site}/legal/refunds.html">refund within 4 days</a> of buying.</p>
<p>Need help? Just reply to this email.</p>
<p>Lumen Audio</p></div>`;
  return { subject: "Your Lumen download", text, html };
}

const form = (obj) => new URLSearchParams(obj).toString();

// This repository is public, so its run logs are public too. Never print a buyer's full address or full Stripe id.
export const maskEmail = (e) => String (e).replace(/^(.).*?(@.*)$/, "$1***$2");
const shortId = (id) => "..." + String (id).slice(-6);

export async function run ({ env = process.env, fetchImpl = globalThis.fetch, now = () => Math.floor (Date.now() / 1000), log = console.log } = {}) {
  const stripeKey = env.STRIPE_API_KEY, resendKey = env.RESEND_API_KEY;
  if (! stripeKey || ! resendKey)
  {
    log("Download emails are not set up yet. Add the repository secrets STRIPE_API_KEY and RESEND_API_KEY (see docs/LAUNCH.md).");
    return { sent: 0, failed: 0, skipped: 0, configured: false };
  }
  const dryRun = env.DRY_RUN === "1" || env.DRY_RUN === "true";
  const daysBack = Math.max(1, Math.min(90, parseInt(env.DAYS_BACK || "14", 10) || 14));
  const from = env.FROM_EMAIL || "Lumen <support@lumenaudiovst.com>";
  const stripe = async (path, init = {}) => {
    const res = await fetchImpl(STRIPE + path, { ...init, headers: { Authorization: "Bearer " + stripeKey, ...(init.headers || {}) } });
    const body = await res.json().catch(() => ({}));
    if (! res.ok) throw new Error(`Stripe ${res.status}: ${body.error && body.error.message || "request failed"}`);
    return body;
  };

  // 1. recent paid checkouts
  const sessions = [];
  let after = null;
  for (let page = 0; page < 10; ++page)
  {
    const q = new URLSearchParams({ limit: "100", status: "complete", "created[gte]": String (now() - daysBack * 86400) });
    q.append("expand[]", "data.payment_intent.latest_charge");
    if (env.LUMEN_PAYMENT_LINK_ID) q.set("payment_link", env.LUMEN_PAYMENT_LINK_ID);
    if (after) q.set("starting_after", after);
    const res = await stripe("/checkout/sessions?" + q.toString());
    sessions.push(...res.data);
    if (! res.has_more || res.data.length === 0) break;
    after = res.data[res.data.length - 1].id;
  }
  if (! env.LUMEN_PAYMENT_LINK_ID && sessions.length > 0)
    log("Note: LUMEN_PAYMENT_LINK_ID is not set, so every paid checkout on this Stripe account gets the Lumen email.");

  // 2. who still needs an email
  // Paid orders are marked as emailed on their Stripe payment. Free orders (a 100% promo code) have no payment record,
  // so they are tracked in a small saved list of scrambled (hashed) checkout ids instead. It holds nothing personal.
  const stateFile = env.STATE_FILE || "";
  const sentFree = new Set (stateFile && fs.existsSync (stateFile) ? JSON.parse (fs.readFileSync (stateFile, "utf8") || "[]") : []);
  const hashId = (id) => crypto.createHash ("sha256").update (String (id)).digest ("hex");
  let stateChanged = false;
  const emailedThisRun = new Set();

  const result = { sent: 0, failed: 0, skipped: 0, configured: true, reasons: {} };
  const skip = (why) => { ++result.skipped; result.reasons[why] = (result.reasons[why] || 0) + 1; };

  // sends the email; returns true when it was accepted
  const sendMail = async (s, to) => {
    const mail = buildEmail ({ siteUrl: env.SITE_URL, name: s.customer_details && s.customer_details.name });
    const res = await fetchImpl(RESEND, {
      method: "POST",
      headers: { Authorization: "Bearer " + resendKey, "Content-Type": "application/json", "Idempotency-Key": "lumen-download-" + s.id },
      body: JSON.stringify({ from, to: [to], subject: mail.subject, text: mail.text, html: mail.html, ...(env.REPLY_TO ? { reply_to: env.REPLY_TO } : {}) }),
    });
    if (! res.ok) throw new Error(`Resend replied ${res.status}`);   // the reply body can repeat the address, so it is not logged
  };

  for (const s of sessions)
  {
    let pi = s.payment_intent;
    const email = s.customer_details && s.customer_details.email;
    if (s.payment_status !== "paid" && s.payment_status !== "no_payment_required") { skip ("not paid (status: " + s.payment_status + ")"); continue; }
    if (typeof pi === "string")   // Stripe sometimes sends only the id: fetch the whole payment record
    {
      try { pi = await stripe ("/payment_intents/" + pi + "?expand[]=latest_charge"); }
      catch (e) { skip ("could not read the payment: " + e.message.slice (0, 140)); continue; }
    }

    // ---- free order: no payment record
    if (! pi || typeof pi !== "object")
    {
      if (s.amount_total !== 0) { skip (`no payment record on the checkout (mode ${s.mode}, amount ${s.amount_total})`); continue; }
      if (! email) { skip ("free order without an email address"); continue; }
      if (! stateFile) { skip ("free order (turn on the saved list to email these)"); continue; }
      const key = hashId (s.id);
      if (sentFree.has (key)) { skip ("free order already emailed"); continue; }
      if (emailedThisRun.has (email.toLowerCase()))   // the same person checked out several times: one email is enough
      {
        if (! dryRun) { sentFree.add (key); stateChanged = true; }
        skip ("free order from a buyer who is already being emailed");
        continue;
      }
      if (dryRun) { log(`[dry run] would email ${maskEmail (email)} (free order, ${shortId (s.id)})`); ++result.sent; emailedThisRun.add (email.toLowerCase()); continue; }
      try
      {
        await sendMail (s, email);
        sentFree.add (key); stateChanged = true; emailedThisRun.add (email.toLowerCase());
        log(`Emailed download links to ${maskEmail (email)} (free order, ${shortId (s.id)}).`);
        ++result.sent;
      }
      catch (e) { log(`FAILED for ${maskEmail (email)} (${shortId (s.id)}): ${e.message}`); ++result.failed; }
      continue;
    }

    // ---- paid order
    if (pi.metadata && pi.metadata.lumen_download_email) { skip ("already emailed"); continue; }
    if (pi.latest_charge && typeof pi.latest_charge === "object" && pi.latest_charge.refunded) { skip ("refunded"); continue; }
    const to = email || pi.receipt_email;
    if (! to) { skip ("no email address on the payment"); continue; }

    if (dryRun) { log(`[dry run] would email ${maskEmail (to)} (${shortId (s.id)})`); ++result.sent; continue; }
    try
    {
      await sendMail (s, to);
      await stripe("/payment_intents/" + pi.id, {
        method: "POST",
        headers: { "Content-Type": "application/x-www-form-urlencoded" },
        body: form ({ "metadata[lumen_download_email]": String (now()) }),
      });
      log(`Emailed download links to ${maskEmail (to)} (${shortId (s.id)}).`);
      ++result.sent;
    }
    catch (e)
    {
      log(`FAILED for ${maskEmail (to)} (${shortId (s.id)}): ${e.message}`);
      ++result.failed;
    }
  }
  if (stateChanged && stateFile) fs.writeFileSync (stateFile, JSON.stringify ([...sentFree].sort(), null, 1) + "\n");
  log(`Found ${sessions.length} completed checkout(s) in the last ${daysBack} days.`);
  for (const [why, n] of Object.entries (result.reasons)) log(`  skipped ${n}: ${why}`);
  log(`Done. Sent ${result.sent}, skipped ${result.skipped}, failed ${result.failed}.`);
  return result;
}

if (import.meta.url === `file://${process.argv[1]}`)
  run().then((r) => { if (r.failed > 0) process.exitCode = 1; });
