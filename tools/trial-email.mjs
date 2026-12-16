// The email people get when they ask for the free trial on the website. Used by the licence server (licensing/src/worker.js).
import { macHelpText, macHelpHtml } from "./mac-help.mjs";

export const TRIAL_RELEASES = "https://github.com/officialtoju/lumen/releases/latest/download";

// os: "mac" | "windows" | anything else. The matching download is shown first.
export function buildTrialEmail({ siteUrl, os, buyUrl }) {
  const site = (siteUrl || "https://lumenaudiovst.com").replace(/\/$/, "");
  const mac = `${TRIAL_RELEASES}/Lumen-Trial-macOS.zip`, win = `${TRIAL_RELEASES}/Lumen-Trial-Windows.zip`;
  const winFirst = os === "windows";
  const buy = buyUrl || site;
  const text = [
    "Hi,",
    "",
    "Thanks for trying Lumen! Here are your free trial downloads.",
    "",
    ...(winFirst
      ? ["Windows 10/11 (64-bit):", win, "", "Mac (Apple Silicon and Intel):", mac]
      : ["Mac (Apple Silicon and Intel):", mac, "", "Windows 10/11 (64-bit):", win]),
    "",
    "The trial has 21 of Lumen's sounds: keys, pads, bells, leads, bass, plucks and arps, so you can hear how it plays in your own beats. It installs next to the full version and doesn't need a licence key.",
    "",
    "Install in a minute:",
    "1. Unzip the file.",
    "2. Copy Lumen Trial.vst3 into your VST3 folder (Mac: ~/Library/Audio/Plug-Ins/VST3/, Windows: C:\\Program Files\\Common Files\\VST3\\).",
    "   Logic on Mac: copy Lumen Trial.component to ~/Library/Audio/Plug-Ins/Components/.",
    "3. Rescan plugins in your DAW. In FL Studio: Options > Manage plugins > Find installed plugins.",
    "",
    ...macHelpText(site),
    "",
    "Like it? Get the full version (all 78 sounds, one-time payment, no subscription, 4-day refund):",
    buy,
    "",
    "Need help? Just reply to this email.",
    "",
    "Lumen Audio",
  ].join("\n");

  const button = (href, label) => `<a href="${href}" style="display:inline-block;background:#2563eb;color:#fff;text-decoration:none;font-weight:600;padding:12px 22px;border-radius:999px">${label}</a>`;
  const buttons = winFirst ? button(win, "Download for Windows") + " &nbsp; " + button(mac, "Download for Mac")
                           : button(mac, "Download for Mac") + " &nbsp; " + button(win, "Download for Windows");
  const html = `<div style="font-family:-apple-system,Segoe UI,Helvetica,Arial,sans-serif;color:#1e293b;line-height:1.55;max-width:560px">
<p>Hi,</p>
<p>Thanks for trying <strong>Lumen</strong>! Here are your free trial downloads.</p>
<p>${buttons}</p>
<p>The trial has <strong>21 of Lumen's sounds</strong>: keys, pads, bells, leads, bass, plucks and arps, so you can hear how it plays in your own beats. It installs next to the full version and doesn't need a licence key.</p>
<p><strong>Install in a minute</strong></p>
<ol>
<li>Unzip the file.</li>
<li>Copy <code>Lumen Trial.vst3</code> into your VST3 folder (Mac: <code>~/Library/Audio/Plug-Ins/VST3/</code>, Windows: <code>C:\\Program Files\\Common Files\\VST3\\</code>). Logic on Mac: copy <code>Lumen Trial.component</code> to <code>~/Library/Audio/Plug-Ins/Components/</code>.</li>
<li>Rescan plugins in your DAW. In FL Studio: Options &rarr; Manage plugins &rarr; Find installed plugins.</li>
</ol>
${macHelpHtml(site)}
<p>Like it? <a href="${buy}">Get the full version</a>: all 78 sounds, one-time payment, no subscription, 4-day refund.</p>
<p>Need help? Just reply to this email.</p>
<p>Lumen Audio</p></div>`;
  return { subject: "Your Lumen free trial download", text, html };
}
