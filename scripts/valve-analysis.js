// Archive samples are [elapsed ms, upstream bar, output %, scale g].
// Only fit steady intervals. Cup flow is not pump flow during puck saturation.
function archiveIssue(samples) {
  if (!Array.isArray(samples) || !samples.length || samples.length > 2700)
    return 'ショット履歴を選択してください'
  let last = -1
  for (const s of samples) {
    if (!Array.isArray(s) || s.length !== 4 || !Number.isInteger(s[0]) ||
        s[0] < 0 || s[0] <= last || !Number.isInteger(s[2]) || s[2] < 0 || s[2] > 100)
      return 'ショット履歴の形式または時刻を確認してください'
    if (last >= 0 && s[0] - last >= 150 && s[2] > 0)
      return '計測に空白があります'
    last = s[0]
  }
  return ''
}

function emptyPlateau(reason) {
  return {p:null, q:null, power:null, reason}
}

function rate(points, column) {
  const t = points.reduce((sum,s) => sum + s[0], 0) / points.length
  const value = points.reduce((sum,s) => sum + s[column], 0) / points.length
  let xy = 0, xx = 0
  for (const s of points) {
    const dt = (s[0] - t) / 1000
    xy += dt * (s[column] - value)
    xx += dt * dt
  }
  return xy / xx
}

// A repeating pressure ripple can have a steady mean. Never smooth the
// recorded values used for the fit, the weight checks or the live controller.
function stableRipple(points, p, sd) {
  if (sd > .5 || Math.abs(rate(points,1)) > .1) return false
  let side = 0, crossings = 0, firstCross, lastCross
  for (let i = 0; i < points.length; i++) {
    const diff = points[i][1] - p
    if (Math.abs(diff) > 1 || (i && Math.abs(points[i][1] - points[i-1][1]) > .9))
      return false
    if (Math.abs(diff) <= .16) continue
    if (side && side !== Math.sign(diff)) {
      if (!crossings) firstCross = points[i][0]
      lastCross = points[i][0]
      crossings++
    }
    side = Math.sign(diff)
  }
  if (crossings < 4 || lastCross - firstCross < 2000) return false
  // Check every complete 1.5 s moving average against the original limits.
  let sum = 0, start = 0, squared = 0, count = 0
  for (let i = 0; i < points.length; i++) {
    sum += points[i][1]
    if (points[i][0] - points[0][0] < 1500) continue
    while (points[i][0] - points[start][0] >= 1500) sum -= points[start++][1]
    const error = sum / (i - start + 1) - p
    if (Math.abs(error) > .45) return false
    squared += error * error
    count++
  }
  return count > 0 && Math.sqrt(squared / count) <= .16
}

// Only for a separately supplied 100% stage. A near-20 Hz stream can have
// an alternating component. Check both possible pair alignments against
// the original pressure limits. Neither replaces the raw measurements.
function alternatingPressure(points, p, sd) {
  if (sd > .6 || Math.abs(rate(points,1)) > .1) return false
  let turns = 0, previous = 0
  for (let i = 0; i < points.length; i++) {
    if (Math.abs(points[i][1]-p) > 1.25) return false
    if (!i) continue
    const ms = points[i][0]-points[i-1][0], delta = points[i][1]-points[i-1][1]
    if (ms < 40 || ms > 60 || Math.abs(delta) > .9) return false
    if (previous*delta < 0) turns++
    previous = delta
  }
  if (turns < .9*(points.length-2)) return false
  for (const offset of [0,1]) {
    const pairs = []
    for (let i = offset; i+1 < points.length; i+=2) {
      const a = points[i], b = points[i+1]
      pairs.push([(a[0]+b[0])/2,(a[1]+b[1])/2])
    }
    if (!steadyPressure(pairs,true).ok) return false
  }
  return true
}

function steadyPressure(points, allowRipple) {
  const p = points.reduce((sum,s)=>sum+s[1],0) / points.length
  const sd = Math.sqrt(points.reduce((sum,s)=>sum+(s[1]-p)**2,0) / points.length)
  const pulsing = sd > .16 || points.some(s=>Math.abs(s[1]-p) > .45)
  return {p,sd,pulsing,ok:!pulsing || (allowRipple && stableRipple(points,p,sd))}
}

function measurePlateau(points, allowRipple = false, pairedCap = false) {
  const n = points.length
  if (n < 28 || points[n-1][0] - points[0][0] < 4000)
    return emptyPlateau('安定区間が4秒未満です')
  if (points.some(([,p,,g]) => !Number.isFinite(p) || !Number.isFinite(g) ||
        p < 0 || p > 13 || g < -1 || g > 3000))
    return emptyPlateau('圧力または重量が欠損・範囲外です')

  // Use elapsed times rather than assuming periodic BLE weight updates.
  const mean = fn => points.reduce((sum, s) => sum + fn(s), 0) / n
  const {p,sd,pulsing,ok} = steadyPressure(points,allowRipple)
  const power = mean(s => s[2])
  const t = mean(s => s[0]), g = mean(s => s[3])
  const dt = s => (s[0] - t) / 1000
  const q = rate(points,3)
  const rounded = x => Math.round(x * 10000) / 10000
  const alternating = !ok && pairedCap && power === 100 && alternatingPressure(points,p,sd)
  const row = reason => ({p:rounded(p), q:rounded(q), power:rounded(power), reason,
                          sd:rounded(sd), pulsing:!reason && pulsing, alternating})
  if (q < .1 || q > 15) return row('流量が不足または範囲外です')
  if (!ok && !alternating)
    return {...row('圧力が安定していません'), issue:'pressure'}
  if (points.some(s => !s[2] || Math.abs(s[2] - power) > 12))
    return row('出力が安定していません')
  let lastChange = points[0][0]
  for (let i = 1; i < n; i++) {
    const change = points[i][3] - points[i-1][3]
    if (change < -.3 || points[i][0] - lastChange > 1500)
      return row('重量が減少または停滞しています')
    if (change !== 0) lastChange = points[i][0]
  }
  if (Math.sqrt(mean(s => (s[3] - g - q * dt(s)) ** 2)) > .10 + .15 * q)
    return row('流量が安定していません')
  return row('')
}

// Compare disjoint intervals of the commanded full-output stage. The tail
// after 56 s is post-stop drainage and must never enter this comparison.
function fullOutputIssue(samples) {
  const full = samples.filter(s => s[0] >= 48500 && s[0] <= 55800)
  if (full.some(([,p,u,g]) => u !== 100 || !Number.isFinite(g) || !Number.isFinite(p) ||
      p < 0 || p > 10 || g < -1 || g > 3000))
    return '最大出力区間の指令・圧力・重量を確認してください'
  const first = full.filter(s => s[0] < 52000)
  const last = full.filter(s => s[0] >= 53000)
  if (first.length < 2 || last.length < 2 ||
      first[first.length-1][0] - first[0][0] < 3200 || last[last.length-1][0] - last[0][0] < 2500)
    return '最大出力区間の記録が不足しています'
  const before = rate(first,3), after = rate(last,3)
  if (before >= 1 && after < before * .65 && before - after >= 1)
    return '100%指令中に流量が低下（'+before.toFixed(2)+' → '+after.toFixed(2)+' g/s）。給水とタンクの取り付けを確認してください'
  return ''
}

function calibrationRows(samples, paired = false) {
  const rows = []
  const fail = reason => ({rows, valve:null, reason})
  const error = archiveIssue(samples)
  if (error) return fail(error)
  if (samples[0][0] > 100 || samples[samples.length-1][0] < 56000)
    return fail('校正7工程の履歴が必要です')
  // Leave margins for pressure settling, stage timing jitter and scale lag.
  for (let i = 0; i < 7; i++) {
    const start = i * 8000
    const window = samples.filter(s => s[0] >= start + 3500 && s[0] <= start + 7800)
    const row = measurePlateau(window, true, paired && i === 6)
    if (!row.reason) {
      if (row.p > 10) row.reason = '圧力が校正範囲外です'
      else if (i === 6 && row.power !== 100) row.reason = '100%出力の記録が必要です'
      else if (i < 6 && (Math.abs(row.p - (4 + i * .5)) > .35 || row.power >= 100))
        row.reason = '目標圧に追従していません'
    }
    rows.push(row)
  }
  return {rows,reason:''}
}

function analyzeValve(samples) {
  const report = calibrationRows(samples)
  if (report.reason) return report
  const {rows} = report
  const issue = fullOutputIssue(samples)
  if (issue) {
    rows[6].reason = issue
    return {rows, valve:null, reason:issue}
  }
  return selectValve(rows)
}

function selectValve(rows, witnesses = null) {
  const fail = reason => ({rows, valve:null, reason})
  const cap = rows[6]
  if (cap.reason) return fail('最大出力の測定で'+cap.reason)
  const valid = rows.slice(0, 6).filter(r => !r.reason)
  if (valid.length < 2) return fail('安定して通水した工程が2点以上必要です')
  let pair = null, score = Infinity
  for (const a of valid) for (const b of valid) {
    const dp = b.p - a.p, dq = b.q - a.q
    if (dp < .3 || dq < .5 || b.p > cap.p || b.q > cap.q ||
        a.power <= 0 || b.power <= a.power || b.power >= 100) continue
    const slope = dp / dq, intercept = a.p - slope * a.q
    if (slope < .05 || slope > 3 || intercept < 1 || intercept > 8) continue
    if (witnesses) {
      // Require a second observation near the middle point and a consistent
      // upper end of the fitted line, not just two independently valid runs.
      const error = r => Math.abs(r.p - (intercept + slope*r.q))
      if (error(cap) > .2 || !witnesses.some(r => !r.reason &&
          Math.abs(r.q-b.q) <= .15*b.q && Math.abs(r.power-b.power) <= 8 &&
          Math.abs(r.p-b.p) <= .2 && error(r) <= .2)) continue
    }
    // Prefer a low and a mid-flow point, away from the noisy cracking region.
    const cost = Math.abs(a.q - 1) + Math.abs(b.q - 2.5)
    if (cost >= score) continue
    score = cost
    pair = [a,b]
  }
  if (!pair) return fail(witnesses ? '2件の中流量点と最大出力の整合性を確認できません' :
    '圧力・流量・出力の増加と測定間隔を確認してください')
  const [a,b] = pair
  a.selected = b.selected = cap.selected = true
  const valve = {p1:a.p, q1:a.q, u1:a.power, p2:b.p, q2:b.q, u2:b.power,
                 pMax:cap.p, qMax:cap.q}
  return {rows, valve, reason:''}
}

// The first run supplies BOTH valve points. Its early full-output interval
// is only a cross-check, never a substitute for the second run's cap.
function analyzeValvePair(primary, maximum) {
  const fail = reason => ({rows:[], valve:null, reason})
  for (const run of [primary,maximum]) {
    if (!run || run.calibration !== true || run.partial !== false || run.stop !== 'done' ||
        run.estimates || !Array.isArray(run.samples) || run.count !== run.samples.length)
      return fail('完了したバルブ校正の履歴を2件選択してください')
  }
  const base = calibrationRows(primary.samples)
  if (base.reason) return base
  const other = calibrationRows(maximum.samples,true)
  if (other.reason) return other
  if (JSON.stringify(primary.samples) === JSON.stringify(maximum.samples))
    return fail('異なる2件の校正履歴が必要です')
  const trouble = fullOutputIssue(maximum.samples)
  if (trouble) return fail(trouble)
  const cap = other.rows[6]
  if (cap.reason) return fail('別履歴の最大出力の測定で'+cap.reason)
  function interval(run,from,to,includeEnd=false) {
    const z = run.samples.filter(s=>s[0]>=from && (includeEnd ? s[0]<=to : s[0]<to))
    if (z.length < 2 || z[z.length-1][0]-z[0][0] < to-from-300 ||
        z.some(([,p,u,g])=>u!==100 || !Number.isFinite(p) || p<0 || p>10 ||
          !Number.isFinite(g) || g< -1 || g>3000)) return null
    const q = rate(z,3)
    const mean = k => z.reduce((sum,s)=>sum+s[k],0)/z.length
    const t = mean(0), g = mean(3)
    if (q < .1 || q > 15 || z.some((s,i)=>i && s[3]<z[i-1][3]-.3) ||
        Math.sqrt(z.reduce((sum,s)=>sum+(s[3]-g-q*(s[0]-t)/1000)**2,0)/z.length) > .1+.15*q)
      return null
    return {p:mean(1),q}
  }
  const early = interval(primary,48500,52000)
  const before = interval(maximum,48500,52000), after = interval(maximum,53000,55800,true)
  const agrees = (a,b) => a && b && Math.abs(a.p-b.p) <= .2 && Math.abs(a.q-b.q) <= cap.q*.1
  if (!agrees(before,after) || !agrees(before,cap) || !agrees(after,cap))
    return fail('最大出力の前後で圧力または流量が変わっています')
  if (!agrees(early,cap)) return fail('2件の最大出力時の圧力または流量が一致しません')
  return selectValve([...base.rows.slice(0,6),cap],other.rows.slice(0,6))
}

// A separate loaded run is necessary. Never infer pump capacity under load
// from the pressure steps of the free-flow calibration.
function fullLoadInterval(samples) {
  const error = archiveIssue(samples)
  if (error) return emptyPlateau(error)
  const full = samples.filter(s => s[2] === 100)
  if (!full.length) return emptyPlateau('100%出力の記録がありません')
  const start = full[0][0], end = full[full.length-1][0]
  if (samples.some(s => s[0] > start && s[0] < end && s[2] !== 100))
    return emptyPlateau('100%出力の区間を1つだけ含む記録を選択してください')
  return {full,start,end}
}

function analyzeLoad(samples) {
  const run = fullLoadInterval(samples)
  if (run.reason) return run
  return measurePlateau(run.full.filter(s => s[0] >= run.end - 4150))
}

// Provisional only. Stable cup flow cannot establish that the bypass is closed.
// End at the last 100% sample even if a different window would fit better.
function analyzeLoadTrial(samples) {
  const run = fullLoadInterval(samples)
  if (run.reason) return run
  const {full,start,end} = run
  if (end-start < 8000) return emptyPlateau('100%出力の記録が8秒未満です')
  if (full.some(([,p,,g]) => !Number.isFinite(p) || p<0 || p>13 ||
      !Number.isFinite(g) || g< -1 || g>3000))
    return emptyPlateau('圧力または重量が欠損・範囲外です')
  const tail = full.filter(s => s[0] >= end-8000)
  const point = measurePlateau(tail,true)
  if (point.reason) return point
  const first = tail.filter(s => s[0] < end-4000)
  const last = tail.filter(s => s[0] >= end-4000)
  const pressure = rows => rows.reduce((sum,s) => sum+s[1],0)/rows.length
  if (Math.abs(pressure(first)-pressure(last)) > .2 ||
      Math.abs(rate(first,3)-rate(last,3)) > .1*point.q)
    return emptyPlateau('前半と後半の4秒間で圧力または流量が変わっています')
  return {...point,startMs:tail[0][0],endMs:end}
}

// The two-shot workflow accepts only complete dedicated runs. Keep the
// individual analyzers available for inspecting other recordings manually.
function fitCalibration(valve, load, maximum = null) {
  function complete(shot, label, open) {
    if (!shot || shot.partial !== false || shot.stop !== 'done' || shot.estimates ||
        !Array.isArray(shot.samples) || shot.count !== shot.samples.length ||
        (open ? shot.calibration !== true : shot.calibration || shot.name !== '負荷測定'))
      throw Error(label+'の完了した記録を選んでください')
    const issue = archiveIssue(shot.samples)
    if (issue) throw Error(label+'：'+issue)
    if (shot.samples.some(s => !Number.isFinite(s[1]) || !Number.isFinite(s[3])))
      throw Error(label+'の圧力または重量が欠けています')
  }
  complete(valve, '空流し', true)
  if (maximum) complete(maximum, '最大出力用の空流し', true)
  complete(load, '負荷測定', false)
  const result = maximum ? analyzeValvePair(valve, maximum) : analyzeValve(valve.samples)
  if (!result.valve) throw Error('空流し：'+result.reason)
  const full = fullLoadInterval(load.samples)
  if (full.reason || full.start > 150 || full.end < 19850 || full.end > 20150 ||
      load.samples.some(s => s[2] !== 0 && s[2] !== 100))
    throw Error('負荷測定には出力100%で20秒の記録が必要です')
  let point = analyzeLoad(load.samples)
  if (point.issue === 'pressure') point = analyzeLoadTrial(load.samples)
  if (point.reason) throw Error('負荷測定：'+point.reason)
  if (point.p < result.valve.pMax+2) throw Error('負荷測定の圧力が不足しています')
  return {...result.valve, pLoad:point.p, qLoad:point.q}
}

if (typeof module !== 'undefined' && module.exports) module.exports = {analyzeValve, analyzeValvePair, analyzeLoad, analyzeLoadTrial, fitCalibration}
