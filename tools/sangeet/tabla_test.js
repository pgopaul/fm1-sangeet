const {Sim}=require('./harness.js');const s=new Sim(process.argv[2]);
s.idle(1500); s.audio=[];
const notes=[36,38,37,41,47,48,42,46];
for(const n of notes){ s.midi([0x90,n,110]); s.render(0.05); s.midi([0x80,n,0]); s.render(1.6); }
const pat=[[38,36],[37,36],[37,36],[38,36],[38,36],[37,36],[37,36],[38,36],[38],[37],[37],[38],[38,36],[37,36],[37,36],[38,36]];
for(let r=0;r<2;r++) for(const st of pat){ for(const n of st) s.midi([0x90,n,st.length>1?115:100]); s.render(0.33); }
console.log('peak', s.wav(process.argv[3]));
