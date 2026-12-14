// =========================================================================
// Board Game Suite - browser side.
// The C# server owns every rule; this file only draws and sends clicks.
// =========================================================================

const $ = (id) => document.getElementById(id);

const app = {
  games: [],
  mode: 'friend',
  name: '',
  code: null,
  me: null,          // 'X' or 'O'
  room: null,        // last snapshot from the server
  prevMatrix: [],
  letter: null,
  selected: null,    // [row, col] for token games
  scores: { X: 0, O: 0 },
  finished: false,
  watching: false,   // a third person in the room: sees and talks, never moves
};

/* ================================================================ settings */

const DEFAULT_SETTINGS = {
  cellColor: '#1e2a6e',
  boardColor: '#0c0722',
  lineColor: '#3f2a80',
  glyphColor: '#ece8f8',
  lineWidth: 1,
  radius: 14,
  gap: 8,
  hover: 'glow',
  xColor: '#9bd3ff',
  xSize: 76,
  xStroke: 12,
  xGlow: 16,
  xAnim: 'pop',
  oColor: '#ff6b84',
  oSize: 76,
  oStroke: 12,
  oGlow: 16,
  oAnim: 'pop',
  font: '"Segoe UI", system-ui, sans-serif',
  fontSize: 15,
  textColor: '#ece8f8',
  nameColor: '#ece8f8',
  scoreColor: '#34d399',
  sound: 'on',
  volume: 60,
};

const PRESETS = {
  'Neon Cyberpunk': { boardColor: '#05050f', cellColor: '#101430', lineColor: '#22d3ee', lineWidth: 1, radius: 6, gap: 7,
    xColor: '#22d3ee', oColor: '#ff2e97', xGlow: 26, oGlow: 26, xStroke: 10, oStroke: 10, glyphColor: '#d9fbff' },
  'Midnight Blue': { boardColor: '#080c20', cellColor: '#16233f', lineColor: '#2b4a7a', lineWidth: 1, radius: 14, gap: 8,
    xColor: '#9bd3ff', oColor: '#ff6b84', xGlow: 16, oGlow: 16, xStroke: 12, oStroke: 12, glyphColor: '#e8f2ff' },
  'Emerald': { boardColor: '#04170f', cellColor: '#0f3d2e', lineColor: '#1f7a5a', lineWidth: 1, radius: 12, gap: 8,
    xColor: '#a7f3d0', oColor: '#fbbf24', xGlow: 18, oGlow: 18, xStroke: 12, oStroke: 12, glyphColor: '#eafff5' },
  'Crimson': { boardColor: '#1a0508', cellColor: '#3b0d16', lineColor: '#7f1d2b', lineWidth: 1, radius: 12, gap: 8,
    xColor: '#ff8a8a', oColor: '#fde68a', xGlow: 20, oGlow: 20, xStroke: 12, oStroke: 12, glyphColor: '#ffe9e9' },
  'Purple Galaxy': { boardColor: '#0d0620', cellColor: '#241a52', lineColor: '#5b3aa8', lineWidth: 1, radius: 16, gap: 9,
    xColor: '#d8b4fe', oColor: '#f0abfc', xGlow: 22, oGlow: 22, xStroke: 12, oStroke: 12, glyphColor: '#f3e8ff' },
  'Minimal White': { boardColor: '#f4f4f7', cellColor: '#ffffff', lineColor: '#d4d4d8', lineWidth: 2, radius: 4, gap: 4,
    xColor: '#18181b', oColor: '#dc2626', xGlow: 0, oGlow: 0, xStroke: 10, oStroke: 10, glyphColor: '#18181b' },
  'Gold Luxury': { boardColor: '#140f04', cellColor: '#2a2010', lineColor: '#8a6d24', lineWidth: 2, radius: 10, gap: 8,
    xColor: '#ffd76e', oColor: '#fff3c4', xGlow: 18, oGlow: 12, xStroke: 11, oStroke: 11, glyphColor: '#fff8e1' },
};

const settings = Object.assign({}, DEFAULT_SETTINGS,
  JSON.parse(localStorage.getItem('xo-settings') || '{}'));

const CSS_VARS = {
  cellColor: '--cell-color',
  boardColor: '--board-color',
  lineColor: '--line-color',
  glyphColor: '--glyph-color',
  lineWidth: '--line-width',
  radius: '--radius',
  gap: '--gap',
  xColor: '--x-color',
  xSize: '--x-size',
  xStroke: '--x-stroke',
  xGlow: '--x-glow',
  oColor: '--o-color',
  oSize: '--o-size',
  oStroke: '--o-stroke',
  oGlow: '--o-glow',
  font: '--font-ui',
  fontSize: '--font-size',
  textColor: '--text',
  nameColor: '--name-color',
  scoreColor: '--score-color',
};

// the theme engine drives the same settings object the panel uses
window.XO = {
  get settings() { return settings; },
  applySettings,
};

function applySettings() {
  const root = document.documentElement.style;
  for (const [key, variable] of Object.entries(CSS_VARS)) {
    let value = settings[key];
    if (key === 'lineWidth') value = value + 'px';
    else if (key === 'radius') value = value + 'px';
    else if (key === 'gap') value = value + 'px';
    else if (key === 'fontSize') value = value + 'px';
    root.setProperty(variable, value);
  }
  document.querySelectorAll('.cell').forEach((cell) => {
    cell.dataset.hover = settings.hover;
  });
  localStorage.setItem('xo-settings', JSON.stringify(settings));
}

function syncControls() {
  document.querySelectorAll('[data-set]').forEach((input) => {
    const key = input.dataset.set;
    if (!(key in settings)) return;
    input.value = settings[key];
    const valueLabel = input.parentElement.querySelector('.val');
    if (valueLabel) valueLabel.textContent = settings[key];
  });
  document.querySelectorAll('.preset').forEach((button) => {
    button.classList.toggle('on', matchesPreset(button.dataset.preset));
  });
  updateSoundButton();
}

function matchesPreset(name) {
  const preset = PRESETS[name];
  if (!preset) return false;
  return Object.entries(preset).every(([key, value]) => settings[key] === value);
}

function buildPresets() {
  const box = $('presets');
  box.innerHTML = '';
  for (const [name, preset] of Object.entries(PRESETS)) {
    const button = document.createElement('button');
    button.className = 'preset';
    button.dataset.preset = name;
    button.innerHTML = `<i style="background:linear-gradient(135deg,${preset.xColor},${preset.oColor})"></i>${name}`;
    button.onclick = () => {
      Object.assign(settings, preset);
      applySettings();
      syncControls();
      buildPreview();
      sound.click();
    };
    box.appendChild(button);
  }
}

function buildPreview() {
  const preview = $('preview');
  const cells = ['X', 'O', '', '', 'X', '', 'O', '', 'X'];
  preview.innerHTML = `
    <div class="board preview-board">${cells.map((mark) =>
      `<div class="cell${mark ? '' : ' empty'}" data-hover="${settings.hover}">${mark ? markSvg(mark, true) : ''}</div>`
    ).join('')}</div>
    <div class="preview-side">
      <article class="player-card active">
        <div class="player-mark">${markSvg('X', true)}</div>
        <div class="player-name">Yahia (you)</div>
        <div class="player-score"><b>3</b><span>wins</span></div>
        <div class="player-turn">your turn</div>
      </article>
      <div class="preview-status">Your turn.</div>
      <div class="preview-note">Hover an empty cell to feel the hover effect.</div>
    </div>`;
}

function wireSettings() {
  document.querySelectorAll('[data-set]').forEach((input) => {
    const key = input.dataset.set;
    const handler = () => {
      settings[key] = (input.type === 'range') ? Number(input.value) : input.value;
      const valueLabel = input.parentElement.querySelector('.val');
      if (valueLabel) valueLabel.textContent = settings[key];
      applySettings();
      buildPreview();
      if (key === 'sound' || key === 'volume') updateSoundButton();
      document.querySelectorAll('.preset').forEach((button) => {
        button.classList.toggle('on', matchesPreset(button.dataset.preset));
      });
    };
    input.addEventListener('input', handler);
    input.addEventListener('change', handler);
  });

  $('test-sound').onclick = () => { sound.win(); };

  $('reset-btn').onclick = () => {
    Object.assign(settings, DEFAULT_SETTINGS);
    applySettings();
    syncControls();
    buildPreview();
    toast('Appearance reset to default.');
  };
}

function openSettings() {
  if (!$('home').classList.contains('hidden')) app.settingsFrom = 'home';
  else app.settingsFrom = $('room').classList.contains('hidden') ? 'lobby' : 'room';
  $('settings').classList.remove('hidden');
  $('lobby').classList.add('hidden');
  $('room').classList.add('hidden');
  window.scrollTo({ top: 0 });
  syncControls();
  buildPreview();
}

function closeSettings() {
  $('settings').classList.add('hidden');
  const back = app.settingsFrom === 'room' ? $('room')
    : app.settingsFrom === 'home' ? $('home') : $('lobby');
  back.classList.remove('hidden');
}

/* =================================================================== sound */

const sound = {
  context: null,

  get enabled() { return settings.sound === 'on' && Number(settings.volume) > 0; },
  get level() { return Number(settings.volume) / 100; },

  ensure() {
    if (!this.context) {
      const Ctor = window.AudioContext || window.webkitAudioContext;
      if (Ctor) this.context = new Ctor();
    }
    if (this.context && this.context.state === 'suspended') this.context.resume();
    return this.context;
  },

  tone(frequency, duration, type = 'triangle', gain = 0.15, delay = 0) {
    if (!this.enabled) return;
    const context = this.ensure();
    if (!context) return;
    const start = context.currentTime + delay;
    const oscillator = context.createOscillator();
    const volume = context.createGain();
    oscillator.type = type;
    oscillator.frequency.setValueAtTime(frequency, start);
    volume.gain.setValueAtTime(0.0001, start);
    volume.gain.exponentialRampToValueAtTime(gain * this.level, start + 0.012);
    volume.gain.exponentialRampToValueAtTime(0.0001, start + duration);
    oscillator.connect(volume).connect(context.destination);
    oscillator.start(start);
    oscillator.stop(start + duration + 0.02);
  },

  click() { this.tone(520, 0.06, 'sine', 0.1); },
  place(symbol) { this.tone(symbol === 'X' ? 640 : 480, 0.12, 'triangle', 0.18); },
  reject() { this.tone(150, 0.16, 'sawtooth', 0.1); },
  turn() { this.tone(880, 0.07, 'sine', 0.08); },
  start() { [440, 587, 740].forEach((f, i) => this.tone(f, 0.14, 'triangle', 0.12, i * 0.06)); },
  win() { [523, 659, 784, 1046, 1318].forEach((f, i) => this.tone(f, 0.26, 'triangle', 0.16, i * 0.09)); },
  draw() { [440, 392, 330].forEach((f, i) => this.tone(f, 0.28, 'sine', 0.12, i * 0.13)); },

  say(text) {
    if (!this.enabled || !window.speechSynthesis) return;
    window.speechSynthesis.cancel();
    const voice = new SpeechSynthesisUtterance(text);
    voice.rate = 0.95;
    voice.pitch = 1.05;
    voice.volume = Math.min(1, this.level + 0.2);
    window.speechSynthesis.speak(voice);
  },
};

function updateSoundButton() {
  const button = $('btn-sound');
  if (!button) return;
  button.textContent = settings.sound === 'on' ? 'Sound on' : 'Sound off';
  button.style.opacity = settings.sound === 'on' ? '1' : '.6';
}

/* =================================================================== toast */

let toastTimer = null;
function toast(message) {
  const box = $('toast');
  box.textContent = message;
  box.classList.remove('hidden');
  clearTimeout(toastTimer);
  toastTimer = setTimeout(() => box.classList.add('hidden'), 2600);
}

/* ============================================================ particles fx */

const fx = {
  canvas: null,
  ctx: null,
  pieces: [],
  running: false,

  init() {
    this.canvas = $('fx');
    this.ctx = this.canvas.getContext('2d');
    this.resize();
    window.addEventListener('resize', () => this.resize());
  },

  resize() {
    const ratio = window.devicePixelRatio || 1;
    this.canvas.width = window.innerWidth * ratio;
    this.canvas.height = window.innerHeight * ratio;
    this.canvas.style.width = window.innerWidth + 'px';
    this.canvas.style.height = window.innerHeight + 'px';
    this.ctx.setTransform(ratio, 0, 0, ratio, 0, 0);
  },

  burst(count = 140) {
    const colours = ['#8b5cf6', '#ec4899', '#22d3ee', '#34d399', '#fbbf24', '#f472b6', '#ffffff'];
    for (let i = 0; i < count; i++) {
      const angle = Math.random() * Math.PI * 2;
      const speed = 2.5 + Math.random() * 7;
      this.pieces.push({
        x: window.innerWidth / 2 + (Math.random() - 0.5) * 160,
        y: window.innerHeight * 0.42,
        vx: Math.cos(angle) * speed,
        vy: Math.sin(angle) * speed - 3,
        size: 3 + Math.random() * 6,
        spin: (Math.random() - 0.5) * 0.35,
        angle: Math.random() * Math.PI,
        colour: colours[(Math.random() * colours.length) | 0],
        life: 1,
      });
    }
    if (!this.running) { this.running = true; requestAnimationFrame(() => this.tick()); }
  },

  tick() {
    const ctx = this.ctx;
    ctx.clearRect(0, 0, window.innerWidth, window.innerHeight);

    this.pieces = this.pieces.filter((p) => p.life > 0.02);
    for (const p of this.pieces) {
      p.vy += 0.16;
      p.vx *= 0.995;
      p.x += p.vx;
      p.y += p.vy;
      p.angle += p.spin;
      p.life -= 0.008;

      ctx.save();
      ctx.globalAlpha = Math.max(0, p.life);
      ctx.translate(p.x, p.y);
      ctx.rotate(p.angle);
      ctx.fillStyle = p.colour;
      ctx.fillRect(-p.size / 2, -p.size / 2, p.size, p.size * 0.6);
      ctx.restore();
    }

    if (this.pieces.length) {
      requestAnimationFrame(() => this.tick());
    } else {
      ctx.clearRect(0, 0, window.innerWidth, window.innerHeight);
      this.running = false;
    }
  },
};

/* ================================================================ game art */

const ART_X = '#9bd3ff';
const ART_O = '#ff6b84';

function svgWrap(inner) {
  return `<svg viewBox="0 0 120 64" xmlns="http://www.w3.org/2000/svg">${inner}</svg>`;
}

function dot(cx, cy, r, colour) {
  return `<circle cx="${cx}" cy="${cy}" r="${r}" fill="${colour}"/>`;
}

function gridDots(rows, cols, mask, marked, radius = 4.2) {
  const gapX = 104 / (cols + 0.6);
  const gapY = 48 / (rows + 0.6);
  const startX = 60 - ((cols - 1) * gapX) / 2;
  const startY = 32 - ((rows - 1) * gapY) / 2;
  const keys = mask ? new Set(mask.map(([r, c]) => `${r},${c}`)) : null;
  let out = '';
  for (let r = 0; r < rows; r++) {
    for (let c = 0; c < cols; c++) {
      if (keys && !keys.has(`${r},${c}`)) continue;
      const colour = marked && marked[`${r},${c}`] ? marked[`${r},${c}`] : 'rgba(139,92,246,.42)';
      out += dot(startX + c * gapX, startY + r * gapY, radius, colour);
    }
  }
  return out;
}

function tile(x, text, colour) {
  return `<rect x="${x}" y="12" width="34" height="40" rx="10" fill="#1b1040" stroke="${colour}" stroke-opacity=".45"/>
    <text x="${x + 17}" y="41" font-size="22" font-weight="800" fill="${colour}" text-anchor="middle" font-family="Segoe UI, sans-serif">${text}</text>`;
}

function gameArt(game) {
  const name = game.name;

  if (name.startsWith('Memory')) {
    return svgWrap(`
      <rect x="14" y="10" width="44" height="44" rx="12" fill="#1b1040" stroke="#8b5cf6" stroke-opacity=".55"/>
      <text x="36" y="43" font-size="26" font-weight="800" fill="#cdb8ff" text-anchor="middle" font-family="Segoe UI, sans-serif">?</text>
      <rect x="62" y="10" width="44" height="44" rx="12" fill="#1b1040" stroke="#ec4899" stroke-opacity=".5"/>
      <path d="M74 22 L94 42 M94 22 L74 42" stroke="${ART_X}" stroke-width="6" stroke-linecap="round"/>`);
  }
  if (name.startsWith('Infinity')) {
    return svgWrap(`
      <path d="M60 32 C60 16 38 16 38 32 C38 48 60 48 60 32 C60 16 82 16 82 32 C82 48 60 48 60 32 Z"
            fill="none" stroke="#8b5cf6" stroke-width="5" stroke-linecap="round" opacity=".85"/>
      <circle cx="14" cy="32" r="8" fill="none" stroke="${ART_O}" stroke-width="4.5"/>
      <path d="M98 24 L110 40 M110 24 L98 40" stroke="${ART_X}" stroke-width="4.5" stroke-linecap="round"/>`);
  }
  if (name.startsWith('5x5')) {
    return svgWrap(gridDots(5, 5, null, { '0,0': ART_X, '1,1': ART_O, '2,2': ART_X, '3,3': ART_O, '4,4': ART_X }, 3.6));
  }
  if (name.startsWith('Word')) return svgWrap(tile(8, 'C', '#8b5cf6') + tile(44, 'A', '#ec4899') + tile(80, 'T', '#8b5cf6'));
  if (name === 'SUS') return svgWrap(tile(8, 'S', '#8b5cf6') + tile(44, 'U', '#ec4899') + tile(80, 'S', '#8b5cf6'));
  if (name.startsWith('Four in a Row')) {
    let out = '';
    for (let i = 0; i < 4; i++) out += dot(60, 12 + i * 13, 5.5, i === 3 ? ART_O : ART_X);
    out += `<path d="M30 12 L30 46" stroke="rgba(139,92,246,.45)" stroke-width="3" stroke-linecap="round"/>
            <path d="M24 40 L30 48 L36 40" fill="none" stroke="#8b5cf6" stroke-width="3" stroke-linecap="round"/>
            <path d="M84 12 L84 46" stroke="rgba(236,72,153,.4)" stroke-width="3" stroke-linecap="round"/>`;
    return svgWrap(out);
  }
  if (name.startsWith('Misere')) {
    return svgWrap(`
      <path d="M26 22 L42 38 M42 22 L26 38" stroke="${ART_X}" stroke-width="5.5" stroke-linecap="round"/>
      <path d="M54 22 L70 38 M70 22 L54 38" stroke="${ART_X}" stroke-width="5.5" stroke-linecap="round"/>
      <path d="M82 22 L98 38 M98 22 L82 38" stroke="${ART_X}" stroke-width="5.5" stroke-linecap="round" opacity=".45"/>
      <path d="M20 50 L104 14" stroke="#ff2e55" stroke-width="5" stroke-linecap="round"/>`);
  }
  if (name.startsWith('Diamond')) {
    const mask = game.mask || [];
    const marked = {};
    if (mask.length) { marked[mask[0].join(',')] = ART_X; marked[mask[mask.length - 1].join(',')] = ART_O; }
    return svgWrap(gridDots(game.rows, game.cols, mask, marked, 3.6));
  }
  if (name.startsWith('Pyramid')) {
    return svgWrap(gridDots(game.rows, game.cols, game.mask, { '2,2': ART_X, '1,1': ART_O }, 3.6));
  }
  if (name.startsWith('4x4')) {
    let out = gridDots(4, 4, null, { '0,0': ART_X, '1,1': ART_X, '2,2': ART_O }, 4.2);
    out += `<path d="M78 22 L94 22" stroke="#8b5cf6" stroke-width="3" stroke-linecap="round"/>
            <path d="M89 17 L95 22 L89 27" fill="none" stroke="#8b5cf6" stroke-width="3" stroke-linecap="round"/>`;
    return svgWrap(out);
  }
  if (name.startsWith('Numerical')) {
    let out = '';
    let i = 0;
    for (let r = 0; r < 3; r++) {
      for (let c = 0; c < 3; c++) {
        const colour = (i % 2 === 0) ? '#8b5cf6' : '#ec4899';
        out += `<text x="${36 + c * 24}" y="${26 + r * 16}" font-size="15" font-weight="700"
                fill="${colour}" text-anchor="middle" font-family="Segoe UI, sans-serif">${i + 1}</text>`;
        i++;
      }
    }
    return svgWrap(out);
  }
  return svgWrap(gridDots(game.rows, game.cols, game.mask, null, 3.6));
}

/* ================================================================== marks */

function markSvg(symbol, animation) {
  const cls = symbol === 'X' ? 'mark-x' : 'mark-o';
  const anim = animation ? ` anim-${settings[symbol === 'X' ? 'xAnim' : 'oAnim']}` : '';
  if (symbol === 'X') {
    return `<svg class="${cls}${anim}" viewBox="0 0 100 100"><path d="M22 22 L78 78"/><path d="M78 22 L22 78"/></svg>`;
  }
  return `<svg class="${cls}${anim}" viewBox="0 0 100 100"><circle cx="50" cy="50" r="29"/></svg>`;
}

function glyphSvg(text, animation) {
  const anim = animation ? ` anim-${settings.xAnim}` : '';
  return `<svg class="glyph-svg${anim}" viewBox="0 0 100 100"><text x="50" y="54" text-anchor="middle" dominant-baseline="middle">${text}</text></svg>`;
}

function withRealNames(message, view) {
  return String(message || '')
    .replaceAll('Player 1', view.x ? view.x.name : 'Player 1')
    .replaceAll('Player 2', view.o ? view.o.name : 'Player 2');
}

/* ================================================================== lobby */

async function loadGames() {
  const response = await fetch('/api/games');
  app.games = await response.json();

  $('game-count').textContent = `${app.games.length} games`;
  $('loading').classList.add('hidden');

  const grid = $('game-grid');
  grid.innerHTML = '';
  for (const game of app.games) {
    const card = document.createElement('button');
    card.className = 'game-card';
    card.innerHTML = `
      <span class="badge">${game.badge}</span>
      <div class="art">${gameArt(game)}</div>
      <h3>${game.name}</h3>
      <p>${game.tagline}</p>
      <span class="play">Play</span>`;
    card.onclick = () => openGame(game);
    grid.appendChild(card);
  }
}

async function openGame(game) {
  app.name = myName();
  $('chip-name').textContent = app.name;
  sound.start();
  const opponent = app.mode === 'smart' ? 2 : (app.mode === 'random' ? 1 : 0);
  await connection.invoke('CreateRoom', game.id, app.name, opponent);
}

async function joinRoom(code) {
  const clean = (code || '').trim().toUpperCase();
  if (clean.length < 4) { toast('Enter the 5 character room code.'); sound.reject(); return; }
  app.name = myName();
  $('chip-name').textContent = app.name;
  await connection.invoke('JoinRoom', clean, app.name);
}

function myName() {
  return ($('name-input').value || '').trim() || 'Player';
}

/* =================================================================== room */

function showRoom() {
  $('lobby').classList.add('hidden');
  $('room').classList.remove('hidden');
}

function showLobby() {
  $('room').classList.add('hidden');
  $('lobby').classList.remove('hidden');
  app.room = null;
  app.code = null;
  app.me = null;
  app.watching = false;
  app.letter = null;
  app.selected = null;
  app.prevMatrix = [];
  app.finished = false;
  hideVictory();
}

function renderRoom(view) {
  app.room = view;
  const state = view.state;

  const room = $('room');
  if (room) room.classList.toggle('watching', !!app.watching);
  const badge = $('watch-badge');
  if (badge) badge.classList.toggle('hidden', !app.watching);
  const askSeat = $('ask-seat');
  if (askSeat) askSeat.classList.toggle('hidden', !app.watching);
  if (!app.watching) {
    pendingSeatRequest = null;
    const prompt = $('seat-prompt');
    if (prompt) prompt.classList.add('hidden');
  }
  const watchers = $('watchers-count');
  if (watchers) {
    const count = view.watchers || 0;
    watchers.textContent = count ? (count === 1 ? '1 watching' : count + ' watching') : '';
    watchers.classList.toggle('hidden', count === 0);
  }

  $('room-title').textContent = view.gameName;
  $('room-tagline').textContent = view.tagline;
  $('room-code').textContent = view.code;

  // voice chat is for two people, so it has no place in a game against the computer
  const mic = $('voice-btn');
  mic.classList.toggle('hidden', Boolean(view.vsComputer));
  if (view.vsComputer && voice.on) voiceStop();

  renderSeat('card-x', view.x, state, 'X');
  renderSeat('card-o', view.o, state, 'O');
  renderBoard(view);
  renderLetters(view);
  renderStatus(view);
}

function renderSeat(cardId, player, state, symbol) {
  const card = $(cardId);
  card.querySelector('.player-name').textContent =
    player ? player.name + (symbol === app.me ? ' (you)' : '') : 'Waiting...';
  const wins = app.scores[symbol] || 0;
  card.querySelector('.player-score b').textContent = wins;
  card.querySelector('.player-score span').textContent = wins === 1 ? 'win' : 'wins';

  const active = state.status === 'playing' && state.turn === symbol && player;
  card.classList.toggle('active', Boolean(active));

  let label = 'waiting';
  if (player) {
    if (state.status !== 'playing') label = 'game over';
    else if (state.turn !== symbol) label = 'waiting';
    else label = symbol === app.me ? 'your turn' : 'their turn';
  }
  card.querySelector('.player-turn').textContent = label;
}

function renderBoard(view) {
  const state = view.state;
  const board = $('board');
  const previous = app.prevMatrix || [];
  const winners = winningCells(view);

  board.style.gridTemplateColumns = `repeat(${state.cols}, 1fr)`;
  board.innerHTML = '';

  const mask = state.mask ? new Set(state.mask.map(([r, c]) => `${r},${c}`)) : null;
  const myTurn = state.status === 'playing' && state.turn === app.me;

  for (let r = 0; r < state.rows; r++) {
    for (let c = 0; c < state.cols; c++) {
      const cell = document.createElement('div');
      cell.className = 'cell';
      cell.dataset.hover = settings.hover;

      if (mask && !mask.has(`${r},${c}`)) {
        cell.classList.add('blank');
        board.appendChild(cell);
        continue;
      }

      const value = state.matrix[r]?.[c] ?? state.blank;

      // obstacles (Obstacles XO) are walls: no mark, no hover, no click
      if (value === '#') {
        cell.classList.add('blocked');
        cell.textContent = '#';
        board.appendChild(cell);
        continue;
      }

      const empty = value === state.blank || value === '';
      const flat = r * state.cols + c;
      const isNew = !empty && previous[flat] !== value;

      if (value === 'X' || value === 'O') cell.innerHTML = markSvg(value, isNew);
      else if (!empty) cell.innerHTML = glyphSvg(value, isNew);

      if (winners.has(`${r},${c}`)) cell.classList.add('win');
      if (app.selected && app.selected[0] === r && app.selected[1] === c) cell.classList.add('selected');

      if (empty && myTurn) {
        cell.classList.add('empty');
        cell.onclick = () => onCell(view, r, c, value);
      }
      board.appendChild(cell);
    }
  }
  app.prevMatrix = state.matrix.flat();
}

function renderLetters(view) {
  const box = $('letters');
  if (view.input !== 'letter') { box.classList.add('hidden'); return; }
  box.classList.remove('hidden');

  const symbols = view.symbols && view.symbols.length
    ? view.symbols.split('')
    : 'ABCDEFGHIJKLMNOPQRSTUVWXYZ'.split('');

  box.innerHTML = '';
  for (const symbol of symbols) {
    const button = document.createElement('button');
    button.textContent = symbol;
    if (app.letter === symbol) button.classList.add('on');
    button.onclick = () => { app.letter = symbol; sound.click(); renderLetters(view); };
    box.appendChild(button);
  }
}

function renderStatus(view) {
  const state = view.state;
  const status = $('status');
  const restart = $('restart-btn');
  const both = view.x && view.o;

  status.classList.toggle('live', state.status === 'playing' && state.turn === app.me);
  restart.classList.toggle('hidden', state.status === 'playing');

  if (state.status !== 'playing') {
    status.textContent = withRealNames(state.message || 'Game over', view);
    return;
  }
  if (!both) { status.textContent = 'Send the room link to your friend.'; return; }

  if (state.turn === app.me) {
    status.textContent = (view.input === 'letter' && !app.letter)
      ? 'Pick a symbol, then a square.'
      : 'Your turn.';
  } else {
    const other = view.x && view.x.symbol !== app.me ? view.x : view.o;
    status.textContent = `Waiting for ${other ? other.name : 'your friend'}...`;
  }
}

function winningCells(view) {
  const state = view.state;
  const found = new Set();
  if (state.status === 'playing' || state.status === 'draw') return found;
  if (view.input === 'letter') return found;
  if (state.rows > 5 || state.cols > 5) return found;

  const symbol = state.turn;   // the player who just moved ended the game
  const m = state.matrix;
  const need = view.gameName.startsWith('Four') ? 4 : 3;

  const runs = [];
  for (let r = 0; r < state.rows; r++) runs.push(Array.from({ length: state.cols }, (_, c) => [r, c]));
  for (let c = 0; c < state.cols; c++) runs.push(Array.from({ length: state.rows }, (_, r) => [r, c]));
  for (let r = 0; r < state.rows; r++) {
    for (let c = 0; c < state.cols; c++) {
      const d1 = [], d2 = [];
      for (let k = 0; k < need; k++) {
        if (r + k < state.rows && c + k < state.cols) d1.push([r + k, c + k]);
        if (r + k < state.rows && c - k >= 0) d2.push([r + k, c - k]);
      }
      if (d1.length === need) runs.push(d1);
      if (d2.length === need) runs.push(d2);
    }
  }

  for (const run of runs) {
    if (run.every(([r, c]) => m[r][c] === symbol)) {
      for (const [r, c] of run) found.add(`${r},${c}`);
    }
  }
  return found;
}

/* ================================================================== moves */

async function onCell(view, row, col, value) {
  const state = view.state;
  if (state.status !== 'playing' || state.turn !== app.me) { sound.reject(); return; }

  if (view.tokenMove) {
    if (value === app.me) { app.selected = [row, col]; sound.click(); renderBoard(view); return; }
    if (!app.selected) { toast('Pick one of your own tokens first.'); sound.reject(); return; }
    const [fromRow, fromCol] = app.selected;
    app.selected = null;
    await connection.invoke('Move', row, col, null, fromRow, fromCol);
    return;
  }

  let symbol = null;
  if (view.input === 'letter') {
    if (!app.letter) { toast('Pick a symbol first.'); sound.reject(); return; }
    symbol = app.letter;
  }
  sound.click();
  await connection.invoke('Move', row, col, symbol, -1, -1);
}

/* ================================================================ victory */

function showVictory(view) {
  const state = view.state;
  const card = $('victory');
  const nameEl = $('victory-name');
  const subEl = $('victory-sub');

  if (state.status === 'draw') {
    nameEl.textContent = 'DRAW';
    subEl.textContent = 'nobody wins';
    sound.draw();
    sound.say('It is a draw');
  } else {
    const sentence = withRealNames(state.message || '', view);
    const winner = sentence.replace(/\s*wins!?\s*$/i, '').trim() || 'Winner';
    nameEl.textContent = winner.toUpperCase();
    subEl.textContent = 'wins';
    sound.win();
    setTimeout(() => sound.say(`And the winner is... ${winner}!`), 420);
  }

  card.classList.remove('hidden');
  fx.burst(state.status === 'draw' ? 70 : 150);
}

function hideVictory() {
  $('victory').classList.add('hidden');
}

/* ================================================================ realtime */

const connection = new signalR.HubConnectionBuilder()
  .withUrl('/hub')
  .withAutomaticReconnect()
  .build();

connection.on('welcome', (code, symbol) => {
  app.code = code;
  app.me = symbol;
  app.watching = symbol === 'S';
  app.scores = { X: 0, O: 0 };
  app.finished = false;
  hideVictory();
  showRoom();
});

connection.on('room', (view) => {
  if (!app.code) app.code = view.code;
  const before = app.room;
  showRoom();
  renderRoom(view);

  const now = view.state;
  const finished = now.status !== 'playing';

  if (before) {
    const placed = countMarks(now) > countMarks(before.state);
    if (placed) sound.place(now.turn);
    else if (!finished && now.turn !== before.state.turn) sound.turn();
  }

  if (finished && !app.finished) {
    app.finished = true;
    if (now.status !== 'draw') {
      // the engine writes "<name> wins!", so the winner is whichever seat it names
      const sentence = withRealNames(now.message, view);
      const winner = [view.x, view.o].find((p) => p && sentence.startsWith(p.name));
      if (winner) {
        app.scores[winner.symbol] = (app.scores[winner.symbol] || 0) + 1;
        renderSeat('card-x', view.x, now, 'X');
        renderSeat('card-o', view.o, now, 'O');
      }
    }
    setTimeout(() => showVictory(view), 520);
  }
  if (!finished) { app.finished = false; hideVictory(); }
});

connection.on('error', (message) => toast(message));

connection.onreconnecting(() => toast('Connection lost, reconnecting...'));
connection.onreconnected(() => toast('Back online.'));
connection.onclose(() => toast('Disconnected from the server.'));

function countMarks(state) {
  return state.matrix.flat().filter((v) => v !== state.blank && v !== '').length;
}


/* =================================================================== voice */
// The microphone travels through the server, not browser-to-browser.
// Every router in the chain used to be able to block a direct call; now the
// audio rides the same connection as the game, so anyone with the mic on is
// heard by everyone else in the room.

const voice = {
  on: false,
  myId: null,
  sendCtx: null,
  node: null,
  source: null,
  stream: null,
  playCtx: null,
  players: new Map(),   // sender id -> { nextTime, heard }
  seen: new Map(),      // sender id -> last chunk time
};
window.__voice = voice;

const VOICE_RATE = 16000;      // 16 kHz mono is plenty for talking
const VOICE_CHUNK = 1024;      // samples per ScriptProcessor callback (small = less delay)

function voiceStatus(text, tone) {
  const el = $('voice-status');
  if (!el) return;
  if (!text) { el.classList.add('hidden'); el.textContent = ''; return; }
  el.classList.remove('hidden');
  el.textContent = text;
  el.dataset.tone = tone || '';
}

function voiceUpdate() {
  const button = $('voice-btn');
  const label = $('voice-label');
  if (!button || !label) return;
  button.classList.toggle('voice-on', voice.on);
  if (!voice.on) { label.textContent = 'Mic off'; voiceStatus(''); return; }
  const now = Date.now();
  let live = 0;
  voice.seen.forEach((at) => { if (now - at < 4000) live += 1; });
  label.textContent = 'Mic on';
  voiceStatus(live > 0 ? 'Voice on — hearing ' + live : 'Voice on — waiting for the others', 'ok');
}

function voiceB64(bytes) {
  let binary = '';
  const step = 0x8000;
  for (let i = 0; i < bytes.length; i += step) {
    binary += String.fromCharCode.apply(null, bytes.subarray(i, i + step));
  }
  return btoa(binary);
}

function voiceBytes(b64) {
  const binary = atob(b64);
  const bytes = new Uint8Array(binary.length);
  for (let i = 0; i < binary.length; i++) bytes[i] = binary.charCodeAt(i);
  return bytes;
}

function voicePlayCtx() {
  if (!voice.playCtx) voice.playCtx = new (window.AudioContext || window.webkitAudioContext)();
  if (voice.playCtx.state === 'suspended') voice.playCtx.resume().catch(() => {});
  return voice.playCtx;
}

function voicePlay(from, b64) {
  const bytes = voiceBytes(b64);
  const samples = new Int16Array(bytes.buffer, bytes.byteOffset, Math.floor(bytes.length / 2));
  if (!samples.length) return;

  const ctx = voicePlayCtx();
  const buffer = ctx.createBuffer(1, samples.length, VOICE_RATE);
  const channel = buffer.getChannelData(0);
  for (let i = 0; i < samples.length; i++) channel[i] = samples[i] / 32768;

  let player = voice.players.get(from);
  if (!player) { player = { nextTime: 0 }; voice.players.set(from, player); }

  const now = ctx.currentTime;
  if (player.nextTime < now + 0.035) player.nextTime = now + 0.035;  // small cushion, never fall behind
  const node = ctx.createBufferSource();
  node.buffer = buffer;
  node.connect(ctx.destination);
  node.start(player.nextTime);
  player.nextTime += buffer.duration;

  voice.seen.set(from, Date.now());
  voiceUpdate();
}

async function voiceStart() {
  if (!navigator.mediaDevices || !navigator.mediaDevices.getUserMedia) {
    toast('This browser cannot open the microphone.');
    return;
  }
  if (!window.isSecureContext) {
    toast('The microphone needs the https link that run.bat prints.');
    return;
  }

  try {
    voice.stream = await navigator.mediaDevices.getUserMedia({
      audio: { echoCancellation: true, noiseSuppression: true, autoGainControl: true, channelCount: 1 },
    });
  } catch (error) {
    toast(error && error.name === 'NotAllowedError'
      ? 'The microphone is blocked. Allow it in the browser, then press the mic again.'
      : 'Could not open the microphone.');
    return;
  }

  const Ctx = window.AudioContext || window.webkitAudioContext;
  voice.sendCtx = new Ctx();
  if (voice.sendCtx.state === 'suspended') voice.sendCtx.resume().catch(() => {});
  voice.source = voice.sendCtx.createMediaStreamSource(voice.stream);
  voice.node = voice.sendCtx.createScriptProcessor(VOICE_CHUNK, 1, 1);

  const ratio = voice.sendCtx.sampleRate / VOICE_RATE;
  let pending = [];   // two callbacks per message keeps the traffic sane

  voice.node.onaudioprocess = (event) => {
    if (!voice.on) return;
    const input = event.inputBuffer.getChannelData(0);
    const outLength = Math.floor(input.length / ratio);
    const out = new Int16Array(outLength);
    for (let i = 0; i < outLength; i++) {
      const sample = input[Math.floor(i * ratio)] || 0;
      const clamped = Math.max(-1, Math.min(1, sample));
      out[i] = clamped < 0 ? clamped * 0x8000 : clamped * 0x7fff;
    }
    pending.push(out);
    if (pending.length < 2) return;

    const total = pending.reduce((sum, part) => sum + part.length, 0);
    const joined = new Int16Array(total);
    let at = 0;
    for (const part of pending) { joined.set(part, at); at += part.length; }
    pending = [];
    connection.invoke('AudioChunk', voiceB64(new Uint8Array(joined.buffer))).catch(() => {});
  };

  voice.source.connect(voice.node);
  voice.node.connect(voice.sendCtx.destination);   // a muted sink keeps the node running
  voice.on = true;
  voiceSend({ type: 'ready' });
  voiceUpdate();
}

function voiceStop(tellOthers) {
  if (tellOthers !== false && voice.on) voiceSend({ type: 'bye' });
  voice.on = false;
  try { if (voice.node) { voice.node.disconnect(); voice.node.onaudioprocess = null; } } catch (error) { /* gone */ }
  try { if (voice.source) voice.source.disconnect(); } catch (error) { /* gone */ }
  if (voice.stream) { voice.stream.getTracks().forEach((track) => track.stop()); voice.stream = null; }
  if (voice.sendCtx) { voice.sendCtx.close().catch(() => {}); voice.sendCtx = null; }
  voice.node = null;
  voice.source = null;
  voice.players.clear();
  voice.seen.clear();
  voiceUpdate();
}

function voiceToggle() {
  const button = $('voice-btn');
  if (button) button.classList.remove('pulse');
  if (voice.on) voiceStop();
  else voiceStart();
}

function voiceSend(payload) {
  if (!voice.myId) return;
  payload.from = voice.myId;
  connection.invoke('VoiceSignal', JSON.stringify(payload)).catch(() => {});
}

connection.on('voice-id', (id) => { voice.myId = id; });

connection.on('audio-chunk', (from, data) => {
  if (!voice.on || from === voice.myId) return;
  voicePlay(from, data);
});

connection.on('voice-signal', (raw) => {
  let message;
  try { message = JSON.parse(raw); } catch (error) { return; }
  if (!message || !message.type) return;
  if (!voice.on) {
    if (message.type === 'ready') {
      const button = $('voice-btn');
      if (button) button.classList.add('pulse');
      toast('Someone opened the mic. Press the mic to talk with them.');
    }
    return;
  }
  if (message.type === 'ready' && message.from) voiceSend({ type: 'ready-ack' });
});

setInterval(() => { if (voice.on) voiceUpdate(); }, 2000);

$('voice-btn').onclick = voiceToggle;

/* ============================================================= reactions */
// Everyone in the room can throw an emoji; it floats up the screen for all of us.

const REACTION_SET = ['🔥', '😂', '😱', '👏', '💀', '❤️', '🤯', '🎯'];
let pendingSeatRequest = null;

function buildReactionBar() {
  const bar = $('reaction-bar');
  if (!bar) return;
  bar.innerHTML = REACTION_SET.map((emoji) => '<button type="button">' + emoji + '</button>').join('');
  bar.querySelectorAll('button').forEach((button) => {
    button.addEventListener('click', () => {
      connection.invoke('React', button.textContent).catch(() => {});
      sound.click();
    });
  });
}

function floatReaction(who, emoji) {
  const layer = $('reactions-layer');
  if (!layer) return;
  const node = document.createElement('div');
  node.className = 'float-emoji';
  node.style.left = (12 + Math.random() * 70) + '%';
  node.innerHTML = '<span class="who"></span>' + emoji;
  node.querySelector('.who').textContent = who;
  layer.appendChild(node);
  setTimeout(() => node.remove(), 2700);
}

connection.on('reaction', (who, emoji) => floatReaction(who, emoji));

connection.on('role', (symbol, name) => {
  app.me = symbol;
  app.watching = symbol === 'S';
  if (name) app.name = name;
  if (app.room) renderRoom(app.room);
  toast(symbol === 'S' ? 'You are watching now.' : 'You are playing now.');
});

connection.on('seat-request', (watcherId, name) => {
  pendingSeatRequest = watcherId;
  const prompt = $('seat-prompt');
  const text = $('seat-prompt-text');
  if (text) text.textContent = name + ' wants to take over your seat. Swap?';
  if (prompt) prompt.classList.remove('hidden');
});

connection.on('seat-cancel', () => {
  pendingSeatRequest = null;
  const prompt = $('seat-prompt');
  if (prompt) prompt.classList.add('hidden');
});

connection.on('seat-answer', (accepted, name) => {
  toast(accepted ? 'The seat is yours.' : (name || 'The player') + ' is staying in the game.');
});

/* ================================================================= wiring */

$('join-btn').onclick = () => joinRoom($('code-input').value);
$('code-input').addEventListener('keydown', (e) => { if (e.key === 'Enter') joinRoom($('code-input').value); });

$('btn-settings').onclick = openSettings;
$('btn-settings-room').onclick = openSettings;
$('settings-close').onclick = closeSettings;

$('btn-sound').onclick = () => {
  settings.sound = settings.sound === 'on' ? 'off' : 'on';
  applySettings();
  syncControls();
};

$('leave-btn').onclick = async () => { voiceStop(); await connection.invoke('LeaveRoom'); showLobby(); };
$('victory-leave').onclick = async () => { voiceStop(); await connection.invoke('LeaveRoom'); showLobby(); };

$('ask-seat').onclick = async () => {
  await connection.invoke('AskSeat');
  toast('Asked both players. First one to accept swaps with you.');
};

$('seat-yes').onclick = async () => {
  if (!pendingSeatRequest) return;
  await connection.invoke('AnswerSeat', pendingSeatRequest, true);
  pendingSeatRequest = null;
  $('seat-prompt').classList.add('hidden');
};

$('seat-no').onclick = async () => {
  if (pendingSeatRequest) await connection.invoke('AnswerSeat', pendingSeatRequest, false);
  pendingSeatRequest = null;
  $('seat-prompt').classList.add('hidden');
};

$('restart-btn').onclick = async () => {
  app.selected = null;
  app.prevMatrix = [];
  app.finished = false;
  hideVictory();
  sound.start();
  await connection.invoke('Restart');
};
$('victory-again').onclick = () => $('restart-btn').click();

$('copy-btn').onclick = async () => {
  const link = `${location.origin}/?room=${app.code}`;
  try {
    await navigator.clipboard.writeText(link);
    toast('Link copied. Send it to your friend.');
  } catch {
    toast(link);
  }
};

for (const button of document.querySelectorAll('#mode-seg button')) {
  button.onclick = () => {
    document.querySelectorAll('#mode-seg button').forEach((b) => b.classList.remove('on'));
    button.classList.add('on');
    app.mode = button.dataset.mode;
    $('mode-hint').textContent = app.mode === 'friend'
      ? 'Pick a game to open a room, then send the link to your friend.'
      : app.mode === 'smart'
        ? 'Pick a game and the computer will calculate every move.'
        : 'Pick a game and play against a computer that picks at random.';
    sound.click();
  };
}

$('name-input').addEventListener('input', () => {
  $('chip-name').textContent = myName();
});

document.addEventListener('keydown', (e) => {
  if (e.key === 'Escape') closeSettings();
});

/* ================================================================== start */

(async function start() {
  fx.init();
  buildPresets();
  wireSettings();
  applySettings();
  syncControls();
  buildPreview();

  try {
    await connection.start();
    await loadGames();
  } catch (error) {
    $('loading').textContent = 'Could not reach the server. Is run.bat still running?';
    console.error(error);
  }

  const room = new URLSearchParams(location.search).get('room');
  if (room) $('code-input').value = room.toUpperCase();

  // the terminal menu (menu.html) hands off with ?game=<id>&name=<player>:
  // open the suite straight into that game
  const params = new URLSearchParams(location.search);
  const wanted = params.get('game');
  if (wanted !== null && wanted !== '') {
    const picked = app.games.find((game) => String(game.id) === String(wanted));
    const who = (params.get('name') || '').trim();
    if (who) $('name-input').value = who;
    if (picked) {
      $('home').classList.add('hidden');
      $('lobby').classList.remove('hidden');
      openGame(picked);
    }
  }
})();

// the emoji row is built once everything above exists
buildReactionBar();

/* ==================================================================== home */

function showHome() {
  $('home').classList.remove('hidden');
  $('lobby').classList.add('hidden');
  $('room').classList.add('hidden');
  $('settings').classList.add('hidden');
  $('themes').classList.add('hidden');
  window.scrollTo({ top: 0 });
}

$('home-start').onclick = () => {
  $('home').classList.add('hidden');
  $('lobby').classList.remove('hidden');
  window.scrollTo({ top: 0 });
};

$('home-settings').onclick = openSettings;

// hover a face, learn the name
(function crewHover() {
  const tip = $('crew-tip');
  const crew = $('crew');
  if (!tip || !crew) return;
  crew.querySelectorAll('.crew-hot').forEach((hot) => {
    const show = () => {
      tip.textContent = hot.dataset.name;
      const crewBox = crew.getBoundingClientRect();
      const box = hot.getBoundingClientRect();
      tip.style.left = (box.left - crewBox.left + box.width / 2) + 'px';
      tip.style.top = (box.top - crewBox.top) + 'px';
      tip.classList.remove('hidden');
    };
    const hide = () => tip.classList.add('hidden');
    hot.addEventListener('mouseenter', show);
    hot.addEventListener('mousemove', show);
    hot.addEventListener('focus', show);
    hot.addEventListener('mouseleave', hide);
    hot.addEventListener('blur', hide);
  });
})();
