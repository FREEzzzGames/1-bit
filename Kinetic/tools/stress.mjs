import fs from 'node:fs';
import assert from 'node:assert/strict';
const {instance:{exports:e}}=await WebAssembly.instantiate(fs.readFileSync('build/kinetic.wasm'), {});
e.__wasm_call_ctors?.();
const s=new Int32Array(e.memory.buffer,30720,512),pix=new Uint8Array(e.memory.buffer,32768,32400);
const tail=new Uint8Array(e.memory.buffer,32768+32400);tail.fill(201);
const fence=new Uint8Array(e.memory.buffer,30720-1024,1024);fence.fill(179);
let n=0,seed=1638;
const random=limit=>{seed=(Math.imul(seed,1664525)+1013904223)>>>0;return seed%limit};
function frame(k=0,x=0,y=0,z=0){
 const click=e.frame(30720,512,32768,32400,k,x,y,z);
 assert(click>=0&&click<=3000);
 if(s[3])assert.equal(click,0);
 assert(s[1]>=0&&s[1]<4&&s[2]>=0&&s[2]<6&&s[8]>=0&&s[8]<4);
 assert(s[16]>=0&&s[16]<36000&&Math.abs(s[17])<=7400);
 assert(s[66]>=0&&s[66]<=16);
 assert(s[170]>=0&&s[170]<100000);
 if(s[1]===2&&!s[4]){
  for(let k=80;k<160;k+=4){
   assert(s[k]>=17*64&&s[k]<=117*64&&s[k+1]>=51*64&&s[k+1]<=159*64);
   assert(Math.abs(s[k+2])<1800&&Math.abs(s[k+3])<1800);
  }
 }
 if(n++%50===0){assert(fence.every(v=>v===179));assert(tail.every(v=>v===201));assert(pix.includes(128));}
 return click;
}
const tap=k=>{frame(k);frame()};
frame();for(let i=0;i<6;i++)tap(128);assert.equal(s[2],0);
for(let i=0;i<8;i++){tap(8192);assert.equal(s[13],(i+1)%8);}
tap(512);let phase=s[16];for(let i=0;i<20;i++)frame(1,180,180,500);assert.equal(s[16],phase);tap(512);
for(let i=0;i<10;i++)frame(8,0,0,500);assert(s[17]>6000);
for(let i=0;i<1300;i++)frame();assert.equal(s[17],0);
tap(64);for(let i=0;i<16;++i)tap(32768<<i);
assert.equal(s[66],16);for(let i=0;i<40;i++)frame();assert.equal(s[66],0);
tap(64);for(let i=0;i<6500;i++)frame((i%7===0?2:0)+(i%73<30?1:0),i%700<450?180:-180,i%82<39?180:-180,0);
tap(64);for(let i=0;i<1000;i++)frame(1);assert.equal(s[170],1);
tap(2);assert.equal(s[170],0);
s[170]=99999;tap(1);assert.equal(s[170],0);frame();
for(let i=0;i<8500;i++){
 let k=random(64)|16384;
 if(i%71===0)k|=64;
 if(i%257===0)k|=512;
 if(i%43===0)k|=128;
 if(i%47===0)k|=256;
 if(i%13===0)k|=2048;
 if(i%17===0)k|=8192;
 if(i%4===0)k|=32768<<random(16);
 frame(k,random(600)-300,random(600)-300,random(2000)-1000);
}
assert(fence.every(v=>v===179));assert(tail.every(v=>v===201));
console.log('verified', n, 'frames incl mode changes, edges, holds, overflow, mute, pause, axis transforms, memory guards; heap offset',e.__heap_base.value)
