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
    const controls=i=>mode(i).evaluate(el=>[...el.options].map(o=>o.value).sort())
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
    await tab('settings')
    await page.click('#hydro>summary')
    await page.click('#advancedCal>summary')
    await page.click('#capHelp>summary')
    assert.match(await page.innerText('#capReason'),/11\.73.*5\.50/)
    await tab('recipes')
    await page.selectOption('#editPick',String(i))
    assert.equal(await mode(0).inputValue(),'pressure')
    assert.deepEqual(await controls(0),['output','pressure','standard'])
    assert.equal(Number(await value(0).getAttribute('max')),9)
    assert.deepEqual(await stage(0).locator('select').last().evaluate(el=>[...el.options].map(o=>o.value)),['time','weight'])
    assert.equal(await page.locator('#example,#example9,#recipes #capHelp').count(),0)
    // Author preinfusion, rest and calibrated extraction in the regular editor.
    await page.fill('#pname','自作 2 → 9 bar')
    for(const [j,name,control,target,seconds] of [
      [0,'蒸らし','pressure',2,8],[1,'休止','output',0,5],[2,'抽出','pressure',9,30]
    ]){
      if(j)await page.click('#add')
      await stage(j).locator('input').first().fill(name)
      await mode(j).selectOption(control)
      await value(j).fill(String(target))
      await stage(j).locator('input[type=number]').nth(1).fill(String(seconds))
    }
    await stage(2).locator('select').last().selectOption('weight')
    await stage(2).locator('input').last().fill('35')
    const authored=await save()
    assert.deepEqual(authored.profiles[i].steps.map(s=>[s.mode,s.bar,s.value,s.ms,s.weight,!!s.extended]),[
      ['trial',true,2,8000,0,false],['sensor',false,0,5000,0,false],['trial',true,9,30000,35,true]
    ])
    assert.deepEqual(await Promise.all([0,1,2].map(j=>mode(j).inputValue())),['pressure','output','pressure'])
    assert.equal(await stage(2).locator('select').last().inputValue(),'weight')
    assert.equal(Number(await stage(2).locator('input').last().inputValue()),35)
    await mode(2).selectOption('standard')
    assert.deepEqual(await Promise.all([0,1,2].map(j=>mode(j).inputValue())),['pressure','output','standard'])
    assert.equal(await value(0).inputValue(),'2')
    assert(await value(2).isHidden())
    assert(await page.evaluate(()=>document.documentElement.scrollWidth<=innerWidth))
    await value(0).fill('6.3')
    assert.match(await stage(0).locator('.modeInfo').innerText(),/6\.2/)
    assert.notEqual(await value(0).getAttribute('aria-invalid'),'true')
    await value(0).fill('9.1')
    await page.click('#save')
    assert.match(await page.textContent('#status'),/上限/)
    assert.deepEqual((await plans()).profiles,authored.profiles)
    await value(0).fill('2.7')
    const saved=await save()
    assert.deepEqual(saved.profiles.slice(0,i),initial.profiles)
    assert.deepEqual(saved.hydraulics,initial.hydraulics)
    assert.deepEqual(saved.trial,trial)
    assert(!saved.profiles[i].steps.some(s=>s.extended))
    assert.deepEqual(saved.profiles[i].steps.map(s=>[s.mode||'sensor',s.bar,s.value]),[
      ['trial',true,2.7],['sensor',false,0],['sensor',true,9]
    ])
    await mode(2).selectOption('pressure')
    assert.notEqual(await value(2).inputValue(),'9','the old sensor target must not become puck pressure')
    await page.selectOption('#editPick','2')
    assert.equal(await mode(0).inputValue(),'legacy')
    assert.equal(await mode(1).inputValue(),'standard')
    await page.selectOption('#editPick',String(i))
    assert.equal(await mode(0).inputValue(),'pressure')
    await page.click('#jump')
    await page.waitForSelector('#trialWarning:visible')
    assert.match(await page.textContent('#desc'),/通常抽出/)
    assert(await page.isDisabled('#start'))
    await page.check('#trialAck')
    await page.waitForSelector('#start:enabled')
    await page.selectOption('#mode','2')
    assert(await page.isHidden('#trialWarning'))
    await page.selectOption('#mode',String(i))
    assert(!await page.isChecked('#trialAck'))
    assert(await page.isDisabled('#start'))
    await page.check('#trialAck')
    // While pressure builds up, a sensor reading exists but no estimate is available yet.
    await page.evaluate(()=>{
      const meter=document.getElementById('value')
      window.unavailable=[]
      const observer=new MutationObserver(()=>{
        if(!frame?.owner||frame.puckTarget==null)return
        if(frame.puck!=null)observer.disconnect()
        else if(frame.p>0)window.unavailable.push(meter.textContent)
      })
      observer.observe(meter,{childList:true})
    })
    await page.click('#start')
    await page.waitForSelector('#estimates:visible')
    await page.waitForFunction(()=>frame?.puck>0)
    assert.match(await page.textContent('#valueLabel'),/推定|パック/)
    assert(await page.evaluate(()=>document.getElementById('value').textContent===frame.puck.toFixed(2)))
    assert(await page.evaluate(()=>document.getElementById('upstream').textContent===frame.p.toFixed(2)))
    assert.deepEqual(await page.evaluate(()=>[...new Set(window.unavailable)]),['—'])
    assert.deepEqual(await page.evaluate(()=>window.starts.map(x=>[x.index,x.rev,x.trialAck])),[[i,saved.rev,true]])
    await page.click('#stop')
    await page.waitForSelector('#tare:enabled')
    assert.equal(await page.textContent('#valueLabel'),'実測圧')
    await page.click('#tare')
    await page.waitForFunction(()=>Number(document.getElementById('grams').textContent)===0)

    // Convert only the copy's main stage to a 9 bar puck request. The
    // original 9 bar sensor stage must remain independent of the trial.
    await tab('recipes')
    await page.click('#copy')
    await stage(0).locator('button').click()
    await stage(0).locator('button').click()
    assert.equal(await mode(0).inputValue(),'standard')
    await mode(0).selectOption('pressure')
    await value(0).fill('9')
    const high=await save()
    assert.deepEqual(high.profiles[i],saved.profiles[i])
    const request=high.profiles[i+1].steps[0]
    assert.deepEqual([request.mode,request.bar,request.value,request.extended,request.weight],
      ['trial',true,9,true,35])
    await page.selectOption('#editPick',String(i))
    await page.selectOption('#editPick',String(i+1))
    assert.equal(await mode(0).inputValue(),'pressure')
    assert.equal(Number(await value(0).inputValue()),9)
    await page.click('#jump')
    assert(await page.isDisabled('#start'))
    assert(!await page.isChecked('#trialAck'))
    await page.check('#trialAck')
    await page.waitForSelector('#start:enabled')
    await page.click('#start')
    await page.waitForFunction(()=>frame?.owner&&frame.puckTarget===9&&frame.puck!=null&&frame.puck<9&&
      document.getElementById('rangeStatus').textContent.includes('未達'))
    assert.match(await page.innerText('#rangeStatus'),/上限/)
    assert.deepEqual(await page.evaluate(()=>[frame.target,frame.puckTarget,frame.pressureMode]),[13,9,'trial'])
    assert.deepEqual(await page.evaluate(()=>[window.starts.at(-1).index,window.starts.at(-1).trialAck]),[i+1,true])
    assert(await page.evaluate(()=>document.documentElement.scrollWidth<=innerWidth))
    await page.click('#stop')
    await page.waitForSelector('#tare:enabled')
    await page.click('#tare')
    await page.waitForFunction(()=>Number(document.getElementById('grams').textContent)===0)
    await page.selectOption('#mode',String(i))

    // A regular model may coexist, but it must never silently replace the trial.
    await change({op:'hydraulics',hydraulics:{...h,pLoad:10.5}})
    const profile=saved.profiles[i]
    const original={...profile,steps:[
      profile.steps[0],
      {...profile.steps[1],bar:true,mode:'dynamic',value:3.5},
      {...profile.steps[1],bar:true,mode:'sensor',value:4.2,until:4},
      profile.steps[2]
    ]}
    await change({op:'save',i,p:original,trialModes:true})
    await tab('recipes')
    assert.equal(await mode(0).inputValue(),'pressure')
    assert.equal(await mode(1).inputValue(),'legacy')
    assert.equal(await mode(2).inputValue(),'legacy')
    const condition=stage(2).locator('select').last()
    assert.equal(await condition.inputValue(),'until')
    await condition.selectOption('weight')
    assert.equal(await stage(2).locator('input').last().inputValue(),'')
    await condition.selectOption('until')
    const mixed=await save()
    assert.deepEqual(mixed.profiles[i],original,'a round trip must preserve legacy targets and conditions')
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
    await page.selectOption('#mode',String(i+1))
    assert(await page.isDisabled('#start'),'extended target must also require the trial calibration')
    await page.selectOption('#mode','2')
    await page.waitForSelector('#start:enabled')
    // A machine with only a fixed calibration still has just one pressure control.
    await change({op:'hydraulics',hydraulics:{fixed:5}})
    await tab('recipes')
    await page.selectOption('#editPick',String(i+2))
    assert.equal(await mode(0).inputValue(),'pressure')
    assert.deepEqual(await controls(0),['output','pressure','standard'])
    assert.equal(Number(await value(0).getAttribute('max')),9)
    await page.fill('#pname','固定補正テスト')
    await value(0).fill('9')
    assert.equal((await save()).profiles[i+2].steps[0].extended,true)
    await value(0).fill('2.2')
    const fixed=await save()
    assert.equal(fixed.profiles[i+2].steps[0].mode,'fixed')
    assert(!fixed.profiles[i+2].steps[0].extended)
    assert.deepEqual(fixed.profiles[i],original)
    assert.deepEqual(issues,[])
    console.log('Shared calibration OK: 9 bar requested, upstream saturation, estimate, consent, legacy round trip, replacement and removal')
  }finally{await browser.close()}
})().catch(e=>{console.error(e);process.exit(1)})
