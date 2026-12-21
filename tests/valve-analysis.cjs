const assert = require('node:assert/strict')
const {analyzeValve, analyzeLoad} = require('../scripts/valve-analysis.js')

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

function reject(samples) {
  const result = analyzeValve(samples)
  assert.equal(result.valve, null)
  assert(result.reason)
}
for (const bad of [undefined, [], [null], [[1]], valid.slice(0,1000),
  archive(steps.map(([p,q]) => [p,q,50])),
  archive(steps.map(([p,,u]) => [p,.6,u])),
  archive(steps.map(([p,q,u]) => [p,q,u === 100 ? u : 40])),
  archive([...steps.slice(0,6), [4.3,4,100]])
]) reject(bad)

for (const corrupt of [
  r => {r[20][0] = r[19][0]},
  r => r.splice(100,3),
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
