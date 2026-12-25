// Exercise history through the offline demo, including a pre-upgrade shot.
const {chromium}=require('playwright')
const assert=require('node:assert/strict')
const {readFile}=require('node:fs/promises')
const {pathToFileURL}=require('node:url')
const path=require('node:path')

;(async()=>{
  const browser=await chromium.launch({executablePath:process.env.CHROME_PATH||undefined})
  try{
    const page=await browser.newPage({viewport:{width:360,height:800},isMobile:true,hasTouch:true,timezoneId:'Asia/Tokyo'})
    page.setDefaultTimeout(6000)
    const issues=[]
    page.on('pageerror',e=>issues.push(String(e)))
    await page.goto(pathToFileURL(path.join(__dirname,'../docs/demo.html')).href)
    await page.waitForSelector('#start:enabled')
    await page.evaluate(()=>{
      const mock=window.fetch,stamp=Date.parse('2026-12-25T22:08:09Z')/1000
      window.fetch=async(url,opt={})=>{
        if(url==='/notes?id=3'&&opt.method==='POST'&&window.failSave)return new Response(null,{status:507})
        if(url==='/notes?id=3'&&window.failRead)return new Response(null,{status:500})
        if(url==='/shots?summary=1')return Response.json([1,[2,null,12000],[3,stamp,23265]])
        if(url==='/shot?id=3')return Response.json({
          started_at:stamp,stop_ms:23265,grind:'4.5',name:'減圧',stop:'weight',
          samples:[[0,0,0,0],[23265,12,0,26.5],[26265,9,0,28.5]],final_g:28.5
        })
        if(url==='/shot?id=2')return Response.json({stop_ms:12000,samples:[[0,0,0,0],[15000,0,0,42]]})
        return mock(url,opt)
      }
    })
    const row=id=>page.locator('#list button:first-child').filter({hasText:'ショット #'+id})
    const open=async id=>{
      await row(id).click()
      await page.waitForSelector('#detail')
    }
    const save=async()=>{
      await page.click('#saveNotes')
      await page.waitForFunction(()=>$('notesStatus').textContent==='保存しました')
    }
    const download=async()=>{
      const [file]=await Promise.all([page.waitForEvent('download'),page.click('#download')])
      assert.equal(file.suggestedFilename(),'shot-3.json')
      return JSON.parse(await readFile(await file.path(),'utf8'))
    }
    await page.click('[data-screen=history]')
    assert.match(await row(3).textContent(),/2026\/12\/26 07:08 · 23\.3秒/)
    assert.match(await row(2).textContent(),/12\.0秒/)
    assert.equal(await row(1).textContent(),'ショット #1')
    await open(3)
    assert.equal(await page.textContent('#shotWhen'),'2026/12/26 07:08')
    assert.equal(await page.inputValue('#grindNote'),'4.5')
    assert(await page.isDisabled('#saveNotes'))
    assert(await page.evaluate(()=>document.documentElement.scrollWidth<=innerWidth))
    await page.fill('#grindNote','あ'.repeat(9))
    assert(await page.isDisabled('#saveNotes'))
    await page.fill('#grindNote','4.25')
    await page.fill('#taste','甘'.repeat(81))
    assert(await page.isDisabled('#saveNotes'))
    const taste='えぐみが少ない\n甘み & 酸味 + <b>◎</b>'
    await page.fill('#taste',taste)
    await page.evaluate(()=>window.failSave=true)
    await page.click('#saveNotes')
    await page.waitForFunction(()=>$('notesStatus').textContent.includes('保存できません'))
    assert.equal(await page.inputValue('#taste'),taste)
    assert.equal((await download()).grind,'4.5')
    await page.evaluate(()=>window.failSave=false)
    await save()
    const shot=await download()
    assert.equal(shot.grind,'4.25')
    assert.equal(shot.taste,taste)
    assert.equal(shot.stop_ms,23265)
    assert.equal(shot.samples.length,3)
    await open(2)
    assert.equal(await page.textContent('#shotWhen'),'抽出日時の記録なし')
    assert.equal(await page.inputValue('#taste'),'')
    await page.fill('#taste','旧記録')
    await save()
    await open(3)
    assert.equal(await page.inputValue('#taste'),taste)
    assert.equal(await page.inputValue('#grindNote'),'4.25')
    await page.fill('#grindNote','')
    await page.fill('#taste','')
    await save()
    await open(2)
    assert.equal(await page.inputValue('#taste'),'旧記録')
    await open(3)
    assert.equal(await page.inputValue('#grindNote'),'')
    await page.evaluate(()=>window.failRead=true)
    await open(3)
    assert(await page.isDisabled('#taste'))
    assert.match(await page.textContent('#notesStatus'),/取得できません/)
    assert.deepEqual(issues,[])
    console.log('Shot diary OK: local time, stop duration, legacy edits, UTF-8, failures, export')
  }finally{await browser.close()}
})().catch(e=>{console.error(e);process.exit(1)})
