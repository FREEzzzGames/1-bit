import fs from 'node:fs';
import assert from 'node:assert/strict';
const {instance:{exports:e}} = await WebAssembly.instantiate(fs.readFileSync('build/kinetic.wasm'), {});
console.log('heap start', e.__heap_base.value, 'memory', e.memory.buffer.byteLength);
assert(e.__heap_base.value <= 30720);
assert.equal(e.memory.buffer.byteLength,65536);
e.__wasm_call_ctors?.();
const s=new Int32Array(e.memory.buffer,30720,512);
const input=(k=0)=>e.frame(30720,512,32768,32400,k,0,0,0);
input();input(1);assert(s[17]>2000);
for(let i=0;i<50;i++) input(2);
assert.equal(s[17],0);
input(4);assert(s[17]<0);
console.log('Wasm spinner checks passed.');
input(64);input();assert.equal(s[1],1);
for (let i=0;i<16;++i) { input((1<<15)<<i);input(); }
assert.equal(s[66],16);
for (let i=0;i<18;i++) input();
assert.equal(s[66],0);
input(64);input();assert.equal(s[1],2);
for(let i=0;i<600;i++){
  e.frame(30720,512,32768,32400,i%57===0?2:i%99<20?1:0,(i%300)-150,(i%180)-90,0);
  for(let n=80;n<160;n+=4) {
    assert(s[n]>=17*64 && s[n]<=117*64);
    assert(s[n+1]>=51*64 && s[n+1]<=159*64);
  }
}
input(64);input();assert.equal(s[1],3);
for(let i=0;i<80;i++)input(1);
assert.equal(s[170],1);
input();input(1);assert.equal(s[170],2);
input(2);assert.equal(s[170],0);
console.log('Pop, auto-flip, 20 bodies and latch checks passed.');
