import { test } from "node:test";
import assert from "node:assert/strict";
import { handle, generateKey, sha256Hex, verifyStripeSignature } from "../src/worker.js";
import { makeDb } from "./d1-shim.mjs";

const NOW = 1_800_000_000;
const SECRET = "whsec_test_secret";
const device = (n) => String(n).padStart(2, "0").repeat(32); // 64 hex chars

function setup(extra = {}) {
  const sent = [];
  const realFetch = globalThis.fetch;
  const mail = { status: 200 };
  globalThis.fetch = async (url, init) => { sent.push({ url, init }); return new Response("{}", { status: mail.status }); };
  const env = {
    DB: makeDb(), MAX_DEVICES: "2", PURCHASE_URL: "https://buy.example/lumen",
    STRIPE_WEBHOOK_SECRET: SECRET, ADMIN_TOKEN: "admin-secret", RESEND_API_KEY: "re_test",
    ALLOWED_ORIGINS: "https://lumenaudiovst.com", KEYS_ENABLED: "1", ...extra,
  };
  const call = async (method, path, body, headers = {}, at = NOW) => {
    const init = { method, headers: { "Content-Type": "application/json", ...headers } };
    if (body !== undefined) init.body = typeof body === "string" ? body : JSON.stringify(body);
    const res = await handle(new Request("https://lic.test" + path, init), env, {}, at);
    return { status: res.status, body: await res.json().catch(() => null), headers: res.headers };
  };
  const admin = (method, path, body) => call(method, path, body, { Authorization: "Bearer admin-secret" });
  const newKey = async (email = "buyer@example.com") => (await admin("POST", "/admin/create", { email })).body.key;
  return { env, call, admin, newKey, sent, mail, restore: () => { globalThis.fetch = realFetch; } };
}

async function stripeEvent(env, call, event, at = NOW, secret = SECRET) {
  const raw = JSON.stringify(event);
  const key = await crypto.subtle.importKey("raw", new TextEncoder().encode(secret), { name: "HMAC", hash: "SHA-256" }, false, ["sign"]);
  const sig = [...new Uint8Array(await crypto.subtle.sign("HMAC", key, new TextEncoder().encode(`${at}.${raw}`)))].map((b) => b.toString(16).padStart(2, "0")).join("");
  return call("POST", "/webhook/stripe", raw, { "Stripe-Signature": `t=${at},v1=${sig}` }, at);
}
const paidSession = (id = "cs_test_abc1234567", pi = "pi_1", email = "Buyer@Example.com") => ({
  id: "evt_" + id, type: "checkout.session.completed",
  data: { object: { id, payment_status: "paid", payment_intent: pi, customer_details: { email } } },
});

test("keys have the right format and are unique", async () => {
  const keys = new Set(Array.from({ length: 500 }, generateKey));
  assert.equal(keys.size, 500);
  for (const k of keys) assert.match(k, /^LUMEN(-[A-HJ-NP-Z2-9]{5}){4}$/);
});

test("two computers can activate; the third is refused with a purchase link", async () => {
  const t = setup(); const key = await t.newKey();
  assert.equal((await t.call("POST", "/v1/activate", { key, deviceId: device(1), platform: "Mac", version: "1.5" })).body.devicesUsed, 1);
  assert.equal((await t.call("POST", "/v1/activate", { key, deviceId: device(2), platform: "Windows", version: "1.5" })).body.devicesUsed, 2);
  const third = await t.call("POST", "/v1/activate", { key, deviceId: device(3), platform: "Mac", version: "1.5" });
  assert.equal(third.status, 409);
  assert.equal(third.body.error, "device_limit");
  assert.equal(third.body.maxDevices, 2);
  assert.equal(third.body.purchaseUrl, "https://buy.example/lumen");
  assert.equal(third.body.devices.length, 2);
  assert.ok(!JSON.stringify(third.body).includes(device(1)), "must not leak other computers' ids");
  t.restore();
});

test("re-activating the same computer does not use another slot", async () => {
  const t = setup(); const key = await t.newKey();
  for (let i = 0; i < 5; i++) assert.equal((await t.call("POST", "/v1/activate", { key, deviceId: device(1) })).body.devicesUsed, 1);
  assert.equal((await t.call("POST", "/v1/activate", { key, deviceId: device(2) })).status, 200);
  t.restore();
});

test("parallel activations can never exceed the limit", async () => {
  const t = setup(); const key = await t.newKey();
  const results = await Promise.all(Array.from({ length: 12 }, (_, i) => t.call("POST", "/v1/activate", { key, deviceId: device(i + 1) })));
  assert.equal(results.filter((r) => r.status === 200).length, 2);
  assert.equal(results.filter((r) => r.status === 409).length, 10);
  assert.equal(t.env.DB.raw.prepare("SELECT COUNT(*) AS n FROM devices").get().n, 2);
  t.restore();
});

test("deactivating frees a slot", async () => {
  const t = setup(); const key = await t.newKey();
  await t.call("POST", "/v1/activate", { key, deviceId: device(1) });
  await t.call("POST", "/v1/activate", { key, deviceId: device(2) });
  assert.equal((await t.call("POST", "/v1/activate", { key, deviceId: device(3) })).status, 409);
  assert.equal((await t.call("POST", "/v1/deactivate", { key, deviceId: device(1) })).status, 200);
  assert.equal((await t.call("POST", "/v1/activate", { key, deviceId: device(3) })).status, 200);
  t.restore();
});

test("validate: activated computer passes, unknown computer is told to activate", async () => {
  const t = setup(); const key = await t.newKey();
  await t.call("POST", "/v1/activate", { key, deviceId: device(1) });
  assert.equal((await t.call("POST", "/v1/validate", { key, deviceId: device(1) })).status, 200);
  const other = await t.call("POST", "/v1/validate", { key, deviceId: device(9) });
  assert.equal(other.status, 404); assert.equal(other.body.error, "not_activated");
  assert.equal(t.env.DB.raw.prepare("SELECT COUNT(*) AS n FROM devices").get().n, 1, "validate must not add a computer");
  t.restore();
});

test("bad input is rejected cleanly", async () => {
  const t = setup(); const key = await t.newKey();
  assert.equal((await t.call("POST", "/v1/activate", "not json")).body.error, "bad_json");
  assert.equal((await t.call("POST", "/v1/activate", "[1,2]")).body.error, "bad_json");
  assert.equal((await t.call("POST", "/v1/activate", { key: "nope", deviceId: device(1) })).body.error, "invalid_key");
  assert.equal((await t.call("POST", "/v1/activate", { key: "LUMEN-AAAAA-AAAAA-AAAAA-AAAAA", deviceId: device(1) })).body.error, "invalid_key");
  assert.equal((await t.call("POST", "/v1/activate", { key, deviceId: "short" })).body.error, "bad_device");
  assert.equal((await t.call("POST", "/v1/activate", { key, deviceId: device(1), platform: "x".repeat(5000) })).status, 413);
  assert.equal((await t.call("POST", "/v1/activate", { key: { $ne: 1 }, deviceId: device(1) })).body.error, "invalid_key");
  assert.equal((await t.call("POST", "/v1/activate", { key: "' OR 1=1 --", deviceId: device(1) })).body.error, "invalid_key");
  assert.equal((await t.call("GET", "/v1/activate")).status, 404);
  assert.equal((await t.call("POST", "/nope", {})).status, 404);
  t.restore();
});

test("keys are accepted in lower case and with spaces around them", async () => {
  const t = setup(); const key = await t.newKey();
  assert.equal((await t.call("POST", "/v1/activate", { key: `  ${key.toLowerCase()} `, deviceId: device(1) })).status, 200);
  t.restore();
});

test("the database never stores the key itself", async () => {
  const t = setup(); const key = await t.newKey();
  const rows = JSON.stringify(t.env.DB.raw.prepare("SELECT * FROM licenses").all());
  assert.ok(!rows.includes(key));
  assert.ok(rows.includes(await sha256Hex(key)));
  t.restore();
});

test("Stripe signature checks", async () => {
  const body = '{"a":1}';
  const mk = async (t, secret = SECRET) => {
    const k = await crypto.subtle.importKey("raw", new TextEncoder().encode(secret), { name: "HMAC", hash: "SHA-256" }, false, ["sign"]);
    return [...new Uint8Array(await crypto.subtle.sign("HMAC", k, new TextEncoder().encode(`${t}.${body}`)))].map((b) => b.toString(16).padStart(2, "0")).join("");
  };
  assert.equal(await verifyStripeSignature(body, `t=${NOW},v1=${await mk(NOW)}`, SECRET, NOW), true);
  assert.equal(await verifyStripeSignature(body, `t=${NOW},v1=${await mk(NOW, "wrong")}`, SECRET, NOW), false, "wrong secret");
  assert.equal(await verifyStripeSignature(body + " ", `t=${NOW},v1=${await mk(NOW)}`, SECRET, NOW), false, "tampered body");
  assert.equal(await verifyStripeSignature(body, `t=${NOW - 1000},v1=${await mk(NOW - 1000)}`, SECRET, NOW), false, "replay outside tolerance");
  assert.equal(await verifyStripeSignature(body, `t=${NOW},v1=${await mk(NOW)},v1=deadbeef`, SECRET, NOW), true, "any matching v1");
  assert.equal(await verifyStripeSignature(body, "", SECRET, NOW), false);
  assert.equal(await verifyStripeSignature(body, `t=${NOW},v1=${await mk(NOW)}`, "", NOW), false, "no secret configured");
});

test("webhook with a bad signature is rejected and creates nothing", async () => {
  const t = setup();
  const res = await stripeEvent(t.env, t.call, paidSession(), NOW, "whsec_other");
  assert.equal(res.status, 400);
  assert.equal(t.env.DB.raw.prepare("SELECT COUNT(*) AS n FROM licenses").get().n, 0);
  t.restore();
});

test("a paid checkout creates one key, emails it, and the thank-you page can fetch it", async () => {
  const t = setup();
  const res = await stripeEvent(t.env, t.call, paidSession());
  assert.equal(res.status, 200); assert.equal(res.body.created, true);
  assert.equal(t.sent.length, 1);
  const payload = JSON.parse(t.sent[0].init.body);
  assert.deepEqual(payload.to, ["Buyer@Example.com"]);
  const emailedKey = payload.text.match(/LUMEN(-[A-Z0-9]{5}){4}/)[0];
  assert.ok(payload.text.includes("releases/latest/download/Lumen-macOS.zip") && payload.text.includes("releases/latest/download/Lumen-Windows.zip"), "email has both download links");
  const got = await t.call("GET", "/v1/session-key?session_id=cs_test_abc1234567");
  assert.equal(got.body.key, emailedKey);
  assert.equal((await t.call("POST", "/v1/activate", { key: emailedKey, deviceId: device(1) })).status, 200);
  assert.equal(t.env.DB.raw.prepare("SELECT email FROM licenses").get().email, "buyer@example.com");
  t.restore();
});

test("duplicate Stripe events and re-sent sessions do not create a second key", async () => {
  const t = setup();
  await stripeEvent(t.env, t.call, paidSession());
  assert.equal((await stripeEvent(t.env, t.call, paidSession())).body.duplicate, true);
  const again = paidSession(); again.id = "evt_other_id";
  assert.equal((await stripeEvent(t.env, t.call, again)).body.duplicate, true);
  assert.equal(t.env.DB.raw.prepare("SELECT COUNT(*) AS n FROM licenses").get().n, 1);
  assert.equal(t.sent.length, 1);
  t.restore();
});

test("unpaid checkout sessions get no key", async () => {
  const t = setup();
  const ev = paidSession(); ev.data.object.payment_status = "unpaid";
  assert.equal((await stripeEvent(t.env, t.call, ev)).body.ignored, "unpaid");
  assert.equal(t.env.DB.raw.prepare("SELECT COUNT(*) AS n FROM licenses").get().n, 0);
  t.restore();
});

test("the temporary key copy expires after 24 hours", async () => {
  const t = setup();
  await stripeEvent(t.env, t.call, paidSession());
  assert.equal((await t.call("GET", "/v1/session-key?session_id=cs_test_abc1234567", undefined, {}, NOW + 3600)).status, 200);
  assert.equal((await t.call("GET", "/v1/session-key?session_id=cs_test_abc1234567", undefined, {}, NOW + 86401)).status, 404);
  assert.equal((await t.call("GET", "/v1/session-key?session_id=bad")).status, 400);
  t.restore();
});

test("a full refund switches the licence off; a partial refund does not", async () => {
  const t = setup();
  await stripeEvent(t.env, t.call, paidSession());
  const key = (await t.call("GET", "/v1/session-key?session_id=cs_test_abc1234567")).body.key;
  await t.call("POST", "/v1/activate", { key, deviceId: device(1) });
  await stripeEvent(t.env, t.call, { id: "evt_r1", type: "charge.refunded", data: { object: { payment_intent: "pi_1", refunded: false } } });
  assert.equal((await t.call("POST", "/v1/validate", { key, deviceId: device(1) })).status, 200, "partial refund keeps licence");
  await stripeEvent(t.env, t.call, { id: "evt_r2", type: "charge.refunded", data: { object: { payment_intent: "pi_1", refunded: true } } });
  const after = await t.call("POST", "/v1/validate", { key, deviceId: device(1) });
  assert.equal(after.status, 403); assert.equal(after.body.error, "refunded");
  assert.equal((await t.call("POST", "/v1/activate", { key, deviceId: device(2) })).body.error, "refunded");
  t.restore();
});

test("disputes switch the licence off, and winning one switches it back on", async () => {
  const t = setup();
  await stripeEvent(t.env, t.call, paidSession());
  const key = (await t.call("GET", "/v1/session-key?session_id=cs_test_abc1234567")).body.key;
  await stripeEvent(t.env, t.call, { id: "evt_d1", type: "charge.dispute.created", data: { object: { payment_intent: "pi_1" } } });
  assert.equal((await t.call("POST", "/v1/activate", { key, deviceId: device(1) })).status, 403);
  await stripeEvent(t.env, t.call, { id: "evt_d2", type: "charge.dispute.closed", data: { object: { payment_intent: "pi_1", status: "won" } } });
  assert.equal((await t.call("POST", "/v1/activate", { key, deviceId: device(1) })).status, 200);
  t.restore();
});

test("owner can free all computers with the purchase email, at most 3 times per 30 days", async () => {
  const t = setup(); const key = await t.newKey("owner@example.com");
  await t.call("POST", "/v1/activate", { key, deviceId: device(1) });
  await t.call("POST", "/v1/activate", { key, deviceId: device(2) });
  assert.equal((await t.call("POST", "/v1/reset-devices", { key, email: "sharer@example.com" })).body.error, "email_mismatch");
  assert.equal((await t.call("POST", "/v1/reset-devices", { key })).body.error, "email_mismatch");
  assert.equal((await t.call("POST", "/v1/reset-devices", { key, email: " Owner@Example.com " })).status, 200);
  assert.equal(t.env.DB.raw.prepare("SELECT COUNT(*) AS n FROM devices").get().n, 0);
  for (let i = 0; i < 2; i++) assert.equal((await t.call("POST", "/v1/reset-devices", { key, email: "owner@example.com" })).status, 200);
  assert.equal((await t.call("POST", "/v1/reset-devices", { key, email: "owner@example.com" })).status, 429);
  assert.equal((await t.call("POST", "/v1/reset-devices", { key, email: "owner@example.com" }, {}, NOW + 31 * 86400)).status, 200, "allowed again after 30 days");
  t.restore();
});

test("admin routes need the token", async () => {
  const t = setup();
  assert.equal((await t.call("POST", "/admin/create", { email: "a@b.co" })).status, 401);
  assert.equal((await t.call("POST", "/admin/create", { email: "a@b.co" }, { Authorization: "Bearer wrong" })).status, 401);
  const noToken = setup({ ADMIN_TOKEN: "" });
  assert.equal((await noToken.call("POST", "/admin/create", { email: "a@b.co" }, { Authorization: "Bearer " })).status, 401, "unset token must not allow empty bearer");
  t.restore(); noToken.restore();
});

test("admin can create tester keys, look them up, reset and revoke", async () => {
  const t = setup(); const key = await t.newKey("friend@example.com");
  await t.call("POST", "/v1/activate", { key, deviceId: device(1) });
  const look = await t.admin("GET", "/admin/lookup?email=friend@example.com");
  assert.equal(look.body.licenses.length, 1); assert.equal(look.body.licenses[0].devices, 1);
  assert.ok(!JSON.stringify(look.body).includes(key));
  assert.equal((await t.admin("POST", "/admin/reset", { key })).body.changed, 1);
  assert.equal((await t.admin("POST", "/admin/revoke", { email: "friend@example.com" })).body.changed, 1);
  assert.equal((await t.call("POST", "/v1/activate", { key, deviceId: device(1) })).body.error, "revoked");
  const five = await t.admin("POST", "/admin/create", { email: "studio@example.com", maxDevices: 5 });
  for (let i = 1; i <= 5; i++) assert.equal((await t.call("POST", "/v1/activate", { key: five.body.key, deviceId: device(i) })).status, 200);
  assert.equal((await t.call("POST", "/v1/activate", { key: five.body.key, deviceId: device(6) })).status, 409);
  t.restore();
});

test("CORS only for the website's origins", async () => {
  const t = setup();
  const ok = await t.call("GET", "/health", undefined, { Origin: "https://lumenaudiovst.com" });
  assert.equal(ok.headers.get("Access-Control-Allow-Origin"), "https://lumenaudiovst.com");
  const bad = await t.call("GET", "/health", undefined, { Origin: "https://evil.example" });
  assert.equal(bad.headers.get("Access-Control-Allow-Origin"), null);
  assert.equal((await t.call("OPTIONS", "/v1/activate", undefined, { Origin: "https://lumenaudiovst.com" })).status, 204);
  t.restore();
});

test("country is recorded but the IP address is not", async () => {
  const t = setup(); const key = await t.newKey();
  await t.call("POST", "/v1/activate", { key, deviceId: device(1) }, { "CF-IPCountry": "DE", "CF-Connecting-IP": "203.0.113.9" });
  const row = t.env.DB.raw.prepare("SELECT * FROM devices").get();
  assert.equal(row.country, "DE");
  assert.ok(!JSON.stringify(row).includes("203.0.113.9"));
  t.restore();
});

test("keys switched off: the buyer gets the plain download email, with no key in it", async () => {
  const t = setup({ KEYS_ENABLED: "0", REPLY_TO: "support@lumenaudiovst.com" });
  const ev = paidSession(); ev.data.object.customer_details.name = "Max Knecht";
  assert.equal((await stripeEvent(t.env, t.call, ev)).body.emailed, true);
  const payload = JSON.parse(t.sent[0].init.body);
  assert.equal(payload.subject, "Your Lumen download");
  assert.ok(payload.text.startsWith("Hi Max,"));
  assert.ok(!/LUMEN(-[A-Z0-9]{5}){4}/.test(payload.text), "no key while keys are off");
  assert.ok(payload.html.includes("Lumen-Windows.zip") && payload.html.includes("Lumen-macOS.zip"));
  assert.equal(payload.reply_to, "support@lumenaudiovst.com");
  assert.equal(t.sent[0].init.headers["Idempotency-Key"], "lumen-download-cs_test_abc1234567");
  t.restore();
});

test("free orders (100% promo code) are emailed too", async () => {
  const t = setup({ KEYS_ENABLED: "0" });
  const ev = paidSession(); Object.assign(ev.data.object, { payment_status: "no_payment_required", amount_total: 0, payment_intent: null });
  assert.equal((await stripeEvent(t.env, t.call, ev)).body.emailed, true);
  assert.equal(t.sent.length, 1);
  t.restore();
});

test("checkouts for other products are ignored when PAYMENT_LINK_ID is set", async () => {
  const t = setup({ PAYMENT_LINK_ID: "plink_lumen" });
  const other = paidSession(); other.data.object.payment_link = "plink_other";
  assert.equal((await stripeEvent(t.env, t.call, other)).body.ignored, "other_product");
  const lumen = paidSession("cs_test_lumen123456"); lumen.id = "evt_lumen"; lumen.data.object.payment_link = "plink_lumen";
  assert.equal((await stripeEvent(t.env, t.call, lumen)).body.emailed, true);
  assert.equal(t.sent.length, 1);
  t.restore();
});

test("if the email fails, Stripe's retry sends it, with the same key and only one email", async () => {
  const t = setup();
  t.mail.status = 500;
  assert.equal((await stripeEvent(t.env, t.call, paidSession())).status, 502);
  assert.equal((await t.call("GET", "/v1/emailed?session_id=cs_test_abc1234567")).body.emailed, false);
  t.mail.status = 200;
  const retry = await stripeEvent(t.env, t.call, paidSession());   // Stripe re-sends the same event
  assert.equal(retry.status, 200); assert.equal(retry.body.emailed, true);
  assert.equal(t.env.DB.raw.prepare("SELECT COUNT(*) AS n FROM licenses").get().n, 1);
  const k1 = JSON.parse(t.sent[0].init.body).text.match(/LUMEN(-[A-Z0-9]{5}){4}/)[0];
  const k2 = JSON.parse(t.sent[1].init.body).text.match(/LUMEN(-[A-Z0-9]{5}){4}/)[0];
  assert.equal(k1, k2);
  assert.equal((await t.call("GET", "/v1/emailed?session_id=cs_test_abc1234567")).body.emailed, true);
  assert.equal((await stripeEvent(t.env, t.call, paidSession())).body.duplicate, true);
  assert.equal(t.sent.length, 2);
  t.restore();
});

test("emailed status: bad session ids are rejected", async () => {
  const t = setup();
  assert.equal((await t.call("GET", "/v1/emailed?session_id=nope")).status, 400);
  t.restore();
});

test("backup delivery (/admin/deliver): needs the admin token, sends the key once", async () => {
  const t = setup();
  const body = { sessionId: "cs_test_backup12345", email: "late@example.com", name: "Late Buyer", paymentIntent: "pi_9" };
  assert.equal((await t.call("POST", "/admin/deliver", body)).status, 401);
  const r = await t.admin("POST", "/admin/deliver", body);
  assert.equal(r.status, 200); assert.equal(r.body.created, true); assert.equal(r.body.emailed, true);
  const mail = JSON.parse(t.sent[0].init.body);
  assert.equal(mail.subject, "Your Lumen download and licence key");
  const key = mail.text.match(/LUMEN(-[A-Z0-9]{5}){4}/)[0];
  assert.ok(mail.html.includes(key));
  assert.equal((await t.call("POST", "/v1/activate", { key, deviceId: device(1) })).status, 200);
  assert.equal((await t.admin("POST", "/admin/deliver", body)).body.duplicate, true);
  assert.equal(t.sent.length, 1);
  // the webhook for the same checkout arriving later doesn't send a second email either
  const ev = paidSession("cs_test_backup12345"); ev.id = "evt_late";
  assert.equal((await stripeEvent(t.env, t.call, ev)).body.duplicate, true);
  assert.equal(t.sent.length, 1);
  t.restore();
});

test("a key that was never delivered gets a fresh key once its temporary copy is gone", async () => {
  const t = setup();
  t.mail.status = 500;
  await stripeEvent(t.env, t.call, paidSession());                           // key created, email failed
  t.env.DB.raw.prepare("DELETE FROM sessions").run();                        // 24 hours later
  t.mail.status = 200;
  const r = await t.admin("POST", "/admin/deliver", { sessionId: "cs_test_abc1234567", email: "buyer@example.com" });
  assert.equal(r.body.emailed, true);
  const key = JSON.parse(t.sent[t.sent.length - 1].init.body).text.match(/LUMEN(-[A-Z0-9]{5}){4}/)[0];
  assert.equal((await t.call("POST", "/v1/activate", { key, deviceId: device(1) })).status, 200);
  assert.equal(t.env.DB.raw.prepare("SELECT COUNT(*) AS n FROM licenses").get().n, 1);
  t.restore();
});

// ---------------------------------------------------------------- free trial form

test("trial: a valid email gets the download links at once, and is saved", async () => {
  const t = setup({ KEYS_ENABLED: "0" });
  const r = await t.call("POST", "/v1/trial", { email: "  New.Person@Example.com ", os: "windows", updates: true });
  assert.equal(r.status, 200); assert.equal(r.body.ok, true);
  assert.equal(t.sent.length, 1);
  const mail = JSON.parse(t.sent[0].init.body);
  assert.deepEqual(mail.to, ["new.person@example.com"]);
  assert.equal(mail.subject, "Your Lumen free trial download");
  assert.ok(mail.text.includes("releases/latest/download/Lumen-Trial-macOS.zip") && mail.text.includes("releases/latest/download/Lumen-Trial-Windows.zip"));
  assert.ok(mail.text.indexOf("Lumen-Trial-Windows.zip") < mail.text.indexOf("Lumen-Trial-macOS.zip"), "the visitor's own system comes first");
  assert.ok(mail.html.includes("Lumen-Trial-macOS.zip") && mail.html.includes("Lumen-Trial-Windows.zip"));
  assert.ok(mail.text.includes("xattr -dr com.apple.quarantine"), "Mac help is in the email");
  assert.ok(!/LUMEN(-[A-Z0-9]{5}){4}/.test(mail.text), "no licence key in the trial email");
  const row = t.env.DB.raw.prepare("SELECT email, os, updates, emailed FROM trial_requests").get();
  assert.deepEqual({ ...row }, { email: "new.person@example.com", os: "windows", updates: 1, emailed: 1 });
  t.restore();
});

test("trial: Mac visitors see the Mac download first", async () => {
  const t = setup();
  await t.call("POST", "/v1/trial", { email: "mac@example.com", os: "mac" });
  const text = JSON.parse(t.sent[0].init.body).text;
  assert.ok(text.indexOf("Lumen-Trial-macOS.zip") < text.indexOf("Lumen-Trial-Windows.zip"));
  t.restore();
});

test("trial: bad addresses are refused and nothing is sent", async () => {
  const t = setup();
  for (const email of ["", "nope", "a@b", "a b@example.com", "x@@example.com", "<script>@example.com", "a@example.com, b@example.com", "a".repeat(300) + "@example.com", 42, null]) {
    const r = await t.call("POST", "/v1/trial", { email });
    assert.equal(r.status, 400, String(email).slice(0, 30)); assert.equal(r.body.error, "bad_email");
  }
  assert.equal(t.sent.length, 0);
  assert.equal(t.env.DB.raw.prepare("SELECT COUNT(*) AS n FROM trial_requests").get().n, 0);
  t.restore();
});

test("trial: the hidden field catches bots, who get a normal-looking answer and no email", async () => {
  const t = setup();
  const r = await t.call("POST", "/v1/trial", { email: "bot@example.com", website: "http://spam.example" });
  assert.equal(r.status, 200); assert.equal(t.sent.length, 0);
  assert.equal(t.env.DB.raw.prepare("SELECT COUNT(*) AS n FROM trial_requests").get().n, 0);
  t.restore();
});

test("trial: double clicks don't send twice, but asking again later does", async () => {
  const t = setup();
  await t.call("POST", "/v1/trial", { email: "same@example.com" });
  const again = await t.call("POST", "/v1/trial", { email: "SAME@example.com" });
  assert.equal(again.status, 200); assert.equal(again.body.repeat, true);
  assert.equal(t.sent.length, 1);
  await t.call("POST", "/v1/trial", { email: "same@example.com" }, {}, NOW + 120);
  assert.equal(t.sent.length, 2);
  t.restore();
});

test("trial: if the email can't be sent, the visitor is told and can try again at once", async () => {
  const t = setup();
  t.mail.status = 500;
  const r = await t.call("POST", "/v1/trial", { email: "retry@example.com" });
  assert.equal(r.status, 502); assert.equal(r.body.error, "email_failed");
  t.mail.status = 200;
  assert.equal((await t.call("POST", "/v1/trial", { email: "retry@example.com" })).body.repeat, undefined);
  assert.equal(t.sent.length, 2);
  t.restore();
});

test("trial: a flood of requests is capped", async () => {
  const t = setup();
  const insert = t.env.DB.raw.prepare("INSERT INTO trial_requests (email, created_at, os, updates, emailed) VALUES (?1, ?2, 'other', 0, 1)");
  for (let i = 0; i < 300; i++) insert.run(`x${i}@example.com`, NOW - 100);
  const r = await t.call("POST", "/v1/trial", { email: "late@example.com" });
  assert.equal(r.status, 429); assert.equal(t.sent.length, 0);
  t.restore();
});

test("trial: needs the email service to be set up, and the website may call it", async () => {
  const t = setup({ RESEND_API_KEY: "" });
  assert.equal((await t.call("POST", "/v1/trial", { email: "a@example.com" })).status, 503);
  const pre = await t.call("OPTIONS", "/v1/trial", undefined, { Origin: "https://lumenaudiovst.com" });
  assert.equal(pre.status, 204);
  assert.equal(pre.headers.get("Access-Control-Allow-Origin"), "https://lumenaudiovst.com");
  t.restore();
});

test("a database error while creating the licence does not make Stripe's retry look like a duplicate", async () => {
  const t = setup();
  const realPrepare = t.env.DB.prepare;
  let failOnce = true;
  t.env.DB = { ...t.env.DB, prepare: (sql) => {
    if (failOnce && sql.includes("INSERT INTO licenses")) { failOnce = false; throw new Error("D1 unavailable"); }
    return realPrepare(sql);
  } };
  const first = await stripeEvent(t.env, t.call, paidSession());
  assert.equal(first.status, 500);
  const retry = await stripeEvent(t.env, t.call, paidSession());
  assert.equal(retry.status, 200);
  assert.equal(retry.body.created, true);
  assert.equal(retry.body.duplicate, undefined);
  assert.equal(t.sent.length, 1);
  t.restore();
});
