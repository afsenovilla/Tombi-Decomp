// Tombi! port website: the download buttons follow the latest GitHub release (a page with #release-notes would
// also get the latest notes; none has it now).
(function () {
  var tryBox = document.getElementById("fonttry");                 // the "try the lettering" box
  if (tryBox) {
    var outs = document.querySelectorAll("[data-font-out]");
    var show = function () { outs.forEach(function (o) { o.textContent = tryBox.value || " "; }); };
    tryBox.addEventListener("input", show);
    show();
  }
  var REPO = "afsenovilla/Tombi-Decomp", API = "https://api.github.com/repos/" + REPO + "/releases";
  var es = document.documentElement.lang === "es";
  function esc(s) { return s.replace(/[&<>"]/g, function (c) { return { "&": "&amp;", "<": "&lt;", ">": "&gt;", '"': "&quot;" }[c]; }); }
  function inline(s) {
    return esc(s).replace(/\*\*(.+?)\*\*/g, "<b>$1</b>").replace(/`([^`]+)`/g, "<code>$1</code>")
      .replace(/\[([^\]]+)\]\((https:\/\/[^)\s]+)\)/g, '<a href="$2">$1</a>');
  }
  function notes(md) {                      // the small part of Markdown the release notes use
    var out = [], list = false;
    md.replace(/\r/g, "").split("\n").forEach(function (l) {
      l = l.replace(/\s*\[skip (ci|changelog)\]/g, "");
      var m;
      if ((m = /^\s*[-*] (.*)/.exec(l))) { if (!list) { out.push("<ul>"); list = true; } out.push("<li>" + inline(m[1]) + "</li>"); return; }
      if (list) { out.push("</ul>"); list = false; }
      if ((m = /^#{1,4} (.*)/.exec(l))) out.push("<h3>" + inline(m[1]) + "</h3>");
      else if (l.trim()) out.push("<p>" + inline(l) + "</p>");
    });
    if (list) out.push("</ul>");
    return out.join("");
  }
  function date(s) { return new Date(s).toLocaleDateString(es ? "es-ES" : "en-GB", { year: "numeric", month: "long", day: "numeric" }); }
  var want = document.querySelector("[data-asset], [data-version], #release-notes");
  if (!want || !window.fetch) return;
  var box = document.getElementById("release-notes");
  fetch(API + (box ? "?per_page=6" : "/latest")).then(function (r) { if (!r.ok) throw 0; return r.json(); }).then(function (data) {
    var list = (box ? data : [data]).filter(function (r) { return !r.draft && !r.prerelease; });
    var latest = list[0];
    if (!latest) return;
    var ver = latest.tag_name.replace(/^v/, "");
    document.querySelectorAll("[data-version]").forEach(function (e) { e.textContent = ver; });
    document.querySelectorAll("[data-asset]").forEach(function (a) {
      var end = a.getAttribute("data-asset");
      var hit = latest.assets.filter(function (x) { return x.name.slice(-end.length) === end && x.name.indexOf("tombi-port-") === 0; })[0];
      if (hit) a.href = hit.browser_download_url;
    });
    if (box) box.innerHTML = list.map(function (r) {
      return '<article><div class="rel-head"><h2>' + esc(r.name || r.tag_name) + "</h2><span>" + date(r.published_at) +
        ' · <a href="' + r.html_url + '">GitHub</a></span></div>' + notes(r.body || "") + "</article>";
    }).join("");
  }).catch(function () { });
})();

// Before & after: the ultrawide slider. The range is the screen's width / height x 1000; the port shows 240 columns
// per unit of it, of the 854 of a 32:9 frame. data-cx: where the 4:3 picture's centre sits in the 32:9 frame (the
// frame stops at the picture's edges, as the camera does).
(function () {
  document.querySelectorAll(".uw:not(.zo)").forEach(function (u) {
    var st = u.querySelector(".uw-stage"), img = u.querySelector(".uw-img"), ml = u.querySelector(".uw-mask.l"),
      mr = u.querySelector(".uw-mask.r"), fr = u.querySelector(".uw-frame"), lb = u.querySelector(".uw-label"),
      rg = u.querySelector(".uw-range"), cx = 0.5;
    var snaps = [[1333, "4:3"], [1778, "16:9"], [2333, "21:9"], [3556, "32:9"]];
    function set(v) {
      var r = v / 1000, vis = Math.min(1, 240 * r / 854), l = Math.max(0, Math.min(1 - vis, cx - vis / 2)), rr = 1 - vis - l;
      ml.style.width = l * 100 + "%"; mr.style.width = rr * 100 + "%"; fr.style.left = l * 100 + "%"; fr.style.right = rr * 100 + "%";
      var n = snaps.reduce(function (a, b) { return Math.abs(b[0] - v) < Math.abs(a[0] - v) ? b : a; });
      lb.textContent = Math.abs(n[0] - v) < 40 ? n[1] : r.toFixed(2) + ":1";
      u.querySelectorAll(".uw-snaps button").forEach(function (b) { b.classList.toggle("on", Math.abs(+b.dataset.r - v) < 40); });
    }
    function fit() { if (img.naturalWidth) st.style.aspectRatio = img.naturalWidth + " / " + img.naturalHeight; }
    rg.addEventListener("input", function () { set(+rg.value); });
    u.querySelectorAll(".uw-snaps button").forEach(function (b) {
      b.style.left = (+b.dataset.r - 1333) / (3556 - 1333) * 100 + "%";
      b.onclick = function () {
        var a = +rg.value, z = +b.dataset.r, t0 = performance.now();
        (function step(t) {
          var k = Math.min(1, (t - t0) / 450); k = k < .5 ? 2 * k * k : 1 - Math.pow(-2 * k + 2, 2) / 2;
          rg.value = a + (z - a) * k; set(+rg.value); if (k < 1) requestAnimationFrame(step);
        })(t0);
      };
    });
    u.querySelectorAll(".uw-tabs button").forEach(function (b) {
      b.onclick = function () {
        img.src = b.dataset.img; cx = +b.dataset.cx; u.querySelector(".uw-where").textContent = b.dataset.where;
        u.querySelectorAll(".uw-tabs button").forEach(function (c) { c.classList.toggle("on", c === b); });
        set(+rg.value);
      };
    });
    img.addEventListener("load", fit); fit(); set(+rg.value);
  });
})();

// Before & after: the zoom out slider. The picture is the port at level 4 (256 + 64 rows, the extra ones on top); r rows
// of zoom show its lower middle part, as the port does. data-bars: a pre-rendered room, which has two black bars of
// 16 rows until the zoom is on.
(function () {
  document.querySelectorAll(".uw.zo").forEach(function (u) {
    var img = u.querySelector(".uw-img"), fr = u.querySelector(".uw-frame"), lb = u.querySelector(".uw-label"), rg = u.querySelector(".uw-range");
    var tabs = u.querySelectorAll(".uw-tabs button"), snaps = u.querySelectorAll(".uw-snaps button"), bars = tabs[0].dataset.bars === "1";
    function set() {
      var r = +rg.value, k = 256 / (256 + r), near = Math.round(r / 16);
      img.style.transform = "scale(" + 320 / (256 + r) + ")";
      fr.style.width = fr.style.height = k * 100 + "%"; fr.style.left = (1 - k) * 50 + "%";
      fr.style.opacity = Math.min(1, r / 6);
      lb.textContent = snaps[near].textContent; lb.style.opacity = near ? 1 : 0;
      u.querySelectorAll(".zo-bar").forEach(function (b) { b.style.opacity = bars ? Math.max(0, 1 - r / 10) : 0; });
      snaps.forEach(function (b, i) { b.classList.toggle("on", i === near); });
    }
    rg.addEventListener("input", set);
    snaps.forEach(function (b) {
      b.onclick = function () {
        var a = +rg.value, z = +b.dataset.r, t0 = performance.now();
        (function step(t) {
          var k = Math.max(0, Math.min(1, (t - t0) / 450)); k = k < .5 ? 2 * k * k : 1 - Math.pow(-2 * k + 2, 2) / 2;
          rg.value = a + (z - a) * k; set(); if (k < 1) requestAnimationFrame(step);
        })(t0);
      };
    });
    tabs.forEach(function (b) {
      b.onclick = function () {
        img.src = b.dataset.img; bars = b.dataset.bars === "1"; u.querySelector(".uw-where").textContent = b.dataset.where;
        tabs.forEach(function (c) { c.classList.toggle("on", c === b); });
        set();
      };
    });
    set();
  });
})();

// Achievements: the three groups as tabs; the hidden ones (the port's new achievements and the secret ones) are
// revealed only after a warning, one by one or all at once.
(function () {
  var box = document.querySelector(".achtabs:not(.shottabs .achtabs)");
  if (!box) return;
  var dlg = document.querySelector(".spoildlg"), pending = null;
  box.querySelectorAll("button").forEach(function (b) {
    b.addEventListener("click", function () {
      box.querySelectorAll("button").forEach(function (c) { c.classList.toggle("on", c === b); c.setAttribute("aria-selected", c === b); });
      document.querySelectorAll(".achpane").forEach(function (p) { p.hidden = p.dataset.pane !== b.dataset.tab; });
    });
  });
  function show(li, on) {
    var b = li.querySelector("b"), s = li.querySelector("span");
    if (on) { li._h = li._h || [b.textContent, s.textContent]; b.textContent = li.dataset.n; s.textContent = li.dataset.d; }
    else if (li._h) { b.textContent = li._h[0]; s.textContent = li._h[1]; }
    li.classList.toggle("hid", !on); li.classList.toggle("shown", on);
    li.setAttribute("tabindex", on ? "-1" : "0");
  }
  function sync(pane) {
    var left = pane.querySelectorAll(".ach.hid").length, any = pane.querySelectorAll(".ach.shown").length;
    var r = pane.querySelector("[data-reveal]"), h = pane.querySelector("[data-hide]");
    if (r) r.hidden = !left; if (h) h.hidden = !any;
  }
  function ask(fn, all) {
    if (!dlg || !dlg.showModal) { fn(); return; }
    dlg.querySelector("[data-one]").hidden = !!all; dlg.querySelector("[data-all]").hidden = !all;
    pending = fn; dlg.showModal(); dlg.querySelector("[data-no]").focus();
  }
  if (dlg) {
    dlg.querySelector("[data-yes]").addEventListener("click", function () { dlg.close(); if (pending) pending(); pending = null; });
    dlg.querySelector("[data-no]").addEventListener("click", function () { dlg.close(); pending = null; });
  }
  document.querySelectorAll(".achpane").forEach(function (pane) {
    pane.querySelectorAll(".ach[data-n]").forEach(function (li) {
      function go() { if (li.classList.contains("hid")) ask(function () { show(li, true); sync(pane); }); }
      li.addEventListener("click", go);
      li.addEventListener("keydown", function (e) { if (e.key === "Enter" || e.key === " ") { e.preventDefault(); go(); } });
    });
    var r = pane.querySelector("[data-reveal]"), h = pane.querySelector("[data-hide]");
    if (r) r.addEventListener("click", function () {
      ask(function () { pane.querySelectorAll(".ach.hid").forEach(function (li) { show(li, true); }); sync(pane); }, true);
    });
    if (h) h.addEventListener("click", function () {
      pane.querySelectorAll(".ach.shown").forEach(function (li) { show(li, false); }); sync(pane);
    });
  });
})();

/* a picture with buttons that swap it (the Steam patcher's tabs) */
(function () {
  document.querySelectorAll(".shottabs").forEach(function (fig) {
    var img = fig.querySelector("img"), bs = fig.querySelectorAll("button[data-src]");
    bs.forEach(function (b) {
      new Image().src = b.getAttribute("data-src");
      b.addEventListener("click", function () {
        bs.forEach(function (x) { x.classList.toggle("on", x === b); });
        img.src = b.getAttribute("data-src");
      });
    });
  });
})();

// The 3D models: each sheet holds pictures of a model from every side (tools/site_models.py), `turns` of them for each of
// the `steps` of its movement.  A finger or the mouse turns it; up and down still scrolls the page (touch-action in site.css).
(function () {
  document.querySelectorAll(".m3d").forEach(function (box) {
    var cv = box.querySelector(".m3d-new canvas"), cx = cv.getContext("2d"), hint = box.querySelector(".m3d-hint"), cols = +box.dataset.cols;
    var angle = 0, speed = 0, still = false, held = null, near = false, seen = false, cur = null, asked = "", last = 0, clock = 0, shown = "";
    var calm = window.matchMedia && matchMedia("(prefers-reduced-motion: reduce)").matches;
    var state = { model: "tomba", move: false, pants: "green", beside: true };
    var beside = box.querySelector(".m3d-beside"), old = box.querySelector(".m3d-old"), ocv = old.querySelector("canvas"), ox = ocv.getContext("2d"), flat = null;
    if (!cx) return;
    still = calm;
    // the first game's drawing beside the model, turning with it.  Standing, the game has him drawn from the front to the back;
    // the other half is the mirror.  Running he is only drawn from the side: the drawing itself turns, as a sheet of card.
    function draw_flat(step) {
      if (!flat || !flat.naturalWidth || old.hidden) return;
      var cell = +box.dataset.cell, px = +box.dataset.pivotX, py = +box.dataset.pivotY, turn = +box.dataset.turn;
      var yaw = ((cur.first + angle) % 360 + 360) % 360, left = yaw > 90 && yaw < 270, i, wide = 1;
      if (cur.steps > 1) {
        i = turn + step;
        wide = Math.max(0.05, Math.abs(Math.cos(yaw * Math.PI / 180)));
      } else {
        var side = left ? 180 - yaw : yaw > 180 ? yaw - 360 : yaw;       // 90 the front, 0 the side, -90 the back
        i = side >= 0 ? Math.round((90 - side) / 30) : 3 + Math.round(-side / 22.5);
      }
      var tall = cur.steps > 1 ? 54 : 48, top = py + 21 - tall, k = Math.max(1, Math.ceil(ocv.clientHeight * (window.devicePixelRatio || 1) / tall));
      var w = Math.round(tall * cv.width / cv.height) * k, h = tall * k;
      if (ocv.width !== w || ocv.height !== h) { ocv.width = w; ocv.height = h; }
      ox.setTransform(1, 0, 0, 1, 0, 0);
      ox.clearRect(0, 0, w, h);
      ox.imageSmoothingEnabled = false;
      ox.setTransform((left ? -1 : 1) * wide * k, 0, 0, k, w / 2, 0);
      ox.drawImage(flat, i % 8 * cell, Math.floor(i / 8) * cell + top, cell, tall, -px, 0, cell, tall);
    }
    // both pictures get the same shape (0.96: the widest drawing), so they are shown at the same size on any screen
    function sizes() {
      old.hidden = !state.beside || !flat;
      box.classList.toggle("beside", !old.hidden);
      box.querySelector(".m3d-new figcaption").hidden = old.hidden;
      cv.width = old.hidden ? cur.w : Math.max(cur.w, Math.round(cur.h * 0.96)); cv.height = cur.h; shown = "";
    }
    function draw() {
      if (!cur) return;
      var n = Math.round(angle / 360 * cur.turns) % cur.turns, step = calm && !state.move ? 0 : Math.floor(clock * cur.fps) % (cur.swing ? 2 * cur.steps - 2 : cur.steps);
      if (step >= cur.steps) step = 2 * cur.steps - 2 - step;
      if (n < 0) n += cur.turns;
      var i = step * cur.turns + n, key = cur.name + i;
      if (key === shown) return;
      shown = key;
      cx.clearRect(0, 0, cv.width, cv.height);
      var img = cur.imgs[Math.floor(i / cur.each)];
      i %= cur.each;
      cx.drawImage(img, i % cols * cur.w, Math.floor(i / cols) * cur.h, cur.w, cur.h, (cv.width - cur.w) / 2, 0, cur.w, cur.h);
      draw_flat(step);
      cv.setAttribute("aria-valuenow", Math.round(n * 360 / cur.turns));
    }
    function load() {
      var tab = box.querySelector('[data-model="' + state.model + '"]'), move = state.move ? tab.dataset.move : "";
      var name = tab.dataset.model + move + (tab.dataset.pants ? "-" + state.pants : "");
      var own = state.move ? {} : tab.dataset;          // the flying pig moves its wings while still
      var turns = +(own.stillTurns || box.dataset[state.move ? "moveTurns" : "stillTurns"]), steps = +(own.stillSteps || (state.move ? box.dataset.moveSteps : 1));
      var files = +(own.stillFiles || (state.move ? box.dataset.moveFiles : 1)), each = turns * steps / files, imgs = [], drawn = null, left = files + (tab.dataset.pants ? 1 : 0);
      asked = name;
      box.classList.add("wait");
      function ready() {
        if (--left || asked !== name) return;           // one more to come, or another model was picked meanwhile
        cur = { name: name, imgs: imgs, turns: turns, steps: steps, each: each, swing: own.stillSwing, fps: +(own.stillFps || tab.dataset.fps), first: +tab.dataset[state.move ? "firstMove" : "first"], w: imgs[0].naturalWidth / cols, h: imgs[0].naturalHeight / Math.ceil(each / cols) };
        flat = drawn && drawn.naturalWidth ? drawn : null;
        sizes();
        box.classList.remove("wait");
        draw();
      }
      if (tab.dataset.pants) {
        drawn = new Image();
        drawn.onload = drawn.onerror = ready;           // (without it the model still shows)
        drawn.src = box.dataset.base + "tomba-2d-" + state.pants + ".webp";
      }
      for (var k = 0; k < files; k++) {
        imgs[k] = new Image();
        imgs[k].onload = ready;
        imgs[k].onerror = function () { if (asked === name) box.classList.remove("wait"); };
        imgs[k].src = box.dataset.base + name + (files > 1 ? "-" + (k + 1) : "") + ".webp";
      }
    }
    function frame(t) {
      var dt = Math.min(0.1, (t - last) / 1000);
      last = t;
      if (!near) return;
      if (!held) {
        if (!still && !state.move) angle += 50 * dt;    // on its own until somebody touches it
        angle += speed * dt;
        speed *= Math.pow(0.03, dt);
        if (Math.abs(speed) < 4) speed = 0;
      }
      clock += dt;
      draw();
      requestAnimationFrame(frame);
    }
    function touched() { still = true; if (hint) hint.classList.add("gone"); }
    cv.addEventListener("pointerdown", function (e) {
      if (e.button) return;
      held = { id: e.pointerId, x: e.clientX, t: e.timeStamp }; speed = 0; touched();
      cv.setPointerCapture(e.pointerId);
    });
    cv.addEventListener("pointermove", function (e) {
      if (!held || e.pointerId !== held.id) return;
      var by = -(e.clientX - held.x) * 300 / cv.clientWidth, dt = Math.max(1, e.timeStamp - held.t) / 1000;
      angle += by; speed = speed * 0.5 + by / dt * 0.5;
      held.x = e.clientX; held.t = e.timeStamp;
      draw();
    });
    function let_go(e) {
      if (!held || e.pointerId !== held.id) return;
      if (e.type !== "pointerup" || e.timeStamp - held.t > 80 || calm) speed = 0;
      speed = Math.max(-500, Math.min(500, speed));
      held = null;
    }
    cv.addEventListener("pointerup", let_go);
    cv.addEventListener("pointercancel", let_go);
    cv.addEventListener("keydown", function (e) {
      var by = { ArrowLeft: 15, ArrowRight: -15 }[e.key];
      if (!by) return;
      e.preventDefault(); touched(); speed = 0; angle += by; draw();
    });
    function pick(sel, fn) {
      box.querySelectorAll(sel).forEach(function (b) {
        b.addEventListener("click", function () {
          fn(b);
          box.querySelectorAll(sel).forEach(function (c) { c.classList.toggle("on", c === b); c.setAttribute("aria-pressed", c === b); });
          box.querySelector(".m3d-pants").hidden = beside.hidden = !box.querySelector('[data-model="' + state.model + '"]').dataset.pants;
          load();
        });
      });
    }
    pick("[data-model]", function (b) { state.model = b.dataset.model; });
    pick("[data-moves]", function (b) { state.move = b.dataset.moves === "1"; });
    pick("[data-colour]", function (b) { state.pants = b.dataset.colour; });
    beside.addEventListener("click", function () {
      state.beside = !state.beside;
      beside.classList.toggle("on", state.beside); beside.setAttribute("aria-pressed", state.beside);
      if (cur) { sizes(); draw(); }
    });
    function look(on) {
      if (on && !seen) { seen = true; load(); }
      if (on && !near) { near = true; last = performance.now(); requestAnimationFrame(frame); }
      if (!on) near = false;
    }
    if (window.IntersectionObserver) new IntersectionObserver(function (es) { look(es[es.length - 1].isIntersecting); }, { rootMargin: "200px" }).observe(cv);
    else look(true);
  });
})();
