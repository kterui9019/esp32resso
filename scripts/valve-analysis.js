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

function measurePlateau(points) {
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
  const q = mean(s => dt(s) * (s[3] - g)) / mean(s => dt(s) ** 2)
  const rounded = x => Math.round(x * 10000) / 10000
  const row = reason => ({p:rounded(p), q:rounded(q), power:rounded(power), reason})
  if (q < .1 || q > 15) return row('流量が不足または範囲外です')
  if (points.some(s => Math.abs(s[1] - p) > .45) ||
      Math.sqrt(mean(s => (s[1] - p) ** 2)) > .16)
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
    const row = measurePlateau(window)
    if (!row.reason) {
      if (row.p > 10) row.reason = '圧力が校正範囲外です'
      else if (i === 6 && row.power !== 100) row.reason = '100%出力の記録が必要です'
      else if (i < 6 && (Math.abs(row.p - (4 + i * .5)) > .35 || row.power >= 100))
        row.reason = '目標圧に追従していません'
    }
    rows.push(row)
  }
  const cap = rows[6]
  if (cap.reason) return fail('最大出力の測定を確認してください')
  const valid = rows.slice(0, 6).filter(r => !r.reason)
  if (valid.length < 2) return fail('安定して通水した工程が2点以上必要です')
  let valve = null, score = Infinity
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
    valve = {p1:a.p, q1:a.q, u1:a.power, p2:b.p, q2:b.q, u2:b.power,
             pMax:cap.p, qMax:cap.q}
  }
  return valve ? {rows, valve, reason:''} : fail('圧力・流量・出力の増加と測定間隔を確認してください')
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
