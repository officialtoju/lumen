#!/usr/bin/env node
// Emails every Lumen buyer once about a new version (run by hand: .github/workflows/send-update-email.yml).
//
// Buyers come from Stripe: completed checkouts (paid or free with a promo code) on the Lumen Payment Link.
// Each address gets one email per version, even if they checked out several times. Fully refunded payments are skipped.
// Who already got this update email is saved as scrambled (hashed) addresses in STATE_FILE, so running it again
// only reaches new buyers.
//
//   env  STRIPE_API_KEY, RESEND_API_KEY, LUMEN_PAYMENT_LINK_ID, SITE_URL, FROM_EMAIL, REPLY_TO (same as the download emails)
//        UPDATE_VERSION  e.g. 1.7.1      DAYS_BACK  default 90      STATE_FILE  saved list      DRY_RUN=1  send nothing

import crypto from "node:crypto";
import fs from "node:fs";
import { maskEmail } from "./send-download-emails.mjs";

const STRIPE = "https://api.stripe.com/v1";
const RESEND = "https://api.resend.com/emails";
const RELEASES = "https://github.com/officialtoju/lumen/releases/latest/download";

export function buildUpdateEmail ({ siteUrl, name, version }) {
  const site = (siteUrl || "https://lumenaudiovst.com").replace(/\/$/, "");
  const hello = name ? `Hi ${name.split(" ")[0]},` : "Hi,";
  const mac = `${RELEASES}/Lumen-macOS.zip`, win = `${RELEASES}/Lumen-Windows.zip`;
  const text = [
    hello,
    "",
    `Lumen ${version} is out. It's a free update for you.`,
    "",
    "What's new:",
    "- In FL Studio, the channel rack now says \"Lumen\" instead of the preset name (like \"Rage Lead\").",
    "  Your presets are all still in Lumen's own preset browser.",
    "",
    "Download the new version:",
    "Mac (Apple Silicon and Intel):",
    mac,
    "",
    "Windows 10/11 (64-bit):",
    win,
    "",
    "How to update:",
    "1. Close your DAW.",
    "2. Unzip the download and copy Lumen.vst3 into your VST3 folder, replacing the old one",
    "   (Mac: ~/Library/Audio/Plug-Ins/VST3/, Windows: C:\\Program Files\\Common Files\\VST3\\).",
    "   Logic on Mac: also replace Lumen.component in ~/Library/Audio/Plug-Ins/Components/.",
    "3. Open your DAW again. In FL Studio: Options > Manage plugins > Find installed plugins.",
    "Your projects keep their sounds and settings. A channel that's already named \"Rage Lead\" keeps that name;",
    "right-click it and choose Rename, or load Lumen into a new channel.",
    "",
    "Need help? Just reply to this email.",
    "",
    "Lumen Audio",
  ].join("\n");

  const html = `<div style="font-family:-apple-system,Segoe UI,Helvetica,Arial,sans-serif;color:#1e293b;line-height:1.55;max-width:560px">
<p>${hello}</p>
<p><strong>Lumen ${version}</strong> is out. It's a free update for you.</p>
<p><strong>What's new</strong></p>
<ul><li>In FL Studio, the channel rack now says <strong>Lumen</strong> instead of the preset name (like &ldquo;Rage Lead&rdquo;). Your presets are all still in Lumen's own preset browser.</li></ul>
<p><a href="${mac}" style="display:inline-block;background:#2563eb;color:#fff;text-decoration:none;font-weight:600;padding:12px 22px;border-radius:999px">Download for Mac</a>
&nbsp; <a href="${win}" style="display:inline-block;background:#2563eb;color:#fff;text-decoration:none;font-weight:600;padding:12px 22px;border-radius:999px">Download for Windows</a></p>
<p><strong>How to update</strong></p>
<ol>
<li>Close your DAW.</li>
<li>Unzip the download and copy <code>Lumen.vst3</code> into your VST3 folder, replacing the old one (Mac: <code>~/Library/Audio/Plug-Ins/VST3/</code>, Windows: <code>C:\\Program Files\\Common Files\\VST3\\</code>). Logic on Mac: also replace <code>Lumen.component</code> in <code>~/Library/Audio/Plug-Ins/Components/</code>.</li>
<li>Open your DAW again. In FL Studio: Options &rarr; Manage plugins &rarr; Find installed plugins.</li>
</ol>
<p>Your projects keep their sounds and settings. A channel that's already named &ldquo;Rage Lead&rdquo; keeps that name: right-click it and choose Rename, or load Lumen into a new channel.</p>
<p>Need help? Just reply to this email.</p>
<p>Lumen Audio</p></div>`;
  return { subject: `Lumen ${version} update: download the new version`, text, html };
}

export async function run ({ env = process.env, fetchImpl = globalThis.fetch, now = () => Math.floor (Date.now() / 1000), log = console.log } = {}) {
  const stripeKey = env.STRIPE_API_KEY, resendKey = env.RESEND_API_KEY, version = (env.UPDATE_VERSION || "").trim();
  if (! stripeKey || ! resendKey) { log("Missing STRIPE_API_KEY or RESEND_API_KEY."); return { sent: 0, failed: 1 }; }
  if (! /^\d+\.\d+\.\d+$/.test (version)) { log("UPDATE_VERSION must look like 1.7.1."); return { sent: 0, failed: 1 }; }
  const dryRun = env.DRY_RUN === "1" || env.DRY_RUN === "true";
  const daysBack = Math.max(1, Math.min(365, parseInt(env.DAYS_BACK || "90", 10) || 90));
  const from = env.FROM_EMAIL || "Lumen <support@lumenaudiovst.com>";
  const stripe = async (path) => {
    const res = await fetchImpl(STRIPE + path, { headers: { Authorization: "Bearer " + stripeKey } });
    const body = await res.json().catch(() => ({}));
    if (! res.ok) throw new Error(`Stripe ${res.status}: ${body.error && body.error.message || "request failed"}`);
    return body;
  };

  const sessions = [];
  let after = null;
  for (let page = 0; page < 20; ++page)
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

  const stateFile = env.STATE_FILE || "";
  const done = new Set (stateFile && fs.existsSync (stateFile) ? JSON.parse (fs.readFileSync (stateFile, "utf8") || "[]") : []);
  const keyFor = (email) => crypto.createHash ("sha256").update (version + ":" + email).digest ("hex");
  const seen = new Set();
  const result = { sent: 0, failed: 0, skipped: 0, reasons: {} };
  const skip = (why) => { ++result.skipped; result.reasons[why] = (result.reasons[why] || 0) + 1; };

  for (const s of sessions)
  {
    if (s.payment_status !== "paid" && s.payment_status !== "no_payment_required") { skip ("not paid"); continue; }
    const pi = s.payment_intent;
    if (pi && typeof pi === "object" && pi.latest_charge && typeof pi.latest_charge === "object" && pi.latest_charge.refunded) { skip ("refunded"); continue; }
    const email = ((s.customer_details && s.customer_details.email) || (pi && pi.receipt_email) || "").trim().toLowerCase();
    if (! email) { skip ("no email address"); continue; }
    if (seen.has (email)) { skip ("same buyer, another checkout"); continue; }
    seen.add (email);
    const key = keyFor (email);
    if (done.has (key)) { skip ("already got this update email"); continue; }
    if (dryRun) { log(`[dry run] would email ${maskEmail (email)} about ${version}`); ++result.sent; continue; }

    const mail = buildUpdateEmail ({ siteUrl: env.SITE_URL, name: s.customer_details && s.customer_details.name, version });
    try
    {
      const res = await fetchImpl(RESEND, {
        method: "POST",
        headers: { Authorization: "Bearer " + resendKey, "Content-Type": "application/json", "Idempotency-Key": "lumen-update-" + key.slice (0, 40) },
        body: JSON.stringify({ from, to: [email], subject: mail.subject, text: mail.text, html: mail.html, ...(env.REPLY_TO ? { reply_to: env.REPLY_TO } : {}) }),
      });
      if (! res.ok) throw new Error(`Resend replied ${res.status}`);
      done.add (key);
      if (stateFile) fs.writeFileSync (stateFile, JSON.stringify ([...done].sort(), null, 1) + "\n"); // save after every email
      log(`Emailed the ${version} update to ${maskEmail (email)}.`);
      ++result.sent;
    }
    catch (e) { log(`FAILED for ${maskEmail (email)}: ${e.message}`); ++result.failed; }
  }
  log(`Found ${sessions.length} completed checkout(s) in the last ${daysBack} days (${seen.size} different buyers).`);
  for (const [why, n] of Object.entries (result.reasons)) log(`  skipped ${n}: ${why}`);
  log(`Done. Sent ${result.sent}, skipped ${result.skipped}, failed ${result.failed}.`);
  return result;
}

if (import.meta.url === `file://${process.argv[1]}`)
  run().then((r) => { if (r.failed > 0) process.exitCode = 1; });
