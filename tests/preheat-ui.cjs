// Exercise the real page against its offline simulator. Hide all DOT samples
// from the browser, including while running. Never contact a physical pump.
const {chromium}=require('playwright')
const assert=require('node:assert/strict')
const {pathToFileURL}=require('node:url')
const path=require('node:path')

;(async()=>{
  const browser=await chromium.launch({executablePath:process.env.CHROME_PATH||undefined})
  try{
    const page=await browser.newPage({viewport:{width:320,height:720},isMobile:true,hasTouch:true})
    page.setDefaultTimeout(6000)
    const issues=[]
    page.on('pageerror',e=>issues.push(String(e)))
    page.on('request',r=>{if(!r.url().startsWith('file:'))issues.push(r.url())})
    await page.goto(pathToFileURL(path.join(__dirname,'../docs/demo.html')).href)
    await page.waitForSelector('#start:enabled')
    const initial=await page.evaluate(()=>{
      const receive=ws.onmessage,send=ws.send.bind(ws),clock=performance.now.bind(performance)
      window.commands=[]
      window.extraTime=0
      performance.now=()=>clock()+window.extraTime
      ws.send=s=>{commands.push(JSON.parse(s));send(s)}
      ws.onmessage=e=>receive({data:JSON.stringify({...JSON.parse(e.data),ble:'search',link:'scan',g:null,...window.block})})
      return [cfg.rev,frame.id]
    })
    await page.waitForSelector('#start:disabled')
    assert.match(await page.textContent('#reason'),/DOT/)
    await page.selectOption('#mode','-2')
    await page.waitForSelector('#start:enabled')
    assert.equal(await page.textContent('#picked'),'予熱')
    assert.equal(await page.inputValue('#preheatSeconds'),'5')
    assert.match(await page.textContent('#start'),/予熱開始/)
    assert.match(await page.textContent('#fixedGoal'),/100%/)
    for(const id of ['tare','dose','grind','calWarning','manual','useGram','ble','progress'])
      assert(await page.isHidden('#'+id),id)
    assert(await page.evaluate(()=>document.documentElement.scrollWidth<=innerWidth))
    for(const value of ['','0','1.5','31']){
      await page.fill('#preheatSeconds',value)
      assert(await page.isDisabled('#start'),value)
    }
    for(const value of ['1','30','7']){
      await page.fill('#preheatSeconds',value)
      assert(await page.isEnabled('#start'),value)
    }
    // Scale independence does not bypass the pressure or AC interlocks.
    for(const block of [{ready:false,startState:'pressure',p:2.1,instant:2.1},{hz:0}]){
      await page.evaluate(d=>window.block=d,block)
      await page.waitForSelector('#start:disabled')
      await page.evaluate(()=>window.block={})
      await page.waitForSelector('#start:enabled')
    }
    await page.click('#start')
    await page.waitForFunction(()=>frame.owner&&frame.profileId===-2&&frame.power===100)
    assert(await page.isDisabled('#preheatSeconds'))
    assert(await page.isEnabled('#stop'))
    assert.match(await page.textContent('#reason'),/残り/)
    const cmd=await page.evaluate(()=>commands.find(x=>x.cmd==='start'))
    assert.deepEqual([cmd.index,cmd.power,cmd.seconds],[-2,100,7])
    assert(!('dose' in cmd)&&!cmd.grind&&!cmd.calAck)
    assert(!(await page.evaluate(()=>commands.some(x=>x.cmd==='tare'))))
    await page.evaluate(()=>window.extraTime+=7200)
    await page.waitForFunction(()=>!frame.owner&&frame.why==='done'&&frame.power===0)
    assert.deepEqual(await page.evaluate(()=>[cfg.rev,frame.id]),initial)
    assert(await page.evaluate(()=>!frame.rec&&!frame.post&&frame.elapsed>=7000))
    assert.match(await page.textContent('#reason'),/予熱完了/)
    await page.waitForSelector('#start:enabled')
    await page.click('#start')
    await page.waitForFunction(()=>frame.owner&&frame.power===100)
    await page.click('#stop')
    await page.waitForFunction(()=>!frame.owner&&frame.why==='stop'&&frame.power===0)
    await page.waitForSelector('#mode:enabled')
    await page.selectOption('#mode','0')
    await page.waitForFunction(()=>frame.ready)
    assert(await page.isHidden('#preheatTime'))
    assert(await page.isVisible('#tare'))
    assert(await page.isDisabled('#start'))
    assert.match(await page.textContent('#reason'),/DOT/)
    assert.deepEqual(issues,[])
    console.log('Timed preheat UI OK: no scale, validated duration, interlocks, stop, no shot saved')
  }finally{await browser.close()}
})().catch(e=>{console.error(e);process.exit(1)})
