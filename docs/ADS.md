# Lumen ad kit (@lumenaudiovst)

A ready-to-use plan for the first paid test (Meta renames menus now and then, so a button may be called something slightly different): 3 ads, 7 days, about 56 USD in total. Everything here uses videos and pictures that already exist. Nothing in this file spends money by itself; you click the buttons in Meta Ads Manager.

## 0. Before you start (one time, about 20 minutes)

1. Instagram: @lumenaudiovst must be a **Professional account** (Business or Creator). Settings, then Account type and tools.
2. Create a **Facebook Page** for Lumen and link it to the Instagram account (Instagram: Edit profile, Page).
3. Open **Meta Business Suite** (business.facebook.com) and create a **Business portfolio**. Add the Page, the Instagram account and a new **Ad account**. Add your card to the ad account.
4. Turn on two-step login for the Instagram and Facebook accounts.
5. **Mac warning:** join the Apple Developer Program and add the five secrets (see `docs/LAUNCH.md`, "Mac signing and notarization"). Until then, Mac visitors who install Lumen see a malware warning, which costs you sales. If you start ads first, expect lower results from Mac users.
6. Stop the old boost: Instagram, Professional dashboard, Ad tools. You only pay for what has already been delivered.

## 1. The three ads

| Ad | Video | Format | Use |
|---|---|---|---|
| A, "pro" | [Lumen-Commercial-pro.mp4](https://github.com/officialtoju/lumen/releases/download/commercials-1/Lumen-Commercial-pro.mp4) | 9:16, 19.6 s | Experienced producers |
| B, "new" | [Lumen-Commercial-new.mp4](https://github.com/officialtoju/lumen/releases/download/commercials-1/Lumen-Commercial-new.mp4) | 9:16, 19.6 s | New producers |
| C, "beat" | [Lumen-Producer-Square-plugin.mp4](https://github.com/officialtoju/lumen/releases/download/square-2/Lumen-Producer-Square-plugin.mp4) | 1:1, 32 s, has sound | Proof that a real person makes beats with it |

The two commercials already have large on-screen text in the first two seconds ("Never made a beat?" and "Same presets. Every plugin."), and each ends on lumenaudiovst.com and the free trial.

Download each video, then upload it in Ads Manager. The plugin-focused crop of the producer video cuts off his face; if you prefer to show him, use [Lumen-Producer-Square-face.mp4](https://github.com/officialtoju/lumen/releases/download/square-2/Lumen-Producer-Square-face.mp4) as a fourth test later.

### Tracking links

Give every ad its own link, so you can tell them apart. Use the **trial section** of the site as the destination for cold viewers:

- Ad A: `https://lumenaudiovst.com/?utm_source=instagram&utm_medium=paid&utm_campaign=wk1&utm_content=pro`
- Ad B: `https://lumenaudiovst.com/?utm_source=instagram&utm_medium=paid&utm_campaign=wk1&utm_content=new`
- Ad C: `https://lumenaudiovst.com/?utm_source=instagram&utm_medium=paid&utm_campaign=wk1&utm_content=beat`

The site ignores the extra words, so the page looks normal. In Ads Manager, paste the matching link into **Website URL** for each ad. Meta then shows link clicks per ad, and later tools can read the tags.

### Ad text (Primary text, Headline, Button)

Keep it short. Use only claims that are true today (78 presets, free trial with 21 sounds, VST3 and AU, Mac and Windows, 49.99 USD, 4-day refund).

**Ad A, experienced producers**
- Primary text: `Same presets in every plugin? Lumen has a built-in arpeggiator, an FM / Tine layer, a ladder filter and a RANDOM button. Try the free version. Mac + Windows.`
- Headline: `A synth for rage, plugg and hyperpop`
- Button: Learn more

**Ad B, new producers**
- Primary text: `Never made a beat? Start here. Lumen has 78 sounds sorted by use, with 10 starred "Play this first". Download the free version and try it today.`
- Headline: `Start your first beat with Lumen`
- Button: Download

**Ad C, the producer video**
- Primary text: `A producer makes a beat with Lumen. Hear the sound, then try it yourself with the free version.`
- Headline: `Hear Lumen in a real beat`
- Button: Learn more

Do not claim "No card" unless you checked the trial page says so. (The trial form only asks for an email, so this is accurate today.)

## 2. Campaign settings (Ads Manager, ads.facebook.com)

1. **Create** a campaign. Objective: **Traffic**. (The Sales objective needs a tracking pixel, and the site has none yet.)
2. **Campaign name:** `Lumen wk1`. Turn **Advantage campaign budget** off.
3. **Ad set:**
   - Conversion location: **Website**. Performance goal: **Maximize number of landing page views** if shown, otherwise **link clicks**.
   - Budget: **Daily, 8 USD**. Schedule: today for 7 days.
   - Audience: location **United States, United Kingdom, Canada, Australia**. Age **16 to 30**. Leave detailed targeting broad, or add up to 6 interests such as FL Studio, Ableton Live, Splice, BeatStars, trap music, hip hop production.
   - Placements: **Manual**. Keep **Instagram Reels** and **Instagram Stories**. Turn everything else off.
4. **Ads:** make 3 ads inside the one ad set (A, B, C). Identity: the Lumen Page and @lumenaudiovst. Add each video, the text, the website link and the button from section 1.
5. **Publish.** Don't change anything for the first 3 days (changes reset Meta's learning).

## 3. Daily check (2 minutes), then day 7

Open Ads Manager and write down, per ad: **spend**, **link clicks**, **cost per click**.

| What you see on day 7 | What it means | What to do |
|---|---|---|
| Few clicks on every ad | The first 2 seconds don't stop the scroll | Change the opening text, run another week |
| Clicks, but nobody downloads the trial | The website or Mac install is the problem | Fix the site first, see `docs/LAUNCH.md` |
| Trial downloads, no sales | The follow-up or the product isn't convincing | Use the follow-up emails below |
| One ad has the lowest cost per click | That ad works | Pause the others, spend the 8 USD on it for another week |

Judge an ad only after about 100 clicks. If there are no trial downloads by day 14, stop and rethink the message, not the budget.

Break-even: you keep about 48 USD of each 49.99 USD sale after card fees, so 56 USD of ads needs about 2 sales to pay for itself.

## 4. After the click: follow up by email

Everyone who asks for the trial gets the download email right away. A short follow-up is where most sales come from. Plan (I can build and schedule these in the existing email tool; ask for it):

- **Day 3:** "Have you tried Hyper Arp and Rage Lead yet?" with the "Play this first" list.
- **Day 7:** a **new** discount code that expires in 3 days. Do not reuse the 25% code that's already public.

Use one Stripe promotion code per source (for example `IGPRO`, `IGNEW`, `IGBEAT`), so a sale tells you which ad worked.

## 5. How AI can run this for you

- **Ask me every week.** Paste the three numbers per ad (spend, clicks, cost per click) and tell me how many trial downloads and sales you had. I'll tell you what to keep, stop or change, and write new hooks and captions.
- **Use Meta's own automation.** Ads Manager has **Advantage+** options and **Automated rules** (for example "pause an ad if cost per click goes above 1 USD after 100 clicks"). Meta's AI then moves the budget for you inside the limits you set.
- **Do not give an AI (or anyone) your Instagram password.** If you want a person or tool to manage ads, add them in Meta Business Suite, **Business settings, People or Partners**, with limited access. They sign in with their own login, and you can remove them any time.
- **Your computer tools:** some AI assistants can control a browser on your own computer while you watch. I can't do that from here. If you try one, stay logged in yourself, watch every step, and never let it enter payment details or change the budget without you.
