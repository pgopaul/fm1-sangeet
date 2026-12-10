// Headless driver for the FM1 simulator wasm: buttons, keys, encoders, audio and LCD capture.
'use strict';
const fs = require('fs'), zlib = require('zlib');
const BTN = {OCT_DOWN:0, OCT_UP:1, FX:2, SCL:3, ENV:4, LFO:5, EDIT:6, GLO:7, HOME:8, SAVE:9, ARP:10, SEQ:11, PLAY:12, REC:13};
class Sim {
  constructor(wasmPath) {
    this.c = new WebAssembly.Instance(new WebAssembly.Module(fs.readFileSync(wasmPath)), {}).exports;
    this.c._initialize(); this.c.sim_boot(1); this.audio = [];
  }
  render(seconds, keep = true) {
    const blocks = Math.ceil(seconds * 44100 / 128);
    for (let b = 0; b < blocks; b++) {
      const at = this.c.sim_render();
      if (keep) this.audio.push(new Float32Array(this.c.memory.buffer, at, 256).slice());
    }
  }
  idle(ms = 60) { this.render(ms / 1000, true); }
  button(name, ms = 60) { const i = BTN[name]; this.c.sim_control(0, i, 1); this.idle(ms); this.c.sim_control(0, i, 0); this.idle(ms); }
  hold(name, on) { this.c.sim_control(0, BTN[name], on ? 1 : 0); this.idle(30); }
  key(i, ms = 300) { this.c.sim_control(1, i, 1); this.idle(ms); this.c.sim_control(1, i, 0); this.idle(30); }
  keyDown(i, on) { this.c.sim_control(1, i, on ? 1 : 0); this.idle(20); }
  enc(i, d) { this.c.sim_control(2, i, d); this.idle(40); }
  midi(bytes) { new Uint8Array(this.c.memory.buffer, this.c.sim_file(), bytes.length).set(bytes); return this.c.sim_midi(bytes.length); }
  wav(path) {
    const n = this.audio.length * 128, buf = Buffer.alloc(44 + n * 4);
    buf.write('RIFF', 0); buf.writeUInt32LE(36 + n * 4, 4); buf.write('WAVEfmt ', 8);
    buf.writeUInt32LE(16, 16); buf.writeUInt16LE(1, 20); buf.writeUInt16LE(2, 22);
    buf.writeUInt32LE(44100, 24); buf.writeUInt32LE(44100 * 4, 28); buf.writeUInt16LE(4, 32); buf.writeUInt16LE(16, 34);
    buf.write('data', 36); buf.writeUInt32LE(n * 4, 40);
    let o = 44, peak = 0;
    for (const blk of this.audio) for (let i = 0; i < 256; i++) {
      const v = Math.max(-1, Math.min(1, blk[i])); peak = Math.max(peak, Math.abs(v));
      buf.writeInt16LE(Math.round(v * 32767), o); o += 2;
    }
    fs.writeFileSync(path, buf); this.audio = []; return peak;
  }
  png(path) {
    const px = new Uint16Array(this.c.memory.buffer, this.c.sim_pixels(), 240 * 240);
    const raw = Buffer.alloc(240 * (1 + 240 * 3));
    for (let y = 0; y < 240; y++) {
      raw[y * 721] = 0;
      for (let x = 0; x < 240; x++) {
        const v = px[y * 240 + x], o = y * 721 + 1 + x * 3;
        raw[o] = ((v >> 11) & 31) * 255 / 31; raw[o + 1] = ((v >> 5) & 63) * 255 / 63; raw[o + 2] = (v & 31) * 255 / 31;
      }
    }
    const crcTable = [...Array(256)].map((_, n) => { let c = n; for (let k = 0; k < 8; k++) c = c & 1 ? 0xedb88320 ^ (c >>> 1) : c >>> 1; return c >>> 0; });
    const crc = b => { let c = 0xffffffff; for (const x of b) c = crcTable[(c ^ x) & 255] ^ (c >>> 8); return (c ^ 0xffffffff) >>> 0; };
    const chunk = (t, d) => { const l = Buffer.alloc(4); l.writeUInt32BE(d.length); const td = Buffer.concat([Buffer.from(t), d]); const cc = Buffer.alloc(4); cc.writeUInt32BE(crc(td)); return Buffer.concat([l, td, cc]); };
    const ihdr = Buffer.alloc(13); ihdr.writeUInt32BE(240, 0); ihdr.writeUInt32BE(240, 4); ihdr[8] = 8; ihdr[9] = 2;
    fs.writeFileSync(path, Buffer.concat([Buffer.from([137, 80, 78, 71, 13, 10, 26, 10]), chunk('IHDR', ihdr), chunk('IDAT', zlib.deflateSync(raw)), chunk('IEND', Buffer.alloc(0))]));
  }
  str(at, n = 64) { const b = new Uint8Array(this.c.memory.buffer, at, n); let s = ''; for (const x of b) { if (!x) break; s += String.fromCharCode(x); } return s; }
}
module.exports = {Sim, BTN};
