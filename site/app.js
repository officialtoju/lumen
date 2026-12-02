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
  document.getElementById("year").textContent = new Date().getFullYear();
})();
