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
    const change=async (data,expected=true)=>{
      const rev=(await plans()).rev
      const ok=await page.evaluate(async body=>(await fetch('/plans',{
        method:'POST',body:new URLSearchParams({change:JSON.stringify(body)})
      })).ok,{v:4,recipeVersion:3,rev,...data})
      assert.equal(ok,expected,'unexpected demo result for '+data.op)
      if(!expected){
        assert.equal((await plans()).rev,rev)
        return
      }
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
    assert.equal(initial.recipeVersion,3)
    const targets=profiles=>profiles.map(p=>[p.name,p.steps.map(s=>[s.name,s.bar,s.value,s.ramp,s.ms,s.weight||0,s.ratio||0])])
    const basis=(data,mode)=>{
      for(const profile of data.profiles){
        for(const step of profile.steps)assert.equal(step.mode||'sensor',step.bar?mode:'sensor')
      }
    }
    basis(initial,'sensor')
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
    const calibrated=await plans()
    basis(calibrated,'trial')
    assert.deepEqual(targets(calibrated.profiles),targets(initial.profiles))
    assert.equal(calibrated.trialProfile,undefined)
    // The 6 bar endpoint is inside the model, but the ramp starts at 9.
    assert.deepEqual(calibrated.profiles[3].steps.map(s=>!!s.extended),[true,true])
    assert.deepEqual(await page.evaluate(()=>plannedRows(cfg.profiles[3]).map(r=>[r[0],r[5]])),
      [[0,9],[12000,9],[12000,9],[30000,6]])
    assert.equal(await page.locator('#mode option[value="9"]').count(),0)
    // An untouched default follows the same calibration as user recipes.
    await page.selectOption('#mode','2')
    assert.deepEqual(calibrated.profiles[2].steps.map(s=>[s.mode,s.value,s.ms,!!s.extended]),[
      ['trial',3,8000,false],['trial',9,40000,true]
    ])
    assert.deepEqual(await page.locator('#desc > div').evaluateAll(rows=>rows.map(row=>
      [...row.children].map(el=>el.textContent))),[['蒸らし','3 bar','8秒'],['抽出','9 bar','最大40秒']])
    assert.equal(calibrated.profiles[2].steps.at(-1).ratio,2)
    assert(await page.isVisible('#doseRow'))
    await page.waitForSelector('#start:enabled')
    assert.equal(await page.locator('#trialWarning,#trialAck').count(),0)
    assert.match(await page.textContent('#rangeStatus'),/6\.2.*参考値/)
    assert.doesNotMatch(await page.textContent('#rangeStatus'),/13 bar|届かない/)
    await tab('settings')
    await page.click('#hydro>summary')
    await page.click('#advancedCal>summary')
    await page.click('#capHelp>summary')
    assert.match(await page.innerText('#capReason'),/11\.73.*5\.50/)
    assert.doesNotMatch(await page.innerText('#capReason'),/13 bar/)
    await tab('recipes')
    await page.selectOption('#editPick','2')
    for(const j of [0,1]){
      assert.deepEqual(await controls(j),['output','pressure'])
      assert.equal(await mode(j).inputValue(),'pressure')
      assert.equal(Number(await value(j).inputValue()),j===0?3:9)
      assert(await value(j).isEditable())
    }
    await page.selectOption('#editPick',String(i))
    assert.equal(await mode(0).inputValue(),'pressure')
    assert.deepEqual(await controls(0),['output','pressure'])
    assert.equal(Number(await value(0).getAttribute('max')),9)
    assert.deepEqual(await page.locator('#finishKind').evaluate(el=>[...el.options].map(o=>o.value)),['ratio','weight','time'])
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
    await page.locator('#finishKind').selectOption('weight')
    await page.locator('#finishGoal').fill('35')
    const authored=await save()
    assert.deepEqual(authored.profiles[i].steps.map(s=>[s.mode||'sensor',s.bar,s.value,s.ms,s.weight||0,!!s.extended]),[
      ['trial',true,2,8000,0,false],['sensor',false,0,5000,0,false],['trial',true,9,30000,35,true]
    ])
    assert(authored.profiles[i].steps.every(s=>!s.ratio))
    assert.deepEqual(await Promise.all([0,1,2].map(j=>mode(j).inputValue())),['pressure','output','pressure'])
    assert.equal(await page.locator('#finishKind').inputValue(),'weight')
    assert.equal(Number(await page.locator('#finishGoal').inputValue()),35)
    await mode(2).selectOption('output')
    await value(2).fill('65')
    await mode(2).selectOption('pressure')
    assert.equal(await value(2).inputValue(),'9','output and pressure have independent drafts')
    assert.equal(await value(0).inputValue(),'2')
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
    assert.deepEqual(saved.profiles.slice(0,i),calibrated.profiles)
    assert.deepEqual(saved.hydraulics,initial.hydraulics)
    assert.deepEqual(saved.trial,trial)
    assert.deepEqual(saved.profiles[i].steps.map(s=>!!s.extended),[false,false,true])
    assert.deepEqual(saved.profiles[i].steps.map(s=>[s.mode||'sensor',s.bar,s.value]),[
      ['trial',true,2.7],['sensor',false,0],['trial',true,9]
    ])
    await page.selectOption('#editPick','2')
    assert.equal(await mode(0).inputValue(),'pressure')
    assert.equal(await mode(1).inputValue(),'pressure')
    await page.selectOption('#editPick',String(i))
    assert.equal(await mode(0).inputValue(),'pressure')
    await page.click('#jump')
    await page.waitForSelector('#start:enabled')
    assert(await page.isHidden('#doseRow'))
    assert.match(await page.textContent('#desc'),/9 bar/)
    assert.doesNotMatch(await page.textContent('#desc'),/旧・実測|通常抽出|旧設定/)
    await page.selectOption('#mode','2')
    assert(await page.isEnabled('#start'))
    await page.selectOption('#mode',String(i))
    assert(await page.isEnabled('#start'))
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
    assert.deepEqual(await page.evaluate(()=>window.starts.map(x=>[x.index,x.rev,'trialAck' in x,x.recipeVersion])),[[i,saved.rev,false,3]])
    assert(await page.evaluate(()=>!('dose' in window.starts.at(-1))))
    await page.click('#stop')
    await page.waitForSelector('#tare:enabled')
    assert.equal(await page.textContent('#valueLabel'),'実測圧')
    await page.click('#tare')
    await page.waitForFunction(()=>Number(document.getElementById('grams').textContent)===0)

    // A copy that starts directly at 9 bar must keep the same target and weight stop.
    await tab('recipes')
    await page.click('#copy')
    await stage(0).locator('button').click()
    await stage(0).locator('button').click()
    assert.equal(await mode(0).inputValue(),'pressure')
    assert.equal(Number(await value(0).inputValue()),9)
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
    await page.waitForSelector('#start:enabled')
    await page.click('#start')
    await page.waitForFunction(()=>frame?.owner&&frame.puckTarget===9&&frame.puck!=null&&frame.puck<9&&
      document.getElementById('rangeStatus').textContent.includes('未達'))
    assert.match(await page.innerText('#rangeStatus'),/出力上限 100%/)
    const active=await page.evaluate(()=>frame)
    assert.deepEqual([active.power,active.puckTarget,active.pressureMode],[100,9,'trial'])
    assert(active.target>13 && active.target===9+active.drop)
    assert.deepEqual(await page.evaluate(()=>[window.starts.at(-1).index,'trialAck' in window.starts.at(-1)]),[i+1,false])
    assert(await page.evaluate(()=>document.documentElement.scrollWidth<=innerWidth))
    await page.click('#stop')
    await page.waitForSelector('#tare:enabled')
    assert(await page.evaluate(async()=>((await (await fetch('/shot?id='+frame.saved)).json()).max_upstream_target_bar)>13))
    await page.click('#tare')
    await page.waitForFunction(()=>Number(document.getElementById('grams').textContent)===0)
    await page.selectOption('#mode',String(i))

    // A stale editor cannot replace the global pressure basis or restore
    // a sensor-based exit condition. The unchanged revision keeps both tabs in sync.
    const profile=high.profiles[i]
    const invalid=patch=>({...profile,steps:[{...profile.steps[0],...patch},...profile.steps.slice(1)]})
    await change({op:'save',i,p:profile,recipeVersion:undefined},false)
    await change({op:'save',i,p:profile,recipeVersion:2},false)
    for(const patch of [{mode:'sensor'},{mode:'dynamic'},{until:3}]){
      await change({op:'save',i,p:invalid(patch)},false)
    }
    assert.deepEqual((await plans()).profiles,high.profiles)

    // Changes on another phone rebind every profile without changing the recipe.
    await change({op:'hydraulics',hydraulics:{...h,pLoad:10.5}})
    basis(await plans(),'trial')
    await page.waitForSelector('#start:enabled')
    await change({op:'saveTrial',trialAck:true,trial:{...trial,hydraulics:{...h,pLoad:8}}})
    const tighter=await plans()
    assert.equal(tighter.profiles[i].steps[0].extended,true)
    assert.deepEqual(targets(tighter.profiles),targets(high.profiles))
    await page.waitForSelector('#start:enabled')
    await change({op:'clearTrial'})
    const normal=await plans()
    basis(normal,'dynamic')
    assert.deepEqual(targets(normal.profiles),targets(high.profiles))
    assert.equal(await page.inputValue('#mode'),String(i))
    assert(!normal.profiles[i].steps[0].extended)
    assert.equal(normal.profiles[i].steps[2].extended,true)
    await page.waitForSelector('#start:enabled')
    // The sensor range is checked again after calibration changes, before a shot can start.
    await change({op:'hydraulics',hydraulics:{...h,pMax:7.1}})
    assert(await page.isDisabled('#start'))
    assert.match(await page.textContent('#reason'),/センサー.*16 bar/)
    await change({op:'hydraulics',hydraulics:{...h,pLoad:13.1}},false)

    // Clearing the last calibration must never silently turn a puck target
    // back into raw sensor pressure, including on untouched defaults.
    await change({op:'hydraulics',hydraulics:{}})
    const missing=await plans()
    assert.equal(missing.needsCalibration,true)
    assert.deepEqual(targets(missing.profiles),targets(high.profiles))
    for(const id of [i,i+1,2]){
      await page.selectOption('#mode',String(id))
      assert(await page.isDisabled('#start'))
      assert.match(await page.textContent('#reason'),/校正/)
    }
    // A machine with only a fixed calibration still has just one pressure control.
    await change({op:'hydraulics',hydraulics:{fixed:5}})
    await page.waitForSelector('#start:enabled')
    basis(await plans(),'fixed')
    await tab('recipes')
    await page.selectOption('#editPick',String(i+2))
    assert.equal(await mode(0).inputValue(),'pressure')
    assert.deepEqual(await controls(0),['output','pressure'])
    assert.equal(Number(await value(0).getAttribute('max')),9)
    await page.fill('#pname','固定補正テスト')
    await value(0).fill('9')
    assert(!('extended' in (await save()).profiles[i+2].steps[0]))
    await value(0).fill('2.2')
    const fixed=await save()
    assert.equal(fixed.profiles[i+2].steps[0].mode,'fixed')
    assert(!fixed.profiles[i+2].steps[0].extended)
    assert.deepEqual(targets(fixed.profiles.slice(0,i+2)),targets(high.profiles))
    await tab('brew')
    await page.selectOption('#mode','3')
    await change({op:'hydraulics',hydraulics:{fixed:7.1}})
    assert(await page.isDisabled('#start'))
    assert.match(await page.textContent('#reason'),/センサー.*16 bar/)
    await change({op:'save',i:3,p:fixed.profiles[3]},false)
    await change({op:'hydraulics',hydraulics:{fixed:7}})
    await page.waitForSelector('#start:enabled')
    await change({op:'hydraulics',hydraulics:{fixed:5}})
    await page.click('#start')
    await page.waitForFunction(()=>frame?.owner&&frame.pressureMode==='fixed'&&frame.puckTarget===9)
    assert.deepEqual(await page.evaluate(()=>[frame.target,frame.drop,frame.power]),[14,5,100])
    await page.click('#stop')
    assert.deepEqual(issues,[])
    console.log('Shared calibration OK: 9 bar plus loss, sensor range, output limit, default and custom recipes, calibration replacement and removal')
  }finally{await browser.close()}
})().catch(e=>{console.error(e);process.exit(1)})
