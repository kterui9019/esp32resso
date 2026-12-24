const assert = require('node:assert/strict')
const {previewCompensation,previewTargets} = require('../scripts/compensation-preview.js')

// Synthetic model: capacity = 12 - p (4..10 bar), loss = 3 + q/2
// (capped at 6), calibrated fractions = 1/4 and 4/7.
const h = Object.freeze({fixed:4,p1:4,q1:2,u1:40,p2:5,q2:4,u2:70,pMax:6,qMax:6,pLoad:10,qLoad:2})
const near = (a,b) => assert(Number.isFinite(a) && Math.abs(a-b) < 1e-7, a+' vs '+b)

// At 100%, 2 bar + 3 + (12-p)/2 = p. A 1 g/s return changes the
// capacity to 10.5 - 0.75p. The shift compares both at the original p.
const atMax = previewTargets(h,2,100,1)
near(atMax.upstream,22/3)
near(atMax.shift,1/6)
for (const [u,r] of [[20,1/8],[40,1/4],[55,(1/4+4/7)/2],[70,4/7],[85,11/14],[100,1]]) {
  const a = previewTargets(h,2,u,0)
  near(a.upstream,(5+6*r)/(1+r/2))
  assert.equal(a.shift,0)
}
const atFirst = previewTargets(h,2,40,1)
near(atFirst.upstream,52/9)
near(atFirst.shift,Math.abs((2/7.5)*(10.5-.75*52/9)-(1/4)*(12-52/9))/2)
near(previewTargets(h,.1,100,0).upstream,18.2/3)
assert(previewTargets(h,4,1,0))
for (const args of [[0,50,1],[4.1,50,1],[2,0,1],[2,101,1],[2,50,-1],[2,50,4],
                    [2,50,null],[2,50,NaN],[Infinity,50,1],[2,'50',1]]) {
  assert.equal(previewTargets(h,...args),null)
}

// Pressure is already filtered by the device. Do not average it again or use
// the next command. Check two unequal time steps, pause, restart and tail.
const rows = [[0,5,0,0],[50,5,40,0],[150,8,70,0],[200,5,0,1],
              [250,7,100,1],[300,7,100,2],[350,7,0,2],[400,6,0,3]]
const compare = previewCompensation(h,rows)
assert.deepEqual(compare.map(r=>r[0]),rows.map(r=>r[0]))
for (const i of [0,1,3,4,6,7]) assert.deepEqual(compare[i].slice(1),[null,null])
near(compare[2][1],4)
near(compare[2][2],8-3-.25/2)
let q = .25
for (const flow of [4,0,5]) q += (flow-q)/7
near(compare[5][2],7-3-q/2)
assert.deepEqual(previewCompensation(h,rows.map(r=>[...r,1,2,3])),compare)
assert.deepEqual(previewCompensation(h,rows.map(r=>[...r.slice(0,3),null])),compare)
assert.equal(previewCompensation(h,[[0,13.9,90,0],[50,14.1,90,1]]).length,2)
const below = previewCompensation(h,[[0,0,40,0],[50,2,40,0],[100,4,40,0]])
assert.deepEqual(below[1],[50,null,null])
assert.equal(below[2][1],null)
assert(below[2][2]>0)
for (const samples of [null,[],[null],[[0,0,100]],[[-1,0,0,0]],
     [[0,0,0,0],[0,1,5,1]],[[0,0,30,0],[150,5,30,1]],
     [[0,5,101,0]],[[0,5,NaN,0]],[[0,NaN,50,0]],[[0,null,50,0]],[[0,17.49,90,1]]]) {
  assert.deepEqual(previewCompensation(h,samples),[])
}
for (const bad of [{pLoad:6},{qLoad:0},{qLoad:6},{q2:2},{p2:4},{u1:70},{q1:NaN},{u1:'40'}]) {
  assert.deepEqual(previewCompensation({...h,...bad},rows),[])
  assert.equal(previewTargets({...h,...bad},2,60,1),null)
}
assert.deepEqual(previewCompensation({...h,fixed:0},rows),[])
console.log('Offline estimates OK: history, filter, command interpolation and return scenarios')
