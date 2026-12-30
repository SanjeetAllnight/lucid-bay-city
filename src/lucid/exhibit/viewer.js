'use strict';
const states = JSON.parse(document.getElementById('observations').textContent);
document.getElementById('observations').remove();
const $ = (selector) => document.querySelector(selector);
const all = (selector) => [...document.querySelectorAll(selector)];
const canvas = $('canvas');
const ctx = canvas.getContext('2d');
const backing = document.createElement('canvas');
const offscreen = backing.getContext('2d');
const play = $('#play');
const road = $('#switch');
const range = $('input');
const dial = $('dialog');
const last = states[0].frames.length - 1;
let step = last;
let branch = 0;
let timer = 0;
let selection = null;
const number = new Intl.NumberFormat('en-US');
const formatTime = (n) => String(Math.floor(n / 2)).padStart(2, '0') + (n % 2 ? ':30' : ':00');

// Matched colors in both scenes. Shallow water leaves the paper surface visible.
const stops = [
  [0, 241, 235, 220, 0],
  [7, 215, 234, 227, 0.12],
  [12, 176, 222, 224, 0.34],
  [15, 125, 210, 221, 0.57],
  [22, 66, 195, 216, 0.83],
  [30, 27, 172, 207, 0.92],
  [48, 15, 142, 199, 0.97],
  [75, 16, 101, 179, 0.99],
  [120, 20, 67, 143, 1],
  [170, 15, 42, 91, 1],
];
const palette = new Float32Array(1701 * 4);
for (let i = 1; i < stops.length; i++) {
  const a = stops[i - 1],
    b = stops[i];
  for (let j = a[0] * 10; j <= b[0] * 10; j++) {
    const t = (j / 10 - a[0]) / (b[0] - a[0]);
    for (let k = 0; k < 4; k++) palette[4 * j + k] = a[k + 1] * (1 - t) + b[k + 1] * t;
  }
}
const scalePositions = [0, 15, 30, 75, 170];
$('#bar').style.background =
  'linear-gradient(to right,' +
  stops
    .map(([mm, r, g, b, opacity]) => {
      const i = Math.max(
        1,
        scalePositions.findIndex((s) => s >= mm),
      );
      const offset =
        (i - 1 + (mm - scalePositions[i - 1]) / (scalePositions[i] - scalePositions[i - 1])) * 25;
      const rgb = [r, g, b].map((v, j) =>
        Math.round(v * opacity + [241, 235, 220][j] * (1 - opacity)),
      );
      return 'rgb(' + rgb.join(',') + ') ' + offset + '%';
    })
    .join(',') +
  ')';

async function decode(raw) {
  const img = new Image();
  img.src = 'data:image/webp;base64,' + raw;
  await img.decode();
  const c = document.createElement('canvas');
  c.width = img.width;
  c.height = img.height;
  const context = c.getContext('2d', { willReadFrequently: true });
  context.drawImage(img, 0, 0);
  return context.getImageData(0, 0, c.width, c.height);
}

// Unproject each surface texel through the orthographic camera. Store lookup
// coordinates once so scrubbing only needs four samples per visible point.
async function prepare(state) {
  const [art, field] = await Promise.all([decode(state.model), decode(state.field)]);
  state.model = state.field = null;
  const raw = atob(state.depth);
  const water = new Uint16Array(raw.length / 2);
  for (let i = 0; i < water.length; i++)
    water[i] = raw.charCodeAt(2 * i) + 256 * raw.charCodeAt(2 * i + 1);
  state.depth = water;
  state.bed = Float32Array.from(atob(state.bed), (ch) => ch.charCodeAt(0) / 2);
  const [right, down, , offset] = state.camera;
  const det = right[0] * down[1] - right[1] * down[0];
  const { width: w, height: h } = art;
  const ratio = state.width / w;
  const u = new Float32Array(w * h);
  const v = new Float32Array(w * h);
  const map = field.data;
  const surface = new Uint32Array(w * h);
  let count = 0;
  for (let y = 0; y < h; y++)
    for (let x = 0; x < w; x++) {
      const p = y * w + x;
      const k = 4 * p;
      const cover = map[k + 1];
      if (!cover) continue;
      const z = (map[k] * 127.5) / cover;
      const a = (x + 0.5) * ratio - offset[0],
        b = (y + 0.5) * ratio - offset[1] - down[2] * z;
      const east = (a * down[1] - b * right[1]) / det;
      const north = (b * right[0] - a * down[0]) / det;
      u[p] = Math.min(126.9999, Math.max(0, east * 0.2 + 63.5));
      v[p] = Math.min(126.9999, Math.max(0, north * 0.2 + 63.5));
      map[k + 2] = (map[k + 2] * 255) / cover;
      surface[count++] = p;
    }
  Object.assign(state, {
    art,
    map,
    u,
    v,
    surface: surface.slice(0, count),
    image: new ImageData(art.data.slice(), w, h),
  });
}

function paint(state) {
  const { art, depth, map, u, v, surface, image } = state;
  const out = image.data,
    base = art.data;
  const offset = step * 128 * 128;
  for (let i = 0; i < surface.length; i++) {
    const p = surface[i],
      k = p * 4;
    const x = u[p],
      y = v[p],
      ix = x | 0,
      iy = y | 0;
    const j = offset + iy * 128 + ix,
      f = x - ix,
      g = y - iy;
    const d =
      (depth[j] * (1 - f) + depth[j + 1] * f) * (1 - g) +
      (depth[j + 128] * (1 - f) + depth[j + 129] * f) * g;
    const c = 4 * Math.round(d * 0.1);
    const alpha = (palette[c + 3] * map[k + 1]) / 255;
    const light = (map[k + 2] - 130) * 0.84;
    out[k] = base[k] * (1 - alpha) + alpha * (palette[c] + light);
    out[k + 1] = base[k + 1] * (1 - alpha) + alpha * (palette[c + 1] + light);
    out[k + 2] = base[k + 2] * (1 - alpha) + alpha * (palette[c + 2] + light);
  }
  offscreen.putImageData(image, 0, 0);
  composite();
}

// Downsample the 2x art with an area filter instead of relying on the CSS
// compositor. This keeps road markings and fine contours legible on phones.
function composite() {
  const width = Math.min(
    Math.round(canvas.getBoundingClientRect().width * devicePixelRatio * 1.75),
    backing.width,
  );
  if (!width) return;
  if (canvas.width !== width) {
    canvas.width = width;
    canvas.height = Math.round((width * backing.height) / backing.width);
  }
  ctx.imageSmoothingQuality = 'high';
  ctx.globalCompositeOperation = 'copy';
  ctx.drawImage(backing, 0, 0, canvas.width, canvas.height);
}

function placePins() {
  const compact = window.matchMedia('(max-width:600px)').matches;
  const pins = states[branch].pins;
  const points = all('.point'),
    tags = all('.pin'),
    lines = all('.leaders path');
  pins.forEach(([x, y], i) => {
    const dx = (i ? 1 : -1) * (compact ? 49 : 91);
    const dy = compact ? 207 : i ? 157 : 141;
    points[i].style.left = x * 100 + '%';
    points[i].style.top = y * 100 + '%';
    tags[i].style.left = (x * 1024 + dx) / 10.24 + '%';
    tags[i].style.top = (y * 640 - dy) / 6.4 + '%';
    lines[i].setAttribute(
      'd',
      'M' +
        x * 1024 +
        ' ' +
        y * 640 +
        'v-' +
        (dy - Math.abs(dx) * 0.8) +
        'l' +
        dx +
        ' -' +
        Math.abs(dx) * 0.8,
    );
  });
}

function readPoint() {
  const tag = $('#reading');
  tag.hidden = !selection;
  if (!selection) {
    tag.textContent = '';
    return;
  }
  const [col, row] = selection;
  const mm = states.map((s) => Math.round(s.depth[step * 128 * 128 + 128 * row + col] / 100));
  tag.textContent = 'With road   ' + mm[0] + ' mm\nNo road     ' + mm[1] + ' mm';
  const {
    camera: [r, d, , o],
    width,
    height,
  } = states[branch];
  const x = (col - 63.5) * 5,
    y = (row - 63.5) * 5;
  const z = states[branch].bed[128 * row + col];
  const px = (o[0] + r[0] * x + r[1] * y) / width;
  const rect = canvas.getBoundingClientRect();
  const screenX = rect.left + px * rect.width;
  const margin = tag.offsetWidth / 2 + 8;
  const shift = Math.max(margin - screenX, Math.min(0, innerWidth - margin - screenX));
  tag.style.setProperty('--shift', shift + 'px');
  tag.style.left = px * 100 + '%';
  tag.style.top = 'calc(' + ((o[1] + d[0] * x + d[1] * y + d[2] * z) / height) * 100 + '% - 22px)';
}

function inspect(event) {
  const rect = canvas.getBoundingClientRect();
  const px = Math.floor(((event.clientX - rect.left) * backing.width) / rect.width);
  const py = Math.floor(((event.clientY - rect.top) * backing.height) / rect.height);
  const s = states[branch],
    p = py * backing.width + px;
  if (!s.map[4 * p + 1]) selection = null;
  else {
    const col = Math.round(s.u[p]),
      row = Math.round(s.v[p]);
    selection = selection && selection[0] === col && selection[1] === row ? null : [col, row];
  }
  readPoint();
}

function show(n) {
  step = n;
  const state = states[branch];
  const frame = state.frames[n];
  const area = frame.area;
  const delta = states[1 - branch].frames[n].area - area;
  const other = branch ? 'with' : 'without';
  const comparison =
    number.format(Math.abs(delta)) +
    ' m² ' +
    (delta < 0 ? 'less' : 'more') +
    ' ' +
    other +
    ' the road';
  $('#area').textContent = number.format(area);
  $('#difference').textContent = !n
    ? 'No water yet'
    : delta === 0
      ? 'Same area in both versions'
      : comparison;
  $('#volume').textContent = number.format(frame.volume) + ' m³';
  all('.pin span').forEach((el, i) => (el.textContent = frame.pins[i]));
  $('#clock').textContent = formatTime(n);
  $('#clock').dateTime = 'PT' + n * 30 + 'S';
  range.value = n;
  range.setAttribute('aria-valuetext', formatTime(n) + ' of 15:00');
  $('.timeline').style.setProperty('--pct', (n / last) * 100 + '%');
  paint(state);
  readPoint();
  if (step === last) pause();
  else updatePlay();
}

function announce() {
  const f = states[branch].frames[step];
  $('#summary').textContent =
    $('#scenario').textContent +
    ', ' +
    formatTime(step) +
    '. Downhill ' +
    f.pins[0] +
    ' mm, uphill ' +
    f.pins[1] +
    ' mm. ' +
    f.area +
    ' square metres at least 30 mm deep.';
}

function updatePlay() {
  $('#play span').textContent = timer ? 'Pause' : step === last ? 'Replay' : 'Play';
  $('#playIcon').setAttribute('d', timer ? 'M5 4H10V20H5ZM14 4H19V20H14Z' : 'M6 3 21 12 6 21Z');
}

function pause() {
  clearInterval(timer);
  timer = 0;
  updatePlay();
}

function togglePlay() {
  if (timer) {
    pause();
    announce();
    return;
  }
  if (step === last) show(0);
  timer = setInterval(() => {
    show(step + 1);
    if (step === last) announce();
  }, 20000 / last);
  updatePlay();
}

function changeRoad() {
  branch = 1 - branch;
  $('aside').classList.toggle('absent', Boolean(branch));
  $('#scenario').textContent = branch ? 'Road absent' : 'Raised road';
  $('#switch span').textContent = branch ? 'Restore road' : 'Remove road';
  placePins();
  show(step);
  announce();
}

async function start() {
  await Promise.all(states.map(prepare));
  backing.width = states[0].art.width;
  backing.height = states[0].art.height;
  for (let i = 0; i <= last; i++) {
    const tick = document.createElement('i');
    tick.style.left = (i / last) * 100 + '%';
    if (i % 6 === 0) {
      const label = document.createElement('b');
      label.textContent = formatTime(i);
      tick.append(label);
    }
    $('.marks').append(tick);
  }
  placePins();
  show(last);
  $('#diorama').classList.add('loaded');
  play.disabled = road.disabled = range.disabled = false;
  play.onclick = togglePlay;
  road.onclick = changeRoad;
  range.onpointerdown = pause;
  range.oninput = () => {
    pause();
    show(range.valueAsNumber);
  };
  range.onchange = announce;
  canvas.onclick = inspect;
  canvas.onkeydown = (event) => {
    const arrows = { ArrowLeft: [-1, 0], ArrowRight: [1, 0], ArrowDown: [0, -1], ArrowUp: [0, 1] };
    if (event.key === 'Enter' || event.key === ' ') {
      event.preventDefault();
      selection = selection ? null : [64, 64];
    } else if (arrows[event.key]) {
      event.preventDefault();
      const index = selection || [64, 64];
      selection = arrows[event.key].map((sign, i) =>
        Math.max(0, Math.min(127, index[i] + sign * (event.shiftKey ? 5 : 1))),
      );
    } else return;
    readPoint();
  };
  new ResizeObserver(() => {
    placePins();
    readPoint();
    composite();
  }).observe(canvas);
  document.addEventListener('visibilitychange', () => {
    if (document.hidden) pause();
  });
  document.addEventListener('keydown', (event) => {
    if (dial.open) return;
    if (event.key === 'Escape') {
      selection = null;
      readPoint();
    }
    if (event.code === 'Space' && event.target === document.body) {
      event.preventDefault();
      if (!event.repeat) togglePlay();
    }
  });
  document.addEventListener('pointerdown', (event) => {
    if (selection && event.target !== canvas && !event.target.closest('button,input')) {
      selection = null;
      readPoint();
    }
  });
}

$('#about').onclick = () => {
  pause();
  dial.showModal();
  dial.scrollTop = 0;
};
$('#close').onclick = () => dial.close();
dial.onclick = (event) => {
  if (event.target !== dial) return;
  const rect = dial.getBoundingClientRect();
  if (
    event.clientX < rect.left ||
    event.clientX > rect.right ||
    event.clientY < rect.top ||
    event.clientY > rect.bottom
  )
    dial.close();
};
const expand = $('#expand');
expand.hidden = !document.fullscreenEnabled;
expand.onclick = async () => {
  try {
    if (document.fullscreenElement) await document.exitFullscreen();
    else await document.documentElement.requestFullscreen();
  } catch {
    expand.hidden = true;
  }
};
document.onfullscreenchange = () => {
  const full = !!document.fullscreenElement;
  expand.title = full ? 'Exit fullscreen' : 'Enter fullscreen';
  expand.setAttribute('aria-label', expand.title);
  $('#corners').setAttribute(
    'd',
    full ? 'M9 4v5H4m16 0h-5V4M4 15h5v5m6 0v-5h5' : 'M4 9V4h5m6 0h5v5m0 6v5h-5m-6 0H4v-5',
  );
};
start().catch((err) => {
  console.error(err);
  $('#diorama').textContent =
    'The model could not be decoded. Open the full HTML file in a recent browser.';
});
