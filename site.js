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
