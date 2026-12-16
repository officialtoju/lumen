// The download email. Shared by the backup checker (tools/send-download-emails.mjs) and the instant sender
// (licensing/src/worker.js), so buyers get the same email either way. No Node-only imports: it runs in a Worker too.

import { macHelpText, macHelpHtml } from "./mac-help.mjs";

export const RELEASES = "https://github.com/officialtoju/lumen/releases/latest/download";

// key: the buyer's licence key, when Lumen asks for one (otherwise left out)
export function buildEmail ({ siteUrl, name, key }) {
  const site = (siteUrl || "https://lumenaudiovst.com").replace(/\/$/, "");
  const hello = name ? `Hi ${name.split(" ")[0]},` : "Hi,";
  const mac = `${RELEASES}/Lumen-macOS.zip`, win = `${RELEASES}/Lumen-Windows.zip`;
  const keyText = key ? [
    "Your licence key:",
    key,
    "",
    "Lumen needs this key before it makes sound. After installing, open Lumen in your DAW, paste the key and click Activate.",
    "It works on up to 2 of your computers. Please keep it private.",
    "",
  ] : [];
  const text = [
    hello,
    "",
    "Thank you for buying Lumen! Here are your downloads. They always give you the newest version.",
    "",
    ...keyText,
    "Mac (Apple Silicon and Intel):",
    mac,
    "",
    "Windows 10/11 (64-bit):",
    win,
    "",
    "Or open your download page and pick your computer there:",
    `${site}/thanks.html`,
    "",
    "Install in a minute:",
    "1. Unzip the file.",
    "2. Copy Lumen.vst3 into your VST3 folder (Mac: ~/Library/Audio/Plug-Ins/VST3/, Windows: C:\\Program Files\\Common Files\\VST3\\).",
    "   Logic on Mac: copy Lumen.component to ~/Library/Audio/Plug-Ins/Components/.",
    "3. Rescan plugins in your DAW. In FL Studio: Options > Manage plugins > Find installed plugins.",
    ...(key ? ["4. Open Lumen, paste your licence key and click Activate."] : []),
    "The zip also has a READ-ME-FIRST.txt with the same steps.",
    "",
    ...macHelpText (site),
    "",
    "Your licence works on up to 2 of your computers. You can ask for a refund within 4 days of buying:",
    `${site}/legal/refunds.html`,
    "",
    "Need help? Just reply to this email.",
    "",
    "Lumen Audio",
  ].join("\n");

  const html = `<div style="font-family:-apple-system,Segoe UI,Helvetica,Arial,sans-serif;color:#1e293b;line-height:1.55;max-width:560px">
<p>${hello}</p>
<p>Thank you for buying <strong>Lumen</strong>! Here are your downloads. They always give you the newest version.</p>
${key ? `<p style="margin:18px 0 6px"><strong>Your licence key</strong></p>
<p style="font-family:SFMono-Regular,Consolas,monospace;font-size:18px;letter-spacing:1px;background:#eff6ff;border:1px solid #bfdbfe;border-radius:10px;padding:12px 14px;display:inline-block">${key}</p>
<p>Lumen needs this key before it makes sound. After installing, open Lumen in your DAW, paste the key and click <strong>Activate</strong>. It works on up to 2 of your computers. Please keep it private.</p>` : ""}
<p><a href="${mac}" style="display:inline-block;background:#2563eb;color:#fff;text-decoration:none;font-weight:600;padding:12px 22px;border-radius:999px">Download for Mac</a>
&nbsp; <a href="${win}" style="display:inline-block;background:#2563eb;color:#fff;text-decoration:none;font-weight:600;padding:12px 22px;border-radius:999px">Download for Windows</a></p>
<p>Prefer a page? <a href="${site}/thanks.html">Open your download page</a>.</p>
<p><strong>Install in a minute</strong></p>
<ol>
<li>Unzip the file.</li>
<li>Copy <code>Lumen.vst3</code> into your VST3 folder (Mac: <code>~/Library/Audio/Plug-Ins/VST3/</code>, Windows: <code>C:\\Program Files\\Common Files\\VST3\\</code>). Logic on Mac: copy <code>Lumen.component</code> to <code>~/Library/Audio/Plug-Ins/Components/</code>.</li>
<li>Rescan plugins in your DAW. In FL Studio: Options &rarr; Manage plugins &rarr; Find installed plugins.</li>
${key ? "<li>Open Lumen, paste your licence key and click <strong>Activate</strong>.</li>" : ""}
</ol>
<p>The zip also has a READ-ME-FIRST.txt with the same steps.</p>
${macHelpHtml (site)}
<p>Your licence works on up to 2 of your computers. You can ask for a <a href="${site}/legal/refunds.html">refund within 4 days</a> of buying.</p>
<p>Need help? Just reply to this email.</p>
<p>Lumen Audio</p></div>`;
  return { subject: key ? "Your Lumen download and licence key" : "Your Lumen download", text, html };
}
