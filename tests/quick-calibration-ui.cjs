// Run the compact phone flow against the standalone demo, never hardware.
const {chromium}=require('playwright')
const assert=require('node:assert/strict')
const {pathToFileURL}=require('node:url')
const path=require('node:path')

;(async()=>{
  const browser=await chromium.launch({executablePath:process.env.CHROME_PATH||undefined})
  try{
    const page=await browser.newPage({viewport:{width:360,height:800},isMobile:true,hasTouch:true})
    page.setDefaultTimeout(6500)
    const issues=[]
    page.on('pageerror',e=>issues.push(String(e)))
    page.on('request',r=>{if(!r.url().startsWith('file:'))issues.push(r.url())})
    const get=url=>page.evaluate(async u=>(await fetch(u)).json(),url)
    const fits=async()=>assert(await page.evaluate(()=>document.documentElement.scrollWidth<=innerWidth))
    const msg=text=>page.waitForFunction(t=>document.getElementById('quickMsg').textContent.includes(t),text)
    const save=async yes=>{
      const dialog=page.waitForEvent('dialog').then(async d=>{
        assert.match(d.message(),/同じ機材/)
        await (yes?d.accept():d.dismiss())
      })
      await Promise.all([dialog,page.click('#quickApply')])
      await msg(yes?'保存しました':'取り消し')
    }
    await page.goto(pathToFileURL(path.join(__dirname,'../docs/demo.html')).href)
    await page.waitForSelector('#start:enabled')
    await page.evaluate(()=>{
      const api=window.fetch
      window.writes=[]
      window.fetch=(url,opt)=>{
        if(opt?.method==='POST')window.writes.push(JSON.parse(opt.body.get('change')))
        return api(url,opt)
      }
    })
    const initial=await get('/plans')
    assert(initial.loadProfile.loadTest)
    assert.equal(initial.loadProfile.steps[0].ms,20000)
    assert.equal(await page.locator('#editPick option[value="10"]').count(),0)
    await page.click('[data-screen=settings]')
    await page.click('#hydro>summary')
    await page.waitForSelector('#freeSource option[value="1"]',{state:'attached'})
    assert(await page.isHidden('#fixed'))
    assert(await page.isHidden('#maxSource'))
    await page.click('#runFree')
    assert.equal(await page.inputValue('#mode'),'8')
    assert(await page.isDisabled('#start'))
    await page.click('#returnCal')
    await page.selectOption('#freeSource','1')
    await page.click('#runLoad')
    assert.equal(await page.inputValue('#mode'),'10')
    assert.match(await page.innerText('#calConsent'),/20秒/)
    assert(await page.isDisabled('#start'))
    assert(!await page.isChecked('#calAck'))
    await page.check('#calAck')
    await page.waitForSelector('#start:enabled')
    await page.click('#start')
    await page.waitForFunction(()=>frame?.owner&&frame.profileId===10&&frame.power===100)
    // Skip the demo's 20-second run and post-shot delay after observing full output.
    await page.evaluate(()=>{
      const clock=performance.now.bind(performance)
      window.jump=21000
      performance.now=()=>clock()+window.jump
    })
    await page.waitForFunction(()=>frame?.post)
    await page.evaluate(()=>{window.jump+=3500})
    await page.waitForFunction(()=>frame?.saved===4&&!frame.rec)
    await page.click('#returnCal')
    assert.equal(await page.inputValue('#freeSource'),'1')
    assert.equal(await page.inputValue('#loadSource'),'4')
    await fits()
    await save(false)
    assert.deepEqual(await get('/plans'),initial)
    await save(true)
    const saved=await get('/plans')
    assert.equal(saved.recipeVersion,3)
    assert(saved.needsCalibration&&!('trialProfile' in saved))
    assert.deepEqual(saved.calibrationProfile,initial.calibrationProfile)
    assert.deepEqual(saved.loadProfile,initial.loadProfile)
    assert.deepEqual(saved.profiles,initial.profiles.map(p=>({...p,steps:p.steps.map(s=>
      ({...s,mode:'trial',...(s.value>4.7?{extended:true}:{})}))})))
    assert.deepEqual(saved.hydraulics,initial.hydraulics)
    assert.deepEqual([saved.trial.source,saved.trial.maxSource,saved.trial.loadSource],[1,1,4])
    assert.equal(saved.trial.hydraulics.pLoad,11.5)
    const valve=await get('/shot?id=1'),load=await get('/shot?id=3')
    await page.selectOption('#freeSource','json')
    await page.selectOption('#loadSource','json')
    const paste=(key,data)=>page.fill('#'+key+'Row textarea',JSON.stringify(data))
    await page.fill('#freeRow textarea','{')
    await paste('load',load)
    await page.click('#quickApply')
    await msg('JSONを確認')
    for(const data of [{...load,stop:'stop'},{...load,partial:true},{...load,count:5},{...load,estimates:true},valve]){
      await paste('free',valve)
      await paste('load',data)
      await page.click('#quickApply')
      await msg('負荷測定の完了')
    }
    assert.deepEqual(await get('/plans'),saved)
    await page.setInputFiles('#loadRow input[type=file]',{
      name:'shot.json',mimeType:'application/json',buffer:Buffer.from(JSON.stringify(load))
    })
    await fits()
    await save(true)
    const imported=await get('/plans')
    assert.deepEqual([imported.trial.source,imported.trial.maxSource,imported.trial.loadSource],['json','json','json'])
    assert.deepEqual(imported.profiles,saved.profiles)
    assert(Math.abs(imported.trial.hydraulics.qLoad-2.1)<.01)
    assert.doesNotMatch(await page.textContent('#trialState'),/#json|#0/)
    const writes=await page.evaluate(()=>window.writes)
    assert.equal(writes.length,2)
    for(const w of writes){
      assert(w.op==='saveTrial'&&w.trialAck===true)
      assert(!JSON.stringify(w).includes('samples'))
    }
    assert.deepEqual(issues,[])
    console.log('Quick calibration OK: reserved measurements, auto-selection, import, rejections and compact save')
  }finally{await browser.close()}
})().catch(e=>{console.error(e);process.exit(1)})
