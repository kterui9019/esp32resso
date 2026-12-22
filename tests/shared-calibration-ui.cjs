// Use the offline demo to represent a controller with a previously saved trial.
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
    const tab=name=>page.click('[data-screen='+name+']')
    const plans=()=>page.evaluate(async()=>await (await fetch('/plans')).json())
    const change=async data=>{
      const rev=(await plans()).rev
      const ok=await page.evaluate(async body=>(await fetch('/plans',{
        method:'POST',body:new URLSearchParams({change:JSON.stringify(body)})
      })).ok,{v:4,rev,...data})
      assert(ok,'demo rejected fixture '+data.op)
      // As with an edit on another phone, wait for the UI to reload the revision.
      await page.waitForFunction(next=>cfg?.rev===next,rev+1)
    }
    const stage=i=>page.locator('#steps article').nth(i)
    const mode=i=>stage(i).locator('select').first()
    const value=i=>stage(i).locator('input[type=number]').first()
    const index=i=>mode(i).evaluate(el=>el.selectedIndex)
    const save=async()=>{
      const rev=(await plans()).rev
      await page.click('#save')
      await page.waitForFunction(next=>cfg?.rev===next,rev+1)
      return plans()
    }
    await page.goto(pathToFileURL(path.join(__dirname,'../docs/demo.html')).href)
    await page.waitForSelector('#start:enabled')
    const initial=await plans(),i=initial.profiles.length
    assert.equal(initial.trialModes,true)
    await page.evaluate(()=>{
      const send=WebSocket.prototype.send
      window.starts=[]
      WebSocket.prototype.send=function(message){
        const cmd=JSON.parse(message)
        if(cmd.cmd==='start')window.starts.push(cmd)
        return send.call(this,message)
      }
    })
    const h={p1:4.8,q1:2.5,u1:55,p2:5.2,q2:4.4,u2:66,pMax:5.5,qMax:6,pLoad:11.73,qLoad:3.2}
    const trial={source:1,maxSource:1,loadSource:3,hydraulics:h}
    await change({op:'saveTrial',trial,trialAck:true})
    await tab('recipes')
    await page.click('#example')
    assert.equal(await index(0),4)
    assert.equal(await value(0).inputValue(),'2')
    await mode(0).selectOption({index:0})
    await mode(0).selectOption('trial')
    assert.match(await stage(0).innerText(),/6\.2/)
    assert(await page.evaluate(()=>document.documentElement.scrollWidth<=innerWidth))
    await value(0).fill('6.3')
    if(await page.isEnabled('#save'))await page.click('#save')
    assert.deepEqual((await plans()).profiles,initial.profiles)
    await value(0).fill('2.7')
    const saved=await save()
    assert.deepEqual(saved.profiles.slice(0,i),initial.profiles)
    assert.deepEqual(saved.hydraulics,initial.hydraulics)
    assert.deepEqual(saved.trial,trial)
    assert.deepEqual(saved.profiles[i].steps.map(s=>[s.mode||'sensor',s.bar,s.value]),[
      ['trial',true,2.7],['sensor',false,0],['sensor',true,9]
    ])
    await page.selectOption('#editPick','2')
    assert.equal(await index(0),0)
    await page.selectOption('#editPick',String(i))
    assert.equal(await index(0),4)
    await page.click('#jump')
    await page.waitForSelector('#trialWarning:visible')
    assert(await page.isDisabled('#start'))
    await page.check('#trialAck')
    await page.waitForSelector('#start:enabled')
    await page.selectOption('#mode','2')
    assert(await page.isHidden('#trialWarning'))
    await page.selectOption('#mode',String(i))
    assert(!await page.isChecked('#trialAck'))
    assert(await page.isDisabled('#start'))
    await page.check('#trialAck')
    await page.click('#start')
    await page.waitForSelector('#estimates:visible')
    await page.waitForFunction(()=>Number(document.getElementById('puck').textContent)>0)
    assert.deepEqual(await page.evaluate(()=>window.starts.map(x=>[x.index,x.rev,x.trialAck])),[[i,saved.rev,true]])
    await page.click('#stop')
    await page.waitForSelector('#tare:enabled')
    await page.click('#tare')
    await page.waitForFunction(()=>Number(document.getElementById('grams').textContent)===0)

    // A regular model may coexist, but it must never silently replace the trial.
    await change({op:'hydraulics',hydraulics:{...h,pLoad:10.5}})
    await tab('recipes')
    await mode(1).selectOption({index:3})
    await value(1).fill('3.5')
    const mixed=await save()
    assert.deepEqual(mixed.profiles[i].steps.map(s=>s.mode||'sensor'),['trial','dynamic','sensor'])
    await page.click('#jump')
    await page.check('#trialAck')
    await page.waitForSelector('#start:enabled')
    await change({op:'saveTrial',trialAck:true,trial:{...trial,hydraulics:{...h,pLoad:8}}})
    assert(!await page.isChecked('#trialAck'))
    if(await page.isVisible('#trialAck')&&await page.isEnabled('#trialAck'))await page.check('#trialAck')
    assert(await page.isDisabled('#start'),'a reduced trial cap must invalidate the 2.7 bar step')
    await change({op:'clearTrial'})
    assert.deepEqual((await plans()).profiles,mixed.profiles)
    assert.equal(await page.inputValue('#mode'),String(i))
    await page.waitForFunction(()=>document.getElementById('reason').textContent.includes('暫定'))
    assert(await page.isDisabled('#start'))
    await page.selectOption('#mode','2')
    await page.waitForSelector('#start:enabled')
    assert.deepEqual(issues,[])
    console.log('Shared calibration OK: editable example, cap, consent, mixed modes, replacement and removal')
  }finally{await browser.close()}
})().catch(e=>{console.error(e);process.exit(1)})
