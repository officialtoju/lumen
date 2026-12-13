// Highlights the download that matches the visitor's computer and puts it first.
(function () {
  const ua = (navigator.userAgent || "") + " " + (navigator.platform || "");
  const isWin = /Win/i.test(ua);
  const isMac = /Mac/i.test(ua) && !/iPhone|iPad|iPod/i.test(ua);
  const mac = document.getElementById("dl-mac"), win = document.getElementById("dl-win");
  const pick = isWin ? win : isMac ? mac : null;
  if (pick) {
    pick.classList.add("detected");
    if (pick === win && win.parentNode && mac) win.parentNode.insertBefore(win, mac);
  }
})();

// Shows the buyer's licence key after Stripe redirects them here with ?session_id=cs_...
// Needs window.LUMEN_LICENSE_API (set in checkout.js) to be the licence server URL. Hidden until then.
(function () {
  const api = window.LUMEN_LICENSE_API;
  const sid = new URLSearchParams(location.search).get("session_id");
  const box = document.getElementById("keybox");
  if (!api || !sid || !box) return;
  box.hidden = false;
  const lead = document.querySelector(".lead");
  if (lead) lead.textContent = "Your receipt and licence key are on their way to your email. Download Lumen for your computer below.";
  const out = document.getElementById("licensekey");
  const note = document.getElementById("keynote");
  let tries = 0;
  (function poll() {
    fetch(api + "/v1/session-key?session_id=" + encodeURIComponent(sid))
      .then(function (r) { return r.ok ? r.json() : Promise.reject(r.status); })
      .then(function (d) { out.textContent = d.key; })
      .catch(function () {
        // the payment can take a few seconds to reach the licence server
        if (++tries < 20) { setTimeout(poll, 2000); return; }
        out.textContent = "Check your email";
        note.textContent = "We emailed your key. If it hasn't arrived in a few minutes, email support@lumenaudiovst.com.";
      });
  })();
})();
