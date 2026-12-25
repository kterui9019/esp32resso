// Offline fixture. Settings and history live for this page load only.
(()=>{
  const phase=(name,value,seconds,ramp=false,weight=0)=>({name,value,ms:seconds*1000,ramp,weight,bar:true,until:0})
  const profiles=[
    {name:'Balanced 14g',steps:[phase('蒸らし',3,5),phase('昇圧',8.5,4,true),phase('抽出',8.5,8),phase('減圧',6,10,true),{...phase('仕上げ',6,12),ratio:2}]},
    {name:'クラシック 9 bar',steps:[{...phase('抽出',9,40),ratio:2}]},
    {name:'プリインフュージョン',steps:[phase('蒸らし',3,8),{...phase('抽出',9,40),ratio:2}]},
    {name:'減圧 9 → 6 bar',steps:[phase('抽出',9,12),{...phase('減圧',6,18,true),ratio:2}]},
    {name:'DOT 36 g',steps:[phase('蒸らし',3,8),phase('抽出',9,40,false,36)]}
  ]
  const hydraulics={fixed:0,p1:0,q1:0,p2:0,q2:0,pMax:0,qMax:0,u1:0,u2:0,pLoad:0,qLoad:0}
  const calibrationProfile={name:'バルブ校正',calibration:true,
    steps:Array.from({length:7},(_,i)=>({...phase(i===6?'最大出力':'測定 '+(i+1),i===6?100:4+i*.5,8),bar:i<6}))}
  const loadProfile={name:'負荷測定',loadTest:true,steps:[{...phase('負荷測定',100,20),bar:false}]}
  const plans={kp:8,ki:3,drip:1.5,rev:1,profiles,hydraulics,calibrationProfile,loadProfile,recipeVersion:3,needsCalibration:false}
  const heat={name:'予熱',steps:[{...phase('予熱',100,5),bar:false}]}
  const profileAt=i=>i===-2?heat:i===10?loadProfile:i===8?calibrationProfile:profiles[i]
  const corrected=s=>['fixed','dynamic','trial'].includes(s.mode)
  const modelFor=mode=>mode==='trial'?plans.trial?.hydraulics:plans.hydraulics
  function globalMode(){
    if(plans.trial)return 'trial'
    if(previewHydraulics(plans.hydraulics))return 'dynamic'
    if(plans.hydraulics.fixed)return 'fixed'
    return plans.needsCalibration?'dynamic':'sensor'
  }
  // Only editable recipes follow the shared model. Calibration runs always use the sensor.
  function bindRecipes(){
    const mode=globalMode(),h=modelFor(mode)
    if(mode!=='sensor')plans.needsCalibration=true
    const limit=mode!=='fixed'&&h.pLoad?h.pLoad-h.pMax:Infinity
    for(const plan of profiles)for(const [i,step] of plan.steps.entries()){
      if(!step.bar)continue
      if(mode==='sensor')delete step.mode
      else step.mode=mode
      const prev=plan.steps[i-1]
      const peak=step.ramp&&prev?.bar?Math.max(prev.value,step.value):step.value
      if(peak>limit+1e-6)step.extended=true
      else delete step.extended
    }
  }
  function validTrial({source,maxSource,loadSource,hydraulics:h}={}){
    return [source,maxSource,loadSource].every(id=>id==='json'||(Number.isInteger(id)&&id>0&&id<=0xffffffff))&&
      (loadSource==='json'||(source!==loadSource&&maxSource!==loadSource))&&previewHydraulics(h)&&
      !('fixed' in h)&&h.pMax+2<=h.pLoad
  }
  const validInput=(v,min,max,scale)=>Number.isFinite(v)&&v>=min&&v<=max&&
    Math.abs(v*scale-Math.round(v*scale))<1e-6
  const validGoal=(g,drip)=>g>=1&&g<=500&&g>drip+.5
  // Mirror the controller's integer rounding. Never trust a client-supplied goal.
  function shotTarget(plan,dose){
    const end=plan?.steps.at(-1)
    const ratio=end?.ratio
    let goalGrams=end?.weight||0
    if(ratio){
      if(!validInput(dose,1,100,10))return null
      goalGrams=Math.floor((Math.round(dose*10)*Math.round(ratio*100)+50)/100)/10
    }
    if(!goalGrams)return {}
    if(!validGoal(goalGrams,plans.drip))return null
    const stopGrams=Number((goalGrams-plans.drip).toFixed(6))
    return {goalGrams,stopGrams,...(ratio?{ratio,dose}:{})}
  }
  function validProfile(plan){
    const mode=globalMode(),h=modelFor(mode)
    let duration=0
    return Array.isArray(plan?.steps)&&plan.steps.length>0&&plan.steps.length<=8&&plan.steps.every((s,i)=>{
      if(!Number.isInteger(s?.ms)||s.ms<500||(duration+=s.ms)>120000)return false
      if(s.ratio!==undefined&&(!validInput(s.ratio,.1,10,100)||s.weight))return false
      if(s.weight!==undefined&&s.weight!==0&&(!Number.isFinite(s.weight)||!validGoal(s.weight,plans.drip)))return false
      if((s.ratio||s.weight)&&i!==plan.steps.length-1)return false
      if(!s||typeof s.bar!=='boolean'||!Number.isFinite(s.value)||
         s.value<(s.bar?0.1:0)||s.value>(s.bar?9:100)||(s.until!==undefined&&s.until!==0))return false
      if(s.extended!==undefined&&typeof s.extended!=='boolean')return false
      const basis=s.mode===undefined?'sensor':s.mode
      if(basis!==(s.bar?mode:'sensor'))return false
      if(basis==='sensor')return !s.extended
      if(s.value+(basis==='fixed'?h.fixed:h.pMax)>16+1e-6)return false
      if(basis==='fixed')return h.fixed>=.1&&h.fixed<=10
      return !!previewHydraulics(h)
    })
  }
  // Synthetic plateaus [bar, command %, g/s]. No parameters are pre-applied.
  const valve=[[4,23,0],[4.5,31,.4],[5,42,1.2],[5.5,52,2],[6,65,2.8],[6.5,81,3.6],[6.8,100,4.2]]
  const load=[[11.5,100,2.1]]
  function sampleAt(ms,steps) {
    const i=Math.min(Math.floor(ms/8000),steps.length-1)
    const [pressure,power,q]=steps[i]
    const prior=steps.slice(0,i).reduce((g,row)=>g+8*row[2],0)
    return [ms,pressure,power,Math.round((prior+q*(ms-i*8000)/1000)*10)/10]
  }
  function example(name,steps,calibration=false,duration=steps.length*8000) {
    const samples=Array.from({length:duration/50+1},(_,i)=>sampleAt(i*50,steps))
    return {name,calibration,samples,count:samples.length,stop:'done',partial:false,demo:true,final_g:samples.at(-1)[3]}
  }
  const ripple=example('負荷測定',load,false,20000)
  for(const row of ripple.samples)row[1]+=.38*Math.sin(row[0]*2*Math.PI/1000)
  const shots={1:example('バルブ校正',valve,true),2:example('負荷測定',load,false,20000),3:ripple}
  const now=()=>Math.round(performance.now())
  let n=0,saved=3,profileId=0,phaseId=0,manual=0,start=null,stopAt=null,elapsed=0,g=0,code='idle',samples=[],p=0
  let targetMass={},request={}
  const notes={}
  let phaseStart=0,from=0,previousPower=0,previousGoal=null,estimates=false,maxUpstreamTarget=0
  function record(t,p,power,g,goal=null,puck=null,flow=null){
    const row=[t,Math.max(0,p),power,g]
    if(estimates)row.push(goal,puck,flow)
    samples.push(row)
  }
  const reply=(v,status=200)=>new Response(v===undefined?null:JSON.stringify(v),{status})
  window.fetch=async (path,opt={})=>{
    if(path==='/plans'){
      if(opt.method==='POST'){
        const x=JSON.parse(opt.body.get('change'))
        if(x.rev!==plans.rev||start!==null||stopAt!==null)return reply(undefined,409)
        if(x.op==='save'||x.op==='erase'){
          if(x.recipeVersion!==plans.recipeVersion||x.v!==4||!Number.isInteger(x.i)||x.i<0||
             x.i>profiles.length||x.i>=8||x.p?.calibration||x.p?.loadTest)return reply(undefined,422)
          if(x.op==='save'){
            if(!validProfile(x.p))return reply(undefined,422)
            profiles[x.i]=x.p
          }else{
            if(x.i===profiles.length)return reply(undefined,422)
            profiles.splice(x.i,1)
          }
        }
        else if(x.op==='gains'){
          if(!Number.isFinite(x.drip)||x.drip<0||x.drip>10||
             profiles.some(p=>p.steps.at(-1).weight&& !validGoal(p.steps.at(-1).weight,x.drip)))return reply(undefined,422)
          for(const k of ['kp','ki','drip'])plans[k]=x[k]
        }
        else if(x.op==='hydraulics'){
          const h={...hydraulics,...x.hydraulics}
          if(x.v!==4||!x.hydraulics||modelIssue(h))return reply(undefined,422)
          plans.hydraulics=h
        }
        else if(x.op==='saveTrial'){
          if(x.v!==4||x.trialAck!==true||!x.trial||!validTrial(x.trial))return reply(undefined,422)
          plans.trial=x.trial
        }
        else if(x.op==='clearTrial'&&x.v===4)delete plans.trial
        else return reply(undefined,422)
        bindRecipes()
        plans.rev++
        return reply(undefined,204)
      }
      return reply(plans)
    }
    if(path==='/dot')return reply({version:'デモ',stage:'stream',scans:1,devices:1,attempts:1,notifications:n,weights:n,unit:'g',trailer:'0000',errors:0,lastError:0})
    if(path==='/storage')return reply({mounted:true,total:1441792,used:84356+JSON.stringify(shots).length,files:[]})
    if(path==='/shots')return reply(Object.keys(shots).map(Number))
    if(path==='/shots?summary=1')return reply(Object.entries(shots).map(([id,row])=>[+id,row.started_at,row.stop_ms]))
    if(path.startsWith('/notes?id=')){
      const id=path.split('=')[1]
      if(!shots[id])return reply(undefined,404)
      if(opt.method==='POST'){
        if(start!==null||stopAt!==null)return reply(undefined,409)
        notes[id]=Object.fromEntries(opt.body)
        return reply(undefined,204)
      }
      return reply(notes[id]||{})
    }
    if(path.startsWith('/shot?id=')){
      const id=path.split('=')[1]
      if(opt.method==='DELETE'){delete shots[id];delete notes[id];return reply(undefined,204)}
      return reply(shots[id],shots[id]?200:404)
    }
    return reply(undefined,403)
  }
  function halt(reason){if(start===null)return;elapsed=now()-start;start=null;stopAt=profileId===-2?null:now();code=reason}
  // The simulated flow is a visual stand-in, not a prediction for a physical machine.
  function estimate({mode,extended},value,ms){
    const h=modelFor(mode),dynamic=mode==='dynamic'||mode==='trial'
    if(!h||!Number.isFinite(value)||(!extended&&dynamic&&value+h.pMax>h.pLoad))return null
    const flow=dynamic?Math.max(.1,1+value*.16+.2*Math.sin(ms/1300)):null
    const drop=dynamic?Math.min(h.pMax,h.p1+(flow-h.q1)*(h.p2-h.p1)/(h.q2-h.q1)):h.fixed
    if(!Number.isFinite(drop)||drop<=0)return null
    return {drop,flow,puckTarget:value,target:value+drop}
  }
  window.WebSocket=class {
    constructor(){
      this.readyState=1
      setTimeout(()=>this.onmessage({data:'{"client":1}'}),10)
      this.timer=setInterval(()=>{
        const t=now(),plan=profileAt(profileId)
        let power=0,target=null,stage='',pressureMode='sensor',puckTarget=null,puck=null,flow=null,drop=null
        if(start!==null){
          const dt=(t-start-elapsed)/1000
          elapsed=t-start
          if(plan){
            let ms=elapsed-phaseStart,s=plan.steps[phaseId]
            if(ms>=s.ms){
              if(s.weight||s.ratio)halt('threshold')
              else if(phaseId===plan.steps.length-1)halt('done')
              else{
                phaseStart=elapsed
                ms=0
                s=plan.steps[++phaseId]
                if(!s.bar)from=previousPower
                else if(!corrected(s))from=Math.max(0,p)
                else{
                  const h=modelFor(s.mode)
                  const cap=Math.min(9,s.mode==='fixed'?16-h.fixed:(s.extended?16:h.pLoad)-h.pMax)
                  const same=plan.steps[phaseId-1].mode===s.mode&&previousGoal!=null
                  from=Math.min(cap,same?previousGoal:Math.max(0,p-estimate(s,0,0).drop))
                }
              }
            }
            const v=s.ramp?from+(s.value-from)*Math.min(1,ms/s.ms):s.value
            stage=s.name
            target=s.bar?v:null
            if(corrected(s)){
              pressureMode=s.mode
              const model=estimate(s,v,ms)
              if(!model)return halt('model')
              ;({target,puckTarget,drop,flow}=model)
              if(start!==null)maxUpstreamTarget=Math.max(maxUpstreamTarget,target)
            }
            power=Math.min(100,Math.max(0,Math.round(s.bar?target*8.25+Math.sin(t*.031)*2:v)))
          }else{stage='手動';power=manual}
          if(plan?.calibration){
            ;[,p,power,g]=sampleAt(Math.min(elapsed,56000),valve)
          }else if(plan?.loadTest){
            ;[,p,power,g]=sampleAt(Math.min(elapsed,plan.steps[0].ms),load)
          }else{
            p+=((target??power/8.25)-p)*.17+Math.sin(t/18)*.085
            if(drop!==null&&p>drop&&previousPower>0)puck=p-drop
            if(profileId!==-2&&elapsed>4700)g+=dt*Math.max(0,p)*.16
          }
          if(targetMass.goalGrams&&g>=targetMass.stopGrams)halt('weight')
          if(elapsed>=120000)halt('time')
          previousPower=power
          previousGoal=puckTarget
          record(elapsed,p,power,g,puckTarget,puck,flow)
        }else{
          p*=.8
          if(stopAt!==null){
            if(t-stopAt>3000){
              shots[++saved]=plan?.calibration&&code==='done'?example(plan.name,valve,true):
                plan?.loadTest&&code==='done'?example(plan.name,load,false,plan.steps[0].ms):
                {samples,count:samples.length,final_g:g,stop:code,name:plan?.name||'手動',partial:false,calibration:!!plan?.calibration,estimates,demo:true,
                  ...(maxUpstreamTarget?{max_upstream_target_bar:maxUpstreamTarget}:{}),
                  ...(targetMass.goalGrams?{target_g:targetMass.goalGrams,stop_g:targetMass.stopGrams}:{}),
                  ...(targetMass.ratio?{dose_g:targetMass.dose,ratio:targetMass.ratio}:{})}
              Object.assign(shots[saved],request,{stop_ms:elapsed})
              stopAt=null
            }else{g+=.025;record(t-stopAt+elapsed,p,0,g)}
          }
        }
        const run=start!==null,post=stopAt!==null
        n++
        this.onmessage({data:JSON.stringify({
          id:saved,saved,save:saved?'saved':'idle',t,p:Math.max(0,p),power:run?power:0,stage:run?stage:'',
          g,ble:'ok',rx:n,wg:n,unit:0,link:'stream',err:0,hz:50,instant:p,startState:run||post?'busy':p>=2?'pressure':'ready',
          sensorV:.5+p/4,zeroV:.5,zRaw:n*6,zLast:642,zSkip:n,zLoss:0,zFault:0,zTest:true,zInit:true,
          ready:!run&&!post&&p<2,owner:run?1:0,elapsed,rec:(run&&profileId!==-2)||post,post,why:code,token:42,
          ...(run&&profileId===-2?{seconds:heat.steps[0].ms/1000}:{}),
          ...(run||post?request:{}),
          ...(run?{dose:targetMass.dose,goalGrams:targetMass.goalGrams}:{}),
          rev:plans.rev,profileId,phaseId,target,puckTarget,puck,flow,drop,pressureMode
        })})
      },50)
    }
    send(data){
      const d=JSON.parse(data)
      if(d.cmd==='tare'&&start===null&&stopAt===null)g=0
      if(d.cmd==='start'){
        if(!Number.isInteger(d.index)||d.rev!==plans.rev||start!==null||stopAt!==null)return
        if(d.index===-2){
          if(!Number.isInteger(d.seconds)||d.seconds<1||d.seconds>30||d.power!==100)return
          heat.steps[0].ms=d.seconds*1000
        }
        const plan=profileAt(d.index)
        const measuring=plan?.calibration||plan?.loadTest
        if(d.index!==-1&&(d.v!==4||(!measuring&&(d.recipeVersion!==plans.recipeVersion||!validProfile(plan)))))return
        if(measuring&&d.calAck!==true)return
        const target=shotTarget(plan,d.dose)
        if(!target||((measuring||target.goalGrams)&&Math.abs(g)>.3))return
        request={...(d.started_at?{started_at:d.started_at}:{}),...(d.grind?{grind:d.grind}:{})}
        targetMass=target
        start=now();code='run';profileId=d.index;manual=d.power;samples=[]
        elapsed=phaseStart=phaseId=from=previousPower=maxUpstreamTarget=0
        previousGoal=null
        estimates=!!plan?.steps.some(corrected)
        record(0,p,0,g)
      }
      if(d.cmd==='set'&&profileId===-1){manual=d.power;if(!manual)halt('stop')}
      if(d.cmd==='stop')halt('stop')
    }
    close(){clearInterval(this.timer);this.readyState=3}
  }
})()
