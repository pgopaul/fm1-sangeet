// Render each DX7 program on track 1 and report loudness/decay/brightness.
'use strict';
const {Sim} = require('./harness.js');
const fs = require('fs');
const names = JSON.parse(fs.readFileSync('gen/names.json'));
const s = new Sim(process.argv[2] || 'out/sangeet.wasm');
s.idle(1500); s.audio = [];
const note = +(process.argv[3] || 60), hold = +(process.argv[4] || 1.2), tail = 1.6;
const out = [];
const only = process.argv[5] ? process.argv[5].split(',').map(Number) : null;
for (let p = 0; p < 128; p++) {
  if (only && !only.includes(p)) continue;
  s.midi([0xC2, p]); s.render(0.3, false); s.audio = [];
  s.midi([0x92, note, 100]); s.render(hold, true); s.midi([0x82, note, 0]); s.render(tail, true);
  const x = []; for (const b of s.audio) for (let i = 0; i < 256; i += 2) x.push((b[i] + b[i + 1]) / 2);
  s.audio = [];
  const sr = 44100, db = v => 20 * Math.log10(v + 1e-9);
  const win = Math.floor(0.05 * sr), env = [];
  for (let i = 0; i + win <= x.length; i += win) { let e = 0; for (let j = i; j < i + win; j++) e += x[j] * x[j]; env.push(Math.sqrt(e / win)); }
  let peak = 0; for (const v of x) peak = Math.max(peak, Math.abs(v));
  const first = env.slice(0, Math.round(0.6 / 0.05)); const rms = Math.sqrt(first.reduce((a, v) => a + v * v, 0) / first.length);
  const top = Math.max(...env); const ti = env.indexOf(top);
  let t20 = null; for (let i = ti; i < env.length; i++) if (env[i] < top * 0.1) { t20 = (i - ti) * 0.05; break; }
  const atEnd = env[Math.round(hold / 0.05) - 1] / top;
  // Brightness: zero-crossing rate proxy on first 0.3 s, normalized by fundamental.
  let zc = 0; const n0 = Math.floor(0.05 * sr), n1 = Math.floor(0.35 * sr);
  for (let i = n0 + 1; i < n1; i++) if ((x[i - 1] < 0) != (x[i] < 0)) zc++;
  const f0 = 440 * Math.pow(2, (note - 69) / 12), zcr = zc / 2 / ((n1 - n0) / sr) / f0;
  const tailEnd = env[env.length - 1] / top;
  out.push({p, name: names[p], peak: +peak.toFixed(3), rmsDb: +db(rms).toFixed(1), attack: +(ti * 0.05).toFixed(2), t20,
    sustain: +atEnd.toFixed(2), bright: +zcr.toFixed(2), tail: +tailEnd.toFixed(3)});
}
fs.writeFileSync(process.argv[6] || 'gen/analysis.json', JSON.stringify(out, null, 1));
for (const r of out) console.log(String(r.p).padStart(3), r.name.padEnd(12), 'pk', r.peak.toFixed(2), 'rms', String(r.rmsDb).padStart(6),
  'atk', r.attack, 't20', r.t20, 'sus', r.sustain, 'zc', r.bright, 'tail', r.tail);
