// One shared audio element: tapping a sound plays it, tapping again (or another) stops it.
(function () {
  const audio = new Audio();
  audio.preload = "none";
  let current = null;

  function stop() {
    audio.pause();
    if (current) current.classList.remove("playing");
    current = null;
  }

  document.querySelectorAll(".sound").forEach(function (btn) {
    btn.setAttribute("aria-pressed", "false");
    btn.addEventListener("click", function () {
      const same = current === btn;
      stop();
      document.querySelectorAll(".sound").forEach(b => b.setAttribute("aria-pressed", "false"));
      if (same) return;
      audio.src = btn.dataset.src;
      audio.currentTime = 0;
      audio.play().then(function () {
        current = btn;
        btn.classList.add("playing");
        btn.setAttribute("aria-pressed", "true");
      }).catch(stop);
    });
  });

  audio.addEventListener("ended", stop);
  // Buy buttons: point at the checkout link, or explain if it has not been set up yet.
  const checkout = window.LUMEN_CHECKOUT_URL;
  document.querySelectorAll("[data-buy]").forEach(function (el) {
    if (checkout) {
      el.href = checkout;
    } else {
      el.addEventListener("click", function (e) {
        e.preventDefault();
        alert("Checkout is not open yet. Please check back soon.");
      });
    }
  });
  // Instagram video: nothing is requested from Instagram until the visitor presses play.
  const reel = document.getElementById("reel");
  if (reel) {
    reel.querySelector(".reel-play").addEventListener("click", function () {
      const frame = document.createElement("iframe");
      frame.src = reel.dataset.embed;
      frame.title = "Lumen video on Instagram";
      frame.allow = "encrypted-media; fullscreen; autoplay";
      frame.setAttribute("allowfullscreen", "");
      frame.setAttribute("referrerpolicy", "strict-origin-when-cross-origin");
      reel.replaceChildren(frame);
    });
  }
  // Hero headline: switches between the two headlines. Pauses on hover or focus; no automatic switching if the visitor prefers reduced motion.
  const headlines = document.querySelectorAll(".hero-headline .hl");
  const heroDots = document.querySelectorAll(".hero .dot");
  if (headlines.length > 1) {
    let idx = 0, timer = null;
    const show = function (n) {
      idx = n;
      headlines.forEach(function (el, k) { el.classList.toggle("active", k === idx); el.setAttribute("aria-hidden", k === idx ? "false" : "true"); });
      heroDots.forEach(function (d, k) { d.classList.toggle("active", k === idx); });
    };
    const stop = function () { clearInterval(timer); timer = null; };
    const start = function () {
      stop();
      if (window.matchMedia && window.matchMedia("(prefers-reduced-motion: reduce)").matches) return;
      timer = setInterval(function () { show((idx + 1) % headlines.length); }, 3500);
    };
    heroDots.forEach(function (d, k) { d.addEventListener("click", function () { show(k); start(); }); });
    const hero = document.querySelector(".hero");
    hero.addEventListener("mouseenter", stop);
    hero.addEventListener("mouseleave", start);
    hero.addEventListener("focusin", stop);
    hero.addEventListener("focusout", start);
    start();
  }
  document.getElementById("year").textContent = new Date().getFullYear();
})();

// Free trial form: sends the email to the licence server, which emails the download links straight away.
(function () {
  const form = document.getElementById("trial-form");
  if (!form) return;
  const msg = document.getElementById("trial-msg");
  const button = form.querySelector("button[type=submit]");
  const ua = (navigator.userAgent || "") + " " + (navigator.platform || "");
  const os = /Win/i.test(ua) ? "windows" : (/Mac/i.test(ua) && !/iPhone|iPad|iPod/i.test(ua)) ? "mac" : "other";
  function say(text, kind) { msg.textContent = text; msg.className = "trial-msg" + (kind ? " " + kind : ""); }

  form.addEventListener("submit", function (e) {
    e.preventDefault();
    const api = window.LUMEN_LICENSE_API;
    const email = form.elements.email.value.trim();
    if (!/^[^\s@]+@[^\s@]+\.[^\s@]+$/.test(email)) { say("Please enter a valid email address.", "err"); form.elements.email.focus(); return; }
    if (!api) { say("The free trial isn't open yet. Please check back soon.", "err"); return; }
    button.disabled = true;
    say("Sending...", "");
    fetch(api + "/v1/trial", {
      method: "POST",
      headers: { "Content-Type": "application/json" },
      body: JSON.stringify({ email: email, os: os, updates: form.elements.updates.checked, website: form.elements.website.value }),
    }).then(function (r) {
      return r.json().catch(function () { return {}; }).then(function (d) { return { ok: r.ok, status: r.status, d: d }; });
    }).then(function (res) {
      if (res.ok) {
        say("Check your inbox. Your download links are on their way to " + email + ". If you don't see them in a minute, look in your spam folder.", "ok");
        form.elements.email.value = "";
      } else if (res.d && res.d.error === "bad_email") {
        say("That email address doesn't look right. Please check it and try again.", "err");
      } else if (res.status === 429) {
        say("Lots of people are asking right now. Please try again in a few minutes.", "err");
      } else {
        say("Something went wrong sending the email. Please try again, or email support@lumenaudiovst.com.", "err");
      }
    }).catch(function () {
      say("Couldn't reach the server. Check your connection and try again.", "err");
    }).then(function () { button.disabled = false; });
  });
})();
