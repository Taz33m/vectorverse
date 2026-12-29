import { simulate } from './engine.js';

const $ = selector => document.querySelector(selector);
const $$ = selector => Array.from(document.querySelectorAll(selector));
const defaults = { speed: 24, hz: 15, mass: 1, offset: 0, restitution: 1 };
const scenarios = {
  head: defaults,
  fine: { ...defaults, hz: 120 },
  heavy: { ...defaults, mass: 3 },
  glance: { ...defaults, offset: .22 },
  miss: { ...defaults, offset: .46 },
  inelastic: { ...defaults, restitution: .35 },
};
const colors = { a: '#214df0', b: '#ef4b1e' };
const sliders = $$('.slider input');
const timeline = $('#timeline');
const epsilon = 1e-8;
const clamp = (n, min, max) => Math.min(max, Math.max(min, n));
const number = n => (Number(n.toFixed(2)) || 0).toLocaleString('en-US', { maximumFractionDigits: 2 });
const millis = t => number(t * 1000) + ' ms';
let runs, settings, view, duration, time, animation, previousTick, noticeTimer;
let preview = false;

// A run has one collision at most. Sample the two straight segments on either
// side of the reported contact, including the instantaneous velocity change.
function sample(run) {
  const i = run.frames.findLastIndex(f => f.time <= time + epsilon);
  const frame = run.frames[i];
  if (Math.abs(time - frame.time) < epsilon || !run.frames[i + 1]) return frame;
  const hit = run.frames[i + 1].hits[0];
  const after = hit && time + epsilon >= hit.time;
  const current = after ? run.frames[i + 1] : frame;
  const dt = time - (after ? hit.time : frame.time);
  const body = name => {
    const { x, y, vx, vy } = current[name];
    return {
      x: (after ? hit[name + 'x'] : x) + vx * dt,
      y: (after ? hit[name + 'y'] : y) + vy * dt,
      vx, vy,
    };
  };
  return { ...current, a: body('a'), b: body('b') };
}

function outcome(run) {
  const result = run.root.querySelector('.outcome');
  if (run.hit) {
    result.className = 'outcome hit';
    result.innerHTML = '<svg class="icon" viewBox="0 0 24 24" aria-hidden="true"><path d="m4 12 5 5L20 6"/></svg> Hit at <button></button>';
    const jump = result.querySelector('button');
    jump.textContent = millis(run.hit.time);
    jump.title = 'Jump to first impact';
    jump.setAttribute('aria-label', 'Jump to ' + run.name + ' impact at ' + jump.textContent);
    jump.onclick = () => seek(run.hit.time);
  } else if (runs[1].hit) {
    result.className = 'outcome missed';
    result.innerHTML = '<svg class="icon" viewBox="0 0 24 24" aria-hidden="true"><path d="M5 5 19 19M5 19 19 5"/></svg> Missed collision';
  } else {
    result.className = 'outcome';
    result.textContent = 'No collision';
  }
}

function summarize() {
  const [discrete, continuous] = runs.map(run => run.hit);
  if (!continuous) return 'The paths are far enough apart for the disks to pass without a collision.';
  if (!discrete) {
    return settings.restitution === 1
      ? 'Both runs conserve energy and momentum. Only one detects the collision.'
      : 'The discrete check misses the impact and the loss of kinetic energy.';
  }
  const lag = discrete.time - continuous.time;
  if (lag > .000005) return 'Both detect the collision. The discrete check is ' + millis(lag) + ' late.';
  return 'Both methods detect the impact at ' + millis(continuous.time) + '.';
}

// Keep one isotropic metre scale for both plots and for the entire replay.
function layout() {
  const width = runs[0].svg.clientWidth;
  const positions = runs.flatMap(run => run.frames.flatMap(f => [f.a, f.b]));
  const xs = positions.map(b => b.x);
  const ys = positions.map(b => b.y);
  const x0 = Math.min(...xs), x1 = Math.max(...xs);
  const y0 = Math.min(...ys), y1 = Math.max(...ys);
  const arrow = Math.min(60, width * .069);
  const minHeight = width < 540 ? 128 : 166;
  const margin = Math.min(20, width * .035);
  const scale = Math.min(
    (width - 2 * (arrow + margin)) / (x1 - x0 + .4),
    180 / (y1 - y0 + .4)
  );
  const height = Math.ceil(Math.max(minHeight, (y1 - y0 + .4) * scale + 111));
  const x = n => (n - (x0 + x1) / 2) * scale + width / 2;
  const y = n => ((y0 + y1) / 2 - n) * scale + (height - 28) / 2;
  view = { width, height, arrow, x, y, r: .2 * scale };
  const left = (x0 + x1) / 2 - width / (2 * scale);
  const right = left + width / scale;
  const spacing = scale >= 54 ? 1 : 2;
  const base = height - 27;
  let grid = '';
  for (let i = Math.ceil(left * 5); i <= right * 5; i++) {
    const px = x(i / 5);
    const major = i % (5 * spacing) === 0;
    if (major) {
      grid += '<path d="M' + px + ' 4V' + base + '" stroke="#e1e5e9" stroke-dasharray="2 4"/>';
      if (px > 14 && px < width - 36) {
        grid += '<text x="' + px + '" y="' + (base + 16) + '" fill="#65707b">' + i / 5 + '</text>';
      }
    }
    grid += '<path d="M' + px + ' ' + base + 'v-' + (major ? 9 : 4) + '" stroke="#b7bec6"/>';
  }
  grid += '<text x="' + (width - 15) + '" y="' + (base + 16) + '" fill="#65707b">m</text>';
  grid += '<path d="M0 ' + y(0) + 'H' + width + '" stroke="#cfd5dc"/>';
  for (const run of runs) {
    run.svg.setAttribute('height', height);
    run.svg.innerHTML = grid + '<g class="motion"></g>';
    run.motion = run.svg.querySelector('.motion');
  }
  paint();
}

function circle(cx, cy, fill, extra = '') {
  return `<circle cx="${cx}" cy="${cy}" r="${view.r}" fill="${fill}" ${extra}/>`;
}

function trail(run, name, body) {
  const { x, y, r } = view;
  const color = colors[name];
  const path = [];
  let ghosts = '';
  for (const frame of run.frames) {
    if (frame.time >= time - epsilon) break;
    const px = x(frame[name].x), py = y(frame[name].y);
    path.push([px, py]);
    if (path.length === 1 || run.frames.length <= 12) {
      ghosts += circle(px, py, color, `fill-opacity=".06" stroke="${color}" stroke-opacity=".42" stroke-width="1.4"`);
    } else {
      ghosts += `<circle cx="${px}" cy="${py}" r="2" fill="${color}" opacity=".5"/>`;
    }
  }
  if (run.hit && run.hit.time < time) {
    const px = x(run.hit[name + 'x']), py = y(run.hit[name + 'y']);
    ghosts += circle(px, py, 'none', `stroke="${color}" stroke-opacity=".6" stroke-dasharray="3 3"`);
    path.splice(run.frames.findIndex(f => f.hits.length), 0, [px, py]);
  }
  path.push([x(body.x), y(body.y)]);
  const points = path.join(' ');
  return `<polyline points="${points}" fill="none" stroke="${color}" stroke-opacity=".055" stroke-width="${2*r}" stroke-linejoin="round" stroke-linecap="round"/>
    <polyline points="${points}" fill="none" stroke="${color}" stroke-opacity=".6" stroke-dasharray="4 6" stroke-dashoffset="${name === 'a' ? 5 : 0}" stroke-width="1.5"/>` + ghosts;
}

function disk(name, body, other) {
  const { x, y, r, arrow, height, width } = view;
  const px = x(body.x), py = y(body.y);
  const color = colors[name], letter = name.toUpperCase();
  const speed = Math.hypot(body.vx, body.vy);
  const dx = x(other.x) - px, dy = y(other.y) - py;
  const overlap = Math.hypot(dx, dy) < 1.88 * r;
  const outside = r < 8 || overlap;
  let velocity = '';
  if (speed > .001) {
    const angle = Math.atan2(-body.vy, body.vx) * 180 / Math.PI;
    // Keep the arrow clear of the rim even on the last step.
    const ux = body.vx / speed, uy = -body.vy / speed;
    const length = Math.min(clamp(speed / settings.speed, .5, 1) * arrow, 31 / Math.abs(uy));
    // Incoming arrows point into the back of the disk, keeping them clear
    // of the other disk at contact. Outgoing arrows point away from it.
    const approaching = dx * ux + dy * uy > 0;
    const tip = approaching ? -r - 3 : r + length;
    const tail = approaching ? -r - length : r + 3;
    const head = Math.min(10, length * .36);
    velocity = `<g transform="translate(${px} ${py}) rotate(${angle})" stroke="${color}" stroke-width="2.5" stroke-linecap="round" fill="none">
      <path d="M${tail} 0H${tip}m-${head} -${head*.62}L${tip} 0l-${head} ${head*.62}"/>
    </g>`;
  }
  const near = Math.abs(dx) < 94 && Math.abs(dy) < 44;
  const left = dx > 0 || (dx === 0 && name === 'a');
  const oblique = Math.abs(body.vy) > Math.abs(body.vx) * .7 &&
    (left ? px : width - px) > 110;
  const side = oblique ? 57 : near ? (outside ? 45 : 25) : 0;
  const labelX = clamp(px + (left ? -side : side), 47, width - 47);
  const offset = oblique ? 4 : body.y < 0 ? r + 20 : -r - 12;
  const labelY = clamp(py + offset, 14, height - 38);
  const label = (outside ? letter + ' · ' : '') + number(speed) + ' m/s';
  const ink = name === 'a' ? '#1741cc' : '#b7350e';
  return { velocity, shape: circle(px, py, color, overlap ? 'opacity=".68"' : '') +
    (outside ? '' : `<text class="id" x="${px}" y="${py}" style="font-size:${Math.min(r,19)}px" dy=".35em" fill="white">${letter}</text>`) +
    `<text class="stamp" x="${labelX}" y="${labelY}" fill="${ink}">${label}</text>` };
}

function paint() {
  const { x, y } = view;
  for (const run of runs) {
    const { a, b, energy, momentum } = sample(run);
    run.root.querySelector('.energy').textContent = number(energy) + ' J';
    run.root.querySelector('.momentum').textContent = number(momentum) + ' kg·m/s';
    const describe = body => '(' + number(body.x) + ', ' + number(body.y) + ') m, velocity (' +
      number(body.vx) + ', ' + number(body.vy) + ') m/s.';
    run.svg.setAttribute('aria-label', 'Disk A at ' + describe(a) + ' Disk B at ' + describe(b));
    let marker = '';
    const h = run.hit;
    if (h && h.time <= time + epsilon) {
      const cx = x((h.ax + h.bx) / 2), cy = y((h.ay + h.by) / 2);
      const label = settings.offset === 0
        ? `<path d="M0 5v24" stroke="currentColor" stroke-dasharray="2 2"/>
          <text class="stamp" y="41">${millis(h.time)}</text>`
        : '';
      marker = `<g transform="translate(${cx} ${cy})" fill="#08714d">
        <path d="M0 -5 5 0 0 5 -5 0Z" stroke="white"/>${label}</g>`;
    }
    const first = disk('a', a, b), second = disk('b', b, a);
    run.motion.innerHTML = trail(run, 'a', a) + trail(run, 'b', b) +
      first.velocity + second.velocity + marker + first.shape + second.shape;
  }
  timeline.value = time;
  setPosition(timeline);
  timeline.setAttribute('aria-valuetext', millis(time));
  $('#time').textContent = (time * 1000).toFixed(2) + ' ms';
  $('#previous').disabled = time <= epsilon;
  $('#next').disabled = time >= duration - epsilon;
}

function setPosition(input) {
  const fraction = (input.value - input.min) / (input.max - input.min);
  input.style.setProperty('--position', fraction * 100 + '%');
}

function stop() {
  cancelAnimationFrame(animation);
  animation = null;
  $('#play use').setAttribute('href', '#go');
  $('#play').title = preview ? 'Play from start (Space)' : 'Play (Space)';
  $('#play').setAttribute('aria-label', 'Play');
}

function seek(value) {
  preview = false;
  stop();
  time = clamp(value, 0, duration);
  paint();
}

function tick(now) {
  const dt = (now - previousTick) / 1000;
  previousTick = now;
  time = Math.min(time + dt * Number($('#rate').value), duration);
  paint();
  if (time >= duration) stop();
  else animation = requestAnimationFrame(tick);
}

function togglePlay() {
  if (animation) return stop();
  if (preview || time >= duration - epsilon) seek(0);
  $('#play use').setAttribute('href', '#stop');
  $('#play').title = 'Pause (Space)';
  $('#play').setAttribute('aria-label', 'Pause');
  previousTick = performance.now();
  animation = requestAnimationFrame(tick);
}

function step(forward) {
  const frames = runs[0].frames;
  const frame = forward
    ? frames.find(f => f.time > time + epsilon)
    : frames.findLast(f => f.time < time - epsilon);
  seek(frame ? frame.time : forward ? duration : 0);
}

function configure(values, initialTime, showPreview = initialTime == null) {
  preview = showPreview;
  stop();
  settings = { ...values };
  $('#preset').value = Object.keys(scenarios).find(key =>
    Object.keys(settings).every(k => scenarios[key][k] === settings[k])) || 'custom';
  $('#hz input[value="' + settings.hz + '"]').checked = true;
  $('#interval').textContent = millis(1 / settings.hz) + ' per step';
  const units = { speed: ' m/s', mass: ' kg', restitution: '', offset: ' m' };
  for (const input of sliders) {
    input.value = settings[input.id];
    const label = number(Number(input.value)) + units[input.id];
    input.setAttribute('aria-valuetext', label);
    $('output[for="' + input.id + '"]').textContent = label;
    setPosition(input);
  }
  runs = ['discrete', 'continuous'].map((name, i) => {
    const root = $('#' + name);
    const trace = simulate(settings, i === 1);
    const hit = trace.frames.find(f => f.hits.length)?.hits[0];
    return { ...trace, name, root, svg: root.querySelector('.plot'), hit };
  });
  duration = runs[0].duration;
  time = initialTime == null ? runs[0].frames[Math.ceil((runs[0].frames.length - 1) * 2 / 3)].time
    : clamp(initialTime, 0, duration);
  runs.forEach(outcome);
  $('#finding').textContent = summarize();
  timeline.max = duration;
  $('#end').textContent = '/ ' + millis(duration);
  const { frames } = runs[0];
  const stride = Math.ceil(frames.length / 66);
  $('#marks').innerHTML = frames.filter((f, i) => i % stride === 0 || i === frames.length - 1)
    .map(f => `<i style="left:${100 * f.time / duration}%"></i>`).join('') +
    (runs[1].hit ? `<i class="impact" style="left:${100 * runs[1].hit.time / duration}%"></i>` : '');
  layout();
}

async function share() {
  stop();
  const link = new URL(location.protocol === 'file:' ? 'https://taz33m.github.io/vectorverse/' : location.href);
  link.search = new URLSearchParams({ ...settings, t: time, rate: $('#rate').value });
  try {
    await navigator.clipboard.writeText(link.href);
    clearTimeout(noticeTimer);
    $('#notice').textContent = 'Link copied';
    noticeTimer = setTimeout(() => $('#notice').textContent = '', 2400);
  } catch {
    $('#link-text').value = link.href;
    $('#copy-dialog').showModal();
    $('#link-text').select();
  }
}

function download() {
  const rows = ['time_s,body,x_m,y_m,vx_m_s,vy_m_s,kinetic_J,potential_J,total_J,mode,momentum_x_kg_m_s,contacts,first_contact_s'];
  for (const run of runs) {
    for (const f of run.frames) {
      [f.a, f.b].forEach(({ x, y, vx, vy }, i) => {
        rows.push([f.time, i + 1, x, y, vx, vy, f.energy, 0, f.energy, run.name,
          f.momentum, f.hits.length, f.hits[0]?.time ?? ''].join(','));
      });
    }
  }
  const file = new Blob([rows.join('\r\n') + '\r\n'], { type: 'text/csv;charset=utf-8' });
  const link = document.createElement('a');
  link.download = 'vectorverse-' + settings.hz + 'hz.csv';
  link.href = URL.createObjectURL(file);
  link.click();
  setTimeout(() => URL.revokeObjectURL(link.href), 1000);
}

$('#play').onclick = togglePlay;
$('#next').onclick = () => step(true);
$('#previous').onclick = () => step(false);
$('#rewind').onclick = () => seek(0);
timeline.oninput = () => seek(Number(timeline.value));
$('#reset').onclick = () => configure(defaults);
$('#preset').onchange = e => configure(scenarios[e.target.value]);
$('#hz').onchange = e => configure({ ...settings, hz: Number(e.target.value) }, time, preview);
sliders.forEach(input => {
  input.oninput = () => {
    const values = { ...settings, [input.id]: Number(input.value) };
    configure(values, time * settings.speed / values.speed, preview);
  };
});
$('#share').onclick = share;
$('#export').onclick = download;

window.addEventListener('keydown', e => {
  if (e.metaKey || e.ctrlKey || e.altKey || e.target.closest('dialog,select')) return;
  if (e.target !== timeline && e.target.matches('input')) return;
  if (e.code === 'Space' && !e.target.matches('button')) togglePlay();
  else if (e.key === 'ArrowLeft') step(false);
  else if (e.key === 'ArrowRight') step(true);
  else if (e.key === 'Home') seek(0);
  else if (e.key === 'End') seek(duration);
  else return;
  e.preventDefault();
});

function load() {
  const query = new URLSearchParams(location.search);
  const values = { ...defaults };
  const valid = key => query.get(key)?.trim() && Number.isFinite(Number(query.get(key)));
  for (const input of sliders) {
    if (!valid(input.id)) continue;
    input.value = query.get(input.id);
    values[input.id] = Number(input.value);
  }
  if ($$('#hz input').some(input => input.value === query.get('hz'))) values.hz = Number(query.get('hz'));
  if ($$('#rate option').some(option => option.value === query.get('rate'))) $('#rate').value = query.get('rate');
  $('#lab').hidden = $('#notes').hidden = false;
  $('#preset').disabled = $('#share').disabled = $('#export').disabled = false;
  configure(values, valid('t') ? Number(query.get('t')) : undefined);
  new ResizeObserver(() => {
    if (runs[0].svg.clientWidth !== view.width) layout();
  }).observe($('.bench'));
}
load();
