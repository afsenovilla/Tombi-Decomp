/* Unused content index: puts the generated pictures and sounds in their places, and runs the search box. */
(function () {
  'use strict';
  var man = window.UNUSED_IMG;
  /* Where a picture is: img/ in the repository's copy; the pictures the visitor gave to their own browser on the public page. */
  var address = function (name) { return 'img/' + name; };

  /* A small element maker: tag, properties, children. */
  function el(tag, props, kids) {
    var e = document.createElement(tag), k;
    for (k in props || {}) e[k] = props[k];
    (kids || []).forEach(function (c) { e.append(c); });
    return e;
  }

  /* An image from img/ with its caption. */
  function shot(src, size, alt, caption) {
    var im = el('img', { src: address(src), alt: alt, loading: 'lazy' });
    if (size) { im.width = size[0]; im.height = size[1]; }
    return el('figure', {}, caption ? [im, el('figcaption', { textContent: caption })] : [im]);
  }

  function pictures() {
    document.querySelectorAll('.pic').forEach(function (d) {
      var m = man[d.dataset.pic], box = d.querySelector('.shots');
      if (!m) return;
      var title = d.closest('article').querySelector('h3').textContent;
      if (m.sheet) box.append(shot(m.sheet, m.size, title + ', all frames'));
      m.anims.forEach(function (a) { box.append(shot(a.src, a.size, title + ', ' + a.note, a.note)); });
      d.classList.add('has');
      m.pals.forEach(function (p) {
        var cell = d.querySelector('tr[data-clut="' + p.clut + '"] .sw');
        if (!cell) return;
        p.colours.forEach(function (c) {
          var i = el('i', { title: c || 'transparent', className: c ? '' : 't' });
          if (c) i.style.background = c;
          cell.append(i);
        });
      });
    });
    document.querySelectorAll('[data-icon]').forEach(function (d) {
      var k = d.dataset.icon.split('/'), m = man[k[0]], src = m && m.icons && m.icons[k[1]];
      if (src) { d.append(el('img', { src: address(src), alt: 'Icon', loading: 'lazy' })); d.removeAttribute('title'); }
    });
    document.querySelectorAll('[data-snd]').forEach(function (d) {
      var src = (man.sounds || {})[d.dataset.snd];
      if (src) { d.append(el('audio', { controls: true, preload: 'none', src: address(src) })); d.classList.add('has'); }
    });
  }

  function search() {
    var q = document.getElementById('q'), box = document.getElementById('results'), idx = window.UNUSED_INDEX || [];
    function close() { box.hidden = true; }
    function run() {
      var words = q.value.toLowerCase().split(/\s+/).filter(Boolean), hits = [];
      if (!words.length) return close();
      idx.forEach(function (x) {
        var t = x[0].toLowerCase(), all = t + ' ' + x[3].toLowerCase(), s = 0;
        if (!words.every(function (w) { return all.indexOf(w) >= 0; })) return;
        words.forEach(function (w) { s += t.indexOf(w) === 0 ? 3 : t.indexOf(w) > 0 ? 2 : 0; });
        hits.push([s, x]);
      });
      hits.sort(function (a, b) { return b[0] - a[0]; });
      box.replaceChildren();
      hits.slice(0, 40).forEach(function (h) {
        var x = h[1], a = el('a', { href: x[2] }, [x[0], el('small', { textContent: x[1] + ': ' + (x[3].length > 110 ? x[3].slice(0, 110).replace(/\s\S*$/, '') + ' …' : x[3]) })]);
        a.addEventListener('click', close);
        box.append(a);
      });
      box.append(el('p', { textContent: hits.length ? hits.length + (hits.length === 1 ? ' result' : ' results') + (hits.length > 40 ? ', first 40 shown' : '') : 'Nothing found.' }));
      box.hidden = false;
    }
    q.addEventListener('input', run);
    q.addEventListener('focus', run);
    document.addEventListener('keydown', function (e) { if (e.key === 'Escape') { close(); q.blur(); } });
    document.addEventListener('click', function (e) { if (!box.contains(e.target) && e.target !== q) close(); });
  }

  /* The visitor's own pictures (public page only) live in the browser's database and are never sent anywhere. */
  function store(mode, work, done) {
    var open = indexedDB.open('unused-content', 1);
    open.onupgradeneeded = function () { open.result.createObjectStore('files'); };
    open.onerror = function () { done(null); };
    open.onsuccess = function () {
      var db = open.result, t = db.transaction('files', mode), out = work(t.objectStore('files'));
      t.oncomplete = function () { db.close(); done(out); };
      t.onerror = t.onabort = function () { db.close(); done(null); };
    };
  }

  /* Reads every stored picture and gives each one an address of its own. */
  function load(done) {
    var files = {};
    store('readonly', function (o) {
      o.openCursor().onsuccess = function (e) {
        var c = e.target.result;
        if (c) { files[c.key] = c.value; c.continue(); }
      };
      return files;
    }, function (f) {
      if (!f || !f['manifest.json']) return done();
      f['manifest.json'].text().then(function (t) {
        var urls = {};
        man = JSON.parse(t);
        address = function (name) { return urls[name] || (urls[name] = f[name] ? URL.createObjectURL(f[name]) : ''); };
        done();
      }).catch(function () { man = null; done(); });
    });
  }

  /* The folder chooser of the overview. */
  function chooser() {
    var pick = document.getElementById('folder'), forget = document.getElementById('forget'), say = document.getElementById('state');
    if (!pick) return;
    forget.hidden = !man;
    pick.addEventListener('change', function () {
      var ours = [].filter.call(pick.files, function (f) { return /^(manifest\.json|.*\.(png|gif|wav))$/.test(f.name); });
      if (!ours.some(function (f) { return f.name === 'manifest.json'; })) { say.textContent = 'That folder has no manifest.json. Choose docs/unused/img.'; return; }
      say.textContent = 'Reading ' + ours.length + ' files.';
      store('readwrite', function (o) { o.clear(); ours.forEach(function (f) { o.put(new Blob([f], { type: f.type }), f.name); }); return true; },
        function (ok) { if (ok) location.reload(); else say.textContent = 'This browser did not let the page keep the files.'; });
    });
    forget.addEventListener('click', function () { store('readwrite', function (o) { o.clear(); return true; }, function () { location.reload(); }); });
  }

  function start() {
    if (man) pictures();
    var st = document.getElementById('state');
    if (st) st.textContent = man ? 'Pictures found: ' + Object.keys(man).filter(function (k) { return k !== 'sounds'; }).length + ' sheets, ' + Object.keys(man.sounds || {}).length + ' samples.'
      : st.dataset.none;
    chooser();
    /* the pictures move the page: go again to the entry of the address */
    if (location.hash) {
      var t = document.getElementById(decodeURIComponent(location.hash.slice(1)));
      if (t) t.scrollIntoView();
      if (document.readyState !== 'complete') window.addEventListener('load', function () { if (t) t.scrollIntoView(); });
    }
  }

  search();
  if (document.body.dataset.site && window.indexedDB) load(start); else start();
}());
