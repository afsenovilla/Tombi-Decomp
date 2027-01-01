/* Unused content index: puts the generated pictures and sounds in their places, and runs the search box. */
(function () {
  'use strict';
  var man = window.UNUSED_IMG;

  /* A small element maker: tag, properties, children. */
  function el(tag, props, kids) {
    var e = document.createElement(tag), k;
    for (k in props || {}) e[k] = props[k];
    (kids || []).forEach(function (c) { e.append(c); });
    return e;
  }

  /* An image from img/ with its caption. */
  function shot(src, size, alt, caption) {
    var im = el('img', { src: 'img/' + src, alt: alt, loading: 'lazy' });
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
      if (src) { d.prepend(el('img', { src: 'img/' + src, alt: 'Icon', loading: 'lazy' })); d.removeAttribute('title'); }
    });
    document.querySelectorAll('[data-snd]').forEach(function (d) {
      var src = (man.sounds || {})[d.dataset.snd];
      if (src) { d.append(el('audio', { controls: true, preload: 'none', src: 'img/' + src })); d.classList.add('has'); }
    });
  }

  /* Movies, and the small pictures of the cards. */
  function media() {
    document.querySelectorAll('[data-vid]').forEach(function (d) {
      var v = (man.videos || {})[d.dataset.vid];
      if (v) { d.append(el('video', { controls: true, preload: 'none', playsInline: true, width: 480, poster: 'img/' + v.poster, src: 'img/' + v.src })); d.classList.add('has'); }
    });
    document.querySelectorAll('[data-thumb]').forEach(function (d) {
      var k = d.dataset.thumb;
      if (!k.indexOf('icons:')) {
        k.slice(6).split(' ').forEach(function (i) { var q = i.split('/'); if (man[q[0]]) d.append(el('img', { src: 'img/' + man[q[0]].icons[q[1]], alt: '', loading: 'lazy' })); });
        return;
      }
      var m = k.indexOf('video:') ? man[k] : (man.videos || {})[k.slice(6)];
      var src = m && (m.poster || (m.anims[0] ? m.anims[0].src : m.sheet));
      if (src) d.append(el('img', { src: 'img/' + src, alt: '', loading: 'lazy', className: m.poster || m.photo ? 'photo' : '' }));
    });
  }

  /* The list of sections on a small screen. */
  function menu() {
    var b = document.getElementById('menu');
    b.hidden = false;
    document.body.classList.add('js');
    b.addEventListener('click', function () { b.setAttribute('aria-expanded', String(document.body.classList.toggle('menu'))); scrollTo(0, 0); });
  }

  /* An address of an entry that now lives on another page. */
  function moved(id) {
    (window.UNUSED_INDEX || []).some(function (x) {
      if (x[2].split('#')[1] !== id) return false;
      location.replace(x[2]);
      return true;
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

  /* The buttons that keep only the entries of one disc. */
  function filter() {
    var bar = document.querySelector('.filter');
    if (!bar) return;
    bar.hidden = false;
    function show(disc) {
      bar.querySelectorAll('button').forEach(function (b) { b.setAttribute('aria-pressed', String(b.dataset.disc === disc)); });
      document.querySelectorAll('article').forEach(function (a) { a.hidden = !!disc && a.dataset.disc !== disc; });
      document.querySelectorAll('main > section').forEach(function (s) { s.hidden = !s.querySelector('article:not([hidden])'); });
    }
    bar.addEventListener('click', function (e) { var b = e.target.closest('button'); if (b) show(b.dataset.disc); });
    window.addEventListener('hashchange', function () {     /* a link to a hidden entry or group shows everything again */
      var t = document.getElementById(decodeURIComponent(location.hash.slice(1)));
      if (t && t.closest('[hidden]')) { show(''); t.scrollIntoView(); }
    });
  }

  function start() {
    if (man) { pictures(); media(); }
    var st = document.getElementById('state');
    if (st) st.textContent = man ? 'Pictures found: ' + Object.keys(man).filter(function (k) { return k !== 'sounds' && k !== 'videos'; }).length + ' sheets, ' + Object.keys(man.sounds || {}).length + ' samples.'
      : st.dataset.none;
    /* the pictures move the page: go again to the entry of the address */
    if (location.hash) {
      var t = document.getElementById(decodeURIComponent(location.hash.slice(1)));
      if (t) t.scrollIntoView();
      else moved(decodeURIComponent(location.hash.slice(1)));
      if (document.readyState !== 'complete') window.addEventListener('load', function () { if (t) t.scrollIntoView(); });
    }
  }

  menu();
  search();
  filter();
  start();
}());
