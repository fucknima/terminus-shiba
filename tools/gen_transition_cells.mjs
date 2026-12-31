// tools/gen_transition_cells.mjs — custom in-between poses between the standing
// rig and the sitting / lying poses.  Each SVG is a 64×64 pt cell that
// akamugi_render.py rasterises into the film atlas (groups sit_down/sit_up/
// lie_down/lie_up).  Uses the procedural rig primitives from art/Mugi.
import fs from 'node:fs';
import path from 'node:path';
import {fileURLToPath} from 'node:url';
import {makeRig, xy, sample} from '../art/Mugi/src/model.mjs';
import {pose} from '../art/Mugi/src/motion.mjs';
import {sprite} from '../art/Mugi/src/preview.mjs';

const here = path.dirname(fileURLToPath(import.meta.url));
const outDir = path.join(here, 'akamugi_transitions');
fs.mkdirSync(outDir, {recursive: true});

const stand = makeRig('stand');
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

// sit transition: hindquarters fold under, front legs straighten, torso
// lowers and tilts up, tail drops behind.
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

// lie transition: all four legs fold, belly drops to the ground, chest and
// head stay up until the lounge pose takes over.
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
function svgOf(state) {
  return '<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 64 64" width="64" height="64" '
    + 'stroke-linejoin="round" stroke-linecap="round">'
    + sprite(stand, fakeClip(stand, state), false) + '</svg>\n';
}

const steps = [0.30, 0.55, 0.76, 0.92];
steps.forEach((s, i) => {
  fs.writeFileSync(path.join(outDir, `sit_down_${i}.svg`), svgOf(sitDown(s)));
  fs.writeFileSync(path.join(outDir, `lie_down_${i}.svg`), svgOf(lieDown(s)));
});
console.log('wrote transition SVGs to', outDir);
