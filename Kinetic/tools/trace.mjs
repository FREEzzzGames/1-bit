// Feed the same events to the portable module and to the native C build.
// Compare every state word, framebuffer pixel and sound event.
import fs from 'node:fs';
const {instance:{exports:e}}=await WebAssembly.instantiate(fs.readFileSync('build/kinetic.wasm'), {});
e.__wasm_call_ctors?.();
const out=fs.openSync('build/trace.bin','w');
function step(key=0,x=0,y=0,z=0){
  const tone=e.frame(30720,512,32768,32400,key,x,y,z);
  fs.writeSync(out,new Int32Array([key,x,y,z,tone]));
  fs.writeSync(out,new Uint8Array(e.memory.buffer,30720,2048+32400));
}
step();
for(let m=0;m<4;m++){
 if(m)step(64);
 for(let i=0;i<240;i++){
   let k=0;
   if(i%8===1)k|=1;
   if(i%19===9)k|=2;
   if(i%66===3)k|=128;
   if(i%78===22||i%78===31)k|=512;
   if(i%4===2)k|=32768<<((i>>2)%16);
   step(k|16384,(i*17)%331-165,(i*23)%341-170,(i*43)%401-200);
 }
}
fs.closeSync(out);
