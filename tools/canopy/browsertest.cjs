const {chromium}=require('playwright-core');
const assert=require('node:assert/strict');
const {pathToFileURL}=require('node:url');
(async()=>{
 const browser=await chromium.launch({executablePath:process.env.CHROME||'/usr/bin/google-chrome',args:['--no-sandbox']});
 try{
 for(const [width,height] of [[393,852],[851,393],[1280,828],[360,640],[320,568]]){
  const context=await browser.newContext({hasTouch:true,viewport:{width,height}}),page=await context.newPage();
  const errors=[];page.on('pageerror',err=>errors.push(String(err)));
  page.setDefaultTimeout(4000);
  await page.goto(pathToFileURL(process.argv[2]).href);
  const state=()=>page.evaluate(()=>core.screen());
  const press=async (k,p)=>{await page.locator('[data-k="'+k+'"]').first().tap();if(p!==undefined)assert.equal(await state(),p)};
  const shot=async label=>{if(process.env.PREVIEW_DIR)await page.screenshot({path:process.env.PREVIEW_DIR+'/'+label+'-'+width+'.png'})};
  const layout=async()=>{
   await page.waitForTimeout(100);
   const report=await page.evaluate(()=>{
    let s=document.querySelector('canvas'),box=s.getBoundingClientRect(),list=[...document.querySelectorAll('button')];
    return {scroll:[document.documentElement.scrollWidth,document.documentElement.scrollHeight],
     bounds:[box.left,box.top,box.right,box.bottom],
     trunc:list.filter(b=>b.scrollWidth>b.clientWidth+1).map(b=>b.innerText),
     buttons:list.map(b=>b.getBoundingClientRect()).every(r=>r.bottom<=innerHeight+1&&r.right<=innerWidth+1&&r.left>=0&&r.top>=0)};
   });
   console.log(width,height,report);
   assert(report.scroll[0]<=width&&report.scroll[1]<=height+1);
   assert.deepEqual(report.trunc,[]);assert(report.buttons);assert(report.bounds[0]>=0&&report.bounds[1]>=0&&report.bounds[3]<=height);
  };
  assert.equal(await state(),5);await shot('start');await layout();
  await press('H',7);await press('Z',7);await press('H',5);
  await press('ENTER',0);await press('SPACE',0);
  assert.equal(await page.evaluate(()=>core.stock()),1);
  await page.keyboard.down('Space');await page.waitForTimeout(680);await page.keyboard.up('Space');
  assert(await page.evaluate(()=>core.stock())>=3);
  for(let i=0;i<21;i++)await page.keyboard.press('Space');
  await press('ENTER',0);assert(await page.evaluate(()=>core.balance())>=4200);
  await press('2',1);await press('ENTER',1);
  assert.equal(await page.evaluate(()=>core.crew()),1);
  await press('R',1);await shot('shop');await layout();
  await press('3',2);await press('Q',2);await press('4',3);await press('Z',3);await shot('order');
  await press('5',4);await press('DEL',0);await press('P',6);await press('P',0);await press('V',0);
  await page.reload();assert.equal(await state(),5);
  assert.deepEqual(await page.evaluate(()=>[core.crew(),core.wide()]),[1,1]);
  await page.keyboard.press('Enter');await page.waitForTimeout(1800);await shot('farm');
  assert.equal(await state(),0);assert(await page.evaluate(()=>core.stock())>0);
  assert.deepEqual(errors,[]);await context.close();
 }
 }finally{await browser.close()}
})().catch(err=>{console.error(err);process.exitCode=1});
