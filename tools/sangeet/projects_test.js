const {Sim}=require('./harness.js');const fs=require('fs');
const s=new Sim(process.argv[2]); s.idle(1500);
const only = process.argv[3] ? process.argv[3].split(',').map(Number) : [...Array(16).keys()];
const report=[];
for (const i of only) {
  const name=s.str(s.c.sim_factory_name(i));
  const built=s.c.sim_factory_project(i);
  s.audio=[];
  const r=s.c.sim_preset(i);
  s.idle(100);
  const st=new Uint8Array(s.c.memory.buffer,s.c.sim_state(),225).slice();
  const tempo=st[8+10]|(st[8+11]<<8), len=st[209];
  // play: press PLAY if not playing
  if(!st[8+6]) s.button('PLAY');
  const secs = Math.min(14, Math.max(6, 2*len*15/tempo));
  s.render(secs);
  s.button('PLAY');
  s.render(0.8);
  const pk=s.wav(`shots/proj${String(i).padStart(2,'0')}.wav`);
  if (i===0||i===5||i===10) s.png(`shots/proj${i}.png`);
  report.push({i,name,built,load:r,tempo,len,secs:+secs.toFixed(1),peak:+pk.toFixed(2)});
}
console.table(report);
