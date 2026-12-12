# Lumen licence server

A small Cloudflare Worker with a D1 database. It gives each buyer a licence key, lets the key be activated on **2 computers**, and refuses a third. When a third computer tries, Lumen shows the buyer a prompt to buy another licence.

How it fits together:

1. A buyer pays on your Stripe Payment Link.
2. Stripe tells this server (a webhook). The server creates a key, emails it, and shows it on the thank-you page.
3. In Lumen, the buyer pastes the key. Lumen asks this server to activate that computer.
4. A full refund or a lost dispute switches the key off. Lumen notices at its next monthly check.

The server stores only a **SHA-256 hash of each key** and a one-way **device code**. See `legal/privacy.md` for what is promised to buyers.

## Deploy (about 20 minutes, free Cloudflare plan is enough)

You need a free Cloudflare account and Node.js.

```bash
cd licensing
npm install -g wrangler              # or use: npx wrangler ...
wrangler login

# 1. Create the database. Copy the database_id it prints into wrangler.toml.
wrangler d1 create lumen-license
wrangler d1 execute lumen-license --remote --file=schema.sql

# 2. Secrets
wrangler secret put STRIPE_WEBHOOK_SECRET   # you get this value in step 4
wrangler secret put ADMIN_TOKEN             # make up a long random string, e.g. from a password manager
wrangler secret put RESEND_API_KEY          # optional, see "Emailing keys" below

# 3. Deploy. It prints your URL, like https://lumen-license.YOURNAME.workers.dev
wrangler deploy
```

**4. Connect Stripe.** In the Stripe Dashboard go to **Developers > Webhooks > Add endpoint**:
- URL: `https://lumen-license.YOURNAME.workers.dev/webhook/stripe`
- Events: `checkout.session.completed`, `checkout.session.async_payment_succeeded`, `charge.refunded`, `charge.dispute.created`, `charge.dispute.closed`
- Copy the **signing secret** (starts with `whsec_`) and run `wrangler secret put STRIPE_WEBHOOK_SECRET` with it. Run `wrangler deploy` again if you set it after the first deploy.

**5. Thank-you page.** In Stripe, edit your Payment Link. Under **After payment**, choose "Don't show confirmation page" and set the redirect URL to:
`https://lumenaudiovst.com/thanks.html?session_id={CHECKOUT_SESSION_ID}`
Then in `site/checkout.js` set `window.LUMEN_LICENSE_API` to your Worker URL.

**6. Turn licensing on in the plugin.** In GitHub, open the repo's **Settings > Secrets and variables > Actions > Variables** and add `LUMEN_LICENSE_URL` with your Worker URL. The next release build requires a key. Until that variable exists, builds do **not** ask for a key.

### Emailing keys
Sign up at resend.com, add and verify `lumenaudiovst.com` (it gives you DNS records to add at Squarespace), create an API key and set it as `RESEND_API_KEY`. Without it, buyers still see their key on the thank-you page, but no email is sent.

### Security settings in Cloudflare (recommended)
- **Security > WAF > Rate limiting rules:** limit `/v1/*` to about 30 requests per minute per IP.
- Turn on **Bot Fight Mode**.

## Day-to-day (you)

Use your `ADMIN_TOKEN`:

```bash
URL=https://lumen-license.YOURNAME.workers.dev
TOKEN=...   # your admin token

# Give a friend a free tester key (optionally maxDevices: 3)
curl -s -X POST $URL/admin/create -H "Authorization: Bearer $TOKEN" -H "Content-Type: application/json" \
     -d '{"email":"friend@example.com","note":"beta tester"}'

# Find someone's licences
curl -s "$URL/admin/lookup?email=buyer@example.com" -H "Authorization: Bearer $TOKEN"

# Free up all computers on a key (e.g. support request)
curl -s -X POST $URL/admin/reset -H "Authorization: Bearer $TOKEN" -H "Content-Type: application/json" -d '{"key":"LUMEN-XXXXX-XXXXX-XXXXX-XXXXX"}'

# Switch a key (or all keys for an email) off
curl -s -X POST $URL/admin/revoke -H "Authorization: Bearer $TOKEN" -H "Content-Type: application/json" -d '{"email":"someone@example.com"}'
```

You can also see and edit rows in the Cloudflare dashboard under **Storage & Databases > D1 > lumen-license > Explore data**. Keys are not stored (only hashes), so a lost key can't be looked up: revoke it and create a new one.

## Run the tests

```bash
cd licensing
npm test       # needs Node 22+
```

The tests run the Worker against a real SQLite engine and cover: the 2-computer limit (including parallel requests), deactivate and reset, refunds and disputes, Stripe signature and replay checks, duplicate webhooks, malformed input, admin access and CORS.

## What this can't do

Licence checks in software can always be bypassed by a determined person who edits the program. The goal is to stop casual sharing between friends, not to stop piracy. Keep an eye out for leaked keys, and use `/admin/revoke` if a key is posted publicly.
