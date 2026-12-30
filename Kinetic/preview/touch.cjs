const {chromium}=require('playwright-core'),assert=require('node:assert/strict');
const {pathToFileURL}=require('url'),path=require('path');
(async()=>{let br=await chromium.launch({executablePath:'/usr/bin/google-chrome',args:['--no-sandbox','--disable-dev-shm-usage']});try{
let url=pathToFileURL(path.resolve('build/KINETIC-Preview.html')).href;
for(const [width,height] of [[393,852],[1280,790],[360,640],[745,358]]){
const page=await br.newPage({viewport:{width,height},hasTouch:true});
const errors=[];page.on('pageerror',err=>errors.push(err.message));
await page.goto(url);await page.waitForTimeout(100);
const st=i=>page.evaluate(i=>state[i],i);
const snap=async label=>{await page.screenshot({path:'build/d'+width+label+'.png'})};
const tap=(x,y)=>page.locator('canvas').boundingBox().then(r=>page.touchscreen.tap(r.x+r.width*x/135,r.y+r.height*y/240));
const layout=await page.evaluate(()=>[document.documentElement.scrollWidth,document.documentElement.scrollHeight]);
console.log(width,layout,errors);await snap('');
assert(!errors.length);assert.equal(await st(1),0);
await tap(52,100);await page.waitForTimeout(50);assert(await st(17)>100);
await page.locator('#palette').tap();assert.equal(await st(2),1);
await page.locator('#sound').tap();assert.equal(await st(3),1);
await page.getByText('Поп-ит',{exact:true}).tap();await tap(20,56);await tap(51,120);assert.equal(await st(66),2);
await page.keyboard.press('KeyV');await page.waitForTimeout(50);assert.equal(await st(66),3);
await page.locator('#alt').tap();await page.waitForTimeout(50);assert.equal(await st(66),0);
await page.keyboard.press('Tab');await page.waitForTimeout(80);assert.equal(await st(1),2);
await page.locator('#alt').tap();await page.waitForTimeout(80);assert(await st(162)>0);await snap('b');
await page.locator('nav button').nth(3).tap();
await page.locator('#fire').tap();await page.waitForTimeout(80);assert.equal(await st(170),1);
await tap(67,80);await page.waitForTimeout(80);assert.equal(await st(170),2);
await page.locator('#help').tap();assert.equal(await st(4),1);await page.locator('#fire').tap();assert.equal(await st(4),0);
assert(!errors.length);console.log('all input tests passed',width);await page.close();
}
}finally{await br.close()}})().catch(e=>{console.error(e);process.exit(1)});
