// =========================================================================
// Gaming Theme Engine - eight complete worlds plus a custom one.
// Chrome (background, surfaces, accents, type) lives in theme.css as design
// tokens on <html data-theme>. The board and marks travel through the same
// settings object the Settings page uses, so a theme never fights the player.
// =========================================================================

const THEMES = [
  {
    id: 'cyber', name: 'Cyberpunk Neon',
    desc: 'Neon rain, scanlines and hard glowing edges.',
    head: '"Orbitron", "Segoe UI", sans-serif',
    ui: '"Rajdhani", "Segoe UI", sans-serif',
    swatch: ['#00e5ff', '#ff2e97', '#a855f7', '#0a0318'],
    board: { boardColor: '#05050f', cellColor: '#101430', lineColor: '#22d3ee', lineWidth: 1, radius: 6, gap: 7,
      xColor: '#22d3ee', oColor: '#ff2e97', xGlow: 26, oGlow: 26, xStroke: 10, oStroke: 10, glyphColor: '#d9fbff' },
  },
  {
    id: 'esports', name: 'Esports Arena',
    desc: 'Tournament stage. Red beams, metallic type, zero patience.',
    head: '"Russo One", "Segoe UI", sans-serif',
    ui: '"Rajdhani", "Segoe UI", sans-serif',
    swatch: ['#ff3b3b', '#e4e4e7', '#ffb020', '#0b0b0e'],
    board: { boardColor: '#0a0a0c', cellColor: '#1b1b20', lineColor: '#ff3b3b', lineWidth: 2, radius: 3, gap: 6,
      xColor: '#ffffff', oColor: '#ff3b3b', xGlow: 14, oGlow: 22, xStroke: 12, oStroke: 12, glyphColor: '#ffffff' },
  },
  {
    id: 'galaxy', name: 'Galaxy Universe',
    desc: 'Deep space, drifting stars, cosmic light.',
    head: '"Exo 2", "Segoe UI", sans-serif',
    ui: '"Exo 2", "Segoe UI", sans-serif',
    swatch: ['#a855f7', '#6366f1', '#22d3ee', '#0b0426'],
    board: { boardColor: '#0a0420', cellColor: '#241a52', lineColor: '#5b3aa8', lineWidth: 1, radius: 18, gap: 9,
      xColor: '#d8b4fe', oColor: '#f0abfc', xGlow: 24, oGlow: 24, xStroke: 12, oStroke: 12, glyphColor: '#f3e8ff' },
  },
  {
    id: 'luxury', name: 'Gaming Luxury',
    desc: 'Black and gold. Slow shine, serif titles, quiet money.',
    head: '"Cinzel", Georgia, serif',
    ui: '"Cinzel", Georgia, serif',
    swatch: ['#d4af37', '#f7e8b0', '#8a6d24', '#0b0904'],
    board: { boardColor: '#140f04', cellColor: '#2a2010', lineColor: '#8a6d24', lineWidth: 2, radius: 10, gap: 8,
      xColor: '#ffd76e', oColor: '#fff3c4', xGlow: 18, oGlow: 12, xStroke: 11, oStroke: 11, glyphColor: '#fff8e1' },
  },
  {
    id: 'retro', name: 'Retro Arcade',
    desc: 'CRT flicker, pixel type, cabinet neon.',
    head: '"Press Start 2P", "Courier New", monospace',
    ui: '"Rajdhani", "Segoe UI", sans-serif',
    swatch: ['#ff2e97', '#00ffc8', '#ffe600', '#150030'],
    board: { boardColor: '#0b0020', cellColor: '#26004d', lineColor: '#ff2e97', lineWidth: 2, radius: 0, gap: 5,
      xColor: '#00ffc8', oColor: '#ffe600', xGlow: 20, oGlow: 20, xStroke: 12, oStroke: 12, glyphColor: '#fff4ff' },
  },
  {
    id: 'fire', name: 'Fire & Inferno',
    desc: 'Heat rising from the bottom of the screen.',
    head: '"Bebas Neue", "Segoe UI", sans-serif',
    ui: '"Rubik", "Segoe UI", sans-serif',
    swatch: ['#ff6a00', '#ffd166', '#e11d1d', '#1c0600'],
    board: { boardColor: '#160500', cellColor: '#3a1104', lineColor: '#ff6a00', lineWidth: 1, radius: 10, gap: 8,
      xColor: '#ffd166', oColor: '#ff6a00', xGlow: 28, oGlow: 22, xStroke: 11, oStroke: 11, glyphColor: '#ffeede' },
  },
  {
    id: 'ice', name: 'Ice & Frost',
    desc: 'Frosted glass, cold light, clean lines.',
    head: '"Rajdhani", "Segoe UI", sans-serif',
    ui: '"Rajdhani", "Segoe UI", sans-serif',
    swatch: ['#67e8f9', '#bae6fd', '#38bdf8', '#081d2f'],
    board: { boardColor: '#071a2b', cellColor: '#123a54', lineColor: '#38bdf8', lineWidth: 1, radius: 16, gap: 9,
      xColor: '#bae6fd', oColor: '#67e8f9', xGlow: 20, oGlow: 20, xStroke: 11, oStroke: 11, glyphColor: '#eaf7ff' },
  },
  {
    id: 'minimal', name: 'Minimal Pro',
    desc: 'No noise. Dark, flat, and out of the way.',
    head: '"Inter", "Segoe UI", sans-serif',
    ui: '"Inter", "Segoe UI", sans-serif',
    swatch: ['#e5e7eb', '#9ca3af', '#6b7280', '#131316'],
    board: { boardColor: '#0f0f11', cellColor: '#1d1d21', lineColor: '#33333a', lineWidth: 1, radius: 10, gap: 8,
      xColor: '#f4f4f5', oColor: '#a3e635', xGlow: 0, oGlow: 0, xStroke: 10, oStroke: 10, glyphColor: '#f4f4f5' },
  },
];

const CUSTOM_VARS = ['--bg-1', '--bg-2', '--surface', '--surface-2', '--line', '--line-strong',
  '--accent', '--accent-2', '--accent-3', '--text', '--text-dim', '--success', '--head-font', '--line-style',
  '--glow-strength', '--anim-speed'];

const FONT_CHOICES = [
  ['"Inter", "Segoe UI", sans-serif', 'Inter (clean)'],
  ['"Orbitron", "Segoe UI", sans-serif', 'Orbitron (futuristic)'],
  ['"Russo One", "Segoe UI", sans-serif', 'Russo One (sport)'],
  ['"Exo 2", "Segoe UI", sans-serif', 'Exo 2 (cosmic)'],
  ['"Cinzel", Georgia, serif', 'Cinzel (elegant)'],
  ['"Bebas Neue", "Segoe UI", sans-serif', 'Bebas Neue (bold)'],
  ['"Rajdhani", "Segoe UI", sans-serif', 'Rajdhani (technical)'],
  ['"Press Start 2P", "Courier New", monospace', 'Press Start (pixel)'],
];

const themeState = { current: 'cyber', customs: [], draft: null };

/* ------------------------------------------------------------------ helpers */
function hexToRgba(hex, alpha) {
  const clean = (hex || '#000000').replace('#', '');
  const full = clean.length === 3 ? clean.split('').map((c) => c + c).join('') : clean;
  const n = parseInt(full, 16);
  return 'rgba(' + ((n >> 16) & 255) + ', ' + ((n >> 8) & 255) + ', ' + (n & 255) + ', ' + alpha + ')';
}

function saveThemeState() {
  localStorage.setItem('xo-theme', JSON.stringify({ current: themeState.current, customs: themeState.customs }));
}

function loadThemeState() {
  try {
    const raw = JSON.parse(localStorage.getItem('xo-theme') || '{}');
    if (raw.customs) themeState.customs = raw.customs;
    if (raw.current) themeState.current = raw.current;
  } catch (error) { /* first run */ }
}

function findTheme(id) {
  return THEMES.find((t) => t.id === id) || themeState.customs.find((t) => t.id === id) || THEMES[0];
}

/* -------------------------------------------------------------- apply a theme */
function applyTheme(id, options) {
  const theme = findTheme(id);
  const opts = options || {};
  const root = document.documentElement;

  CUSTOM_VARS.forEach((name) => root.style.removeProperty(name));

  if (theme.custom) {
    root.dataset.theme = 'custom';
    root.style.setProperty('--bg-1', theme.colors.bg);
    root.style.setProperty('--bg-2', theme.colors.bg);
    root.style.setProperty('--surface', hexToRgba(theme.colors.card, 0.82));
    root.style.setProperty('--surface-2', hexToRgba(theme.colors.bg, 0.94));
    root.style.setProperty('--line', hexToRgba(theme.colors.accent, 0.28));
    root.style.setProperty('--line-strong', hexToRgba(theme.colors.accent, 0.72));
    root.style.setProperty('--accent', theme.colors.accent);
    root.style.setProperty('--accent-2', theme.colors.accent2);
    root.style.setProperty('--accent-3', theme.colors.accent3);
    root.style.setProperty('--text', theme.colors.text);
    root.style.setProperty('--text-dim', hexToRgba(theme.colors.text, 0.6));
    root.style.setProperty('--success', theme.colors.accent3);
    root.style.setProperty('--head-font', theme.head);
    root.style.setProperty('--line-style', theme.border);
    root.style.setProperty('--glow-strength', String(theme.glow));
    root.style.setProperty('--anim-speed', String(theme.anim));
  } else {
    root.dataset.theme = theme.id;
  }

  if (window.XO) {
    Object.assign(window.XO.settings, theme.board);
    window.XO.settings.font = theme.ui;
    if (theme.custom) {
      window.XO.settings.textColor = theme.colors.text;
      window.XO.settings.nameColor = theme.colors.text;
      window.XO.settings.scoreColor = theme.colors.accent3;
    }
    window.XO.applySettings();
  }

  themeState.current = theme.id;
  saveThemeState();

  if (!opts.silent) {
    document.documentElement.classList.add('theme-switching');
    const wipe = $('theme-wipe');
    if (wipe) {
      wipe.classList.remove('go');
      void wipe.offsetWidth;
      wipe.classList.add('go');
    }
    clearTimeout(applyTheme._timer);
    applyTheme._timer = setTimeout(() => document.documentElement.classList.remove('theme-switching'), 700);
  }
}

/* ------------------------------------------------------------------- gallery */
function miniBoard(theme) {
  const b = theme.board;
  const cells = [];
  for (let i = 0; i < 9; i++) {
    let inner = '';
    if (i === 0) inner = '<span style="color:' + b.xColor + ';font-weight:800;font-size:13px">X</span>';
    if (i === 4) inner = '<span style="color:' + b.oColor + ';font-weight:800;font-size:13px">O</span>';
    cells.push('<i style="background:' + b.cellColor + ';border:' + b.lineWidth + 'px solid ' + b.lineColor +
      ';display:grid;place-items:center">' + inner + '</i>');
  }
  return '<div class="mini">' + cells.join('') + '</div>';
}

function themeCard(theme) {
  const selected = themeState.current === theme.id;
  const swatchList = theme.custom
    ? [theme.colors.accent, theme.colors.accent2, theme.colors.accent3, theme.colors.bg]
    : theme.swatch;
  const swatches = swatchList.map((c) => '<i style="background:' + c + '"></i>').join('');
  const background = theme.custom
    ? 'background:radial-gradient(120% 90% at 20% 0%, ' + hexToRgba(theme.colors.accent, .5) + ', transparent 60%), ' + theme.colors.bg
    : 'background:linear-gradient(140deg, ' + theme.swatch[3] + ', ' + theme.swatch[0] + '55)';
  return '<button class="theme-card' + (selected ? ' on' : '') + '" data-theme-id="' + theme.id + '">' +
    '<div class="preview" style="' + background + '">' + miniBoard(theme) + '</div>' +
    '<div class="tick">&#10003;</div>' +
    '<div class="body"><h4>' + theme.name + '</h4><p>' + theme.desc + '</p>' +
    '<div class="swatches">' + swatches + '</div></div>' +
    '<div class="apply">Apply theme</div></button>';
}

function renderGallery() {
  const grid = $('theme-grid');
  if (!grid) return;
  grid.innerHTML = THEMES.map(themeCard).join('') + themeState.customs.map(themeCard).join('') +
    '<button class="theme-card" id="theme-new">' +
    '<div class="preview" style="background:linear-gradient(135deg,#2b2b34,#14141a)">' +
    '<div style="font-size:26px;color:#c7c7d1">+</div></div>' +
    '<div class="body"><h4>Custom theme</h4><p>Build your own world: colours, type, glow, borders.</p>' +
    '<div class="swatches"><i style="background:#8b5cf6"></i><i style="background:#ec4899"></i>' +
    '<i style="background:#22d3ee"></i></div></div><div class="apply">Open editor</div></button>';

  grid.querySelectorAll('[data-theme-id]').forEach((card) => {
    card.addEventListener('click', () => {
      applyTheme(card.dataset.themeId);
      renderGallery();
      renderSaved();
    });
  });
  const fresh = $('theme-new');
  if (fresh) fresh.addEventListener('click', () => openCustom());
}

/* -------------------------------------------------------------- custom editor */
function defaultDraft() {
  return {
    id: 'custom-' + Date.now().toString(36),
    name: 'My theme',
    custom: true,
    head: FONT_CHOICES[1][0],
    ui: FONT_CHOICES[6][0],
    border: 'solid',
    glow: 1,
    anim: 1,
    colors: { bg: '#0d0a1f', card: '#171233', accent: '#8b5cf6', accent2: '#ec4899', accent3: '#22d3ee', text: '#f2eefc' },
    board: { boardColor: '#0d0a1f', cellColor: '#1b1540', lineColor: '#8b5cf6', lineWidth: 1, radius: 14, gap: 8,
      xColor: '#9bd3ff', oColor: '#ff6b84', xGlow: 18, oGlow: 18, xStroke: 12, oStroke: 12, glyphColor: '#f2eefc' },
  };
}

function openCustom(existing) {
  themeState.draft = existing ? JSON.parse(JSON.stringify(existing)) : defaultDraft();
  $('theme-gallery-view').classList.add('hidden');
  $('theme-custom-view').classList.remove('hidden');
  fillCustomForm();
}

function closeCustom() {
  const custom = $('theme-custom-view');
  const gallery = $('theme-gallery-view');
  if (custom) custom.classList.add('hidden');
  if (gallery) gallery.classList.remove('hidden');
  themeState.draft = null;
}

function fillCustomForm() {
  const d = themeState.draft;
  if (!d) return;
  $('custom-name').value = d.name;
  ['bg', 'card', 'accent', 'accent2', 'accent3', 'text'].forEach((key) => {
    const input = $('custom-' + key);
    if (input) input.value = d.colors[key];
  });
  $('custom-head').value = d.head;
  $('custom-ui').value = d.ui;
  $('custom-border').value = d.border;
  $('custom-glow').value = d.glow;
  $('custom-anim').value = d.anim;
  paintCustomPreview();
}

function paintCustomPreview() {
  const d = themeState.draft;
  if (!d) return;
  const wrap = $('custom-preview');
  if (!wrap) return;
  wrap.style.background = 'radial-gradient(120% 90% at 20% 0%, ' + hexToRgba(d.colors.accent, .35) + ', transparent 60%), ' + d.colors.bg;
  wrap.style.borderStyle = d.border;
  wrap.style.borderColor = hexToRgba(d.colors.accent, .6);
  const dot = wrap.querySelector('.cp-dot');
  if (dot) {
    dot.style.background = d.colors.accent;
    dot.style.boxShadow = '0 0 ' + (8 * d.glow) + 'px ' + hexToRgba(d.colors.accent, .8);
  }
  const title = wrap.querySelector('.cp-title');
  if (title) { title.style.fontFamily = d.head; title.style.color = d.colors.text; }
  const card = wrap.querySelector('.cp-card');
  if (card) {
    card.style.background = d.colors.card;
    card.style.borderStyle = d.border;
    card.style.borderColor = hexToRgba(d.colors.accent2, .45);
    card.style.fontFamily = d.ui;
    card.style.color = d.colors.text;
    card.style.boxShadow = '0 0 ' + (10 * d.glow) + 'px ' + hexToRgba(d.colors.accent2, .35);
  }
  wrap.querySelectorAll('.cp-cell').forEach((cell, index) => {
    cell.style.background = d.colors.card;
    cell.style.border = '1px ' + d.border + ' ' + hexToRgba(d.colors.accent, .5);
    cell.style.borderRadius = '8px';
    cell.style.color = index === 0 ? d.colors.accent3 : (index === 4 ? d.colors.accent2 : 'transparent');
  });
}

function readCustomForm() {
  const d = themeState.draft;
  if (!d) return;
  d.name = ($('custom-name').value || 'My theme').slice(0, 32);
  ['bg', 'card', 'accent', 'accent2', 'accent3', 'text'].forEach((key) => { d.colors[key] = $('custom-' + key).value; });
  d.head = $('custom-head').value;
  d.ui = $('custom-ui').value;
  d.border = $('custom-border').value;
  d.glow = Number($('custom-glow').value);
  d.anim = Number($('custom-anim').value);
  d.board.boardColor = d.colors.bg;
  d.board.cellColor = d.colors.card;
  d.board.lineColor = d.colors.accent;
  d.board.glyphColor = d.colors.text;
  d.board.xColor = d.colors.accent3;
  d.board.oColor = d.colors.accent2;
  paintCustomPreview();
}

function saveCustom() {
  readCustomForm();
  const d = themeState.draft;
  const existing = themeState.customs.findIndex((t) => t.id === d.id);
  if (existing >= 0) themeState.customs[existing] = JSON.parse(JSON.stringify(d));
  else themeState.customs.push(JSON.parse(JSON.stringify(d)));
  applyTheme(d.id);
  closeCustom();
  renderGallery();
  renderSaved();
  showThemeToast('Theme saved');
}

function renderSaved() {
  const list = $('theme-saved');
  if (!list) return;
  if (!themeState.customs.length) { list.innerHTML = ''; return; }
  list.innerHTML = themeState.customs.map((t) =>
    '<span class="saved-chip' + (themeState.current === t.id ? ' on' : '') + '" data-saved="' + t.id + '">' +
    '<i style="width:10px;height:10px;border-radius:50%;background:' + t.colors.accent + ';display:inline-block"></i>' +
    t.name +
    '<button data-edit="' + t.id + '" title="Edit">&#9998;</button>' +
    '<button data-del="' + t.id + '" title="Delete">&times;</button></span>').join('');
  list.querySelectorAll('[data-saved]').forEach((chip) => {
    chip.addEventListener('click', (event) => {
      if (event.target.dataset.edit || event.target.dataset.del) return;
      applyTheme(chip.dataset.saved);
      renderGallery();
      renderSaved();
    });
  });
  list.querySelectorAll('[data-edit]').forEach((button) => {
    button.addEventListener('click', () => {
      const theme = themeState.customs.find((t) => t.id === button.dataset.edit);
      if (theme) openCustom(theme);
    });
  });
  list.querySelectorAll('[data-del]').forEach((button) => {
    button.addEventListener('click', () => {
      themeState.customs = themeState.customs.filter((t) => t.id !== button.dataset.del);
      if (themeState.current === button.dataset.del) applyTheme(THEMES[0].id);
      saveThemeState();
      renderGallery();
      renderSaved();
      showThemeToast('Theme deleted');
    });
  });
}

/* ------------------------------------------------------------------- wiring */
function openThemes() {
  closeCustom();
  renderGallery();
  renderSaved();
  themeState.cameFrom = $('room').classList.contains('hidden') ? 'lobby' : 'room';
  $('themes').classList.remove('hidden');
  $('lobby').classList.add('hidden');
  $('room').classList.add('hidden');
  window.scrollTo({ top: 0 });
}

function closeThemes() {
  $('themes').classList.add('hidden');
  const back = themeState.cameFrom === 'room' ? $('room') : $('lobby');
  back.classList.remove('hidden');
}

function showThemeToast(message) {
  const el = $('toast');
  if (!el) return;
  el.textContent = message;
  el.classList.remove('hidden');
  clearTimeout(showThemeToast._timer);
  showThemeToast._timer = setTimeout(() => el.classList.add('hidden'), 1600);
}

function initThemeEngine() {
  loadThemeState();
  applyTheme(themeState.current, { silent: true });

  const openBtn = $('btn-theme');
  if (openBtn) openBtn.addEventListener('click', openThemes);
  const closeBtn = $('theme-close');
  if (closeBtn) closeBtn.addEventListener('click', closeThemes);
  const backBtn = $('custom-back');
  if (backBtn) backBtn.addEventListener('click', closeCustom);
  const saveBtn = $('custom-save');
  if (saveBtn) saveBtn.addEventListener('click', saveCustom);

  const headSelect = $('custom-head');
  const uiSelect = $('custom-ui');
  [headSelect, uiSelect].forEach((select) => {
    if (!select) return;
    select.innerHTML = FONT_CHOICES.map((f) => '<option value=\'' + f[0] + '\'>' + f[1] + '</option>').join('');
  });

  const randBtn = $('custom-random');
  if (randBtn) {
    randBtn.addEventListener('click', () => {
      const pick = () => '#' + Math.floor(Math.random() * 0xffffff).toString(16).padStart(6, '0');
      themeState.draft.colors = { bg: pick(), card: pick(), accent: pick(), accent2: pick(), accent3: pick(), text: '#ffffff' };
      fillCustomForm();
    });
  }

  ['bg', 'card', 'accent', 'accent2', 'accent3', 'text'].forEach((key) => {
    const input = $('custom-' + key);
    if (input) input.addEventListener('input', readCustomForm);
  });
  ['custom-head', 'custom-ui', 'custom-border', 'custom-glow', 'custom-anim'].forEach((id) => {
    const input = $(id);
    if (input) input.addEventListener('input', readCustomForm);
  });

  renderGallery();
  renderSaved();
}

if (document.readyState === 'loading') document.addEventListener('DOMContentLoaded', initThemeEngine);
else initThemeEngine();
