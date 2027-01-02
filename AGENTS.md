# Lumen: project handoff for AI coding agents

Lumen is a JUCE synth plugin (VST3, AU, standalone; Mac and Windows) for rage, plugg, hyperpop and R&B producers. It is sold at https://lumenaudiovst.com for 49.99 USD (Stripe Payment Link), with a free trial (21 presets), a 4-day refund and 2 computers per licence key. Repo: `officialtoju/lumen` (public). Owner: a solo, non-technical seller, so explain things in plain language and ask before anything that spends money, emails customers or is hard to undo.

## Where things are

| Path | What it is |
|---|---|
| `Source/` | Plugin: `SynthEngine.h` (voices, envelopes), `Arpeggiator.h` (plain C++), `PluginProcessor.cpp` (parameters, RANDOM, arp routing), `PluginEditor.cpp/.h` (UI), `Presets.cpp` (78 presets with `use` tags and 10 "Play this first"), `License.cpp` (activation) |
| `Tools/` | `RenderCheck.cpp` (CI audio and UI checks), `ExtraTests.h` (licence and stress tests), `ArpTest.cpp` (arp unit tests, compiles without JUCE) |
| `licensing/` | Cloudflare Worker (`src/worker.js`), D1 schema, tests (`node --test licensing/test`). Keys are stored only as hashes and can't be read back |
| `tools/` | Email builders and senders (download, trial, update), `mac-sign.sh`, `commercials/` (promo video renderer) |
| `site/` | The website. Published by copying `site/` onto the `gh-pages` branch (add `.nojekyll`) |
| `docs/LAUNCH.md`, `docs/ADS.md` | Launch checklist, Mac notarization steps, ad kit |
| `.github/workflows/` | `build.yml` (build, tests, release on `v*` tags), email workflows, `commercials.yml`, `square.yml` |

## How to work here

- **The plugin can't be compiled locally** (JUCE needs network). Change code, open a PR, and let GitHub Actions build and test it. `Tools/ArpTest.cpp` and the Node tests do run locally.
- **Flow:** branch, PR, wait for "Build Lumen", squash-merge to `main`. Never commit to `main` directly.
- **Release:** bump `project(Lumen VERSION x.y.z)` in `CMakeLists.txt`, merge, then push a tag `vx.y.z`. The tag build publishes the GitHub release (Mac and Windows plugin, trial builds, preset demos). The website and emails link to `releases/latest`, so a release is also the website download.
- **Mac CI runners are sometimes unavailable** ("job was not acquired by Runner"). Re-run the failed jobs later: `gh api -X POST repos/officialtoju/lumen/actions/runs/<id>/rerun-failed-jobs`.
- **Site publish:** after merging site changes, copy `site/` to `gh-pages` and push.
- Use `gh api` for GitHub calls. `gh workflow run` and `gh pr` didn't work in the original environment. Start a workflow with `gh api -X POST repos/officialtoju/lumen/actions/workflows/<file>/dispatches -f ref=main -f 'inputs[name]=value'`.
- Artifacts can't be downloaded in that environment (403). To look at CI output, print it to the log or push a small file to a temporary branch.
- The repo is public: never print licence keys, emails or tokens in logs (use `::add-mask::`), and keep secrets out of commits.

## Sales and email system

- Stripe Payment Link, then Stripe webhook, then the Worker (`https://lumen-license.lumenaudio.workers.dev`) creates a key and emails the download (Resend). `send-download-emails.yml` is the backup checker. Thank-you page: `site/thanks.html` (needs `?session_id={CHECKOUT_SESSION_ID}` in the Payment Link's after-payment URL, set in the Stripe dashboard).
- Lumen makes **no sound without a key** since v1.8.0. Versions 1.0 to 1.7.1 stay downloadable and key-free.
- `send-update-email.yml` emails buyers about a version (dry run first, `key_for_early_buyers` gives a key to buyers who have none). It sends once per version per buyer. Never send customer emails without the owner's explicit OK.
- GitHub secrets (names only): `STRIPE_API_KEY`, `RESEND_API_KEY`, `CLOUDFLARE_API_TOKEN`, `CLOUDFLARE_ACCOUNT_ID`, `STRIPE_WEBHOOK_SECRET`, optional `LUMEN_ADMIN_TOKEN`, and (not yet set) the five Apple ones for notarization.

## Owner preferences

- Site and plugin must not say "late-night R&B". Preset names avoid artist names.
- Default plugin window about 780 x 500. Three skins (light, dark, glow).
- Promo videos show no people or hands. The beat is `(yeat) lumen 147 shunk.mp3`.
- Plain, short explanations. State what was checked and what could not be.

## Current state (latest release v1.10.3)

Done: licensing, free trial, arpeggiator (new keys sound at once), RANDOM button, browse by use and Play this first, click-free note starts, Mac help page with a Logic section, ad kit, two commercials, square video crops.

Open items:
1. **Mac notarization:** the owner must join the Apple Developer Program and add the five secrets (`docs/LAUNCH.md`). Until then Mac users see a malware warning, and Logic may not scan the AU until the quarantine flag is removed.
2. **Arpeggiator allocates memory on the audio thread** (vectors in `Arpeggiator.h`, `pick()`, a new `MidiBuffer` each block in `runArp`). Fix with reserved members, then check by listening.
3. **Verify in the Stripe dashboard:** the after-payment redirect, that `LUMEN_PAYMENT_LINK_ID` is set, and the webhook events.
4. Trial form has no bot protection (consider Cloudflare Turnstile). Admin token falls back to a hash of the Cloudflare token unless `LUMEN_ADMIN_TOKEN` is set.
5. Logic Pro report from a friend on an Apple Silicon MacBook: AU not recognized in the scan. Waiting for the output of `auval -v aumu Lm01 Lumn`.
6. Marketing: the first paid ad test (see `docs/ADS.md`). The Instagram and Meta accounts belong to the owner. An AI agent should never be given the password.
