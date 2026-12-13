"use strict";

const motion = window.matchMedia("(prefers-reduced-motion: reduce)");
const byId = id => document.getElementById(id);

function enableNavigation() {
  const nav = document.querySelector("nav");
  const menu = nav.querySelector(".menu");
  const narrow = window.matchMedia("(max-width: 680px)");
  const links = [...nav.querySelectorAll("a[href^='#']")];
  const sections = links.map(link => byId(link.hash.slice(1)));
  const isOpen = () => menu.getAttribute("aria-expanded") === "true";
  const setOpen = open => menu.setAttribute("aria-expanded", String(open));

  menu.hidden = false;
  menu.addEventListener("click", () => setOpen(!isOpen()));
  nav.addEventListener("click", event => {
    if (event.target.closest("a")) setOpen(false);
  });
  document.addEventListener("keydown", event => {
    if (event.key === "Escape" && isOpen()) {
      setOpen(false);
      menu.focus();
    }
  });
  function closeOutside(event) {
    if (!nav.contains(event.target)) setOpen(false);
  }
  document.addEventListener("pointerdown", closeOutside);
  document.addEventListener("focusin", closeOutside);
  narrow.addEventListener("change", () => setOpen(false));

  let active = -1;
  let frame;
  function syncNav() {
    frame = null;
    const line = nav.offsetHeight + Math.min(180, window.innerHeight * .22);
    const atBottom = window.scrollY + window.innerHeight >= document.documentElement.scrollHeight - 2;
    let next = 0;
    sections.forEach((section, i) => {
      if (section.getBoundingClientRect().top <= line) next = i;
    });
    if (atBottom) next = links.length - 1;
    if (next === active) return;
    if (active >= 0) links[active].removeAttribute("aria-current");
    links[next].setAttribute("aria-current", "location");
    active = next;
  }
  function scheduleSync() {
    if (!frame) frame = requestAnimationFrame(syncNav);
  }
  window.addEventListener("scroll", scheduleSync, {passive:true});
  window.addEventListener("resize", scheduleSync);
  document.addEventListener("toggle", scheduleSync, true);
  syncNav();
}

function enableGreeting() {
  const stage = byId("stage");
  const wave = stage.querySelector(".wave");
  const label = wave.querySelector(".wave-label");
  const gaze = byId("gaze");
  const status = byId("greeting");
  let timer;

  wave.hidden = false;
  wave.addEventListener("click", () => {
    clearTimeout(timer);
    // A second tap keeps the current gesture fluid.
    stage.classList.add("greet");
    label.textContent = "Hello!";
    status.textContent = "Hello from Nirmit AI!";
    timer = setTimeout(() => {
      stage.classList.remove("greet");
      label.textContent = "Wave hello";
      status.textContent = "";
    }, 1760);
  });

  function look(event) {
    if (motion.matches) return;
    const box = stage.getBoundingClientRect();
    const x = (event.clientX - box.left) / box.width - .5;
    const y = (event.clientY - box.top) / box.height - .5;
    gaze.style.transform = "translate(" + x * 39 + "px," + y * 22 + "px)";
  }
  stage.addEventListener("pointerdown", look);
  stage.addEventListener("pointermove", e => {
    if (e.pointerType === "mouse") look(e);
  });
  const centre = () => gaze.style.transform = "";
  stage.addEventListener("pointerleave", centre);
  stage.addEventListener("pointercancel", centre);
  motion.addEventListener("change", centre);
}

function enableDemo(normal, detours) {
  const panel = byId("demo");
  const controls = [...panel.querySelectorAll("[data-stop]")];
  const status = byId("travel");
  const rover = byId("rover");
  const trail = byId("path");
  const plan = byId("planned");
  const block = byId("block");
  const barrier = byId("barrier");
  const point = cell => [10 + 42 * (cell % 11), 15 + 29 * Math.floor(cell / 11)];
  const length = (a, b) => Math.hypot(a[0] - b[0], a[1] - b[1]);
  let current = 100;
  let position = point(current);
  let destination;
  let frame;

  function travel(button) {
    cancelAnimationFrame(frame);
    destination = button;
    const key = current + "-" + button.dataset.stop;
    const path = (block.checked ? detours : normal)[key];
    const name = button.textContent;
    const start = performance.now();
    const detour = path.length > normal[key].length;
    controls.forEach(control => control.setAttribute("aria-pressed", String(control === button)));
    status.textContent = (detour ? "Taking a detour to " : "Heading to ") + name;
    rover.classList.remove("arrived");

    // Continue from the exact on-screen point if another station is selected.
    const points = [position, ...path.map(point)];
    const cumulative = [0];
    for (let i = 1; i < points.length; i++) {
      cumulative.push(cumulative[i-1] + length(points[i-1], points[i]));
    }
    const distance = cumulative.at(-1);
    const duration = Math.max(260, distance * 2.7);
    const coords = points.join(" ");
    plan.setAttribute("points", coords);
    trail.setAttribute("points", coords);
    trail.setAttribute("stroke-dasharray", (distance + 1) + " " + (distance + 1));

    function draw(now) {
      const t = motion.matches || !distance ? 1 : Math.min(1, Math.max(0, (now-start)/duration));
      const travelled = distance * (t*t*(3-2*t));
      let i = 1;
      while (i < points.length - 1 && cumulative[i] <= travelled) i++;
      const span = cumulative[i] - cumulative[i-1];
      const u = span ? (travelled - cumulative[i-1]) / span : 1;
      position = points[i-1].map((v,j) => v + (points[i][j] - v)*u);
      current = path[Math.max(0, i - 2 + Math.round(u))];
      trail.setAttribute("stroke-dashoffset", distance - travelled);
      rover.setAttribute("transform", "translate(" + position.join(" ") + ")");
      if (t < 1) {
        frame = requestAnimationFrame(draw);
      } else {
        frame = null;
        rover.classList.add("arrived");
        status.textContent = name + " reached" + (detour ? " · Detour complete" : "");
      }
    }
    draw(start);
  }

  controls.forEach(button => button.addEventListener("click", () => travel(button)));
  panel.querySelectorAll("[data-target]").forEach(target => {
    const button = controls.find(b => b.dataset.stop === target.dataset.target);
    target.addEventListener("click", () => travel(button));
  });
  function changeLane() {
    barrier.setAttribute("visibility", block.checked ? "visible" : "hidden");
    if (frame != null) {
      travel(destination);
    } else {
      plan.removeAttribute("points");
      trail.removeAttribute("points");
      status.textContent = block.checked ? "Lane blocked · Try Desk to Shelf" : "Lane open · Choose a stop";
    }
  }
  block.addEventListener("change", changeLane);
  if (block.checked) changeLane();
  panel.hidden = false;
}

function enableCopy() {
  const button = byId("copy");
  const email = byId("email");
  const label = button.querySelector("span");
  const status = byId("copy-result");
  let timer;
  button.hidden = false;
  button.addEventListener("click", async () => {
    clearTimeout(timer);
    try {
      await navigator.clipboard.writeText(email.textContent.trim());
      label.textContent = status.textContent = "Email copied";
    } catch {
      const selection = window.getSelection();
      const range = document.createRange();
      range.selectNodeContents(email);
      selection.removeAllRanges();
      selection.addRange(range);
      label.textContent = status.textContent = "Select Copy to finish";
    }
    timer = setTimeout(() => {
      label.textContent = "Copy email";
      status.textContent = "";
    }, 2700);
  });
}

enableNavigation();
enableGreeting();
enableCopy();
if (typeof boardPaths !== "undefined" && typeof detourPaths !== "undefined") {
  enableDemo(boardPaths, detourPaths);
}
