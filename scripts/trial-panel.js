// Read-only view. Keep provisional values separate from the settings form.
function createTrialPanel(fetchShot) {
  const get=id=>document.getElementById('trial'+id)
  const panel=get('Panel'),shot=get('Shot'),cursor=get('Cursor'),canvas=get('Plot')
  const fmt=(x,d=2)=>Number.isFinite(x)?x.toFixed(d):'—'
  let model,rows=[],revision=0
  function clear(){
    revision++
    panel.hidden=true
    model=null;rows=[]
    shot.replaceChildren()
  }
  function sensitivity(){
    const power=+get('Duty').value,rate=+get('Return').value
    get('DutyValue').textContent=power+' %'
    get('Rate').textContent=fmt(rate,1)+' g/s'
    const result=previewTargets(model,2,power,rate)
    get('Impact').textContent=result?
      '戻り流ゼロとした上流目標は、固定 '+fmt(2+model.fixed)+' bar、動的 '+fmt(result.upstream)+' bar。'+
      '同じ上流圧・出力で戻り流の仮定を変えたときの動的推定圧の差は '+fmt(result.shift,3)+' bar です。':
      '2 barの目標または仮定した戻り流がモデルの範囲を超えています。'
  }
  function draw(){
    if(panel.hidden)return
    const w=canvas.clientWidth,H=canvas.clientHeight,d=Math.min(window.devicePixelRatio||1,3)
    if(!w||!H)return
    canvas.width=w*d;canvas.height=H*d
    if(!rows.length)return
    const selected=rows[+cursor.value]
    if(!selected)return
    const [ms,fixed,dynamic]=selected
    get('Time').textContent=fmt(ms/1000)+' 秒'
    get('Readout').textContent='#'+shot.value+'　固定 '+fmt(fixed)+' bar　動的 '+fmt(dynamic)+' bar'+
      (fixed!=null&&dynamic!=null?'　差 '+fmt(Math.abs(dynamic-fixed))+' bar':'')
    const c=canvas.getContext('2d'),left=23,right=w-16,top=12,bottom=H-23
    c.scale(d,d);c.font='11px system-ui'
    const end=rows.at(-1)[0]||1
    const high=Math.max(4,Math.ceil(rows.reduce((m,r)=>Math.max(m,r[1]||0,r[2]||0),0)/4)*4)
    const x=t=>left+t*(right-left)/end, y=p=>bottom-p*(bottom-top)/high
    for(let i=0;i<=4;i++){
      const p=i*high/4,t=i*end/4
      c.fillStyle='#34414a';c.fillRect(left,y(p),right-left,1)
      c.fillStyle='#a7b1bd';c.textAlign='right';c.fillText(p,left-5,y(p)+4)
      c.textAlign='center';c.fillText(+(t/1000).toFixed(1)+'s',x(t),H-5)
    }
    c.fillStyle='#8695a4';c.fillRect(x(ms),top,1,bottom-top)
    for(const col of [1,2]){
      c.beginPath();c.lineWidth=2
      c.strokeStyle=c.fillStyle=col===1?'#6ecaff':'#61e1ac'
      c.setLineDash(col===1?[5,4]:[])
      let gap=true
      for(const r of rows){
        if(r[col]==null){gap=true;continue}
        if(gap)c.moveTo(x(r[0]),y(r[col]))
        else c.lineTo(x(r[0]),y(r[col]))
        gap=false
      }
      c.stroke()
      if(selected[col]!=null){c.beginPath();c.arc(x(ms),y(selected[col]),3,0,2*Math.PI);c.fill()}
    }
  }
  async function replay(data){
    const ticket=++revision,id=shot.value
    rows=[];canvas.hidden=cursor.disabled=true
    get('Time').textContent='';get('Readout').textContent='読み込み中…'
    try{
      const record=data||await fetchShot(id)
      if(ticket!==revision)return
      if(record.partial || record.count!==record.samples?.length)throw Error('完全な履歴を選んでください')
      rows=previewCompensation(model,record.samples)
      if(!rows.length)throw Error('この履歴には比較に必要な連続データがありません')
      let at=rows.length-1
      while(at>=0&&(rows[at][1]==null||rows[at][2]==null))at--
      if(at<0)throw Error('両方の圧力を推定できる区間がありません')
      cursor.max=rows.length-1;cursor.value=at
      canvas.hidden=cursor.disabled=false
      draw()
    }catch(e){
      if(ticket===revision){rows=[];get('Readout').textContent='#'+id+'　'+e.message}
    }
  }
  function show(h,id,data,point,ids){
    clear()
    model={...h,fixed:h.fixed||Math.round(h.p1*100)/100}
    get('Source').textContent='負荷 #'+id+'　'+fmt(point.startMs/1000)+'〜'+fmt(point.endMs/1000)+' 秒。戻り流は未確認です。比較操作では校正値は変わりません。'
    get('Pressure').textContent=fmt(point.p)+' bar'
    get('Flow').textContent=fmt(point.q,4)+' g/s'
    get('Spread').textContent='圧力の標準偏差 '+fmt(point.sd,3)+' bar。カップに出た流量を使った暫定値です。'
    get('Fixed').textContent='固定 '+fmt(model.fixed)+(h.fixed?'':'（低流量点）')
    for(const key of ids)shot.add(new Option('ショット #'+key,key))
    shot.value=String(id)
    get('Duty').value=60;get('Return').value=1
    panel.hidden=false
    sensitivity();replay(data)
  }
  cursor.oninput=draw
  shot.onchange=()=>replay()
  get('Duty').oninput=get('Return').oninput=sensitivity
  return {show,draw,clear}
}
