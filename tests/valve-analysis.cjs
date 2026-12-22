const assert = require('node:assert/strict')
const {analyzeValve, analyzeLoad, analyzeLoadTrial} = require('../scripts/valve-analysis.js')

// Nominal 20 Hz recording, 5 Hz weight updates rounded to 0.1 g, a 3 s
// post-stop tail and pressure transients at the start of each stage.
function archive(stages) {
  const rows = []
  let g = 0
  for (const [p, q, power] of stages) {
    for (let i = 0; i < 160; i++) {
      const ms = rows.length * 50
      const pressure = p * Math.min(1, i / 40) + Math.sin(i) * .03
      const weight = Math.round((g + Math.floor(i / 4) * q / 5) * 10) / 10
      rows.push([ms, pressure, power, weight])
    }
    g += q * 8
  }
  for (let i = 0; i <= 60; i++) rows.push([rows.length * 50, 0, 0, null])
  return rows
}

const steps = [
  [4,0,22],[4.5,.3,26],[5,1.1,34],[5.5,1.9,42],
  [6,2.6,52],[6.5,3.8,86],[6.65,4.4,100]
]
const near = (actual, expected) => assert(Math.abs(actual - expected) < .03, String(actual))
const valid = archive(steps)
const {rows,valve,reason} = analyzeValve(valid)
assert.equal(rows.length, 7)
assert(rows[0].reason)
assert.equal(reason, '')
near(valve.p1,5)
near(valve.q1,1.1)
near(valve.p2,6)
near(valve.q2,2.6)
near(valve.pMax,6.65)
near(valve.qMax,4.4)
assert.deepEqual([valve.u1,valve.u2], [34,52])
assert.deepEqual(analyzeValve(valid).valve, valve)

// Bounded pressure oscillation with a linear increase in cup weight. The
// last two pressure targets are above the attainable free-flow pressure.
const pulsing = archive([
  [2,0,60],[4.7,2.5,56],[4.9,3.2,60],[5.2,4.4,68],
  [5.4,5.8,83],[5.4,6,98],[5.6,6.1,100]
])
for (const r of pulsing) {
  if (r[0] >= 8000 && r[0] < 56000) r[1] += .58 * Math.sin(r[0] * 2 * Math.PI / 1000)
}
const clean = analyzeValve(pulsing)
assert(clean.valve, clean.reason)
near(clean.valve.q1,2.5)
near(clean.valve.q2,4.4)
near(clean.valve.qMax,6.1)
assert(clean.rows[1].pulsing && clean.rows[3].pulsing && clean.rows[6].pulsing)
assert(clean.rows[4].reason && clean.rows[5].reason)
assert.deepEqual(clean.rows.map((r,i)=>r.selected ? i+1 : 0).filter(Boolean),[2,4,7])
assert(analyzeLoad(pulsing.filter(s=>s[0]>=48000)).reason)

// A falling flow at unchanged 100% output invalidates the cap. A good early
// segment must not silently replace it, even if the pressure looks steady.
for (const pressureDrop of [0, .8]) {
  const falling = pulsing.map(([t,p,u,g]) => t >= 53000 && t < 56000
    ? [t,p-pressureDrop,u,g - 4*(t-53000)/1000] : [t,p,u,g])
  const f = analyzeValve(falling)
  assert.equal(f.valve,null)
  assert.match(f.reason,/給水/)
  assert.match(f.rows[6].reason,/流量が低下/)
  assert(!f.rows[1].reason && !f.rows[3].reason)
  assert(!f.rows.some(r=>r.selected))
}

function reject(samples) {
  const result = analyzeValve(samples)
  assert.equal(result.valve, null)
  assert(result.reason)
}
for (const corrupt of [
  (t,p) => p + .2*(t-53500)/1000,
  (t,p) => p + (t === 53500 ? 1.5 : 0),
  t => 5.5 + (t>=53000 && t<=53400 ? .7*Math.cos((t-53000)*Math.PI/100) : 0),
  (t,p) => 5.5 + 1.1*Math.sin(t*2*Math.PI/1000),
  (t,p) => 5.5 + .4*Math.sin(t*2*Math.PI/4000)
]) reject(pulsing.map(([t,p,u,g]) => [t,t>=51500 && t<=55800 ? corrupt(t,p) : p,u,g]))
for (const bad of [undefined, [], [null], [[1]], valid.slice(0,1000),
  archive(steps.map(([p,q]) => [p,q,50])),
  archive(steps.map(([p,,u]) => [p,.6,u])),
  archive(steps.map(([p,q,u]) => [p,q,u === 100 ? u : 40])),
  archive([...steps.slice(0,6), [4.3,4,100]])
]) reject(bad)

for (const corrupt of [
  r => {r[20][0] = r[19][0]},
  r => r.splice(100,3),
  r => {r[990][2] = 99},
  r => {r[990][3] = null},
  r => {r[1060][3] = null},
  r => {r[1060][1] = NaN},
  r => {r[1060][2] = 99},
  r => {r[1060][1] += 1},
  r => {r[1060][3] -= 2},
  r => {for(let i=1040;i<=1090;i++) r[i][3]=r[1040][3]},
  r => {for(let i=1040;i<=1090;i++) r[i][3]+=3}
]) {
  const samples = archive(steps)
  corrupt(samples)
  reject(samples)
}
const loaded = archive([[8.2,2.3,100]])
const point = analyzeLoad(loaded)
near(point.p,8.2)
near(point.q,2.3)
assert.equal(point.power,100)
assert.equal(point.reason,'')
for (const bad of [null, [], loaded.slice(0,80), archive([[8,2,98]]),
  archive([[8,0,100]]), archive([[8,1,100],[8,2,90],[8,3,100]])]) {
  assert(analyzeLoad(bad).reason)
}
loaded[147][3] = null
assert(analyzeLoad(loaded).reason)
console.log('Valve analysis OK: stable plateaus, pair selection, cap, separate load, invalid data')

// A slow pressure ripple with a steady mean and staircase scale updates.
// Earlier pressure buildup and later drainage must not enter the estimate.
const trial = Array.from({length:201},(_,i)=>[
  i*50, i<40 ? i/4 : 10+.4*Math.sin(i*Math.PI/10), 100, Math.floor(i/4)*.5
])
const withDrainage = trial.concat([[10050,10,0,26],[10100,9,0,28],[10150,9,0,null]])
const preview = analyzeLoadTrial(withDrainage)
assert.equal(preview.reason,'')
assert.equal(preview.startMs,2000)
assert.equal(preview.endMs,10000)
assert(preview.pulsing && preview.sd>.16)
near(preview.p,10)
near(preview.q,2.5)
assert.equal(preview.power,100)
assert.deepEqual(analyzeLoadTrial(trial.slice(40)),preview)
assert.match(analyzeLoadTrial(trial.slice(41)).reason,/8秒/)
assert.match(analyzeLoad(withDrainage).reason,/圧力が安定/)
assert.equal(analyzeLoad(withDrainage).issue,'pressure')
for (const bad of [
  undefined, [], [[null]], trial.filter(r=>r[0]<9500 || r[0]>=9650),
  trial.map(([t,p,u,g])=>[t,p,t===500 ? 0 : u,g]),
  trial.map(([t,p,u,g])=>[t,p,99,g]),
  trial.map(([t,p,u,g])=>[t,t===200 ? null : p,u,g]),
  trial.map(([t,p,u,g])=>[t,t===9950 ? 13.1 : p,u,g]),
  trial.map(([t,p,u,g])=>[t,p,u,t===2500 ? null : g]),
  trial.map(([t,p,u,g])=>[t,p,u,t===9950 ? g-2 : g]),
  trial.map(([t,p,u,g])=>[t,p,u,Math.min(g,20)]),
  trial.map(([t,p,u,g])=>[t,p+.15*t/1000,u,g])
]) assert(analyzeLoadTrial(bad).reason)
// Low overall scatter alone can hide a shift between the two halves.
for(const bad of [
  trial.map(([t,p,u,g])=>[t,t<6000 ? 10 : 10.26,u,g]),
  trial.map(([t,p,u,g])=>[t,10,u,g-.4*Math.max(0,t-6000)/1000])
]) assert.match(analyzeLoadTrial(bad).reason,/前半と後半/)
console.log('Load preview OK: final eight seconds, ripple, drift, uninterrupted output and strict isolation')

// Pair two completed free-flow runs. Neither run by itself establishes
// all three points; only the last stage is drawn from the second one.
const {analyzeValvePair} = require('../scripts/valve-analysis.js')
const record = samples => ({calibration:true,partial:false,stop:'done',count:samples.length,samples})
const source = record(pulsing.map(([t,p,u,g]) => t>=48000 && t<56000
  ? [t,5.55,u,g - 4*Math.max(t-53000,0)/1000] : [t,p,u,g]))
const cap = record(pulsing.map(([t,p,u,g]) => t>=48000 && t<56000
  ? [t,5.6+.56*Math.sin(t*2*Math.PI/1000)+(t%100 ? .34 : -.34),u,g] : [t,p,u,g]))
reject(source.samples)
reject(cap.samples)
const combined = analyzeValvePair(source,cap)
assert(combined.valve,combined.reason)
near(combined.valve.q1,2.5)
near(combined.valve.q2,4.4)
near(combined.valve.qMax,6.1)
const rawCap=cap.samples.filter(r=>r[0]>=51500 && r[0]<=55800)
assert.equal(combined.valve.pMax,+(rawCap.reduce((sum,s)=>sum+s[1],0)/rawCap.length).toFixed(4))
assert(combined.rows[6].alternating && combined.rows[6].sd>.5)
assert.deepEqual(combined.rows.map((r,i)=>r.selected ? i+1 : 0).filter(Boolean),[2,4,7])
assert.deepEqual(analyzeValvePair(source,cap), combined)
function noPair(first,second) {
  const a=analyzeValvePair(first,second)
  assert.equal(a.valve,null)
  assert(a.reason && !a.rows.some(row=>row.selected))
}
noPair(cap,source)
noPair(cap,JSON.parse(JSON.stringify(cap)))
for(const bad of [undefined,{samples:[]},{calibration:false},{partial:true},{stop:'stop'},{estimates:true},{count:1}]) {
  noPair(bad && {...source,...bad},cap)
  noPair(source,bad && {...cap,...bad})
}
for (const corrupt of [
  row=>{if(row[0]===49600)row[3]=null},
  row=>{if(row[0]===54000)row[2]=97},
  row=>{if(row[0]===54000)row[1]+=2},
  row=>{if(row[0]>=48000)row[1]+=.4},
  row=>{if(row[0]>=48000 && row[0]<52000)row[1]+=.5},
  row=>{if(row[0]>=53000)row[3]-=2*(row[0]-53000)/1000},
  row=>{if(row[0]>=51500)row[1]=5.6+.75*Math.sin(row[0]*2*Math.PI/1000)},
  row=>{if(row[0]<48000)row[3]=0},
]) {
  const broken=JSON.parse(JSON.stringify(cap))
  broken.samples.forEach(corrupt)
  noPair(source,broken)
}
console.log('Two free-flow records: alternating cap, matching and inconsistent runs OK')
