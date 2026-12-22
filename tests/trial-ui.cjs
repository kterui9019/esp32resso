// Compare the demo's two synthetic load shots without applying the candidate.
const {chromium}=require('playwright')
const assert=require('node:assert/strict')
const {pathToFileURL}=require('node:url')
const path=require('node:path')

;(async()=>{
  const browser=await chromium.launch({executablePath:process.env.CHROME_PATH||undefined})
  try {
    const page=await browser.newPage({viewport:{width:360,height:800},isMobile:true,hasTouch:true})
    page.setDefaultTimeout(5000)
    const issues=[]
    page.on('pageerror',e=>issues.push(String(e)))
    page.on('request',r=>{if(!r.url().startsWith('file:'))issues.push(r.url())})
    page.on('dialog',async d=>{issues.push(d.message());await d.dismiss()})
    const text=(id,value)=>page.waitForFunction(([id,value])=>
      document.getElementById(id).textContent.includes(value),[id,value])
    const fields=()=>page.locator('#valveData input,#loadData input,#fixed').evaluateAll(
      xs=>Object.fromEntries(xs.map(x=>[x.id,x.value])))
    const fits=async()=>assert(await page.evaluate(()=>document.documentElement.scrollWidth<=innerWidth))
    await page.goto(pathToFileURL(path.join(__dirname,'../docs/demo.html')).href)
    await page.waitForSelector('#start:enabled')
    await page.evaluate(()=>{
      const original=window.fetch
      window.writes=[]
      window.fetch=(url,opt)=>{
        if(opt?.method&&opt.method!=='GET')window.writes.push([opt.method,url])
        return original(url,opt)
      }
    })
    await page.click('[data-screen=settings]')
    await page.click('#hydro>summary')
    await page.click('#advancedCal>summary')
    await page.selectOption('#calShot','1')
    await page.click('#fitValve')
    await text('fitNotice','反映')
    const before=await fields()
    assert.equal(before.pLoad,'')
    assert.equal(before.qLoad,'')
    await page.selectOption('#calShot','3')
    await page.click('#fitLoad')
    await text('fitNotice','8秒')
    await page.waitForSelector('#trialPanel:visible')
    await text('trialSource','#3')
    await text('trialSource','戻り流')
    assert.equal(await page.inputValue('#trialShot'),'3')
    await text('trialReadout','#3')
    await page.waitForSelector('#trialPlot:visible')
    const plot=()=>page.locator('#trialPlot').evaluate(c=>c.toDataURL())
    const first=await plot()
    await fits()

    // Change the replay trace. The trial's calibration source must stay put.
    await page.selectOption('#trialShot','2')
    await text('trialReadout','#2')
    await text('trialSource','#3')
    await page.waitForFunction(first=>document.getElementById('trialPlot').toDataURL()!==first,first)
    assert.equal(Number(await page.inputValue('#trialReturn')),1)
    const impact=await page.textContent('#trialImpact')
    assert(impact.trim())
    await page.fill('#trialReturn','0')
    await page.waitForFunction(old=>document.getElementById('trialImpact').textContent!==old,impact)
    assert.deepEqual(await fields(),before)
    await fits()
    await page.selectOption('#calShot','2')
    await page.waitForSelector('#trialPanel',{state:'hidden'})

    // An existing load calibration is also preserved. Editing the model invalidates the preview.
    await page.fill('#pLoad','11.5')
    await page.fill('#qLoad','2.1')
    const existing=await fields()
    await page.selectOption('#calShot','3')
    await page.click('#fitLoad')
    await page.waitForSelector('#trialPanel:visible')
    assert.deepEqual(await fields(),existing)
    await page.fill('#fixed','5')
    await page.waitForSelector('#trialPanel',{state:'hidden'})
    assert.deepEqual(await page.evaluate(()=>window.writes),[])
    assert.deepEqual(issues,[])
    console.log('Load preview OK: comparison, sensitivity, preserved calibration, no writes')
  } finally {await browser.close()}
})().catch(e=>{console.error(e);process.exit(1)})
