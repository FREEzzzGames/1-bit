const {chromium}=require('playwright-core');
const assert=require('node:assert/strict');
const {pathToFileURL}=require('node:url');
(async()=>{
 const browser=await chromium.launch({executablePath:process.env.CHROME||'/usr/bin/google-chrome',args:['--no-sandbox']});
 try{
 for(const [width,height] of [[393,852],[851,393],[1280,828],[360,640]]){
  const context=await browser.newContext({hasTouch:true,viewport:{width,height}}),page=await context.newPage();
  const errors=[];page.on('pageerror',err=>errors.push(String(err)));
  const base=pathToFileURL(process.argv[2]).href;
  await page.goto(base);
  const state=()=>page.evaluate(()=>core.page());
  const press=async (k,p)=>{await page.locator('[data-k="'+k+'"]').first().tap();if(p!==undefined)assert.equal(await state(),p)};
  const shot=async label=>{if(process.env.PREVIEW_DIR)await page.screenshot({path:process.env.PREVIEW_DIR+'/'+label+'-'+width+'.png'})};
  assert.equal(await state(),0);await shot('start');
  await press('H',6);await press('D',6);await press('H',0);
  await press('ENTER',1);await press('SPACE',3);await shot('shop');await press('ENTER',1);
  await press('ENTER',2);await press('Q',2);await press('F',2);await press('TAB',5);
  await press('TAB',2);await page.keyboard.press('Tab');assert.equal(await state(),5);await press('X',11);await press('ENTER',0);
  await page.waitForTimeout(110);await page.reload();
  await press('ENTER',1);await page.keyboard.press('Backspace');assert.equal(await state(),0);
  await press('A',0);await press('ENTER',1);await press('Q',1);
  await press('SPACE',3);await press('ENTER',1);await press('ENTER',2);
  await page.waitForTimeout(3400);await shot('boss');
  const metrics=await page.evaluate(()=>[document.documentElement.scrollWidth,document.querySelector('#extra').getBoundingClientRect().bottom,document.body.scrollHeight, Array.from(document.querySelectorAll("button")).filter(b=>b.scrollWidth>b.clientWidth+1).map(b=>b.innerText)]);
  console.log({width,height,metrics,errors});
  assert.equal(errors.length,0);assert(metrics[0]<=width);assert(metrics[1]<=height);assert.deepEqual(metrics[3],[]);
  assert.equal(await state(),2);await context.close();
 }
 }finally{await browser.close()}
})().catch(err=>{console.error(err);process.exitCode=1});
