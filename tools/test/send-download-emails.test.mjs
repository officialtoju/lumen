import { test } from "node:test";
import assert from "node:assert/strict";
import fs from "node:fs";
import os from "node:os";
import path from "node:path";
import { run, buildEmail, maskEmail } from "../send-download-emails.mjs";

const NOW = 1_800_000_000;
const quiet = () => {};

function session (id, over = {}) {
  return {
    id, payment_status: "paid", status: "complete",
    customer_details: { email: `${id}@example.com`, name: "Max Knecht" },
    payment_intent: { id: "pi_" + id, metadata: {}, latest_charge: { refunded: false }, receipt_email: null },
    ...over,
  };
}

// A fake Stripe + Resend. Marking a payment as emailed updates its metadata, like the real thing.
function world (sessionList, { resendStatus = 200, pageSize = 100 } = {}) {
  const calls = { stripe: [], resend: [], marked: [] };
  const fetchImpl = async (url, init = {}) => {
    const u = new URL (url);
    if (u.hostname === "api.stripe.com" && u.pathname === "/v1/checkout/sessions") {
      calls.stripe.push(u.search);
      const start = u.searchParams.get("starting_after");
      let list = sessionList;
      if (start) list = sessionList.slice(sessionList.findIndex((s) => s.id === start) + 1);
      const data = list.slice(0, pageSize);
      return new Response(JSON.stringify({ data, has_more: list.length > pageSize }), { status: 200 });
    }
    if (u.hostname === "api.stripe.com" && u.pathname.startsWith("/v1/payment_intents/") && (init.method || "GET") === "GET") {
      const id = u.pathname.split("/").pop();
      const owner = sessionList.find((x) => x.paymentIntentFull && x.paymentIntentFull.id === id);
      return new Response(JSON.stringify(owner.paymentIntentFull), { status: 200 });
    }
    if (u.hostname === "api.stripe.com" && u.pathname.startsWith("/v1/payment_intents/")) {
      const id = u.pathname.split("/").pop();
      const body = new URLSearchParams(init.body);
      const s = sessionList.find((x) => (x.paymentIntentFull || x.payment_intent).id === id);
      (s.paymentIntentFull || s.payment_intent).metadata.lumen_download_email = body.get("metadata[lumen_download_email]");
      calls.marked.push(id);
      return new Response("{}", { status: 200 });
    }
    if (u.hostname === "api.resend.com") {
      calls.resend.push({ headers: init.headers, body: JSON.parse(init.body) });
      return new Response(resendStatus === 200 ? "{}" : "nope", { status: resendStatus });
    }
    throw new Error("unexpected request " + url);
  };
  return { fetchImpl, calls };
}
const env = { STRIPE_API_KEY: "rk_test_x", RESEND_API_KEY: "re_x", SITE_URL: "https://lumenaudiovst.com" };

test("email has both download links, install steps, the refund link and the right sender", async () => {
  const m = buildEmail ({ siteUrl: "https://lumenaudiovst.com/", name: "Max Knecht" });
  assert.match(m.text, /^Hi Max,/);
  for (const part of ["releases/latest/download/Lumen-macOS.zip", "releases/latest/download/Lumen-Windows.zip", "lumenaudiovst.com/thanks.html",
                      "legal/refunds.html", "Options > Manage plugins", "up to 2 of your computers"])
    assert.ok(m.text.includes(part), part);
  assert.ok(m.html.includes('href="https://github.com/officialtoju/lumen/releases/latest/download/Lumen-macOS.zip"'));
  assert.ok(! m.text.includes("//thanks"), "no double slash from a trailing slash in SITE_URL");
});

test("does nothing, and says so, until Stripe and Resend keys are added", async () => {
  const w = world ([session("a")]);
  const r = await run ({ env: {}, fetchImpl: w.fetchImpl, now: () => NOW, log: quiet });
  assert.equal(r.configured, false);
  assert.equal(w.calls.stripe.length + w.calls.resend.length, 0);
});

test("emails a new buyer once, then never again", async () => {
  const list = [session("max")];
  const w = world (list);
  const first = await run ({ env, fetchImpl: w.fetchImpl, now: () => NOW, log: quiet });
  assert.equal(first.sent, 1);
  assert.deepEqual(w.calls.resend[0].body.to, ["max@example.com"]);
  assert.equal(w.calls.resend[0].headers["Idempotency-Key"], "lumen-download-max");
  assert.deepEqual(w.calls.marked, ["pi_max"]);
  const second = await run ({ env, fetchImpl: w.fetchImpl, now: () => NOW, log: quiet });
  assert.equal(second.sent, 0);
  assert.equal(w.calls.resend.length, 1, "no second email");
});

test("catches up on buyers who were missed (several, across pages)", async () => {
  const list = Array.from({ length: 5 }, (_, i) => session("s" + i));
  const w = world (list, { pageSize: 2 });
  const r = await run ({ env, fetchImpl: w.fetchImpl, now: () => NOW, log: quiet });
  assert.equal(r.sent, 5);
  assert.equal(new Set(w.calls.resend.map((c) => c.body.to[0])).size, 5);
});

test("skips unpaid, refunded, already-emailed and address-less payments", async () => {
  const list = [
    session("unpaid", { payment_status: "unpaid" }),
    session("refunded", { payment_intent: { id: "pi_r", metadata: {}, latest_charge: { refunded: true } } }),
    session("done", { payment_intent: { id: "pi_d", metadata: { lumen_download_email: "1" }, latest_charge: { refunded: false } } }),
    session("noemail", { customer_details: {} }),
    session("ok"),
  ];
  const w = world (list);
  const r = await run ({ env, fetchImpl: w.fetchImpl, now: () => NOW, log: quiet });
  assert.equal(r.sent, 1);
  assert.equal(r.skipped, 4);
  assert.deepEqual(w.calls.resend.map((c) => c.body.to[0]), ["ok@example.com"]);
});

test("a failed send is reported, not marked as sent, and retried next time", async () => {
  const list = [session("a")];
  const bad = world (list, { resendStatus: 500 });
  const r1 = await run ({ env, fetchImpl: bad.fetchImpl, now: () => NOW, log: quiet });
  assert.equal(r1.failed, 1);
  assert.equal(bad.calls.marked.length, 0);
  const good = world (list);
  const r2 = await run ({ env, fetchImpl: good.fetchImpl, now: () => NOW, log: quiet });
  assert.equal(r2.sent, 1);
});

test("one bad payment doesn't stop the others", async () => {
  const list = [session("a"), session("b")];
  const w = world (list);
  const orig = w.fetchImpl;
  let n = 0;
  const flaky = async (url, init) => { if (String(url).includes("resend") && ++n === 1) return new Response("err", { status: 500 }); return orig (url, init); };
  const r = await run ({ env, fetchImpl: flaky, now: () => NOW, log: quiet });
  assert.equal(r.failed, 1); assert.equal(r.sent, 1);
});

test("dry run sends and marks nothing", async () => {
  const w = world ([session("a")]);
  const r = await run ({ env: { ...env, DRY_RUN: "1" }, fetchImpl: w.fetchImpl, now: () => NOW, log: quiet });
  assert.equal(r.sent, 1);
  assert.equal(w.calls.resend.length, 0); assert.equal(w.calls.marked.length, 0);
});

test("only the chosen Payment Link, and only the chosen number of days", async () => {
  const w = world ([session("a")]);
  await run ({ env: { ...env, LUMEN_PAYMENT_LINK_ID: "plink_123", DAYS_BACK: "3" }, fetchImpl: w.fetchImpl, now: () => NOW, log: quiet });
  const q = new URLSearchParams (w.calls.stripe[0]);
  assert.equal(q.get("payment_link"), "plink_123");
  assert.equal(q.get("created[gte]"), String (NOW - 3 * 86400));
  assert.equal(q.get("status"), "complete");
});

test("when Stripe sends only the payment id, the full record is fetched and the buyer is emailed", async () => {
  const full = { id: "pi_short", metadata: {}, latest_charge: { refunded: false } };
  const w = world ([session("short1", { payment_intent: "pi_short", paymentIntentFull: full })]);
  const r = await run ({ env, fetchImpl: w.fetchImpl, now: () => NOW, log: quiet });
  assert.equal(r.sent, 1);
  assert.deepEqual(w.calls.marked, ["pi_short"]);
});

const free = (id, email = "max@example.com") => ({ id, payment_status: "paid", status: "complete", mode: "payment", amount_total: 0, payment_intent: null, customer_details: { email, name: "Max" } });
const tmpState = () => path.join (fs.mkdtempSync (path.join (os.tmpdir(), "lumen-")), "sent.json");

test("free orders (promo code) are emailed once per person, and remembered", async () => {
  const stateFile = tmpState();
  const list = [free("f1"), free("f2"), free("f3"), free("f4", "other@example.com")];
  const w = world (list);
  const r1 = await run ({ env: { ...env, STATE_FILE: stateFile }, fetchImpl: w.fetchImpl, now: () => NOW, log: quiet });
  assert.equal(r1.sent, 2, "one email per person");
  assert.deepEqual(w.calls.resend.map((c) => c.body.to[0]).sort(), ["max@example.com", "other@example.com"]);
  const saved = JSON.parse (fs.readFileSync (stateFile, "utf8"));
  assert.equal (saved.length, 4, "all four checkouts remembered");
  assert.ok (saved.every ((h) => /^[0-9a-f]{64}$/.test (h)), "only hashes are stored");
  assert.ok (! fs.readFileSync (stateFile, "utf8").includes ("example.com"), "no personal data in the saved list");
  const r2 = await run ({ env: { ...env, STATE_FILE: stateFile }, fetchImpl: w.fetchImpl, now: () => NOW, log: quiet });
  assert.equal (r2.sent, 0);
  assert.equal (w.calls.resend.length, 2, "no repeat emails");
});

test("free orders are left alone when no saved list is set up, and a dry run doesn't change the list", async () => {
  const w = world ([free("f1")]);
  const r = await run ({ env, fetchImpl: w.fetchImpl, now: () => NOW, log: quiet });
  assert.equal (r.sent, 0); assert.match (JSON.stringify (r.reasons), /free order/);
  const stateFile = tmpState();
  await run ({ env: { ...env, STATE_FILE: stateFile, DRY_RUN: "1" }, fetchImpl: w.fetchImpl, now: () => NOW, log: quiet });
  assert.ok (! fs.existsSync (stateFile));
});

test("a failed free-order email is retried, not remembered", async () => {
  const stateFile = tmpState();
  const w = world ([free("f1")], { resendStatus: 500 });
  const r = await run ({ env: { ...env, STATE_FILE: stateFile }, fetchImpl: w.fetchImpl, now: () => NOW, log: quiet });
  assert.equal (r.failed, 1);
  assert.ok (! fs.existsSync (stateFile));
});

test("the log explains why payments were skipped", async () => {
  const lines = [];
  const list = [session("u1", { payment_status: "unpaid" }), session("r1", { payment_intent: { id: "pi_r", metadata: {}, latest_charge: { refunded: true } } }), session("e1", { customer_details: {} })];
  const w = world (list);
  await run ({ env, fetchImpl: w.fetchImpl, now: () => NOW, log: (l) => lines.push (l) });
  const all = lines.join ("\n");
  assert.ok (all.includes ("Found 3 completed"), all);
  for (const why of ["not paid", "refunded", "no email address"]) assert.ok (all.includes (why), why);
});

test("run logs never show a full email address or a full Stripe id (the repository, and so its logs, are public)", async () => {
  const lines = [];
  const w = world ([session("alpha123456"), session("fails9876543", { customer_details: { email: "secret.person@example.com" } })]);
  const orig = w.fetchImpl;
  const mixed = async (url, init) => (String(url).includes("resend") && init.headers["Idempotency-Key"].endsWith("fails9876543")) ? new Response("no", { status: 500 }) : orig (url, init);
  await run ({ env, fetchImpl: mixed, now: () => NOW, log: (l) => lines.push (l) });
  await run ({ env: { ...env, DRY_RUN: "1" }, fetchImpl: orig, now: () => NOW, log: (l) => lines.push (l) });
  const all = lines.join ("\n");
  assert.ok (! /alpha123456@example\.com/.test (all) && ! all.includes ("secret.person@example.com"), "no full address in the log");
  assert.ok (! all.includes ("cs_") && ! all.includes ("alpha123456") && ! all.includes ("fails9876543"), "no full session id in the log");
  assert.ok (all.includes ("a***@example.com"), "masked address is shown");
  assert.equal (maskEmail ("maxwellknecht1@gmail.com"), "m***@gmail.com");
});

test("a Stripe error stops the run clearly", async () => {
  const fetchImpl = async () => new Response(JSON.stringify({ error: { message: "Invalid API Key" } }), { status: 401 });
  await assert.rejects (run ({ env, fetchImpl, now: () => NOW, log: quiet }), /Invalid API Key/);
});

// ---- backup mode: the instant sender (licence server) handles new checkouts
function withInstant (w, emailedIds, { down = false } = {}) {
  const asked = [];
  const fetchImpl = async (url, init) => {
    const u = new URL (url);
    if (u.hostname === "instant.test") {
      if (down) throw new Error ("connection refused");
      const id = u.searchParams.get ("session_id"); asked.push (id);
      return new Response (JSON.stringify ({ ok: true, emailed: emailedIds.includes (id) }), { status: 200 });
    }
    return w.fetchImpl (url, init);
  };
  return { fetchImpl, asked };
}
const instantEnv = { ...env, INSTANT_SERVER_URL: "https://instant.test/" };

test("backup mode: checkouts the instant sender emailed are marked, not emailed again", async () => {
  const stateFile = tmpState();
  const list = [session ("cs_paid", { created: NOW - 600 }), { ...free ("cs_free"), created: NOW - 600 }];
  const w = world (list); const i = withInstant (w, ["cs_paid", "cs_free"]);
  const r = await run ({ env: { ...instantEnv, STATE_FILE: stateFile }, fetchImpl: i.fetchImpl, now: () => NOW, log: quiet });
  assert.equal (r.sent, 0);
  assert.equal (w.calls.resend.length, 0);
  assert.deepEqual (w.calls.marked, ["pi_cs_paid"], "paid one marked on Stripe");
  assert.equal (JSON.parse (fs.readFileSync (stateFile, "utf8")).length, 1, "free one remembered");
  assert.equal (r.reasons["already emailed by the instant sender"], 2);
});

test("backup mode: brand-new checkouts are left to the instant sender for 3 minutes", async () => {
  const w = world ([session ("cs_new", { created: NOW - 60 })]); const i = withInstant (w, []);
  const r = await run ({ env: instantEnv, fetchImpl: i.fetchImpl, now: () => NOW, log: quiet });
  assert.equal (r.sent, 0); assert.equal (i.asked.length, 0);
});

test("backup mode: a buyer the instant sender missed is emailed from here", async () => {
  const w = world ([session ("cs_missed", { created: NOW - 600 })]); const i = withInstant (w, []);
  const r = await run ({ env: instantEnv, fetchImpl: i.fetchImpl, now: () => NOW, log: quiet });
  assert.equal (r.sent, 1); assert.equal (w.calls.resend.length, 1);
});

test("backup mode: if the instant sender can't be reached, buyers are still emailed", async () => {
  const w = world ([session ("cs_x", { created: NOW - 600 })]); const i = withInstant (w, [], { down: true });
  const r = await run ({ env: instantEnv, fetchImpl: i.fetchImpl, now: () => NOW, log: quiet });
  assert.equal (r.sent, 1);
});

test("keys on: a missed buyer is delivered through the licence server (with a key), never emailed directly", async () => {
  const stateFile = tmpState();
  const list = [session ("cs_paid", { created: NOW - 600 }), { ...free ("cs_free"), created: NOW - 600 }];
  const w = world (list);
  const delivered = [];
  const fetchImpl = async (url, init) => {
    const u = new URL (url);
    if (u.hostname === "instant.test" && u.pathname === "/v1/emailed") return new Response (JSON.stringify ({ ok: true, emailed: false }), { status: 200 });
    if (u.hostname === "instant.test" && u.pathname === "/admin/deliver") {
      assert.equal (init.headers.Authorization, "Bearer adm");
      delivered.push (JSON.parse (init.body)); return new Response ("{}", { status: 200 });
    }
    return w.fetchImpl (url, init);
  };
  const r = await run ({ env: { ...instantEnv, KEYS_ON: "1", ADMIN_TOKEN: "adm", STATE_FILE: stateFile }, fetchImpl, now: () => NOW, log: quiet });
  assert.equal (r.sent, 2);
  assert.equal (w.calls.resend.length, 0, "no keyless emails");
  assert.deepEqual (delivered.map ((d) => d.sessionId).sort(), ["cs_free", "cs_paid"]);
  assert.equal (delivered.find ((d) => d.sessionId === "cs_paid").paymentIntent, "pi_cs_paid");
  assert.deepEqual (w.calls.marked, ["pi_cs_paid"]);
});

test("keys on and the licence server is down: nothing is sent or marked, so it's retried", async () => {
  const w = world ([session ("cs_x", { created: NOW - 600 })]); const i = withInstant (w, [], { down: true });
  const r = await run ({ env: { ...instantEnv, KEYS_ON: "1", ADMIN_TOKEN: "adm" }, fetchImpl: i.fetchImpl, now: () => NOW, log: quiet });
  assert.equal (r.sent, 0); assert.equal (r.failed, 1);
  assert.equal (w.calls.resend.length, 0); assert.equal (w.calls.marked.length, 0);
});
