"use strict";

const motion = window.matchMedia("(prefers-reduced-motion: reduce)");

function enableGreeting() {
  const stage = document.getElementById("stage");
  const wave = stage.querySelector(".wave");
  const label = wave.querySelector("span");
  const gaze = document.getElementById("gaze");
  const status = document.getElementById("greeting");
  let timer;

  wave.hidden = false;
  wave.addEventListener("click", () => {
    clearTimeout(timer);
    stage.classList.remove("greet");
    // Restart the gesture even if the last wave is still playing.
    void stage.offsetWidth;
    stage.classList.add("greet");
    label.textContent = "Hello!";
    status.textContent = "Hello from Nirmit AI!";
    timer = setTimeout(() => {
      stage.classList.remove("greet");
      label.textContent = "Wave hello";
      status.textContent = "";
    }, 1800);
  });

  stage.addEventListener("pointermove", event => {
    if (motion.matches || event.pointerType !== "mouse") return;
    const bounds = stage.getBoundingClientRect();
    const x = (event.clientX - bounds.left) / bounds.width - .5;
    const y = (event.clientY - bounds.top) / bounds.height - .5;
    gaze.setAttribute("transform", "translate(" + x * 32 + " " + y * 17 + ")");
  });
  stage.addEventListener("pointerleave", () => gaze.removeAttribute("transform"));
}

function enableDemo(paths) {
  const panel = document.getElementById("demo");
  const controls = panel.querySelectorAll("[data-stop]");
  const status = document.getElementById("travel");
  const rover = document.getElementById("rover");
  const trail = document.getElementById("path");
  const point = cell => [10 + 42 * (cell % 11), 15 + 29 * Math.floor(cell / 11)];
  let current = 100; // lower left, opposite the shelf
  let frame;

  function travel(button) {
    cancelAnimationFrame(frame);
    const path = paths[current + "-" + button.dataset.stop];
    const start = performance.now();
    const distance = path.length - 1;
    controls.forEach(control => control.setAttribute("aria-pressed", String(control === button)));
    status.textContent = "On the way to the " + button.textContent.toLowerCase();
    trail.setAttribute("points", path.map(point).join(" "));

    function draw(now) {
      const elapsed = Math.max(0, now - start);
      const step = motion.matches ? distance : Math.min(distance, elapsed / 105);
      const i = Math.floor(step);
      const a = point(path[i]);
      const b = point(path[i + 1] ?? path[i]);
      const position = a.map((v, j) => v + (b[j] - v) * (step - i));
      current = path[Math.round(step)];
      rover.setAttribute("transform", "translate(" + position.join(" ") + ")");
      if (step < distance) {
        frame = requestAnimationFrame(draw);
      } else {
        status.textContent = button.textContent + " reached";
      }
    }
    draw(start);
  }

  controls.forEach(button => button.addEventListener("click", () => travel(button)));
  panel.hidden = false;
}

enableGreeting();
if (typeof boardPaths !== "undefined") enableDemo(boardPaths);
