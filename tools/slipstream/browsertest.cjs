const {chromium}=require('playwright-core');
const assert=require('node:assert/strict');
const {pathToFileURL}=require('node:url');
(async()=>{
 const browser=await chromium.launch({executablePath:process.env.CHROME||'/usr/bin/google-chrome',args:['--no-sandbox']});
 const failed=[];
 try{
 for(const [width,height] of [[393,852],[850,393],[1366,768],[640,360],[360,640],[320,568]]){
  const c=await browser.newContext({hasTouch:true,viewport:{width,height},isMobile:width<1000});
  let p=await c.newPage(),errors=[];
  p.on('pageerror',err=>{errors.push(String(err));console.error('Page error',err)});
  p.setDefaultTimeout(5800);
  const wait=async cond=>p.waitForFunction(cond);
  const tap=async(k,state)=>{
   await p.locator('button[data-k="'+k+'"]').first().tap();
   if(state!=null)await wait('sim.screen()==='+state);
   await p.waitForTimeout(70);
  };
  const check=async label=>{
   await p.waitForTimeout(100);
   const report=await p.evaluate(()=>{
    let box=document.querySelector('canvas').getBoundingClientRect();
    let buttons=[...document.querySelectorAll('button')];
    return {scroll:[document.documentElement.scrollWidth,document.documentElement.scrollHeight],
     bounds:[box.left,box.top,box.right,box.bottom],
     trunc:buttons.filter(b=>b.scrollWidth>b.clientWidth+1).map(b=>b.innerText),
     buttons:buttons.map(b=>b.getBoundingClientRect()).every(r=>r.bottom<=innerHeight+1&&r.right<=innerWidth+1&&r.left>=0&&r.top>=0)};
   });
   if(process.env.PREVIEW_DIR)await p.screenshot({path:process.env.PREVIEW_DIR+'/'+label+'-'+width+'.png'});
   console.log(width,label,JSON.stringify(report));
   assert(report.scroll[0]<=width+1&&report.scroll[1]<=height+1);
   assert.deepEqual(report.trunc,[]);assert(report.buttons);assert(report.bounds[0]>=0&&report.bounds[1]>=0&&report.bounds[3]<=height);
  };
  try{
   await p.goto(pathToFileURL(process.argv[2]).href);
   await wait('document.querySelectorAll("button").length>0');
   await check('hangar');
   await tap('d');await wait('sim.planesel()===5');
   await tap('q');await tap('enter',1);await check('flight');
   await tap('f');await wait('sim.mode()===1');
   await tap('c');await wait('sim.camera()===1');
   await tap('m',2);await tap('enter',1);await tap('p',3);await tap('h',4);
   await tap('enter',3);await tap('z',0);
   for(let i=0;i<4;i++)await tap('s');
   await wait('sim.task()===4');await tap('enter',1);await tap('f');
   await wait('sim.mode()===1');
   await p.keyboard.down('d');await wait('sim.screen()===5&&sim.result()===1');await p.keyboard.up('d');
   await tap('n',0);await wait('sim.task()===5');await p.waitForTimeout(1000);
   await p.reload();await wait('sim.task()===5');
   assert.deepEqual(errors,[]);
   console.log('Touch inputs, keyboard roll and saved profile OK',width,height);
  }catch(error){console.error(width,error);failed.push(width)}
  finally{await c.close()}
 }
 assert.deepEqual(failed,[]);
 }finally{await browser.close()}
})().catch(err=>{console.error(err);process.exit(1)});
