// All requests are intercepted. No real credentials or firmware are used.
const {chromium}=require('playwright')
const assert=require('node:assert/strict')
const fs=require('node:fs'),path=require('node:path')
;(async()=>{
  const browser=await chromium.launch({executablePath:process.env.CHROME_PATH||undefined})
  try{
    const page=await browser.newPage({viewport:{width:360,height:810},isMobile:true,hasTouch:true})
    page.setDefaultTimeout(5500)
    const html=fs.readFileSync(path.join(__dirname,'../src/page.h'),'utf8').split('R"HTML(')[1].split(')HTML"')[0]
    const code='0123456789abcdef0123456789abcdef'
    const info={ap:true,connected:false,configured:false,ip:'',mdns:false,build:'simulated',updating:false}
    let reads=0,uploads=[],saved=[],status=422
    const issues=[]
    page.on('pageerror',e=>issues.push(String(e)))
    await page.route('**/*',route=>{
      const req=route.request(),url=new URL(req.url())
      if(url.origin!=='http://firmware.test'||req.url().includes(code))issues.push('Unexpected URL')
      const json=value=>route.fulfill({json:value})
      if(url.pathname==='/')return route.fulfill({contentType:'text/html; charset=utf-8',body:html})
      if(url.pathname==='/plans')return json({kp:8,ki:3,drip:1.5,rev:1,profiles:[]})
      if(url.pathname==='/network'){
        if(req.method()==='GET'){reads++;return json(info)}
        const values=Object.fromEntries(new URLSearchParams(req.postData()))
        saved.push(values)
        if(values.forget){
          info.configured=info.connected=false
          return route.fulfill({status:204})
        }
        Object.assign(info,{configured:true,connected:true,ip:'192.168.1.42',mdns:true})
        return json({code})
      }
      if(url.pathname==='/pairing')return json({code})
      if(url.pathname==='/ota'){
        uploads.push({headers:req.headers(),method:req.method()})
        return route.fulfill({status,body:''})
      }
      return json([])
    })
    await page.addInitScript(()=>{
      // Chromium can omit file-backed bodies in the devtools request payload.
      const send=XMLHttpRequest.prototype.send
      XMLHttpRequest.prototype.send=function(body){
        window.updateBody=body
        send.call(this,body)
      }
      window.testFrame={p:.1,instant:.1,hz:0,otaQuiet:true,rev:1,t:1,ready:true,owner:0,rec:false,held:0,
        zInit:true,zTest:true,g:0,ble:'ok',power:0,elapsed:0,stage:'',save:'idle'}
      window.WebSocket=class{
        constructor(){
          this.readyState=1
          setTimeout(()=>this.onmessage({data:'{"client":1}'}),5)
          this.timer=setInterval(()=>this.onmessage({data:JSON.stringify(window.testFrame)}),50)
        }
        send(){}
        close(){clearInterval(this.timer);this.readyState=3;this.onclose()}
      }
    })
    const tab=name=>page.click('[data-screen='+name+']')
    const text=(id,part)=>page.waitForFunction(([i,p])=>document.getElementById(i).textContent.includes(p),[id,part])
    const update=fields=>page.evaluate(x=>Object.assign(window.testFrame,x),fields)
    await page.goto('http://firmware.test/')
    await page.waitForSelector('#tare:enabled')
    await tab('settings')
    assert.equal(reads,0)
    await page.click('#network summary')
    await page.waitForSelector('#homeJoin:enabled')
    await page.fill('#homeSsid','あ'.repeat(11))
    await page.fill('#homeKey','mock-password')
    await page.click('#homeJoin')
    await text('netMsg','32バイト')
    assert.deepEqual(saved,[])
    await page.fill('#homeSsid','test + &')
    await page.click('#homeJoin')
    await page.waitForSelector('#netCode:visible')
    assert.equal(await page.inputValue('#homeKey'),'')
    assert.equal(await page.inputValue('#netCode'),code)
    assert.deepEqual(saved,[{ssid:'test + &',key:'mock-password'}])
    assert.equal(await page.evaluate(()=>document.documentElement.scrollWidth<=innerWidth),true)
    await page.click('#hideCode')
    assert.equal(await page.inputValue('#netCode'),'')
    await page.click('#netRefresh')
    await page.waitForSelector('#netHost:visible')
    assert.equal(await page.getAttribute('#netAddress','href'),'http://192.168.1.42/')
    assert.equal(await page.getAttribute('#netHost','href'),'http://espresso.local/')
    // The first OTA build has no diagnostics. A saved SSID alone is not a connection.
    Object.assign(info,{connected:false,ip:'',mdns:false})
    await page.click('#netRefresh')
    await text('netStatus','未接続')
    assert(await page.isHidden('#netHint'))
    assert(await page.isHidden('#netHost'))
    assert(await page.isHidden('#netAddress'))
    Object.assign(info,{wifiState:'failed',wifiReason:201,attempts:1})
    await page.click('#netRefresh')
    await text('netHint','2.4 GHz')
    await text('netHint','201')
    assert.equal(await page.evaluate(()=>document.documentElement.scrollWidth<=innerWidth),true)
    // Observe a second attempt without saving credentials or pressing refresh.
    Object.assign(info,{wifiReason:202,attempts:2})
    await page.waitForFunction(()=>document.getElementById('netHint').textContent.includes('認証'),null,{timeout:8500})
    await text('netHint','試行 2 回')
    for(const [reason,part] of [[203,'接続台数'],[204,'タイムアウト'],[15,'タイムアウト'],[200,'ルーターの状態']]){
      info.wifiReason=reason
      await page.click('#netRefresh')
      await text('netHint','理由 '+reason+'）')
      await text('netHint',part)
    }
    for(const [state,part] of [['start_failed','開始できません'],['applying','反映'],['connecting','接続中'],['waiting_ip','DHCP'],['ip_conflict','192.168.4.x']]){
      Object.assign(info,{wifiState:state,wifiReason:0})
      await page.click('#netRefresh')
      await text('netHint',part)
      assert(await page.isHidden('#netAddress'))
    }
    Object.assign(info,{connected:true,wifiState:'online',ip:'192.168.1.42'})
    await page.click('#netRefresh')
    await page.waitForSelector('#netAddress:visible')
    assert(await page.isHidden('#netHint'))
    assert(await page.isHidden('#netHost'))
    assert.equal(saved.length,1)
    await page.click('#showCode')
    await page.waitForSelector('#netCode:visible')
    await page.click('#network summary')
    await page.waitForFunction(()=>!document.getElementById('netCode').value)
    info.ap=false
    await page.click('#network summary')
    await page.waitForSelector('#netHelp:visible')
    assert(await page.isHidden('#form'))
    assert(await page.isHidden('#showCode'))

    for(const [k,v,normal] of [['hz',50,0],['otaQuiet',false,true],['p',null,0],['held',3,0],['rec',true,false],['updating',true,false]]){
      await update({[k]:v})
      await page.waitForSelector('#updateFile:disabled')
      await update({[k]:normal})
      await page.waitForSelector('#updateFile:enabled')
    }
    // Residual pressure can block brew without blocking an idle OTA.
    await update({p:2.5,instant:2.7,ready:false,startState:'pressure'})
    await page.waitForFunction(()=>frame.instant===2.7)
    assert(await page.isEnabled('#updateFile'))
    const image=Buffer.alloc(512)
    image.write('ECP3220J-DOT-OTA')
    image.writeUInt32LE(image.length-52,16)
    const select=async buffer=>{
      await page.setInputFiles('#updateFile',{name:'test-OTA.bin',mimeType:'application/octet-stream',buffer})
      assert(await page.isDisabled('#updateStart'))
      await page.check('#updateAck')
      await page.click('#updateStart')
    }
    await select(Buffer.alloc(512))
    await text('updateMsg','-OTA.bin')
    await select(image.subarray(0,500))
    await text('updateMsg','-OTA.bin')
    assert.equal(uploads.length,0)
    await select(image)
    await text('updateMsg','無効')
    assert.equal(uploads.length,1)
    assert.equal(uploads[0].method,'POST')
    assert.equal(uploads[0].headers['x-espresso-update'],'1')
    assert.equal(uploads[0].headers['content-type'],'application/octet-stream')
    const bytes=await page.evaluate(async()=>Array.from(new Uint8Array(await window.updateBody.arrayBuffer())))
    assert.deepEqual(Buffer.from(bytes),image)
    assert(!await page.isChecked('#updateAck'))
    status=200
    await select(image)
    await text('updateMsg','再起動後')
    assert.equal(uploads.length,2)
    assert(await page.isDisabled('#updateStart'))
    await tab('brew')
    await update({hz:50})
    await text('reason','更新中')
    assert(await page.isDisabled('#start'))
    assert.deepEqual(issues,[])
    console.log('Network UI OK: AP setup, diagnostics, retry, code, LAN visibility, OTA interlocks, file framing, errors and restart')
  }finally{await browser.close()}
})().catch(e=>{console.error(e);process.exit(1)})
