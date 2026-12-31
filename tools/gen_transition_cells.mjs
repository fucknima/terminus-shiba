// tools/gen_transition_cells.mjs — custom cells and in-between poses for the
// film: stand <-> sit / lie transitions, continuous lounge-rig doze/sleep/wake
// cells, and 2-frame vector transitions for every chained action boundary.
// Renders 64×64 pt SVG cells into tools/akamugi_transitions/ for
// akamugi_render.py.  Uses the procedural rig primitives from art/Mugi.
import fs from 'node:fs';
import path from 'node:path';
import {fileURLToPath} from 'node:url';
import {makeRig, xy, sample} from '../art/Mugi/src/model.mjs';
import {pose, films} from '../art/Mugi/src/motion.mjs';
import {sprite} from '../art/Mugi/src/preview.mjs';

const here = path.dirname(fileURLToPath(import.meta.url));
const outDir = path.join(here, 'akamugi_transitions');
fs.mkdirSync(outDir, {recursive: true});

const stand = makeRig('stand');
const sit = makeRig('sit');
const lounge = makeRig('lounge');

function fakeClip(model, state) {
  const tracks = {};
  for (const id of Object.keys(model.defaults)) {
    const [x, y, r, sx, sy, op] = state[id];
    tracks[id] = [[0, x / 4, y / 4, r, sx, sy, op]];
  }
  const visible = [];
  for (const [i, node] of model.nodes.entries()) {
    visible[i] = (node.parent === -1 || visible[node.parent]) &&
      (!node.id || tracks[node.id].some(k => k[6] !== 0));
  }
  return {kind: model.kind, frames: 1, still: 0, tracks, visible};
}
function svgOf(model, state) {
  return '<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 64 64" width="64" height="64" '
    + 'stroke-linejoin="round" stroke-linecap="round">'
    + sprite(model, fakeClip(model, state), false) + '</svg>\n';
}
function writeSvg(name, model, state) {
  fs.writeFileSync(path.join(outDir, name + '.svg'), svgOf(model, state));
}

/* ---------------- stand-rig sit / lie transitions ---------------- */
function setLeg(state, id, hind, far, rootX, rootY, footX, footY, roll = 0) {
  const x = footX - rootX, y = footY - rootY;
  const dist = Math.min(78.95, Math.max(1.05, Math.hypot(x, y)));
  const base = Math.atan2(-x, y);
  const elbow = Math.acos((40 * 40 + dist * dist - 39 * 39) / (80 * dist));
  const top = base + (hind ? -1 : 1) * elbow;
  const lower = Math.atan2(-(x + 40 * Math.sin(top)), y - 40 * Math.cos(top));
  const deg = 180 / Math.PI;
  state[id] = [rootX, rootY, top * deg, 1, 1, 1];
  state[id + 'Shin'] = [0, 40, (lower - top) * deg, 1, 1, 1];
  state[id + 'Foot'] = [0, 39, (roll - lower) * deg, 1, 1, 1];
}
const L = (s, a, b) => a + (b - a) * s;
function sitDown(s) {
  const st = pose('stand', 'stand', 0.0, stand.defaults);
  setLeg(st, 'hind', true, false, L(s, 63, 80), L(s, 133, 176), L(s, 55, 72), 208);
  setLeg(st, 'hindFar', true, true, L(s, 83, 98), L(s, 131, 174), L(s, 96, 106), 203);
  setLeg(st, 'fore', false, false, L(s, 161, 157), L(s, 133, 131), L(s, 160, 150), 208);
  setLeg(st, 'foreFar', false, true, L(s, 183, 178), L(s, 131, 129), L(s, 198, 189), 203);
  st.back[0] += L(s, 0, -7);  st.back[1] += L(s, 0, 44);  st.back[2] += L(s, 0, -18);
  st.chest[0] += L(s, 0, -14); st.chest[1] += L(s, 0, 26); st.chest[2] += L(s, 0, -12);
  st.head[0] += L(s, 0, -8);  st.head[1] += L(s, 0, -12); st.head[2] += L(s, 0, -12);
  st.tail[0] += L(s, 0, -4);  st.tail[1] += L(s, 0, 54);  st.tail[2] += L(s, 0, 30);
  return st;
}
function lieDown(s) {
  const st = pose('stand', 'stand', 0.0, stand.defaults);
  setLeg(st, 'hind', true, false, L(s, 63, 92), L(s, 133, 190), L(s, 55, 84), 208);
  setLeg(st, 'hindFar', true, true, L(s, 83, 108), L(s, 131, 188), L(s, 96, 118), 203);
  setLeg(st, 'fore', false, false, L(s, 161, 174), L(s, 133, 172), L(s, 160, 198), 208);
  setLeg(st, 'foreFar', false, true, L(s, 183, 194), L(s, 131, 170), L(s, 198, 226), 203);
  st.back[0] += L(s, 0, -8);  st.back[1] += L(s, 0, 76);  st.back[2] += L(s, 0, -10);
  st.chest[0] += L(s, 0, -22); st.chest[1] += L(s, 0, 72); st.chest[2] += L(s, 0, -6);
  st.head[0] += L(s, 0, -18); st.head[1] += L(s, 0, 56); st.head[2] += L(s, 0, -8);
  st.tail[0] += L(s, 0, 10);  st.tail[1] += L(s, 0, 50);  st.tail[2] += L(s, 0, -15);
  return st;
}
const steps = [0.30, 0.55, 0.76, 0.92];
steps.forEach((s, i) => {
  writeSvg(`sit_down_${i}`, stand, sitDown(s));
  writeSvg(`lie_down_${i}`, stand, lieDown(s));
});

/* ---------------- lounge-rig doze / sleep / wake cells ---------------- */
function closeEyes(st, closed) {
  for (const side of ['L', 'R']) {
    st['open' + side][5] = Math.max(0.02, 1 - closed);
    st['blink' + side][5] = Math.max(0.02, closed);
    st['gaze' + side][5] = 0;
  }
}
function closeMouth(st) {
  if (st.jaw) st.jaw[5] = 0.05;
  if (st.tongue) st.tongue[5] = 0.05;
}
function dozeState(headDy, headRot, bodySy, closed) {
  const st = pose('lounge', 'lounge', 0.0, lounge.defaults);
  st.head[1] += headDy;
  st.head[2] += headRot;
  st.back[4] *= bodySy;
  st.chest[4] *= bodySy;
  closeEyes(st, closed);
  closeMouth(st);
  return st;
}
const drowsySpecs = [
  [10, 2, 0.995, 0.55], [22, 4, 0.985, 0.85],
  [34, 6, 0.975, 1.0],  [44, 8, 0.965, 1.0]
];
const sleepSpecs = [
  [48, 9, 0.960, 1.0], [50, 9, 0.978, 1.0],
  [48, 10, 0.965, 1.0], [50, 10, 0.950, 1.0]
];
const wakeSpecs = [
  [32, 6, 0.970, 0.80], [22, 4, 0.980, 0.50],
  [12, 2, 0.995, 0.20], [5, 0, 1.0, 0.0]
];
drowsySpecs.forEach((v, i) => writeSvg(`drowsy_${i}`, lounge, dozeState(...v)));
sleepSpecs.forEach((v, i) => writeSvg(`sleep_${i}`, lounge, dozeState(...v)));
wakeSpecs.forEach((v, i) => writeSvg(`wake_${i}`, lounge, dozeState(...v)));

/* ---------------- state registry + vector transitions ---------------- */
const models = {stand, sit, lounge};
function clipState(kind, name, frame) {
  const total = films[kind][name][0];
  return pose(kind, name, frame / total, models[kind].defaults);
}
function customState(name, idx) {
  if (name === 'drowsy') return dozeState(...drowsySpecs[idx]);
  if (name === 'sleep') return dozeState(...sleepSpecs[idx]);
  if (name === 'wake') return dozeState(...wakeSpecs[idx]);
  throw Error('unknown custom ' + name);
}
function blendState(a, b, t) {
  const out = {};
  for (const id of Object.keys(a)) {
    out[id] = a[id].map((v, k) => v + (b[id][k] - v) * t);
  }
  return out;
}
function transition(name, kind, a, b) {
  const stA = a[0] === 'clip' ? clipState(kind, a[1], a[2]) : customState(a[1], a[2]);
  const stB = b[0] === 'clip' ? clipState(kind, b[1], b[2]) : customState(b[1], b[2]);
  for (const [i, t] of [[0, 0.36], [1, 0.68]]) {
    writeSvg(`${name}_${i}`, models[kind], blendState(stA, stB, t));
  }
}
const C = (name, frame) => ['clip', name, frame];
const X = (name, idx) => ['custom', name, idx];

// Sit rig: every chained sit action enters from sit frame 60 (the SIT segment
// end) and returns to sit frame 0.
transition('t_sit_scratch', 'sit', C('sit', 60), C('scratch', 10));
transition('t_scratch_sit', 'sit', C('scratch', 10), C('sit', 0));
transition('t_sit_pet', 'sit', C('sit', 60), C('pet', 0));
transition('t_pet_sit', 'sit', C('pet', 143), C('sit', 0));
transition('t_sit_tilt', 'sit', C('sit', 60), C('tilt', 0));
transition('t_tilt_sit', 'sit', C('tilt', 107), C('sit', 0));
transition('t_sit_beg', 'sit', C('sit', 60), C('beg', 0));
transition('t_beg_sit', 'sit', C('beg', 113), C('sit', 0));
transition('t_sit_wave', 'sit', C('sit', 60), C('wave', 0));
transition('t_wave_sit', 'sit', C('wave', 110), C('sit', 0));
transition('t_sit_smile', 'sit', C('sit', 60), C('smile', 0));
transition('t_smile_sit', 'sit', C('smile', 125), C('sit', 0));
transition('t_sit_lick', 'sit', C('sit', 60), C('lick', 0));
transition('t_lick_sit', 'sit', C('lick', 83), C('sit', 0));

// Lounge rig: lounge/yawn/custom doze/sleep/wake all share one skeleton.
transition('t_lounge_yawn', 'lounge', C('lounge', 86), C('yawn', 10));
transition('t_yawn_drowsy', 'lounge', C('yawn', 118), X('drowsy', 0));
transition('t_drowsy_sleep', 'lounge', X('drowsy', 2), X('sleep', 0));
transition('t_sleep_wake', 'lounge', X('sleep', 3), X('wake', 0));
transition('t_wake_lounge', 'lounge', X('wake', 2), C('lounge', 0));

// Stand rig: stand <-> sniff / bow.
transition('t_stand_sniff', 'stand', C('stand', 0), C('sniff', 2));
transition('t_sniff_stand', 'stand', C('sniff', 131), C('stand', 0));
transition('t_stand_bow', 'stand', C('stand', 0), C('bow', 8));
transition('t_bow_stand', 'stand', C('bow', 98), C('stand', 0));

console.log('wrote transition SVGs to', outDir);
