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
//   INSTANT_SERVER_URL  the instant sender (licence server). When set, this checker is only the backup: it waits
//            3 minutes after a checkout, then asks the server whether the buyer was emailed, and only emails them if not.
//   KEYS_ON=1   Lumen needs licence keys: buyers the server missed are delivered through the server (/admin/deliver,
//            with ADMIN_TOKEN) so they get their key. This checker never sends an email without a key then.
//   STATE_FILE  path of the saved list of free orders already emailed (the workflow keeps it on the email-state branch)
//   DRY_RUN=1  shows who would get an email, and sends nothing.

import crypto from "node:crypto";
import fs from "node:fs";

const STRIPE = "https://api.stripe.com/v1";
const RESEND = "https://api.resend.com/emails";
import { buildEmail } from "./download-email.mjs";
export { buildEmail };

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

  // the instant sender handles new checkouts; this asks it whether it already emailed one
  const instant = (env.INSTANT_SERVER_URL || "").replace(/\/$/, "");
  const instantStatus = async (s) => {
    if (! instant) return "no";
    if (s.created && s.created > now() - 180) return "wait";
    try
    {
      const res = await fetchImpl (instant + "/v1/emailed?session_id=" + encodeURIComponent (s.id));
      const body = await res.json().catch (() => ({}));
      return res.ok && body.emailed === true ? "done" : "no";
    }
    catch { return "no"; }   // server unreachable: send it from here
  };

  const keysOn = env.KEYS_ON === "1";
  // sends the email; throws when it was not accepted
  const sendMail = async (s, to) => {
    if (keysOn)
    {
      if (! instant || ! env.ADMIN_TOKEN) throw new Error ("licence keys are on but the licence server isn't reachable");
      const res = await fetchImpl (instant + "/admin/deliver", {
        method: "POST",
        headers: { Authorization: "Bearer " + env.ADMIN_TOKEN, "Content-Type": "application/json" },
        body: JSON.stringify ({ sessionId: s.id, email: to, name: s.customer_details && s.customer_details.name,
                                paymentIntent: s.payment_intent && typeof s.payment_intent === "object" ? s.payment_intent.id : s.payment_intent }),
      });
      if (! res.ok) throw new Error (`licence server replied ${res.status}`);
      return;
    }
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
      const st = await instantStatus (s);
      if (st === "wait") { skip ("new checkout, left to the instant sender for 3 minutes"); continue; }
      if (st === "done") { if (! dryRun) { sentFree.add (key); stateChanged = true; } skip ("already emailed by the instant sender"); continue; }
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

    const st = await instantStatus (s);
    if (st === "wait") { skip ("new checkout, left to the instant sender for 3 minutes"); continue; }
    if (st === "done")
    {
      if (! dryRun)
        await stripe("/payment_intents/" + pi.id, { method: "POST", headers: { "Content-Type": "application/x-www-form-urlencoded" },
                                                    body: form ({ "metadata[lumen_download_email]": String (now()) }) }).catch (() => {});
      skip ("already emailed by the instant sender");
      continue;
    }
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
