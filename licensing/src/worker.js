// Lumen licence server (Cloudflare Worker + D1).
//
//   POST /v1/activate       {key, deviceId, platform, version}  -> adds this computer (max 2) or says device_limit
//   POST /v1/validate       {key, deviceId}                      -> is this computer still activated?
//   POST /v1/deactivate     {key, deviceId}                      -> frees this computer's slot
//   POST /v1/trial          {email, os, updates, website}       -> emails the free trial download links (website form)
//   POST /v1/reset-devices  {key, email}                         -> frees all slots (owner's email must match, max 3 per 30 days)
//   GET  /v1/session-key?session_id=cs_...                       -> the key for a new purchase (thank-you page)
//   GET  /v1/emailed?session_id=cs_...                           -> has this checkout been emailed? (used by the backup checker)
//   POST /webhook/stripe                                         -> creates keys after payment, revokes after refund/dispute
//   POST /admin/create | /admin/revoke | /admin/reset ; GET /admin/lookup   (Bearer ADMIN_TOKEN)

import { buildEmail } from "../../tools/download-email.mjs";
import { buildTrialEmail } from "../../tools/trial-email.mjs";

const KEY_ALPHABET = "ABCDEFGHJKLMNPQRSTUVWXYZ23456789"; // no 0/O/1/I
const KEY_RE = /^LUMEN(-[A-HJ-NP-Z2-9]{5}){4}$/;
const DEVICE_RE = /^[a-f0-9]{64}$/;
const SESSION_RE = /^cs_[A-Za-z0-9_]{10,200}$/;
const DAY = 86400;

const enc = new TextEncoder();

export function generateKey() {
  const bytes = crypto.getRandomValues(new Uint8Array(20));
  let s = "";
  for (const b of bytes) s += KEY_ALPHABET[b & 31]; // 32 symbols, so no modulo bias
  return "LUMEN-" + [0, 5, 10, 15].map((i) => s.slice(i, i + 5)).join("-");
}

export async function sha256Hex(text) {
  const buf = await crypto.subtle.digest("SHA-256", enc.encode(text));
  return [...new Uint8Array(buf)].map((b) => b.toString(16).padStart(2, "0")).join("");
}

async function hmacHex(secret, message) {
  const key = await crypto.subtle.importKey("raw", enc.encode(secret), { name: "HMAC", hash: "SHA-256" }, false, ["sign"]);
  const sig = await crypto.subtle.sign("HMAC", key, enc.encode(message));
  return [...new Uint8Array(sig)].map((b) => b.toString(16).padStart(2, "0")).join("");
}

function safeEqual(a, b) {
  if (typeof a !== "string" || typeof b !== "string" || a.length !== b.length) return false;
  let diff = 0;
  for (let i = 0; i < a.length; i++) diff |= a.charCodeAt(i) ^ b.charCodeAt(i);
  return diff === 0;
}

function corsHeaders(request, env) {
  const origin = request.headers.get("Origin");
  const allowed = (env.ALLOWED_ORIGINS || "").split(",").map((s) => s.trim()).filter(Boolean);
  const h = { "Vary": "Origin" };
  if (origin && allowed.includes(origin)) {
    h["Access-Control-Allow-Origin"] = origin;
    h["Access-Control-Allow-Methods"] = "GET, POST, OPTIONS";
    h["Access-Control-Allow-Headers"] = "Content-Type";
  }
  return h;
}

function json(data, status, extra = {}) {
  return new Response(JSON.stringify(data), {
    status,
    headers: { "Content-Type": "application/json", "Cache-Control": "no-store", ...extra },
  });
}
const fail = (status, error, more = {}) => json({ ok: false, error, ...more }, status);

async function readJson(request, limit = 4096) {
  const text = await request.text();
  if (text.length > limit) return { error: fail(413, "too_large") };
  try {
    const body = JSON.parse(text);
    if (!body || typeof body !== "object" || Array.isArray(body)) throw new Error("not an object");
    return { body };
  } catch {
    return { error: fail(400, "bad_json") };
  }
}

const cleanKey = (k) => (typeof k === "string" ? k.trim().toUpperCase() : "");
const cleanText = (v, max = 40) => (typeof v === "string" ? v.slice(0, max).replace(/[^\w .:+-]/g, "") : "");

export default {
  async fetch(request, env, ctx) {
    return handle(request, env, ctx);
  },
};

export async function handle(request, env, ctx = {}, now = Math.floor(Date.now() / 1000)) {
  const url = new URL(request.url);
  const cors = corsHeaders(request, env);
  const withCors = (res) => {
    for (const [k, v] of Object.entries(cors)) res.headers.set(k, v);
    return res;
  };

  try {
    if (request.method === "OPTIONS") return withCors(new Response(null, { status: 204 }));
    const path = url.pathname;

    if (path === "/" || path === "/health") return withCors(json({ ok: true, service: "lumen-license" }, 200));
    if (path === "/webhook/stripe" && request.method === "POST") return await stripeWebhook(request, env, ctx, now);
    if (path.startsWith("/admin/")) return withCors(await admin(request, env, url, now));

    if (path === "/v1/session-key" && request.method === "GET") return withCors(await sessionKey(env, url, now));
    if (path === "/v1/emailed" && request.method === "GET") return withCors(await emailedStatus(env, url));
    if (request.method === "POST" && path.startsWith("/v1/")) {
      const { body, error } = await readJson(request);
      if (error) return withCors(error);
      const country = request.headers.get("CF-IPCountry") || null; // country only; we never store the IP address
      switch (path) {
        case "/v1/activate": return withCors(await activate(env, body, country, now));
        case "/v1/validate": return withCors(await validate(env, body, now));
        case "/v1/deactivate": return withCors(await deactivate(env, body));
        case "/v1/reset-devices": return withCors(await resetDevices(env, body, now));
        case "/v1/trial": return withCors(await trialRequest(env, body, now));
      }
    }
    return withCors(fail(404, "not_found"));
  } catch (err) {
    console.error("unhandled", err && err.stack ? err.stack : err);
    return withCors(fail(500, "server_error"));
  }
}

// ---------------------------------------------------------------- licences

async function findLicense(env, key) {
  if (!KEY_RE.test(key)) return { error: fail(404, "invalid_key") };
  const id = await sha256Hex(key);
  const lic = await env.DB.prepare("SELECT id, email, status, max_devices FROM licenses WHERE id = ?1").bind(id).first();
  if (!lic) return { error: fail(404, "invalid_key") };
  if (lic.status !== "active") return { error: fail(403, lic.status === "refunded" ? "refunded" : "revoked") };
  return { lic };
}

async function deviceCount(env, id) {
  const row = await env.DB.prepare("SELECT COUNT(*) AS n FROM devices WHERE license_id = ?1").bind(id).first();
  return row ? row.n : 0;
}

async function activate(env, body, country, now) {
  const key = cleanKey(body.key);
  const deviceId = typeof body.deviceId === "string" ? body.deviceId.toLowerCase() : "";
  if (!DEVICE_RE.test(deviceId)) return fail(400, "bad_device");
  const { lic, error } = await findLicense(env, key);
  if (error) return error;

  const platform = cleanText(body.platform, 12);
  const version = cleanText(body.version, 16);

  const existing = await env.DB.prepare("SELECT 1 AS x FROM devices WHERE license_id = ?1 AND device_id = ?2").bind(lic.id, deviceId).first();
  if (existing) {
    await env.DB.prepare("UPDATE devices SET last_seen = ?3, platform = ?4, version = ?5 WHERE license_id = ?1 AND device_id = ?2")
      .bind(lic.id, deviceId, now, platform, version).run();
  } else {
    // One statement: insert only if fewer than max_devices rows exist. Atomic, so parallel requests can't both take the last slot.
    const res = await env.DB.prepare(
      `INSERT INTO devices (license_id, device_id, platform, version, country, first_seen, last_seen)
       SELECT ?1, ?2, ?3, ?4, ?5, ?6, ?6
       WHERE (SELECT COUNT(*) FROM devices WHERE license_id = ?1) < ?7`
    ).bind(lic.id, deviceId, platform, version, country, now, lic.max_devices).run();
    if (!res.meta || res.meta.changes === 0) {
      const rows = await env.DB.prepare("SELECT platform, last_seen FROM devices WHERE license_id = ?1 ORDER BY last_seen DESC").bind(lic.id).all();
      return fail(409, "device_limit", {
        maxDevices: lic.max_devices,
        devices: (rows.results || []).map((d) => ({ platform: d.platform, lastSeen: d.last_seen })),
        purchaseUrl: env.PURCHASE_URL || "",
      });
    }
  }
  return json({ ok: true, devicesUsed: await deviceCount(env, lic.id), maxDevices: lic.max_devices, checkedAt: now }, 200);
}

async function validate(env, body, now) {
  const key = cleanKey(body.key);
  const deviceId = typeof body.deviceId === "string" ? body.deviceId.toLowerCase() : "";
  if (!DEVICE_RE.test(deviceId)) return fail(400, "bad_device");
  const { lic, error } = await findLicense(env, key);
  if (error) return error;
  const res = await env.DB.prepare("UPDATE devices SET last_seen = ?3 WHERE license_id = ?1 AND device_id = ?2").bind(lic.id, deviceId, now).run();
  if (!res.meta || res.meta.changes === 0) return fail(404, "not_activated");
  return json({ ok: true, devicesUsed: await deviceCount(env, lic.id), maxDevices: lic.max_devices, checkedAt: now }, 200);
}

async function deactivate(env, body) {
  const key = cleanKey(body.key);
  const deviceId = typeof body.deviceId === "string" ? body.deviceId.toLowerCase() : "";
  if (!DEVICE_RE.test(deviceId) || !KEY_RE.test(key)) return fail(400, "bad_request");
  const id = await sha256Hex(key);
  await env.DB.prepare("DELETE FROM devices WHERE license_id = ?1 AND device_id = ?2").bind(id, deviceId).run();
  return json({ ok: true }, 200);
}

// The owner (who knows the purchase email) can free all computers, e.g. after a computer was lost. Limited to 3 per 30 days.
async function resetDevices(env, body, now) {
  const key = cleanKey(body.key);
  const email = typeof body.email === "string" ? body.email.trim().toLowerCase() : "";
  const { lic, error } = await findLicense(env, key);
  if (error) return error;
  if (!email || !safeEqual(email, lic.email)) return fail(403, "email_mismatch");
  const row = await env.DB.prepare("SELECT reset_count, last_reset FROM licenses WHERE id = ?1").bind(lic.id).first();
  const recent = row.last_reset && now - row.last_reset < 30 * DAY;
  if (recent && row.reset_count >= 3) return fail(429, "too_many_resets");
  await env.DB.prepare("UPDATE licenses SET reset_count = ?2, last_reset = ?3 WHERE id = ?1")
    .bind(lic.id, recent ? row.reset_count + 1 : 1, now).run();
  await env.DB.prepare("DELETE FROM devices WHERE license_id = ?1").bind(lic.id).run();
  return json({ ok: true }, 200);
}

// ---------------------------------------------------------------- free trial

const EMAIL_RE = /^[^\s@<>",;:()\[\]\\]{1,64}@[A-Za-z0-9](?:[A-Za-z0-9-]{0,61}[A-Za-z0-9])?(?:\.[A-Za-z0-9](?:[A-Za-z0-9-]{0,61}[A-Za-z0-9])?)+$/;
const TRIAL_REPEAT_SECONDS = 60;       // the same address can ask again after this long (e.g. the email went to spam)
const TRIAL_PER_HOUR = 300;            // safety valve: stops anyone from using the form to send a flood of emails

async function trialRequest(env, body, now) {
  // a hidden field real visitors never fill in: bots do
  if (typeof body.website === "string" && body.website.trim() !== "") return json({ ok: true }, 200);
  const email = typeof body.email === "string" ? body.email.trim().toLowerCase() : "";
  if (email.length > 254 || !EMAIL_RE.test(email)) return fail(400, "bad_email");
  if (!env.RESEND_API_KEY) return fail(503, "email_not_set_up");
  const os = body.os === "mac" || body.os === "windows" ? body.os : "other";

  const recent = await env.DB.prepare("SELECT created_at FROM trial_requests WHERE email = ?1 AND emailed = 1 ORDER BY created_at DESC LIMIT 1").bind(email).first();
  if (recent && now - recent.created_at < TRIAL_REPEAT_SECONDS) return json({ ok: true, repeat: true }, 200);   // just sent: don't send again
  const hour = await env.DB.prepare("SELECT COUNT(*) AS n FROM trial_requests WHERE created_at > ?1").bind(now - 3600).first();
  if (hour && hour.n >= TRIAL_PER_HOUR) return fail(429, "busy");

  await env.DB.prepare("INSERT INTO trial_requests (email, created_at, os, updates) VALUES (?1, ?2, ?3, ?4)")
    .bind(email, now, os, body.updates === true ? 1 : 0).run();
  const mail = buildTrialEmail({ siteUrl: env.SITE_URL, os, buyUrl: env.PURCHASE_URL });
  let ok = false;
  try {
    const res = await fetch("https://api.resend.com/emails", {
      method: "POST",
      headers: { "Authorization": "Bearer " + env.RESEND_API_KEY, "Content-Type": "application/json" },
      body: JSON.stringify({ from: env.FROM_EMAIL || "Lumen <support@lumenaudiovst.com>", to: [email], subject: mail.subject, text: mail.text, html: mail.html,
                             ...(env.REPLY_TO ? { reply_to: env.REPLY_TO } : {}) }),
    });
    ok = res.ok;
  } catch (e) { console.error("trial email failed", e && e.message); }
  if (!ok) return fail(502, "email_failed");
  await env.DB.prepare("UPDATE trial_requests SET emailed = 1 WHERE email = ?1 AND created_at = ?2").bind(email, now).run();
  return json({ ok: true }, 200);
}

async function emailedStatus(env, url) {
  const sid = url.searchParams.get("session_id") || "";
  if (!SESSION_RE.test(sid)) return fail(400, "bad_session");
  const row = await env.DB.prepare("SELECT at FROM emailed WHERE session_id = ?1").bind(sid).first();
  return json({ ok: true, emailed: !!row }, 200);
}

async function sessionKey(env, url, now) {
  const sid = url.searchParams.get("session_id") || "";
  if (!SESSION_RE.test(sid)) return fail(400, "bad_session");
  const row = await env.DB.prepare("SELECT license_key, expires_at FROM sessions WHERE session_id = ?1").bind(sid).first();
  if (!row || row.expires_at < now) return fail(404, "pending");
  return json({ ok: true, key: row.license_key }, 200);
}

// ---------------------------------------------------------------- Stripe

export async function verifyStripeSignature(rawBody, header, secret, now, toleranceSec = 300) {
  if (!header || !secret) return false;
  const parts = Object.fromEntries(header.split(",").map((p) => p.trim().split("=")).filter((p) => p.length === 2));
  const t = parseInt(parts.t, 10);
  const sigs = header.split(",").map((p) => p.trim()).filter((p) => p.startsWith("v1=")).map((p) => p.slice(3));
  if (!t || !sigs.length || Math.abs(now - t) > toleranceSec) return false;
  const expected = await hmacHex(secret, `${t}.${rawBody}`);
  return sigs.some((s) => safeEqual(s, expected));
}

async function createLicense(env, { email, session, paymentIntent, source, note, maxDevices }, now) {
  const key = generateKey();
  const id = await sha256Hex(key);
  await env.DB.prepare(
    `INSERT INTO licenses (id, email, status, max_devices, source, stripe_session, stripe_payment_intent, note, created_at)
     VALUES (?1, ?2, 'active', ?3, ?4, ?5, ?6, ?7, ?8)`
  ).bind(id, (email || "").toLowerCase(), maxDevices || parseInt(env.MAX_DEVICES || "2", 10), source, session || null, paymentIntent || null, note || null, now).run();
  return key;
}

// The download email; with the buyer's licence key in it when keys are switched on (KEYS_ENABLED = "1").
async function sendBuyerEmail(env, session, key) {
  const to = session.customer_details.email;
  const withKey = env.KEYS_ENABLED === "1" ? key : null;
  const mail = buildEmail({ siteUrl: env.SITE_URL, name: session.customer_details.name, key: withKey });
  const res = await fetch("https://api.resend.com/emails", {
    method: "POST",
    headers: { "Authorization": "Bearer " + env.RESEND_API_KEY, "Content-Type": "application/json", "Idempotency-Key": (withKey ? "lumen-key-" : "lumen-download-") + session.id },
    body: JSON.stringify({ from: env.FROM_EMAIL || "Lumen <support@lumenaudiovst.com>", to: [to], subject: mail.subject, text: mail.text, html: mail.html,
                           ...(env.REPLY_TO ? { reply_to: env.REPLY_TO } : {}) }),
  });
  return res.ok;
}

// Makes sure a checkout has a licence and its buyer has been emailed (once). Used by the Stripe webhook and by the
// backup checker on GitHub (/admin/deliver). Returns ok: false only when the email could not be sent.
async function deliver(env, { id, email, name, paymentIntent }, now) {
  let created = false;
  let key = null;
  const existing = await env.DB.prepare("SELECT id FROM licenses WHERE stripe_session = ?1").bind(id).first();
  if (!existing) {
    key = await createLicense(env, { email, session: id, paymentIntent, source: "stripe" }, now);
    created = true;
  } else {
    const row = await env.DB.prepare("SELECT license_key FROM sessions WHERE session_id = ?1").bind(id).first();
    key = row ? row.license_key : null;
  }

  const done = await env.DB.prepare("SELECT at FROM emailed WHERE session_id = ?1").bind(id).first();
  if (done) return { ok: true, created, emailed: true, duplicate: true };

  if (existing && !key) {
    // the temporary copy of the key is gone and the buyer never got it: give this licence a fresh key
    key = generateKey();
    const newId = await sha256Hex(key);
    await env.DB.prepare("DELETE FROM devices WHERE license_id = ?1").bind(existing.id).run();
    await env.DB.prepare("UPDATE licenses SET id = ?1 WHERE id = ?2").bind(newId, existing.id).run();
  }
  if (created || (existing && key))
    await env.DB.prepare("INSERT OR REPLACE INTO sessions (session_id, license_key, expires_at) VALUES (?1, ?2, ?3)").bind(id, key, now + DAY).run();

  if (!email || !env.RESEND_API_KEY) return { ok: true, created, emailed: false };
  let ok = false;
  try { ok = await sendBuyerEmail(env, { id, customer_details: { email, name } }, key); }
  catch (e) { console.error("email failed", e && e.message); }
  if (!ok) return { ok: false, created, emailed: false };
  await env.DB.prepare("INSERT OR IGNORE INTO emailed (session_id, at) VALUES (?1, ?2)").bind(id, now).run();
  return { ok: true, created, emailed: true };
}

async function stripeWebhook(request, env, ctx, now) {
  const raw = await request.text();
  if (raw.length > 262144) return fail(413, "too_large");
  const ok = await verifyStripeSignature(raw, request.headers.get("Stripe-Signature"), env.STRIPE_WEBHOOK_SECRET, now);
  if (!ok) return fail(400, "bad_signature");

  let event;
  try { event = JSON.parse(raw); } catch { return fail(400, "bad_json"); }
  if (!event || typeof event.id !== "string" || !event.data || !event.data.object) return fail(400, "bad_event");

  // Stripe can send the same event more than once.
  const seen = await env.DB.prepare("INSERT OR IGNORE INTO events (id, at) VALUES (?1, ?2)").bind(event.id, now).run();
  if (seen.meta && seen.meta.changes === 0) return json({ ok: true, duplicate: true }, 200);

  const obj = event.data.object;
  const type = event.type;
  await env.DB.prepare("DELETE FROM sessions WHERE expires_at < ?1").bind(now).run();

  if (type === "checkout.session.completed" || type === "checkout.session.async_payment_succeeded") {
    // free orders (100% promo code) arrive as "no_payment_required"
    const free = obj.payment_status === "no_payment_required" && obj.amount_total === 0;
    if (obj.payment_status !== "paid" && !free) return json({ ok: true, ignored: "unpaid" }, 200);
    if (env.PAYMENT_LINK_ID && obj.payment_link !== env.PAYMENT_LINK_ID) return json({ ok: true, ignored: "other_product" }, 200);
    let r;
    try {
      r = await deliver(env, { id: obj.id, email: obj.customer_details && obj.customer_details.email,
                               name: obj.customer_details && obj.customer_details.name, paymentIntent: obj.payment_intent }, now);
    } catch (err) {
      // e.g. a database error: forget the event id, or Stripe's retry would be dropped as a duplicate
      await env.DB.prepare("DELETE FROM events WHERE id = ?1").bind(event.id).run().catch(() => {});
      throw err;
    }
    if (!r.ok) {
      // let Stripe send the event again later (it retries for up to 3 days); the backup checker also picks it up
      await env.DB.prepare("DELETE FROM events WHERE id = ?1").bind(event.id).run();
      return fail(502, "email_failed");
    }
    return json({ ok: true, created: r.created, emailed: r.emailed, ...(r.duplicate ? { duplicate: true } : {}) }, 200);
  }

  if (type === "charge.refunded") {
    if (obj.refunded === true && obj.payment_intent) {
      await env.DB.prepare("UPDATE licenses SET status = 'refunded' WHERE stripe_payment_intent = ?1").bind(obj.payment_intent).run();
    }
    return json({ ok: true }, 200);
  }
  if (type === "charge.dispute.created" && obj.payment_intent) {
    await env.DB.prepare("UPDATE licenses SET status = 'disputed' WHERE stripe_payment_intent = ?1 AND status = 'active'").bind(obj.payment_intent).run();
    return json({ ok: true }, 200);
  }
  if (type === "charge.dispute.closed" && obj.payment_intent && obj.status === "won") {
    await env.DB.prepare("UPDATE licenses SET status = 'active' WHERE stripe_payment_intent = ?1 AND status = 'disputed'").bind(obj.payment_intent).run();
    return json({ ok: true }, 200);
  }
  return json({ ok: true, ignored: type }, 200);
}

// ---------------------------------------------------------------- admin (you, with the ADMIN_TOKEN)

async function admin(request, env, url, now) {
  const auth = request.headers.get("Authorization") || "";
  if (!env.ADMIN_TOKEN || !safeEqual(auth, "Bearer " + env.ADMIN_TOKEN)) return fail(401, "unauthorized");
  const path = url.pathname;

  if (path === "/admin/lookup" && request.method === "GET") {
    const email = (url.searchParams.get("email") || "").trim().toLowerCase();
    if (!email) return fail(400, "email_required");
    const rows = await env.DB.prepare(
      `SELECT substr(id, 1, 8) AS ref, status, source, max_devices, created_at,
              (SELECT COUNT(*) FROM devices d WHERE d.license_id = licenses.id) AS devices
       FROM licenses WHERE email = ?1 ORDER BY created_at DESC`
    ).bind(email).all();
    return json({ ok: true, licenses: rows.results || [] }, 200);
  }

  if (request.method !== "POST") return fail(405, "method_not_allowed");
  const { body, error } = await readJson(request);
  if (error) return error;

  if (path === "/admin/deliver") {
    const id = typeof body.sessionId === "string" ? body.sessionId : "";
    if (!SESSION_RE.test(id)) return fail(400, "bad_session");
    const email = typeof body.email === "string" ? body.email.trim() : "";
    if (!email.includes("@")) return fail(400, "email_required");
    const r = await deliver(env, { id, email, name: cleanText(body.name, 80), paymentIntent: typeof body.paymentIntent === "string" ? body.paymentIntent : null }, now);
    return r.ok ? json({ ok: true, created: r.created, emailed: r.emailed, duplicate: !!r.duplicate }, 200) : fail(502, "email_failed");
  }

  if (path === "/admin/create") {
    const email = typeof body.email === "string" ? body.email.trim().toLowerCase() : "";
    if (!email.includes("@")) return fail(400, "email_required");
    const maxDevices = Number.isInteger(body.maxDevices) && body.maxDevices >= 1 && body.maxDevices <= 20 ? body.maxDevices : undefined;
    const key = await createLicense(env, { email, source: "admin", note: cleanText(body.note, 80), maxDevices }, now);
    return json({ ok: true, key }, 200);
  }
  const key = cleanKey(body.key);
  const email = typeof body.email === "string" ? body.email.trim().toLowerCase() : "";
  let where, arg;
  if (KEY_RE.test(key)) { where = "id = ?1"; arg = await sha256Hex(key); }
  else if (email) { where = "email = ?1"; arg = email; }
  else return fail(400, "key_or_email_required");

  if (path === "/admin/revoke") {
    const res = await env.DB.prepare(`UPDATE licenses SET status = 'revoked' WHERE ${where}`).bind(arg).run();
    return json({ ok: true, changed: res.meta.changes }, 200);
  }
  if (path === "/admin/reset") {
    const res = await env.DB.prepare(`DELETE FROM devices WHERE license_id IN (SELECT id FROM licenses WHERE ${where})`).bind(arg).run();
    return json({ ok: true, changed: res.meta.changes }, 200);
  }
  return fail(404, "not_found");
}
