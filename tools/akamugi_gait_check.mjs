#!/usr/bin/env node
// tools/akamugi_gait_check.mjs — v7.2 walk/trot/run gait assertions.
//
// Samples art/Mugi/src/motion.mjs pose() for the stand-rig travel clips and checks:
//   * film frames are walk 16 / trot 12 / run 12
//   * every leg's hip-to-foot IK distance stays <= 78.7 units (256-unit artboard)
//   * planted paws travel at constant x speed during stance (+-0.02 units)
//   * stance paws keep their sole flat (world foot rotation 0) at ground y
//   * first/last cycle pose closes (u=1 matches u=0)
// Exit code 1 on any failure.
import {makeRig} from '../art/Mugi/src/model.mjs';
import {films,pose} from '../art/Mugi/src/motion.mjs';

const LIMIT = 78.7;
// Contract v7.2 hard numbers (artboard units unless noted).
export const GAITS = {
  walk: {frames: 16, reach: 24, stance: 0.62, offsets: {hind: 0, fore: 0.25, hindFar: 0.5, foreFar: 0.75}},
  trot: {frames: 12, reach: 28, stance: 0.46, offsets: {hind: 0, hindFar: 0.5, fore: 0.5, foreFar: 0}},
  run:  {frames: 12, reach: 32, stance: 0.30, offsets: {hind: 0, hindFar: 0.12, foreFar: 0.42, fore: 0.56}},
};
const LEGS = ['hind', 'hindFar', 'fore', 'foreFar'];
const fract = x => x - Math.floor(x);
const rad = d => d * Math.PI / 180;

function chain(state, id) {
  const hip = state[id], shin = state[id + 'Shin'], foot = state[id + 'Foot'];
  const top = rad(hip[2]), low = rad(hip[2] + shin[2]);
  const sx = shin[0] * Math.cos(top) - shin[1] * Math.sin(top);
  const sy = shin[0] * Math.sin(top) + shin[1] * Math.cos(top);
  const fx = foot[0] * Math.cos(low) - foot[1] * Math.sin(low);
  const fy = foot[0] * Math.sin(low) + foot[1] * Math.cos(low);
  return {
    hip: [hip[0], hip[1]],
    foot: [hip[0] + sx + fx, hip[1] + sy + fy],
    soleRot: hip[2] + shin[2] + foot[2],
  };
}

const defaults = makeRig('stand').defaults;
const failures = [];
const fail = msg => { failures.push(msg); console.error('FAIL ' + msg); };
const maxIK = {walk: {max: 0, at: ''}, trot: {max: 0, at: ''}, run: {max: 0, at: ''}};

for (const [name, spec] of Object.entries(GAITS)) {
  const film = films.stand?.[name];
  if (!film) { fail(`${name}: missing from films.stand`); continue; }
  if (film[0] !== spec.frames) fail(`${name}: frames ${film[0]} != ${spec.frames}`);
  const n = spec.frames;
  const states = [];
  for (let i = 0; i <= n; i++) states.push(pose('stand', name, i / n, defaults));

  // IK distance: integer frames plus 3 sub-steps per frame for path coverage.
  for (let s = 0; s <= n * 4; s++) {
    const u = s / (n * 4);
    const st = pose('stand', name, u, defaults);
    for (const id of LEGS) {
      const {hip, foot} = chain(st, id);
      const d = Math.hypot(foot[0] - hip[0], foot[1] - hip[1]);
      if (d > maxIK[name].max) maxIK[name] = {max: d, at: `${id}@u=${u.toFixed(4)}`};
      if (d > LIMIT + 1e-9) fail(`${name} ${id} u=${u.toFixed(4)} IK ${d.toFixed(3)} > ${LIMIT}`);
    }
  }

  // Stance: constant x speed, flat sole, fixed ground y. Frame 0..n-1 pairs only.
  const legs = {};
  for (const id of LEGS) {
    const off = spec.offsets[id];
    const expect = -2 * spec.reach / (spec.stance * n);
    const samples = [];
    for (let i = 0; i < n; i++) {
      const a = fract(i / n - off);
      if (a >= spec.stance) continue;
      const {foot, soleRot} = chain(states[i], id);
      samples.push({i, a, x: foot[0], y: foot[1], soleRot});
      if (Math.abs(soleRot) > 1e-6) fail(`${name} ${id} stance f${i} sole roll ${soleRot.toFixed(4)} deg`);
      if (Math.abs(foot[1] - (['hind', 'fore'].includes(id) ? 208 : 203)) > 1e-6)
        fail(`${name} ${id} stance f${i} y ${foot[1].toFixed(3)} left ground`);
    }
    let pairs = 0, worst = 0;
    for (let k = 1; k < samples.length; k++) {
      const a = samples[k - 1], b = samples[k];
      if (b.i !== a.i + 1) continue; // wrap or gap
      if (b.a < a.a) continue;
      const dx = b.x - a.x;
      const err = Math.abs(dx - expect);
      worst = Math.max(worst, err);
      pairs++;
      if (err > 0.02 + 1e-9)
        fail(`${name} ${id} stance f${a.i}->f${b.i} dx ${dx.toFixed(4)} != ${expect.toFixed(4)}`);
    }
    if (pairs < 2) fail(`${name} ${id}: only ${pairs} stance frame pairs checked`);
    legs[id] = {pairs, maxStepErr: worst, stridePt: (2 * spec.reach) / 4};
  }

  // Cycle closure.
  const first = states[0], last = states[n];
  for (const id of Object.keys(defaults)) {
    for (let k = 0; k < 6; k++) {
      if (Math.abs(first[id][k] - last[id][k]) > 1e-6)
        fail(`${name} ${id} opens at u=1 component ${k}: ${first[id][k]} vs ${last[id][k]}`);
    }
  }
  const speed = (2 * spec.reach / 4) / (n / 30);
  console.log(`${name}: ${n}f stride=${(2 * spec.reach / 4).toFixed(1)}pt speed=${speed.toFixed(2)}pt/s ` +
    `maxIK=${maxIK[name].max.toFixed(3)} (${maxIK[name].at}) ` +
    LEGS.map(id => `${id}:${legs[id].pairs} pairs err=${legs[id].maxStepErr.toFixed(5)}`).join(' '));
}

if (failures.length) {
  console.error(`akamugi_gait_check: FAIL (${failures.length})`);
  process.exit(1);
}
console.log(`PASS gait check: max IK ${Math.max(...Object.values(maxIK).map(v => v.max)).toFixed(3)} <= ${LIMIT}`);
