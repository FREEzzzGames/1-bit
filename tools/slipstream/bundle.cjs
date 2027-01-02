const fs=require('fs');
const tpl=fs.readFileSync(__dirname+'/preview.html','utf8');
if(tpl.split('DATAWASM').length!==2)throw Error('template');
fs.writeFileSync(process.argv[3],tpl.replace('DATAWASM',fs.readFileSync(process.argv[2]).toString('base64')));
