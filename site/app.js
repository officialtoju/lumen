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
