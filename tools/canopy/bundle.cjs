const fs=require('node:fs');
const tpl=fs.readFileSync(__dirname+'/preview.html','utf8');
const wasm=fs.readFileSync(process.argv[2]);
if(!WebAssembly.validate(wasm))throw Error('WebAssembly validation failed');
fs.writeFileSync(process.argv[3],tpl.replace('CANOPY_WASM_BINARY',wasm.toString('base64')));
