// Synthetic shots only. A preview is not permission to save or start a trial.
const {chromium}=require('playwright')
const assert=require('node:assert/strict')
const {pathToFileURL}=require('node:url')
const path=require('node:path')

;(async()=>{
  const browser=await chromium.launch({executablePath:process.env.CHROME_PATH||undefined})
  try {
    const page=await browser.newPage({viewport:{width:360,height:800},isMobile:true,hasTouch:true})
    page.setDefaultTimeout(6500)
    const issues=[]
    page.on('pageerror',e=>issues.push(String(e)))
    page.on('request',r=>{if(!r.url().startsWith('file:'))issues.push(r.url())})
    let answer=null
    page.on('dialog',d=>{
      if(answer===null||d.type()!=='confirm')issues.push(d.message())
      const yes=answer
      answer=null
      return yes?d.accept():d.dismiss()
    })
    const confirm=async(selector,yes)=>{
      answer=yes
      await page.click(selector)
      assert.equal(answer,null,'Missing confirmation for '+selector)
    }
    const text=(id,value)=>page.waitForFunction(([id,value])=>
      document.getElementById(id).textContent.includes(value),[id,value])
    const fits=async()=>assert(await page.evaluate(()=>document.documentElement.scrollWidth<=innerWidth))
    const plans=()=>page.evaluate(async()=>await (await fetch('/plans')).json())
    const writes=()=>page.evaluate(()=>window.trialWrites)
    const starts=()=>page.evaluate(()=>window.trialStarts)
    const trialOption='#mode option[value="9"]'
    await page.goto(pathToFileURL(path.join(__dirname,'../docs/demo.html')).href)
    await page.waitForSelector('#start:enabled')
    assert.equal(await page.locator(trialOption).count(),0)
    await page.click('[data-screen=settings]')
    await page.click('#hydro>summary')
    await page.click('#advancedCal>summary')
    await page.fill('#fixed','4.5')
    await page.click('#saveHydro')
    await text('hydroState','4.50')
    const original=await plans()
    await page.evaluate(()=>{
      const post=window.fetch,send=WebSocket.prototype.send
      window.trialWrites=[]
      window.trialStarts=[]
      window.fetch=(url,opt)=>{
        if(opt?.method==='POST')window.trialWrites.push(JSON.parse(opt.body.get('change')))
        return post(url,opt)
      }
      WebSocket.prototype.send=function(data){
        const cmd=JSON.parse(data)
        if(cmd.cmd==='start')window.trialStarts.push(cmd)
        return send.call(this,data)
      }
    })

    const preview=async()=>{
      await page.selectOption('#calShot','1')
      await page.click('#fitValve')
      await text('fitNotice','反映')
      await page.selectOption('#calShot','3')
      await page.click('#fitLoad')
      await text('trialReadout','#3')
      await page.waitForSelector('#saveTrial:visible:enabled')
    }
    await preview()
    await fits()
    await page.fill('#fixed','5')
    await page.waitForSelector('#trialPanel',{state:'hidden'})
    assert(!await page.isVisible('#saveTrial')||await page.isDisabled('#saveTrial'))
    await preview()
    // Replay and sensitivity controls must not alter the calibration being saved.
    await page.selectOption('#trialShot','2')
    await text('trialReadout','#2')
    await page.fill('#trialReturn','2')
    await confirm('#saveTrial',false)
    assert.deepEqual(await writes(),[])
    assert.deepEqual(await plans(),original)
    await confirm('#saveTrial',true)
    await page.waitForSelector('#trialSaved:visible')
    await text('trialState','#3')
    const saved=await plans()
    assert.deepEqual(await writes(),[{op:'saveTrial',v:4,rev:original.rev,trialAck:true,trial:saved.trial}])
    assert.equal(saved.rev,original.rev+1)
    assert.equal(saved.needsCalibration,true)
    const recipes=cfg=>cfg.profiles.map(p=>({...p,steps:p.steps.map(({mode,extended,...s})=>s)}))
    assert.deepEqual(recipes(saved),recipes(original))
    assert(original.profiles.every(p=>p.steps.every(s=>s.mode==='fixed')))
    assert(saved.profiles.every(p=>p.steps.every(s=>s.mode==='trial')))
    assert.deepEqual(saved.hydraulics,original.hydraulics)
    const {source,maxSource,loadSource,hydraulics}=saved.trial
    assert.deepEqual([source,maxSource,loadSource],[1,1,3])
    assert(!('fixed' in hydraulics))
    assert.equal(hydraulics.pLoad,11.5)
    assert(Math.abs(hydraulics.qLoad-2.1)<.01)
    assert.equal(await page.locator('#editPick option[value="9"]').count(),0)
    assert(!('trialProfile' in saved))
    assert.equal(await page.locator(trialOption+',#openTrial').count(),0)
    // The standard weight-stopped recipe uses the same trial for both pressure phases.
    assert.deepEqual(saved.profiles[4].steps.map(s=>[s.value,s.ms,s.weight,!!s.extended]),[
      [3,8000,0,false],[9,40000,36,true]
    ])
    await page.click('[data-screen=brew]')
    await page.selectOption('#mode','4')
    await page.waitForSelector('#trialWarning:visible')
    assert(await page.isDisabled('#start'))
    await fits()
    await page.check('#trialAck')
    await page.waitForSelector('#start:enabled')
    await page.selectOption('#mode','1')
    await page.selectOption('#mode','4')
    assert(!await page.isChecked('#trialAck'))
    assert(await page.isDisabled('#start'))
    assert.deepEqual(await starts(),[])
    await page.check('#trialAck')
    await page.click('#start')
    await text('stage','パック目標')
    const commands=await starts()
    assert.equal(commands.length,1)
    const {trialAck,index,rev,v,recipeVersion}=commands[0]
    assert.deepEqual([trialAck,index,rev,v,recipeVersion],[true,4,saved.rev,4,2])
    assert.deepEqual(await page.evaluate(()=>[frame.pressureMode,frame.puckTarget]),['trial',3])
    await page.click('#stop')
    await page.waitForSelector('#tare:enabled')
    assert(!await page.isChecked('#trialAck'))
    // The demo adds drips while logging the stop. A second run needs tare and acknowledgement.
    assert(Number(await page.textContent('#grams'))>.3)
    await page.check('#trialAck')
    assert(await page.isDisabled('#start'))
    await page.click('#tare')
    await text('grams','0.0')
    await page.check('#trialAck')
    await page.waitForSelector('#start:enabled')
    await page.click('[data-screen=settings]')
    await confirm('#clearTrial',false)
    assert.deepEqual(await plans(),saved)
    await confirm('#clearTrial',true)
    await page.waitForSelector('#trialSaved',{state:'hidden'})
    assert.deepEqual(await plans(),{...original,rev:saved.rev+1})
    assert.deepEqual((await writes()).map(w=>w.op),['saveTrial','clearTrial'])
    assert.equal((await starts()).length,1)
    assert.deepEqual(issues,[])
    console.log('Shared trial OK: all recipes rebound, consent, weight, stop, reset and fallback to fixed')
  } finally {await browser.close()}
})().catch(e=>{console.error(e);process.exit(1)})
