// Offline phone flow. Advance only the demo's clock, never a physical machine.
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
    const plans=()=>get('/plans')
    const fits=async()=>assert(await page.evaluate(()=>document.documentElement.scrollWidth<=innerWidth))
    const save=async()=>{
      const rev=(await plans()).rev
      await page.click('#save')
      await page.waitForFunction(next=>cfg?.rev===next,rev+1)
      return plans()
    }
    const jump=ms=>page.evaluate(delta=>{window.jumpMs+=delta},ms)
    const target=async(grams,stop)=>{
      const value=await page.textContent('#goal')
      assert.match(value,/目標/)
      assert.equal(Number(value.match(/[0-9.]+/)[0]),grams)
      assert((await page.textContent('#summary')).includes('停止判定 '+stop+' g'))
    }
    await page.goto(pathToFileURL(path.join(__dirname,'../docs/demo.html')).href)
    await page.waitForSelector('#start:enabled')
    await page.evaluate(()=>{
      const send=WebSocket.prototype.send,clock=performance.now.bind(performance)
      window.starts=[]
      window.jumpMs=0
      performance.now=()=>clock()+window.jumpMs
      WebSocket.prototype.send=function(message){
        const cmd=JSON.parse(message)
        if(cmd.cmd==='start')window.starts.push(cmd)
        return send.call(this,message)
      }
    })
    const initial=await plans(),i=initial.profiles.length
    assert.equal(initial.recipeVersion,3)
    for(const id of ['-1','4','8','10']){
      await page.selectOption('#mode',id)
      assert(await page.isHidden('#doseRow'))
    }
    await page.selectOption('#mode','2')
    assert(await page.isVisible('#doseRow'))
    assert.equal(Number(await page.inputValue('#dose')),14)
    assert.equal((await page.textContent('#ratioValue')).replace(/\s/g,''),'1:2')
    await target(28,26.5)
    await fits()
    for(const bad of ['','0','14.11','100.1','1']){
      await page.fill('#dose',bad)
      // Even an otherwise valid 1 g dose would leave only 0.5 g after drip correction.
      assert(await page.isDisabled('#start'),'invalid dose was accepted: '+bad)
    }
    await page.fill('#dose','18')
    await target(36,34.5)
    await page.waitForSelector('#start:enabled')
    assert.deepEqual(await plans(),initial,'changing the dose must not rewrite the profile')

    // Copy the two-stage recipe, with a ratio only on its last stage.
    await page.click('[data-screen=recipes]')
    await page.selectOption('#editPick','2')
    await page.click('#copy')
    assert.equal(await page.inputValue('#finishKind'),'ratio')
    assert.equal(Number(await page.inputValue('#finishGoal')),2)
    await page.fill('#pname','蒸らし 1:2.5')
    for(const bad of ['0','2.555','10.1']){
      await page.fill('#finishGoal',bad)
      await page.click('#save')
      assert.equal((await plans()).rev,initial.rev)
    }
    await page.fill('#finishGoal','2.5')
    await fits()
    const updated=await save(),recipe=updated.profiles[i]
    assert.deepEqual(updated.profiles.slice(0,i),initial.profiles)
    assert.deepEqual(recipe.steps.map(s=>[s.ms,s.ratio||0,s.weight||0]),[[8000,0,0],[40000,2.5,0]])
    await page.selectOption('#editPick','4')
    assert.equal(await page.inputValue('#finishKind'),'weight')
    await page.selectOption('#editPick',String(i))
    assert.equal(await page.inputValue('#finishKind'),'ratio')
    assert.equal(Number(await page.inputValue('#finishGoal')),2.5)
    await page.click('#jump')
    await page.fill('#dose','14.1')
    await page.fill('#grind','あ'.repeat(9))
    assert(await page.isDisabled('#start'))
    await page.fill('#grind','4.25')
    await fits()
    const before=await page.evaluate(()=>Math.floor(Date.now()/1000))
    await target(35.3,33.8)
    await page.click('#start')
    await page.waitForFunction(()=>frame?.owner&&frame.phaseId===0)
    assert(await page.isDisabled('#dose'))
    assert(await page.isDisabled('#grind'))
    assert.deepEqual(await page.evaluate(()=>window.starts.map(s=>[s.index,s.dose,s.recipeVersion])),[[i,14.1,3]])
    assert.deepEqual(await page.evaluate(()=>[frame.dose,frame.goalGrams]),[14.1,35.3])
    await jump(8200)
    await page.waitForFunction(()=>frame?.owner&&frame.phaseId===1&&frame.p>8)
    assert(await page.evaluate(()=>frame.g<33.8))
    await jump(27000)
    await page.waitForFunction(()=>frame?.post&&frame.why==='weight')
    assert(await page.evaluate(()=>frame.g>=33.8&&frame.elapsed<48000))
    await jump(3500)
    await page.waitForFunction(()=>!frame?.rec&&frame.saved===4&&frame.ready)
    const shot=await get('/shot?id=4')
    assert.equal(shot.grind,'4.25')
    assert(shot.started_at>=before && shot.started_at<=await page.evaluate(()=>Math.floor(Date.now()/1000)))
    assert.deepEqual((await get('/shots?summary=1')).at(-1),[4,shot.started_at,shot.stop_ms])
    assert.deepEqual([shot.stop,shot.dose_g,shot.ratio,shot.target_g,shot.stop_g],['weight',14.1,2.5,35.3,33.8])
    assert(await page.isDisabled('#start'),'the cup has not been tared for another shot')

    // A timed preheat has no dose, weight target, or scale/tare requirement.
    await page.click('[data-screen=recipes]')
    await page.selectOption('#editPick',String(i+1))
    assert.equal(await page.inputValue('#finishKind'),'ratio')
    assert.equal(Number(await page.inputValue('#finishGoal')),2)
    await page.selectOption('#finishKind','time')
    assert(await page.isHidden('#finishGoal'))
    await page.fill('#pname','予熱')
    const stage=page.locator('#steps article').first()
    await stage.locator('select').first().selectOption('output')
    await stage.locator('input[type=number]').first().fill('40')
    await stage.locator('input[type=number]').nth(1).fill('3')
    const preheat=(await save()).profiles[i+1]
    assert(preheat.steps.every(s=>!s.ratio&&!s.weight))
    await page.click('#jump')
    assert(await page.isHidden('#doseRow'))
    assert(await page.isHidden('#progress'))
    await page.waitForSelector('#start:enabled')
    await page.click('#start')
    await page.waitForFunction(()=>frame?.owner&&frame.power===40)
    assert(await page.evaluate(()=>!('dose' in window.starts.at(-1))))
    await jump(3200)
    await page.waitForFunction(()=>frame?.post&&frame.why==='done')
    await jump(3500)
    await page.waitForFunction(()=>frame?.saved===5&&!frame.rec)
    const timed=await get('/shot?id=5')
    assert.equal(timed.stop,'done')
    assert(!timed.ratio&&!timed.dose_g&&!timed.target_g)
    assert.deepEqual(issues,[])
    console.log('Ratio UI OK: dose, ratio, rounding, cutoff, history and independent timed preheat')
  }finally{await browser.close()}
})().catch(e=>{console.error(e);process.exit(1)})
