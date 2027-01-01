// VentoSync HRV – https://github.com/thomasengeroff-dotcom/VentoSync
// Copyright (c) 2027 Thomas Engeroff
// SPDX-License-Identifier: GPL-3.0-or-later
//
// File:        website/app.js
// Description: Start page: steps, ticks, room planner, board, control panel, videos, search, air flow.
//              Facts shown here (modes, LED patterns, IDs) repeat the guides in documentation/de/.
// Created:     2027-01-01
// Modified:    2027-01-01
'use strict';
const $ = (s, el = document) => el.querySelector(s);
const $$ = (s, el = document) => [...el.querySelectorAll(s)];
const el = (tag, props = {}, ...kids) => { const e = Object.assign(document.createElement(tag), props); e.append(...kids); return e; };
const still = matchMedia('(prefers-reduced-motion: reduce)');

// Progress stays in this browser; without storage (private mode) the page works the same, it only forgets
const KEY = 'ventosync-start';
let saved = {};
try { saved = JSON.parse(localStorage.getItem(KEY)) || {}; } catch { /* empty */ }
saved = {ticks: {}, done: [], last: '', rooms: null, ...saved};
const save = () => { try { localStorage.setItem(KEY, JSON.stringify(saved)); } catch { /* empty */ } };

/* ---------- Steps ---------- */
const STEPS = $$('.step'), IDS = STEPS.map(s => s.id);
const NAMES = Object.fromEntries($$('.rail a').map(a => [a.hash.slice(1), $('span', a).textContent]));
let current = '';

function showStep(id) {
  current = id;
  const n = IDS.indexOf(id);
  STEPS.forEach(s => s.classList.toggle('on', s.id === id));
  $$('.rail a').forEach((a, i) => {
    a.toggleAttribute('aria-current', i === n);
    if (i === n) a.setAttribute('aria-current', 'step');
    const done = saved.done.includes(IDS[i]) && i !== n;
    a.classList.toggle('done', done);
    a.setAttribute('aria-label', `Schritt ${i + 1}: ${NAMES[IDS[i]]}${done ? ', erledigt' : ''}`);
  });
  $('#zurueck').style.visibility = n ? '' : 'hidden';
  if (n) { $('#zurueck').href = '#' + IDS[n - 1]; $('#zurueck').textContent = 'Zurück zu ' + NAMES[IDS[n - 1]]; }
  const next = IDS[n + 1];
  $('#naechster').href = '#' + (next || 'dokumente');
  $('#naechster').textContent = next ? 'Weiter zu ' + NAMES[next] : 'Fertig, zu allen Dokumenten';
}

function route(first) {
  const target = document.getElementById(decodeURIComponent(location.hash.slice(1)));
  const step = target?.closest('.step');
  if (!step) { if (first) showStep(IDS.includes(saved.last) ? saved.last : IDS[0]); return; }
  showStep(step.id);
  saved.last = step.id;
  save();
  // wait for the new layout, the browser scrolled while the step was still hidden
  requestAnimationFrame(() => {
    (target === step ? $('#anleitung') : target).scrollIntoView({behavior: 'instant'});
    if (!first) $('h2', step).focus({preventScroll: true});
  });
}
$('#naechster').addEventListener('click', () => {
  if (!saved.done.includes(current)) saved.done.push(current);
  save();
});
// a click on the link of the step that is already in the address fires no hashchange
document.addEventListener('click', e => {
  const a = e.target.closest('a[href^="#"]');
  if (a && a.hash === location.hash) { e.preventDefault(); route(false); if (!$(a.hash).closest('.step')) $(a.hash).scrollIntoView(); }
});
addEventListener('hashchange', () => route(false));
$('#reset').addEventListener('click', () => {
  try { localStorage.removeItem(KEY); } catch { /* empty */ }
  location.hash = '';
  location.reload();
});
if (saved.last) {
  $('#weiter').href = '#' + saved.last;
  $('#weiter').textContent = `Weitermachen bei Schritt ${IDS.indexOf(saved.last) + 1}, ${NAMES[saved.last]}`;
}

/* ---------- Lists to tick off ---------- */
$$('.tasks').forEach(list => [...list.children].forEach((li, i) => {
  const key = list.dataset.tasks + i, text = el('div', {id: 't-' + key});
  text.append(...li.childNodes);
  const box = el('input', {type: 'checkbox', checked: !!saved.ticks[key]});
  box.setAttribute('aria-labelledby', text.id);
  box.addEventListener('change', () => { saved.ticks[key] = box.checked; save(); });
  li.append(box, text);
  li.addEventListener('click', e => { if (!e.target.closest('a, input')) box.click(); });
}));

/* ---------- One answer per button (fit, blink codes) ---------- */
$$('.fit').forEach(group => group.addEventListener('click', e => {
  const b = e.target.closest('button');
  if (!b) return;
  const value = b.dataset.fit || b.dataset.blink;
  $$('button', group).forEach(x => x.setAttribute('aria-pressed', x === b));
  $$('.answer', group.nextElementSibling).forEach(a => a.classList.toggle('on', a.dataset.answer === value));
}));

/* ---------- Room planner ---------- */
const TYPES = [
  ['wohnen', 'Wohnraum', 'SCD43'],
  ['nass', 'Küche, Bad', 'SGP41 + SHT45'],
  ['ohne', 'Flur, Sonstiges', 'keine'],
];
const FLOORS = [[1, 'Erdgeschoss'], [2, 'Obergeschoss'], [3, 'Dachgeschoss'], [4, 'Keller'], [5, 'Weiteres']];
const MAX_ROOMS = 10, MAX_UNITS = 10;  // room IDs 1–10 per floor, 10 units per room
const cell = (label, c) => { const td = el('td', {textContent: c}); td.dataset.label = label; return td; };  // label: header on phones
const clean = r => ({
  name: String(r.name ?? '').slice(0, 30),
  type: TYPES.some(t => t[0] === r.type) ? r.type : 'wohnen',
  floor: FLOORS.some(f => f[0] === +r.floor) ? +r.floor : 1,
  units: Math.min(MAX_UNITS, Math.max(1, Math.round(+r.units) || 2)),
});
const ROOMS = (Array.isArray(saved.rooms) && saved.rooms.length ? saved.rooms : [{name: 'Wohnzimmer'}]).map(clean);

function select(options, value, onchange) {
  const s = el('select', {}, ...options.map(([v, t]) => el('option', {value: v, textContent: t})));
  s.value = value;
  s.addEventListener('change', () => onchange(s.value));
  return s;
}
function drawPlanner(focus) {
  const box = $('#planer');
  const full = f => ROOMS.filter(r => r.floor === f).length >= MAX_ROOMS;
  box.replaceChildren(...ROOMS.map((r, i) => {
    const name = el('input', {value: r.name, maxLength: 30, placeholder: 'Raum ' + (i + 1)});
    name.addEventListener('input', () => { r.name = name.value; drawPlan(); });
    const step = (d, sign, label) => {
      const b = el('button', {type: 'button', textContent: sign, disabled: r.units + d < 1 || r.units + d > MAX_UNITS});
      b.setAttribute('aria-label', label);
      b.dataset.focus = i + sign;
      b.addEventListener('click', () => { r.units += d; drawPlanner(i + sign); });
      return b;
    };
    const del = el('button', {type: 'button', className: 'del', disabled: ROOMS.length < 2});
    del.innerHTML = '<svg viewBox="0 0 24 24" aria-hidden="true"><path d="M5 5l14 14M19 5L5 19"/></svg>';
    del.setAttribute('aria-label', `${r.name || 'Raum ' + (i + 1)} entfernen`);
    del.addEventListener('click', () => { ROOMS.splice(i, 1); drawPlanner('add'); });
    const row = el('div', {className: 'room'},
      el('label', {className: 'name'}, 'Name', name),
      el('label', {}, 'Art des Raums', select(TYPES, r.type, v => { r.type = v; drawPlan(); })),
      el('label', {}, 'Stockwerk', select(FLOORS.filter(f => f[0] === r.floor || !full(f[0])), r.floor, v => { r.floor = +v; drawPlanner(); })),
      el('div', {className: 'f'}, 'Lüftungsgeräte', el('div', {className: 'count'}, step(-1, '−', 'Ein Gerät weniger'), el('output', {textContent: r.units}), step(1, '+', 'Ein Gerät mehr'))),
      del);
    row.setAttribute('role', 'group');
    row.setAttribute('aria-label', r.name || 'Raum ' + (i + 1));
    return row;
  }));
  const free = FLOORS.find(f => !full(f[0]));
  const add = el('button', {type: 'button', className: 'btn quiet', textContent: 'Raum hinzufügen', disabled: !free});
  add.dataset.focus = 'add';
  add.addEventListener('click', () => {
    const last = ROOMS.at(-1).floor;
    ROOMS.push(clean({floor: full(last) ? free[0] : last}));
    drawPlanner();
    $$('.room .name input').at(-1).focus();
  });
  box.append(el('p', {className: 'more'}, add));
  if (focus) { const f = $(`[data-focus="${focus}"]`, box); (f?.disabled ? $('.count button:not(:disabled)', f.parentElement) : f)?.focus(); }
  drawPlan();
}
function plan() {
  const count = {};
  return ROOMS.flatMap((r, i) => {
    const room = count[r.floor] = (count[r.floor] || 0) + 1, name = r.name.trim() || 'Raum ' + (i + 1);
    return Array.from({length: r.units}, (_, u) => ({
      unit: r.units > 1 ? `${name} ${u + 1}` : name, floor: r.floor, room, id: u + 1,
      phase: u % 2 ? 'B' : 'A', sensor: u ? 'keine' : TYPES.find(t => t[0] === r.type)[2],
    }));
  });
}
function drawPlan() {
  saved.rooms = ROOMS;
  save();
  const units = plan(), sum = s => units.filter(u => u.sensor === s).length;
  const boards = [[sum('SCD43'), 'SCD43'], [sum('SGP41 + SHT45'), 'SGP41 + SHT45']].filter(b => b[0]).map(b => `${b[0]} × Sensorplatine ${b[1]}`);
  $$('[data-plan]').forEach(box => {
    const head = ['Gerät', 'Stockwerk-ID', 'Raum-ID', 'Geräte-ID', 'Phase', 'Sensorplatine'];
    const rows = units.map(u => [u.unit, u.floor, u.room, u.id === 1 ? '1 (Master)' : u.id, u.phase, u.sensor]);
    const table = el('table', {}, el('thead', {}, el('tr', {}, ...head.map(h => el('th', {scope: 'col', textContent: h})))),
      el('tbody', {}, ...rows.map(r => el('tr', {}, ...r.map((c, i) => i ? cell(head[i], c) : el('th', {scope: 'row', textContent: c}))))));
    box.replaceChildren(el('div', {className: 'scroll', tabIndex: 0}, table));
    if (box.dataset.plan === 'kurz') {
      box.append(el('p', {className: 'sum'}, 'Stimmt etwas nicht? ', el('a', {href: '#planen', textContent: 'Raumplan ändern'})));
      return;
    }
    const print = el('button', {type: 'button', className: 'link plain-link print', textContent: 'Plan drucken'});
    print.addEventListener('click', () => {
      document.documentElement.classList.add('nur-plan');
      window.print();
      document.documentElement.classList.remove('nur-plan');
    });
    const text = el('p', {className: 'sum'}, 'Du brauchst ', el('b', {textContent: [`${units.length} × VentoSync-Platine`, ...boards].join(', ')}), '.');
    if (ROOMS.some(r => r.units % 2)) text.append(' In Räumen mit ungerader Gerätezahl strömt nicht genau gleich viel Luft hinein wie hinaus. Bei einem einzelnen Gerät ist die Phase beliebig.');
    box.append(text, print);
  });
}
drawPlanner();

/* ---------- Board ---------- */
{
  const ports = $$('.ports li');
  const dots = ports.map((li, i) => {
    const d = el('button', {type: 'button', className: 'dot', textContent: i + 1});
    d.style.left = li.dataset.x + '%';
    d.style.top = li.dataset.y + '%';
    d.setAttribute('aria-label', $('b', li).textContent);
    d.addEventListener('click', () => pick(i));
    return d;
  });
  function pick(i, scroll) {
    ports.forEach((li, n) => li.classList.toggle('on', n === i));
    dots.forEach((d, n) => d.setAttribute('aria-pressed', n === i));
    const box = $('.board-scroll');
    if (scroll) box.scrollTo({left: dots[i].offsetLeft - box.clientWidth / 2, behavior: still.matches ? 'auto' : 'smooth'});
  }
  ports.forEach((li, i) => {
    $('b', li).prepend(`${i + 1}. `);
    const nav = el('p', {className: 'nav'});
    const go = (to, text) => { const b = el('button', {type: 'button', className: 'btn quiet', textContent: text}); b.addEventListener('click', () => { pick(to, true); $('.nav button:last-child', ports[to]).focus({preventScroll: true}); }); return b; };
    nav.append(go((i + 1) % ports.length, i + 1 < ports.length ? 'Nächster Anschluss' : 'Noch einmal von vorn'));
    li.append(nav);
  });
  $('.board-pic').append(...dots);
  pick(0);
}

/* ---------- Control panel ---------- */
{
  const MODES = {
    auto: ['Smart-Automatik', 'Lüftet mit Wärmerückgewinnung und wählt die Stufe selbst, nach CO2 oder VOC und Feuchte. Die linke Modus-LED pulsiert langsam.'],
    wrg: ['Wärmerückgewinnung', 'Die Luftrichtung wechselt alle 50 bis 70 Sekunden. Die Stufe bleibt, bis du sie änderst.'],
    durch: ['Durchlüften', 'Ein Gerät bläst nur hinein, das andere nur hinaus. Nach 30 Minuten geht es mit der vorherigen Betriebsart weiter.'],
    stoss: ['Stoßlüftung', '15 Minuten kräftig lüften, dann 105 Minuten Pause. Jeder zweite Durchgang läuft in die Gegenrichtung.'],
    aus: ['Aus', 'Die Lüfter im ganzen Raum stehen. Sensoren und Funk laufen weiter. Die Stufen-Taste reagiert jetzt nicht.'],
  };
  const ORDER = Object.keys(MODES);
  let mode = 'auto', last = 'auto', level = 2, override = false;
  const led = (n, on, cls = '') => { const i = $(`[data-led=${n}]`); i.style.setProperty('--on', on); i.className = cls; };
  function draw() {
    led('power', 1);
    led('master', .25);
    led('wrg', mode === 'auto' || mode === 'wrg' || mode === 'durch' ? 1 : 0, mode === 'auto' ? (override ? 'fast' : 'slow') : '');
    led('ven', mode === 'durch' || mode === 'stoss' ? 1 : 0);
    // each LED stands for two levels: dim = odd, bright = even
    for (let i = 1; i <= 5; i++) led('l' + i, mode === 'aus' ? 0 : level >= 2 * i ? 1 : level === 2 * i - 1 ? .3 : 0);
    $('#sim-titel').textContent = mode === 'aus' ? 'Aus' : `${MODES[mode][0]}, Stufe ${level}`;
    $('#sim-text').textContent = mode === 'auto' && override
      ? `Stufe ${level} gilt jetzt 60 Minuten für den ganzen Raum, danach regelt die Automatik weiter. Die linke Modus-LED pulsiert schnell.` : MODES[mode][1];
  }
  const set = m => { if (m !== 'aus') last = m; mode = m; if (override) { override = false; level = 2; } draw(); };
  $('#sim').addEventListener('click', e => {
    const key = e.target.closest('[data-key]')?.dataset.key;
    if (key === 'mode') set(ORDER[(ORDER.indexOf(mode) + 1) % ORDER.length]);
    if (key === 'power') set(mode === 'aus' ? last : 'aus');
    if (key === 'level' && mode !== 'aus') { level = level % 10 + 1; override = mode === 'auto'; draw(); }
  });
  draw();
}

/* ---------- Videos ---------- */
// Paths starting with ../ are rewritten by web_installer/build.py, keep them as whole strings
const VIDEOS = {
  kurz: {src: '../documentation/video/VentoSync-Erklaervideo.mp4', poster: '../documentation/video/VentoSync-Erklaervideo.jpg', vtt: 'video/kurz.vtt', marks: [
    [0, 'Warum eine neue Steuerung?'], [15, 'Was ist VentoSync?'], [29, 'So bleibt die Wärme im Haus'], [49, 'Smart-Automatik'],
    [70, 'Mehrere Geräte im Raum'], [86, 'Bedienung'], [100, 'So kommt es in dein Gerät']]},
  alle: {src: '../documentation/video/VentoSync-Erklaervideo-Erweitert.mp4', poster: '../documentation/video/VentoSync-Erklaervideo-Erweitert.jpg', vtt: 'video/alle.vtt', marks: [
    [0, 'Worum es geht'], [18, 'Die Platine'], [41, 'Zwei Sensorplatinen'], [84, 'Fünf Betriebsarten'], [109, 'CO2-Intensivlüftung'], [133, 'NOx-Stoßlüftung'],
    [152, 'Mit Home Assistant'], [169, 'Frostschutz'], [188, 'Nachtbetrieb'], [204, 'Selbst eingreifen'], [224, 'Komfort-Assistent'],
    [246, 'Einstellungen übertragen'], [261, 'Live-Ansicht und Hinweise'], [279, 'Warum lüftet es gerade?'], [297, 'Überblick']]},
};
function load(video, key) {
  const v = VIDEOS[key];
  video.replaceChildren(el('track', {kind: 'captions', srclang: 'de', label: 'Deutsch', src: v.vtt}));
  video.poster = v.poster;
  video.src = v.src;
}
function playAt(video, t) {
  const go = () => { video.currentTime = t; video.play().catch(() => {}); };
  if (video.readyState) go(); else { video.addEventListener('loadedmetadata', go, {once: true}); video.preload = 'metadata'; video.load(); }
}
function marks(key) {
  $('#kapitel').replaceChildren(...VIDEOS[key].marks.map(([t, text]) => {
    const b = el('button', {type: 'button'}, el('span', {textContent: `${Math.floor(t / 60)}:${String(t % 60).padStart(2, '0')}`}), text);
    b.addEventListener('click', () => playAt($('#video'), t));
    return el('li', {}, b);
  }));
}
marks('kurz');
$('.video-tabs').addEventListener('click', e => {
  const b = e.target.closest('button');
  if (!b || b.getAttribute('aria-pressed') === 'true') return;
  $$('.video-tabs button').forEach(x => x.setAttribute('aria-pressed', x === b));
  load($('#video'), b.dataset.pick);
  marks(b.dataset.pick);
});
document.addEventListener('click', e => {
  const b = e.target.closest('[data-video]');
  if (!b) return;
  const video = $('#kino video');
  $('#video').pause();
  load(video, b.dataset.video);
  $('#kino').showModal();
  playAt(video, +b.dataset.t || 0);
});
$('#kino').addEventListener('close', () => { const v = $('#kino video'); v.pause(); v.removeAttribute('src'); v.load(); });
$('#kino').addEventListener('click', e => { if (e.target === $('#kino')) $('#kino').close(); });

/* ---------- Find a document ---------- */
const fold = s => s.toLowerCase().replaceAll('ä', 'ae').replaceAll('ö', 'oe').replaceAll('ü', 'ue').replaceAll('ß', 'ss');
$('#suche').addEventListener('input', e => {
  const words = fold(e.target.value).split(/\s+/).filter(Boolean);
  let hits = 0;
  $$('.shelves section').forEach(s => {
    const shown = $$('li', s).filter(li => {
      const hit = words.every(w => fold($('h3', s).textContent + ' ' + $('b', li).textContent + ' ' + $('span', li).textContent).includes(w));
      li.hidden = !hit;
      return hit;
    }).length;
    s.hidden = !shown;
    hits += shown;
  });
  $('#nichts').hidden = hits > 0;
});

/* ---------- Air flow: two units breathing in opposite directions ---------- */
{
  const canvas = $('#luft'), ctx = canvas.getContext('2d');
  const CYCLE = 9, COLD = [45, 134, 184], WARM = [240, 98, 52];
  let w, h, wall, thick, units, air = [], raf = 0, before = 0, time = 2, paused = still.matches, visible = true;
  const mix = (a, b, t) => `rgb(${a.map((v, i) => Math.round(v + (b[i] - v) * t)).join(' ')}`;
  const smooth = t => { t = Math.min(1, Math.max(0, t)); return t * t * (3 - 2 * t); };
  // +1 = into the room, soft change of direction through standstill
  const speed = (t, unit) => { const p = (t / CYCLE + unit / 2) % 1, s = Math.sin(p * 2 * Math.PI); return Math.sign(s) * Math.min(1, Math.abs(s) * 2.2); };

  function size() {
    const r = canvas.getBoundingClientRect(), d = Math.min(2, devicePixelRatio || 1);
    w = r.width; h = r.height;
    canvas.width = w * d; canvas.height = h * d;
    ctx.setTransform(d, 0, 0, d, 0, 0);
    const wide = w > 700;
    wall = wide ? w * .62 : w * .32;
    thick = wide ? Math.min(230, w * .17) : w * .4;
    const tube = Math.min(wide ? 42 : 26, h * .085);
    units = [.3, .68].map(y => ({y: h * y, r: tube, turn: 0}));
    const n = Math.round(Math.min(260, w * h / 2600));
    air = Array.from({length: n}, (_, i) => ({unit: i % 2, x: Math.random() * w, lane: Math.random() * 2 - 1, bend: Math.random() * 6.3, v: .7 + Math.random() * .6}));
  }
  const inWall = x => x > wall - 12 && x < wall + thick + 12;
  function lane(p, x) {
    const u = units[p.unit], d = x < wall ? wall - x : Math.max(0, x - wall - thick), open = smooth(d / (w * .3));
    return u.y + p.lane * (u.r * .78 + open * h * .24) + Math.sin(x / 90 + p.bend) * 9 * open;
  }
  function tube(u, flow) {
    const {y, r} = u, core = wall + thick * .12, len = thick * .46, fan = wall + thick * .78;
    ctx.fillStyle = '#f7fbfb';
    ctx.fillRect(wall - 10, y - r, thick + 20, r * 2);
    // ceramic core: outside end cold, room end warm; it stores heat while blowing out
    const g = ctx.createLinearGradient(core, 0, core + len, 0);
    g.addColorStop(0, '#6db9e0'); g.addColorStop(1, '#ff8a5f');
    ctx.fillStyle = g;
    const n = 6, gap = r * 2 / n;
    for (let i = 0; i < n; i++) ctx.fillRect(core, y - r + i * gap + gap * .2, len, gap * .6);
    ctx.fillStyle = '#0b2e33';
    ctx.fillRect(wall - 10, y - r - 5, thick + 20, 5);
    ctx.fillRect(wall - 10, y + r, thick + 20, 5);
    ctx.save();
    ctx.translate(fan, y);
    ctx.rotate(u.turn);
    for (let i = 0; i < 7; i++) { ctx.rotate(Math.PI * 2 / 7); ctx.beginPath(); ctx.ellipse(0, -r * .5, r * .17, r * .42, .45, 0, 7); ctx.fill(); }
    ctx.beginPath(); ctx.arc(0, 0, r * .24, 0, 7); ctx.fill();
    ctx.restore();
    // covers
    ctx.fillStyle = '#fff'; ctx.strokeStyle = '#0b2e33'; ctx.lineWidth = 2;
    for (const [x, over] of [[wall - 18, 8], [wall + thick + 6, 20]]) { ctx.beginPath(); ctx.roundRect(x, y - r - over, 12, (r + over) * 2, 5); ctx.fill(); ctx.stroke(); }
    ctx.fillStyle = '#fff';
    ctx.font = `600 ${w > 700 ? 15 : 13}px Text, sans-serif`;
    ctx.textAlign = 'center';
    ctx.fillText(Math.abs(flow) < .25 ? 'Richtungswechsel' : flow > 0 ? 'Frische Luft herein' : 'Verbrauchte Luft hinaus', wall + thick / 2, y + r + 28, thick - 8);
  }
  function draw(dt) {
    ctx.clearRect(0, 0, w, h);
    const flow = units.map((_, i) => speed(time, i));
    ctx.fillStyle = '#d8ecf5'; ctx.fillRect(0, 0, wall, h);
    ctx.fillStyle = '#ffe9dd'; ctx.fillRect(wall + thick, 0, w, h);
    ctx.lineCap = 'round';
    for (const p of air) {
      const f = flow[p.unit], dx = f * p.v * (inWall(p.x) ? 260 : 150) * dt;
      p.x += dx;
      if (p.x < -40) p.x = w + 20; else if (p.x > w + 40) p.x = -20;
      if (inWall(p.x)) continue;
      const len = f * p.v * 26, t = smooth((p.x - wall) / thick), far = Math.abs(p.x < wall ? wall - p.x : p.x - wall - thick) / (w * .5);
      const text = w > 700 && p.x < w * .5 ? .45 : 1;  // calmer behind the headline
      ctx.strokeStyle = `${mix(COLD, WARM, t)} / ${Math.max(.05, (.75 - far * .6) * (.25 + .75 * Math.abs(f)) * text)})`;
      ctx.lineWidth = 2.4;
      ctx.beginPath(); ctx.moveTo(p.x - len, lane(p, p.x - len)); ctx.lineTo(p.x, lane(p, p.x)); ctx.stroke();
    }
    ctx.fillStyle = '#35575c'; ctx.fillRect(wall, 0, thick, h);
    units.forEach((u, i) => { u.turn += flow[i] * dt * 9; tube(u, flow[i]); });
    ctx.fillStyle = '#0b2e33'; ctx.font = `680 ${w > 700 ? 20 : 15}px Titel, sans-serif`;
    ctx.textAlign = 'right'; ctx.fillText('Draußen 3 °C', wall - (w > 700 ? 34 : 10), 34);
    ctx.textAlign = 'left'; ctx.fillText('Raum 21 °C', wall + thick + (w > 700 ? 34 : 10), 34);
  }
  function frame(now) {
    const dt = Math.min(.05, (now - before) / 1000);
    before = now; time += dt;
    draw(dt);
    raf = requestAnimationFrame(frame);
  }
  function run() {
    cancelAnimationFrame(raf);
    $('#pause').textContent = paused ? 'Animation starten' : 'Animation anhalten';
    $('#pause').setAttribute('aria-pressed', paused);
    if (paused || !visible) draw(0); else { before = performance.now(); raf = requestAnimationFrame(frame); }
  }
  $('#pause').addEventListener('click', () => { paused = !paused; run(); });
  new ResizeObserver(() => { size(); run(); }).observe(canvas);
  new IntersectionObserver(e => { visible = e[0].isIntersecting; if (w) run(); }).observe(canvas);
  document.fonts?.ready.then(() => { if (w) draw(0); });
}

route(true);
