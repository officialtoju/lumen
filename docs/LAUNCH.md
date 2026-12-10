# Lumen launch guide

Prices below were checked on 8 Dec 2026 and change often. Check each provider's own pricing page before you buy.

## 1. Domain: lumenaudio.com

I couldn't check whether lumenaudio.com is available (GoDaddy blocks automated lookups). Search it yourself at godaddy.com. If it's taken, try `lumen-audio.com`, `getlumen.com`, `lumensynth.com`, or `.audio`, `.io` or `.co`.

| Registrar | First year (.com) | Renewal (.com) |
|---|---|---|
| GoDaddy | $0.01 to $4.99 with promo codes, some need a 3-year purchase | about $22 to $23 per year |
| Porkbun, Cloudflare, Vercel | about $10 to $12 | about $11 to $12 |

GoDaddy's first year is cheap and the renewal is about double. Buying at Cloudflare Registrar or Porkbun costs about $11 to $12 every year. Whichever you choose, turn on **domain privacy** (free at most registrars) and **auto-renew**.

### Point the domain at the website
The site is on GitHub Pages. After buying the domain:
1. In the registrar's DNS settings, add four **A records** for `@` pointing to `185.199.108.153`, `185.199.109.153`, `185.199.110.153` and `185.199.111.153`.
2. Add a **CNAME** record: `www` points to `officialtoju.github.io`.
3. In GitHub, open the repo's **Settings → Pages**, enter `lumenaudio.com` under **Custom domain**, and tick **Enforce HTTPS** once it's available (it can take up to an hour).
4. Tell me when it's done. I'll add the `CNAME` file to the site so the setting doesn't get wiped.

## 2. Business email: support@lumenaudio.com

| Option | Cost per mailbox | Notes |
|---|---|---|
| Zoho Mail | free for up to 5 users (web only), Lite about $1 per month | cheapest real option, 5 GB per mailbox on Lite |
| Google Workspace Business Starter | about $7 per month (annual plan) | Gmail look and feel, 30 GB, easiest to use |
| Microsoft 365 Business Basic | about $7 per month (annual plan) | best if you live in Outlook |

I'd pick **Zoho Mail Lite** to start, or **Google Workspace** if you want Gmail. You only pay for the people who log in. `support@` can be an **alias** of your own mailbox, so one paid mailbox covers support@, hello@ and press@.

Setup is the same for each:
1. Sign up and enter `lumenaudio.com` as your domain.
2. The provider gives you a verification record (TXT) and **MX records**. Add them in your registrar's DNS settings.
3. Also add the **SPF** and **DKIM** records they give you, and a **DMARC** record. Without them your mail can land in spam.
4. Create the `support` address or alias.

## 3. Payments: Stripe, PayPal, Apple Pay

The site currently links to free downloads on GitHub. To sell Lumen:

**Stripe (cards, Apple Pay, Google Pay)**
1. Create an account at stripe.com and finish verification (identity, bank account).
2. **Product catalog → Add product**: name "Lumen", one-time price.
3. **Payment Links → New**: pick the product, and set **After payment** to redirect to a thank-you page.
4. Check **Settings → Payment methods**: cards, Apple Pay, Google Pay and Link should be on. Apple Pay works on Stripe's hosted Payment Link page with no extra setup.
5. Copy the payment link. In `site/index.html`, point the two download buttons at it and rename them "Buy Lumen". I can make this change when you send me the link and price.
6. Test with Stripe test mode first (card `4242 4242 4242 4242`), then switch to live.

**PayPal**
- Easiest: in Stripe, **Settings → Payment methods → PayPal**, if it's offered for your country.
- Otherwise: create a PayPal Business account, go to **paypal.com/buttons**, make a **Buy Now** button, and paste its code into the site. PayPal and Stripe can sit side by side.

**Before you charge anyone**
- **Delivery.** GitHub release downloads are public, so anyone could download Lumen without paying. Sell through a store that delivers the file privately, such as Lemon Squeezy, Gumroad or Paddle. They also handle sales tax and VAT and support PayPal and Apple Pay. Or keep Stripe and host the files privately (for example Cloudflare R2 with expiring links). Tell me which route you want.
- **Pages to add:** terms, refund policy and privacy policy. Stripe and PayPal both expect them.
- **Text to change:** the site says "Free" in the hero and the FAQ.
- **Tax:** Stripe Tax can collect sales tax and VAT automatically, at an extra fee.

## 4. Instagram: @lumen.audio

Logo files are in `brand/`:
- `lumen-logo-profile.png` for the profile picture (blue background, crops cleanly to a circle)
- `lumen-logo-light.png`, `lumen-logo-dark.png`
- `lumen-logo-clear.png` with a transparent background

### Content ideas
**Sound demos (your best posts)**
- 15-second Reels of one preset each: Crystal EP, Honey Lead, 808 Sub Glide. Show the plugin window.
- "One chord, five presets": the same MIDI played through five sounds.
- "Honey Lead with the mod wheel": the filter opening while you play.
- Before and after: a plain demo loop, then the same loop with Lumen layered in.

**Beats and tutorials**
- "Make an R&B beat in FL Studio in 60 seconds" using only Lumen.
- Tip posts: "How to make 808 slides", "How to make your keys sound wide", "3 ways to make a pad sit behind a vocal".
- Producer challenge: "Make a beat using only the Keys category."

**Behind the scenes**
- The build story: "I made a synth plugin with an AI assistant."
- Knob close-ups, the dark and light skin side by side, new-preset teasers.

**Community**
- Free preset packs or a "preset of the week".
- Repost beats other producers make with Lumen and tag them.
- Ask followers which preset to make next.

**Launch plan**
- 2 weeks before: teasers and a "coming soon" countdown.
- Launch day: Reel plus carousel, link in bio, pinned post.
- After: a Reel from each beta tester, and weekly posts of 3 Reels, 1 carousel and Stories.

**Bio idea:** "Synth for late-night R&B | Keys, pads, leads & 808s | VST3 · AU | Free demo ↓"

Save a few hashtags: #rnbproducer #flstudio #vst #synthplugin #producerlife #beatmaker #musicproduction.
