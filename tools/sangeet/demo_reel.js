const {Sim}=require('./harness.js');const fs=require('fs');
const names=JSON.parse(fs.readFileSync('gen/names.json'));
const s=new Sim('out/sangeet.wasm'); s.idle(2500);
// Mute tabla/tanpura in TEENTAAL: we play only track 3 (channel 3) by MIDI with transport stopped.
s.audio=[];
const tour=['SITAR','SITAR+SWAR','SAROD','SANTOOR','SWARMANDAL','VEENA','RUDRA VEEN','SARANGI','ESRAJ','SHEHNAI','BANSURI',
 'HARMONIUM','JAL TARANG','PUNGI BEEN','CLAVIOLINE','HAWAIIAN G','BULBULTRNG','FILM STRNG','ACCORDION','SYNTH SITA'];
const up=[59,62,64,66,67,69,71,72], down=[71,69,67,66,64,62,60];
const order=[];
for (const n of tour) {
  const p=names.findIndex(x=>x.trim()===n); if(p<0) throw n; order.push(p+1+' '+n);
  s.midi([0xC2,p]); s.render(0.2,false);
  const sustained=/SARANGI|ESRAJ|SHEHNAI|BANSURI|HARMONIUM|PUNGI|CLAVIOLINE|FILM STRNG|ACCORDION/.test(n);
  const dur=sustained?0.32:0.26;
  for(const nt of up){ s.midi([0x92,nt,100]); s.render(dur*0.9); s.midi([0x82,nt,0]); s.render(dur*0.1);}
  s.midi([0x92,72,110]); s.render(0.6); s.midi([0x82,72,0]);
  for(const nt of down){ s.midi([0x92,nt,96]); s.render(dur*0.9); s.midi([0x82,nt,0]); s.render(dur*0.1);}
  s.midi([0x92,60,104]); s.render(1.0); s.midi([0x82,60,0]); s.render(1.2);
}
// Tanpura drone alone
const tp=names.findIndex(x=>x.trim()==='TANPURA M'); s.midi([0xC2,tp]); s.render(0.2,false);
for(let r=0;r<2;r++) for(const nt of [55,60,60,48]){ s.midi([0x92,nt,90]); s.render(0.15); s.midi([0x82,nt,0]); s.render(1.0);} s.render(2);
s.wav('shots/tour.wav');
fs.writeFileSync('shots/tour.txt',order.join('\n'));
console.log(order.join(', '));
