// Shared by the emails and the website help page. Plain JavaScript, no Node-only imports (it runs in a Worker too).

// One command that lets macOS open Lumen (and Lumen Trial) wherever they were installed.
// macOS marks downloaded files as "quarantined" and Gatekeeper blocks them unless the developer is registered with Apple.
// This removes that mark from Lumen's files only. It doesn't change any security setting.
export const MAC_FIX_COMMAND = 'find ~/Library/Audio/Plug-Ins /Applications -maxdepth 2 -iname "Lumen*" -exec xattr -dr com.apple.quarantine {} \\;';

export const escapeHtml = (s) => String(s).replace(/&/g, "&amp;").replace(/</g, "&lt;").replace(/>/g, "&gt;").replace(/"/g, "&quot;");

export function macHelpText(site) {
  return [
    "On a Mac and Lumen won't open, or doesn't show up in your DAW? macOS blocks apps that aren't from the App Store.",
    "Open Terminal (press Command + Space, type Terminal, press Enter), paste this line and press Enter:",
    "",
    MAC_FIX_COMMAND,
    "",
    "Then restart your DAW and rescan plugins. Step by step, with a button that copies the line: " + site + "/mac-help.html",
  ];
}

export function macHelpHtml(site) {
  return `<div style="background:#f8fafc;border:1px solid #e2e8f0;border-radius:12px;padding:14px 16px;margin:18px 0">
<p style="margin:0 0 6px"><strong>On a Mac and Lumen won't open?</strong></p>
<p style="margin:0 0 8px">macOS blocks apps that aren't from the App Store. Open <strong>Terminal</strong> (press <strong>Command + Space</strong>, type Terminal, press Enter), paste this line and press Enter:</p>
<p style="margin:0 0 8px;font-family:SFMono-Regular,Consolas,monospace;font-size:12.5px;background:#fff;border:1px solid #e2e8f0;border-radius:8px;padding:10px;word-break:break-all">${escapeHtml(MAC_FIX_COMMAND)}</p>
<p style="margin:0">Then restart your DAW and rescan plugins. <a href="${site}/mac-help.html">Step-by-step help</a>.</p></div>`;
}
