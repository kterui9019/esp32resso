// History-only approximation of src/hydraulics.h. No live commands or writes.
function previewHydraulics(h) {
  if (!h) return null
  const {p1,q1,u1,p2,q2,u2,pMax,qMax,pLoad,qLoad} = h
  if (![p1,q1,u1,p2,q2,u2,pMax,qMax,pLoad,qLoad].every(Number.isFinite) ||
      !(q1 >= .1 && q2 >= q1+.5 && qMax >= q2 && qMax <= 15 &&
        p1 > 0 && p2 >= p1+.3 && pMax >= p2 && pMax <= 10 &&
        u1 > 0 && u1 < u2 && u2 < 100 && pLoad >= pMax+1 && pLoad <= 13 &&
        qLoad > 0 && qLoad < qMax)) return null
  const slope = (p2-p1)/(q2-q1), intercept = p1-slope*q1
  if (slope < .05 || slope > 3 || intercept < 1 || intercept > 8) return null
  function capacity(p) {
    const bounded = Math.min(pLoad,Math.max(p1,p))
    return qLoad+(pLoad-bounded)*(qMax-qLoad)/(pLoad-pMax)
  }
  const r1 = q1/capacity(p1), r2 = q2/capacity(p2)
  if (!(r1 > 0 && r1 < r2 && r2 <= 1)) return null
  function flow(u,p) {
    const fraction = u <= u1 ? u/u1*r1 :
      u <= u2 ? r1+(u-u1)/(u2-u1)*(r2-r1) : r2+(u-u2)/(100-u2)*(1-r2)
    return fraction*capacity(p)
  }
  return {flow,offset:q=>Math.min(pMax,intercept+slope*q)}
}

// Re-evaluate one recorded trajectory, not how a different controller would
// change it. Column 1 is already the five-reading average rounded to 0.001 bar.
// Column 2 holds the command AFTER update(), so filter using the previous row.
function previewCompensation(h,samples) {
  const model = previewHydraulics(h)
  if (!model || !Number.isFinite(h.fixed) || h.fixed < .1 || h.fixed > 10 ||
      !Array.isArray(samples) || !samples.length || samples.length > 2700) return []
  const rows = []
  let previous = 0, last = null, filtered = 0
  for (const s of samples) {
    if (!Array.isArray(s) || (s.length !== 4 && s.length !== 7)) return []
    const [ms,p,u] = s
    if (!Number.isSafeInteger(ms) || ms < 0 || (last !== null && ms <= last) ||
        !Number.isInteger(u) || u < 0 || u > 100) return []
    // Missing samples break the filter state. Never bridge the gap or invent
    // pressure during the post-stop tail, even if residual pressure is high.
    // ADC input <= 4.75 V, zero >= 0.38 V, 4 bar/V. A 14 bar
    // observation is possible in a normal shot, even at nonzero output.
    if (!Number.isFinite(p) || p < 0 || p > 17.48 || (last !== null && ms-last >= 150)) {
      if (u > 0) return []
      filtered = 0
    } else if (last !== null) {
      const dt = (ms-last)/1000
      filtered += (model.flow(previous,p)-filtered)*dt/(.3+dt)
    }
    const valid = previous > 0 && u > 0
    const estimate = loss => valid && p > loss ? p-loss : null
    rows.push([ms,estimate(h.fixed),estimate(model.offset(filtered))])
    previous = u
    last = ms
  }
  return rows
}

// Solve the nominal steady-state target at fixed command. Then suppose the
// load measurement alone omitted returnRate g/s and re-evaluate the pressure
// loss at that SAME upstream pressure. A scenario, not a bound on puck error.
function previewTargets(h,target,power,returnRate) {
  const model = previewHydraulics(h)
  if (!model || ![target,power,returnRate].every(Number.isFinite) ||
      target < .1 || target+h.pMax > h.pLoad ||
      power < 1 || power > 100 || returnRate < 0) return null
  const alt = previewHydraulics({...h,qLoad:h.qLoad+returnRate})
  if (!alt) return null
  // Offset decreases or stays constant with pressure, even for steep fits.
  let lo = target, hi = target+h.pMax
  for (let i=0; i<32; i++) {
    const p = (lo+hi)/2
    if (p < target+model.offset(model.flow(power,p))) lo = p
    else hi = p
  }
  const upstream = (lo+hi)/2
  const loss = m => m.offset(m.flow(power,upstream))
  return {upstream,shift:Math.abs(loss(alt)-loss(model))}
}

if (typeof module !== 'undefined' && module.exports) module.exports = {previewCompensation,previewTargets}
