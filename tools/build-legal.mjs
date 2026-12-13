// Builds the legal pages from one source:
//   legal/*.md  ->  site/legal/*.html  (website)  and  legal/txt/*.txt  (included in the zips)
// Run:  node tools/build-legal.mjs
// Supports the small Markdown subset used in legal/*.md: # / ## headings, paragraphs, - and 1. lists,
// | tables |, **bold**, `code`, [text](url).
import { readFileSync, writeFileSync, mkdirSync } from "node:fs";
import { dirname, join } from "node:path";
import { fileURLToPath } from "node:url";

const root = join(dirname(fileURLToPath(import.meta.url)), "..");

const pages = [
  { src: "terms.md",         slug: "terms",         txt: "LICENSE-AND-TERMS.txt",  nav: "License & Terms" },
  { src: "privacy.md",       slug: "privacy",       txt: "PRIVACY-AND-DATA.txt",   nav: "Privacy & Data" },
  { src: "refunds.md",       slug: "refunds",       txt: "REFUND-POLICY.txt",      nav: "Refund Policy" },
  { src: "international.md", slug: "international", txt: "INTERNATIONAL-USE.txt",  nav: "International Use" },
  { src: "readme-first.md",  slug: null,            txt: "READ-ME-FIRST.txt",      nav: null },
];

const esc = (s) => s.replace(/&/g, "&amp;").replace(/</g, "&lt;").replace(/>/g, "&gt;");

function inlineHtml(s) {
  return esc(s)
    .replace(/`([^`]+)`/g, "<code>$1</code>")
    .replace(/\*\*([^*]+)\*\*/g, "<strong>$1</strong>")
    .replace(/\[([^\]]+)\]\(([^)]+)\)/g, '<a href="$2">$1</a>')
    .replace(/(^|[\s(])(https?:\/\/[^\s<)]+)/g, '$1<a href="$2">$2</a>')
    .replace(/(^|[\s(])(support@lumenaudiovst\.com)/g, '$1<a href="mailto:$2">$2</a>');
}
const inlineTxt = (s) =>
  s.replace(/\*\*([^*]+)\*\*/g, "$1").replace(/`([^`]+)`/g, "$1").replace(/\[([^\]]+)\]\(([^)]+)\)/g, "$1 ($2)");

function parse(md) {
  const lines = md.replace(/\r/g, "").split("\n");
  const blocks = [];
  let i = 0;
  while (i < lines.length) {
    const line = lines[i];
    if (!line.trim()) { i++; continue; }
    let m;
    if ((m = line.match(/^(#{1,2}) (.*)/))) { blocks.push({ t: "h", level: m[1].length, text: m[2] }); i++; continue; }
    if (/^### /.test(line)) { blocks.push({ t: "h", level: 3, text: line.slice(4) }); i++; continue; }
    if (/^\|/.test(line)) {
      const rows = [];
      while (i < lines.length && /^\|/.test(lines[i])) {
        const cells = lines[i].split("|").slice(1, -1).map((c) => c.trim());
        if (!cells.every((c) => /^-+$/.test(c))) rows.push(cells);
        i++;
      }
      blocks.push({ t: "table", rows });
      continue;
    }
    if (/^(- |\d+\. )/.test(line)) {
      const ordered = /^\d+\. /.test(line);
      const items = [];
      while (i < lines.length && (/^(- |\d+\. )/.test(lines[i]) || /^ {2,}\S/.test(lines[i]))) {
        if (/^(- |\d+\. )/.test(lines[i])) items.push(lines[i].replace(/^(- |\d+\. )/, ""));
        else items[items.length - 1] += "\n" + lines[i].trim();
        i++;
      }
      blocks.push({ t: "list", ordered, items });
      continue;
    }
    const para = [];
    while (i < lines.length && lines[i].trim() && !/^(#|- |\d+\. |\|)/.test(lines[i])) para.push(lines[i++]);
    blocks.push({ t: "p", text: para.join(" ") });
  }
  return blocks;
}

function toHtml(blocks) {
  const out = [];
  for (const b of blocks) {
    if (b.t === "h") out.push(`<h${b.level}>${inlineHtml(b.text)}</h${b.level}>`);
    else if (b.t === "p") out.push(`<p>${inlineHtml(b.text)}</p>`);
    else if (b.t === "list") {
      const tag = b.ordered ? "ol" : "ul";
      out.push(`<${tag}>` + b.items.map((x) => `<li>${inlineHtml(x).replace(/\n/g, "<br>")}</li>`).join("") + `</${tag}>`);
    } else if (b.t === "table") {
      const [head, ...rows] = b.rows;
      out.push("<table><thead><tr>" + head.map((c) => `<th>${inlineHtml(c)}</th>`).join("") + "</tr></thead><tbody>" +
        rows.map((r) => "<tr>" + r.map((c) => `<td>${inlineHtml(c)}</td>`).join("") + "</tr>").join("") + "</tbody></table>");
    }
  }
  return out.join("\n");
}

function toTxt(blocks) {
  const out = [];
  for (const b of blocks) {
    if (b.t === "h") {
      const t = inlineTxt(b.text);
      if (b.level === 1) out.push(t.toUpperCase() + "\n" + "=".repeat(t.length));
      else if (b.level === 2) out.push("\n" + t + "\n" + "-".repeat(t.length));
      else out.push("\n" + t);
    } else if (b.t === "p") out.push(inlineTxt(b.text));
    else if (b.t === "list")
      out.push(b.items.map((x, n) => (b.ordered ? `${n + 1}. ` : "- ") + inlineTxt(x).replace(/\n/g, "\n   ")).join("\n"));
    else if (b.t === "table")
      out.push(b.rows.map((r) => "- " + r.map(inlineTxt).join(": ")).join("\n"));
  }
  return out.join("\n\n").replace(/\n{3,}/g, "\n\n").trim() + "\n";
}

const navLinks = pages.filter((p) => p.slug);
const footer = `<footer class="footer">
    <div class="wrap footer-inner legal-footer">
      <span class="logo logo-small">LUMEN</span>
      ${navLinks.map((p) => `<a href="${p.slug}.html">${esc(p.nav)}</a>`).join("\n      ")}
      <a href="mailto:support@lumenaudiovst.com">Contact</a>
    </div>
  </footer>`;

mkdirSync(join(root, "site/legal"), { recursive: true });
mkdirSync(join(root, "legal/txt"), { recursive: true });

for (const p of pages) {
  const md = readFileSync(join(root, "legal", p.src), "utf8");
  const blocks = parse(md);
  const title = blocks.find((b) => b.t === "h" && b.level === 1).text;

  writeFileSync(join(root, "legal/txt", p.txt),
    toTxt(blocks) + "\nLumen Audio  |  https://lumenaudiovst.com  |  support@lumenaudiovst.com\n");

  if (!p.slug) continue;
  const body = toHtml(blocks);
  writeFileSync(join(root, "site/legal", `${p.slug}.html`), `<!doctype html>
<html lang="en">
<head>
  <meta charset="utf-8">
  <meta name="viewport" content="width=device-width, initial-scale=1">
  <title>${esc(title)} — Lumen</title>
  <meta name="description" content="${esc(title)} for Lumen, the synth VST.">
  <link rel="icon" href="../favicon.svg" type="image/svg+xml">
  <link rel="icon" href="../favicon-32.png" type="image/png" sizes="32x32">
  <link rel="icon" href="../favicon-16.png" type="image/png" sizes="16x16">
  <link rel="shortcut icon" href="../favicon.ico">
  <link rel="apple-touch-icon" href="../apple-touch-icon.png">
  <meta name="theme-color" content="#2563eb">
  <link rel="preconnect" href="https://fonts.googleapis.com">
  <link rel="preconnect" href="https://fonts.gstatic.com" crossorigin>
  <link href="https://fonts.googleapis.com/css2?family=Inter:wght@400;500;600;700;800&display=swap" rel="stylesheet">
  <link rel="stylesheet" href="../styles.css">
</head>
<body>
  <header class="nav">
    <div class="wrap nav-inner">
      <a class="logo" href="../">LUMEN</a>
      <nav class="nav-links">
        <a href="../#install">Install</a>
        <a href="../#faq">FAQ</a>
      </nav>
      <a class="btn btn-small" href="../#download" data-buy>Buy $49.99</a>
    </div>
  </header>
  <main>
    <article class="wrap narrow legal">
${body}
    </article>
  </main>
  ${footer}
  <script src="../checkout.js"></script>
  <script src="../app.js"></script>
</body>
</html>
`);
}
console.log("built", pages.length, "pages");
