# Lumen launch guide

How to sell Lumen to customers worldwide. Prices and rules were checked in December 2026 and change often. Check each provider's own pages before you commit. None of this is legal or tax advice. Have a lawyer or accountant look over the policies and tax setup before you take real money.

## 0. Where things stand

| Piece | Status |
|---|---|
| Plugin (VST3 for FL Studio and Ableton, AU for Logic, standalone) | Built and tested for Mac and Windows |
| Website | Live at https://officialtoju.github.io/lumen/ (and lumenaudiovst.com once the DNS records are in) |
| Checkout | Stripe Payment Link, $49.99 |
| Policies: license, privacy and data, refunds (4 days), international use | Written. On the website under `/legal/` and as `.txt` files inside the zips |
| Licence keys (2 computers per key, prompt to buy more) | **On from v1.8.0.** Server: licensing/server-url.txt. Lumen makes no sound until a key is entered. Older versions (v1.0 to v1.7.1) stay key-free |
| Domain, business email, Instagram | Your tasks (sections 6 and 7) |

## 1. What you have to decide or do (checklist)

1. Buy `lumenaudiovst.com` (done), add the DNS records for the website (see section 6).
2. Set up the business email `support@lumenaudiovst.com` (section 6). The policies tell customers to write to it.
3. Deploy the licence server and connect Stripe to it (section 3). About 20 minutes.
4. Set the legal details (section 4): your business name and country.
5. Tax: decide how to handle VAT and sales tax (section 5). This is the most important business decision.
6. Sign the Mac and Windows builds (section 8) or accept the security warnings.
7. Test a real purchase end to end in Stripe test mode (section 9).
8. Remove the old free releases (v1.0.0 to v1.5.0) from GitHub when the licensed version is out, otherwise they stay free forever.

## 2. How the pieces fit together

```
Customer  --pays-->  Stripe Payment Link  --webhook-->  Licence server (Cloudflare Worker + database)
                                                            |  creates a key, emails it, shows it on thanks.html
Customer  --downloads zip from GitHub release-->  installs Lumen
Lumen  --activate / check-->  Licence server  (2 computers per key; a 3rd gets a "buy another licence" prompt)
Refund or chargeback in Stripe  --webhook-->  Licence server switches that key off
```

Because the plugin needs a key, the downloads can stay public on GitHub. The files make no sound without a key.

## 3a. Emailing the download links to buyers (set this up first)

Stripe's own receipt email never contains download links. This sender emails every new buyer the Mac and Windows links, and it keeps the links pointing at the newest version. It runs on GitHub every 10 minutes (so buyers get their email within about 10 to 20 minutes), finds payments that haven't been emailed yet, and marks each one as emailed so nobody gets two. It also catches up on buyers who were missed, so it will email anyone who bought in the last 14 days.

It needs four things, about 15 minutes in total:

1. **Resend (the email sender, free for 3,000 emails a month).** Sign up at resend.com, go to **Domains > Add Domain**, enter `lumenaudiovst.com`, and add the DNS records it shows you in Squarespace Domains (DNS > Custom records). Click **Verify**. Then go to **API Keys > Create API key** (permission: Sending access) and copy the key.
2. **A Stripe key that can only do what's needed.** In Stripe go to **Developers > API keys > Create restricted key**. Give it: **Checkout Sessions: Read**, **PaymentIntents: Write**, **Charges: Read**. Everything else stays at None. Copy the key (it starts with `rk_live_`).
3. **Add them to GitHub.** In the repo, go to **Settings > Secrets and variables > Actions**.
   - Under **Secrets > New repository secret**, add `STRIPE_API_KEY` (the Stripe key) and `RESEND_API_KEY` (the Resend key).
   - Under **Variables > New repository variable**, add `LUMEN_PAYMENT_LINK_ID` (the `plink_...` id: in Stripe open Payment Links, click your Lumen link, and copy the id from the page address). This stops buyers of anything else on your Stripe account from getting the Lumen email. Optionally also add `SITE_URL` (`https://lumenaudiovst.com`) and `REPLY_TO` (`support@lumenaudiovst.com`).
4. **Run it once.** Go to the repo's **Actions** tab, choose **Send download emails**, click **Run workflow**. Set `dry_run` to `1` first if you'd like to see who would get an email without sending anything. After that it runs by itself.

Never paste the Stripe or Resend keys into chat, email or the code. They only go into GitHub's Secrets box.

If you later switch on the licence server (section 3), it sends the emails instead (with the licence key included) and this sender stops by itself once you set the `LUMEN_LICENSE_URL` variable.

**Also set the Payment Link's "After payment" redirect** (Stripe > Payment Links > your link > After payment > Don't show confirmation page) to `https://lumenaudiovst.com/thanks.html`, so buyers also land on the download page straight away.

## 3b. Instant download emails (Cloudflare)

The job in 3a checks Stripe every minute, but GitHub sometimes starts it late. For an email within seconds,
Stripe notifies the licence server (licensing/) on Cloudflare the moment someone checks out.

1. Cloudflare: create a free account. My Profile > API Tokens > Create Custom Token with Account > Workers Scripts > Edit,
   Account > D1 > Edit, Account > Account Settings > Read, for your account only. No zone access needed.
2. GitHub secrets: `CLOUDFLARE_API_TOKEN` (the token) and `CLOUDFLARE_ACCOUNT_ID`.
3. Actions > "Deploy instant emails" > Run workflow. The log ends with the Stripe webhook address
   (`https://lumen-license.<name>.workers.dev/webhook/stripe`).
4. Stripe > Developers > Webhooks > Add endpoint: that address, events `checkout.session.completed`,
   `checkout.session.async_payment_succeeded`, `charge.refunded`, `charge.dispute.created`, `charge.dispute.closed`.
   Copy the signing secret (`whsec_...`) into the GitHub secret `STRIPE_WEBHOOK_SECRET`.
5. Run "Deploy instant emails" again.

The job from 3a keeps running as a backup: it leaves new checkouts to the server for 3 minutes, asks it whether the
buyer was emailed, and only emails the buyers it missed. Until licence keys are switched on (`LUMEN_LICENSE_URL`),
the server sends the same download email as the backup, without a key.

## 3c. The free trial

People ask for the trial on the website (the **Free trial** section). The form sends their email to the licence server (`POST /v1/trial` on Cloudflare), which emails them the Mac and Windows download links within seconds and saves the address.

- **What the trial is:** a separate build called **Lumen Trial** (its own plugin ID, so it installs next to the full version). It has 21 of the 78 sounds, two or three from every category, and needs no licence key. The list is in `Source/Presets.cpp` (`inTrial`). It has a "Buy Lumen" button in its header.
- **Where the files live:** the release assets `Lumen-Trial-macOS.zip` and `Lumen-Trial-Windows.zip`. They are built with every release (`-DLUMEN_TRIAL=ON`). The links in the email always point at the newest release.
- **The email list:** open Cloudflare, **Storage & databases > D1 > lumen-license > Tables > trial_requests**. Each row is one request: email, time, Mac or Windows, and whether they ticked "send me news" (`updates` = 1). Only email people with `updates` = 1 about anything other than their trial.
- **Limits built in:** the same address can't get a second email within a minute, the form sends at most 300 emails an hour in total, and a hidden field catches simple bots.
- **Not leak-proof:** the form asks for an email and sends the links to that inbox, but the trial files are public release assets, so anyone who has the link can share it. A real lock needs file storage behind the server (Cloudflare R2).

## 3d. Mac: "Lumen can't be opened"

macOS blocks apps that aren't from the App Store or an identified developer. The fix is one Terminal line, written out step by step on `site/mac-help.html`, in READ-ME-FIRST.txt in every zip, and in the download and trial emails. It removes only the "downloaded from the internet" mark from Lumen's files. The proper fix is to sign and notarize the Mac build with an Apple Developer account (99 USD a year), after which no warning appears.

## 3. The licence keys (2 computers per key)

What a customer sees:
- After paying, the thank-you page shows their key (and Stripe's receipt arrives by email; with an email provider set up, the key is emailed too).
- In Lumen they click **License**, paste the key and click **Activate**. That uses 1 of 2 computers.
- On a **third** computer, Lumen shows "Already on 2 computers" with these choices: **Buy another license**, **Free up my computers** (enter the purchase email), **Use a different key**.
- To move to a new computer, click **License > Deactivate this computer** on the old one.
- Lumen works offline for 30 days after each check. It re-checks quietly when you open it.

How to switch it on: follow `licensing/README.md` (deploy, Stripe webhook, Payment Link redirect, one GitHub variable). Until you set the GitHub variable `LUMEN_LICENSE_URL`, builds do **not** ask for a key.

Day-to-day (all in `licensing/README.md`): give friends tester keys, look up a customer, free their computers, revoke a key.

**Limits to know about:**
- Software licensing can always be cracked by a determined person. This stops casual key sharing between friends. If a key appears on a leak site, revoke it.
- The licence server is a service you now run. If it is down, new activations fail, and customers already activated keep working for 30 days. Use the free monitoring at uptimerobot.com on `https://your-worker-url/health`.
- Quantity: the Payment Link sells one licence per payment. Leave "Let customers adjust quantity" off.

## 4. Legal pages and what goes in the zip

Written for you in `legal/*.md`. They are turned into the website pages (`site/legal/`) and plain-text files for the zips (`legal/txt/`) by `node tools/build-legal.mjs`. Edit the `.md` file, run the command, commit. CI fails if you forget.

- **License and Terms:** what a licence covers, the 2-computer rule, sharing, offline checks, your music is yours, limits of liability.
- **Privacy, Data Sharing and Storage:** what is collected (email, billing country, a scrambled device code, OS and version), who gets it (Stripe, Cloudflare, your email provider, GitHub, Google Fonts), where it is stored, how long, and customers' rights.
- **Refund Policy:** 4 days (96 hours) from purchase, by email, full refund, licence switched off on refund.
- **International Use Policy:** where Lumen is sold, sanctions, price and tax, local consumer rights, system requirements.
- **READ-ME-FIRST.txt:** install and activation steps.

**Before launch, fill in the gaps only you can fill:**
- Add your legal business name and country to the Terms (section 10 mentions "the place where Lumen Audio is based"). Many card networks and consumer laws expect the seller's name and address to be shown.
- **EU and UK customers (important):** they normally have a 14-day right to cancel online purchases. For downloads they lose it only if they **agree at checkout** that delivery starts straight away. Your 4-day refund is on top of that. In Stripe, edit the Payment Link: under **Terms of service** turn on **Require customers to accept your terms**, link to `https://lumenaudiovst.com/legal/terms.html`, and add a consent line such as: "I want to start using Lumen immediately and understand I lose my 14-day right to cancel once the download begins, but I can still ask for a refund within 4 days under the Refund Policy."
- Have a lawyer check the Terms and Privacy pages once you have revenue. A one-hour review for a product like this is usually inexpensive.

## 5. Selling internationally: tax and compliance

This is where digital sellers get caught out.

- **EU, UK and others charge VAT on digital products at the buyer's country rate.** If your business is **outside the EU**, there is **no minimum threshold**: from your first sale to an EU customer you are expected to register (the "non-Union One Stop Shop", one registration for all 27 countries) and file quarterly. The UK, Norway, Switzerland, Australia, Canada and others have their own rules. The US has sales tax in many states once you pass a sales threshold.
- **Option A, you handle it (Stripe Tax):** Stripe can calculate and collect the tax at checkout, but you still **register** and **file** in each place. Fine if most sales are in your own country at first.
- **Option B, a merchant of record (Paddle, Lemon Squeezy, FastSpring):** they are the legal seller, collect and pay all the taxes worldwide, handle refunds and chargebacks, and they also sell by card, Apple Pay and PayPal. They keep a bigger fee (about 5% + 50 cents, in place of Stripe's roughly 3%) and pay you out. For a solo seller with customers in many countries, this is usually the better choice. They also generate licence keys with activation limits you could use in place of this server.
- **Currency:** Stripe can show local currencies at checkout (Adaptive Pricing). The policies say prices are in USD and the checkout price is what customers pay.
- **Sanctions:** Stripe and Cloudflare already block sanctioned regions. The International Use Policy tells customers the same.
- **Business invoices:** EU businesses with a VAT number can ask for an invoice; the policy says to email you.
- **Records:** keep every receipt and refund. Tax authorities want 6 to 7 years.

## 6. Domain, email and website

**Website on lumenaudiovst.com.** The site already has the domain set. In Squarespace Domains > DNS > Custom records, add four `A` records for `@` (`185.199.108.153`, `185.199.109.153`, `185.199.110.153`, `185.199.111.153`) and a `CNAME` for `www` pointing to `officialtoju.github.io`. Delete any old records for `@` and `www`. In GitHub (repo Settings > Pages) tick **Enforce HTTPS** once the check passes.

**Business email `support@lumenaudiovst.com`.**

| Option | Cost per mailbox |
|---|---|
| Zoho Mail | free for up to 5 users (web only), Lite about $1 per month |
| Google Workspace Business Starter | about $7 per month on an annual plan |
| Microsoft 365 Business Basic | about $7 per month on an annual plan |

Pick one, add the verification (TXT), MX, SPF, DKIM and DMARC records at Squarespace Domains, then create the `support` address. Without these records your mail can land in spam. Add the same domain at resend.com if you want the licence server to email keys.

## 7. Instagram: @lumen.audio

Logos (1080 x 1080): `brand/lumen-logo-profile.png` for the profile picture, plus light, dark and transparent versions.

Bio: **Synth plugin 🎹 Silky keys, wide pads & sliding 808s ↓**

Content ideas:
- Preset demo Reels (15 seconds each) showing the plugin window: Crystal EP, Honey Lead, 808 Sub Glide.
- "One chord, five presets."
- "Honey Lead with the mod wheel."
- Tutorials: 808 slides, widening keys, pads behind a vocal, "make a beat in FL Studio in 60 seconds with only Lumen".
- Behind the scenes: the build story, the dark and light skin, teasing new presets.
- Free preset of the week, repost beats made with Lumen, polls for the next preset.
- Plan: teasers 2 weeks before, launch-day Reel + carousel + pinned post, then 3 Reels and 1 carousel per week. Send keys to friends first (below), and repost their beats.

**Tester keys for friends:** `licensing/README.md` shows the one command that makes a free key. Revoke them later if you want.

## 8. Things you might be missing

- **Trademark:** "Lumen" is a common name. Search the USPTO (tmsearch.uspto.gov), EUIPO and WIPO databases for software or audio products named Lumen before you spend on branding. A name clash is the most expensive mistake on this list.
- **Mac notarization:** without Apple's notarization, macOS shows scary warnings or blocks the plugin. It needs an Apple Developer account ($99 per year). The build is ready for it (`tools/mac-sign.sh`). Until the five GitHub secrets below exist, builds are signed only with an ad-hoc signature, so customers have to run the `xattr` command. Setup steps: see "Mac signing and notarization" below.
- **Windows signing:** unsigned downloads get a SmartScreen warning. Azure Trusted Signing or an OV/EV certificate (about $10 to $500 per year) fixes this.
- **Business entity, bank and accounting:** use a business bank account, keep books (Wave, QuickBooks, or an accountant), and check whether a sole proprietorship or LLC fits where you live.
- **Chargebacks:** Stripe charges about $15 per dispute. Fast refunds within the 4-day window avoid most of them.
- **Support routine:** reply within 2 business days (the policies promise this). Keep a short list of canned answers: install help, resets, refunds.
- **Updates:** decide whether v1.x updates are free (the Terms say future major versions aren't promised). Put a changelog on the site.
- **Backups:** export the licence database now and then (`wrangler d1 export lumen-license --remote --output backup.sql`).
- **Security hygiene:** two-factor authentication on GitHub, Stripe, Cloudflare, Squarespace and your email. Keep the `ADMIN_TOKEN` in a password manager.
- **Analytics:** none now, which keeps the privacy page simple. If you add some later, update the privacy page and use a cookie-free tool.
- **Accessibility and language:** the site and plugin are English-only. Say so (done in the International Use Policy) and add languages later if sales come from specific countries.

## 9. Testing report

Everything below runs automatically on every push (GitHub Actions).

**Plugin sound and stability** (`Tools/RenderCheck.cpp`, `Tools/ExtraTests.h`)
- Silent on load, even with a host sending blocks 16 times larger than announced.
- 30 combinations of sample rate (22 to 192 kHz) and block size (1 to 4096): no NaN, never above full scale.
- 150 random patches with random notes, sustain pedal, pitch bend, pressure and all-notes-off.
- Every preset on every 3rd key at 3 velocities.
- Every preset fades to silence within 30 seconds after release.
- Saved projects restore every parameter, the skin and the window size. Damaged saved data is ignored without crashing.
- Mono output, zero-length blocks and blocks up to 100,000 samples.
- **CPU:** 12 voices on a heavy preset use about 2% of one core.

**Host compatibility**
- **pluginval** (the industry-standard plugin validator) at its strictest level (10) on the VST3 on Mac, Windows and Linux.
- **auval** (Apple's own validator) on the AU used by Logic.

**Licence system**
- 22 server tests against a real SQLite engine, including 12 activations at once (exactly 2 succeed), Stripe signature and replay checks, duplicate webhooks, refunds, disputes, freeing computers with the purchase email, rate limits, admin access, and malformed input. I also broke the 2-computer rule on purpose to prove the tests catch it.
- 29 plugin-side checks against a fake server: the 3rd-computer prompt, deactivating, 30-day offline grace, refunds, keys typed by hand, no internet, clean shutdown.
- In a licensed build: an unlicensed copy fades out after 45 seconds of sound, a licensed copy never does.

**Bugs found and fixed through this testing**
1. Noise on load in FL Studio: the host sent bigger blocks than announced. Fixed earlier by processing in fixed-size chunks.
2. pluginval found that the **Mono** and **Ladder** switches were not restored when a project reloaded. Fixed.
3. Test review found that a saved state could differ for on/off parameters set to an in-between value. The restore now sets every value explicitly.

**What was not tested** (you need to do these):
- The plugin inside FL Studio, Ableton, Logic and Pro Tools. pluginval covers most host behaviour, but please try Lumen in each DAW you care about.
- The real Stripe purchase flow, the deployed Cloudflare server, and the plugin's HTTPS call to it. The code is tested against fakes. After you deploy, buy Lumen in Stripe **test mode** (card `4242 4242 4242 4242`), check the key appears on the thank-you page, activate on two computers, and confirm the third shows the prompt. Then refund the test payment and confirm the key stops working.
- Pro Tools (AAX): not built (needs Avid's SDK and signing).

## 10. Launch day order

1. Deploy the licence server and connect Stripe (section 3).
2. Test a purchase in test mode, end to end (section 9).
3. Switch Stripe to live mode, set the Payment Link redirect and terms checkbox (section 4).
4. Set the GitHub variable `LUMEN_LICENSE_URL`, tag a new version (for example `v2.0.0`), and let CI build the licensed Mac and Windows zips.
5. Delete the old unlicensed releases (v1.0.0 to v1.5.0) on GitHub.
6. Point the site at lumenaudiovst.com, check HTTPS.
7. Post on Instagram.


## Mac signing and notarization (no more malware warning)

macOS shows "Apple could not verify Lumen is free of malware" for any download that isn't signed with an Apple Developer ID and notarized by Apple. Only Apple can remove that warning. The cost is the Apple Developer Program, 99 USD a year.

1. **Join the Apple Developer Program** at developer.apple.com/programs (enroll as an individual or as an organization; approval can take a day or two).
2. **Make the certificate.** On a Mac, open Keychain Access, then Certificate Assistant, then "Request a Certificate From a Certificate Authority" and save the request file. On developer.apple.com, open Certificates, click +, choose **Developer ID Application**, upload the request and download the certificate. Double-click it to add it to Keychain Access.
3. **Export it.** In Keychain Access, find "Developer ID Application: your name", right-click it, Export, save as `lumen.p12` and choose a password.
4. **Make an app-specific password** at appleid.apple.com (Sign-In and Security, then App-Specific Passwords).
5. **Find your Team ID** on developer.apple.com under Membership details (10 letters and digits).
6. **Add five GitHub secrets** (repo Settings, Secrets and variables, Actions):

   | Secret | Value |
   |---|---|
   | `MACOS_CERT_P12` | the `.p12` file as base64: run `base64 -i lumen.p12 | pbcopy` in Terminal and paste |
   | `MACOS_CERT_PASSWORD` | the password from step 3 |
   | `APPLE_ID` | your Apple ID email |
   | `APPLE_TEAM_ID` | the Team ID from step 5 |
   | `APPLE_APP_PASSWORD` | the app-specific password from step 4 |

7. Push a version tag as usual. The Mac builds are then signed, sent to Apple for notarization (usually a few minutes), stapled and zipped. If Apple rejects a build, the log in the "Package (macOS)" step says why.

After the first notarized release, the Terminal line on the Mac help page is only needed for people who downloaded an older version. Never share the `.p12` file or these secrets in chat or email.
