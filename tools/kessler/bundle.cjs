const fs=require('node:fs');
const [wasm,name]=process.argv.slice(2);
const html=fs.readFileSync(__dirname+'/preview.html','utf8');
if (!WebAssembly.validate(fs.readFileSync(wasm))) throw Error('Invalid WebAssembly');
fs.writeFileSync(name,html.replace('@@ENGINE@@',fs.readFileSync(wasm).toString('base64')));
