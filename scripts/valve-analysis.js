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

function measurePlateau(points, allowRipple = false) {
  const n = points.length
  if (n < 28 || points[n-1][0] - points[0][0] < 4000)
    return emptyPlateau('安定区間が4秒未満です')
  if (points.some(([,p,,g]) => !Number.isFinite(p) || !Number.isFinite(g) ||
        p < 0 || p > 13 || g < -1 || g > 3000))
    return emptyPlateau('圧力または重量が欠損・範囲外です')

  // Use elapsed times rather than assuming periodic BLE weight updates.
  const mean = fn => points.reduce((sum, s) => sum + fn(s), 0) / n
  const p = mean(s => s[1]), power = mean(s => s[2])
  const t = mean(s => s[0]), g = mean(s => s[3])
  const dt = s => (s[0] - t) / 1000
  const q = rate(points,3)
  const rounded = x => Math.round(x * 10000) / 10000
  const sd = Math.sqrt(mean(s => (s[1] - p) ** 2))
  const pulsing = sd > .16 || points.some(s => Math.abs(s[1] - p) > .45)
  const row = reason => ({p:rounded(p), q:rounded(q), power:rounded(power), reason,
                          sd:rounded(sd), pulsing:!reason && pulsing})
  if (q < .1 || q > 15) return row('流量が不足または範囲外です')
  if (pulsing && !(allowRipple && stableRipple(points,p,sd)))
    return row('圧力が安定していません')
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

function analyzeValve(samples) {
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
    const row = measurePlateau(window, true)
    if (!row.reason) {
      if (row.p > 10) row.reason = '圧力が校正範囲外です'
      else if (i === 6 && row.power !== 100) row.reason = '100%出力の記録が必要です'
      else if (i < 6 && (Math.abs(row.p - (4 + i * .5)) > .35 || row.power >= 100))
        row.reason = '目標圧に追従していません'
    }
    rows.push(row)
  }
  const cap = rows[6]
  const issue = fullOutputIssue(samples)
  if (issue) {
    cap.reason = issue
    return fail(issue)
  }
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
    // Prefer a low and a mid-flow point, away from the noisy cracking region.
    const cost = Math.abs(a.q - 1) + Math.abs(b.q - 2.5)
    if (cost >= score) continue
    score = cost
    pair = [a,b]
  }
  if (!pair) return fail('圧力・流量・出力の増加と測定間隔を確認してください')
  const [a,b] = pair
  a.selected = b.selected = cap.selected = true
  const valve = {p1:a.p, q1:a.q, u1:a.power, p2:b.p, q2:b.q, u2:b.power,
                 pMax:cap.p, qMax:cap.q}
  return {rows, valve, reason:''}
}

// A separate loaded run is necessary. Never infer pump capacity under load
// from the pressure steps of the free-flow calibration.
function analyzeLoad(samples) {
  const error = archiveIssue(samples)
  if (error) return emptyPlateau(error)
  const full = samples.filter(s => s[2] === 100)
  if (!full.length) return emptyPlateau('100%出力の記録がありません')
  const start = full[0][0], end = full[full.length-1][0]
  if (samples.some(s => s[0] > start && s[0] < end && s[2] !== 100))
    return emptyPlateau('100%出力の区間を1つだけ含む記録を選択してください')
  return measurePlateau(full.filter(s => s[0] >= end - 4150))
}

if (typeof module !== 'undefined' && module.exports) module.exports = {analyzeValve, analyzeLoad}
