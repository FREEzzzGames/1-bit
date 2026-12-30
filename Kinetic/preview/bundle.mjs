import fs from 'node:fs';
const html=fs.readFileSync('preview/device.html','utf8').replace('@@WASM@@',fs.readFileSync('build/kinetic.wasm').toString('base64'));
fs.writeFileSync('build/KINETIC-Preview.html',html);
