#pragma once
const char PAGE[] PROGMEM = R"HTML(<!doctype html>
<html lang="ja"><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1,viewport-fit=cover">
<meta name="theme-color" content="#101317"><title>ECP3220J | 抽出コントロール</title>
<style>
:root{color-scheme:dark;--bg:#101317;--panel:#191e24;--line:#2d353e;--light:#f4f6f8;--muted:#a7b1bd;--green:#61e1ac;--orange:#ffb05e;--blue:#6ecaff;--red:#ff665e}
*{box-sizing:border-box;-webkit-tap-highlight-color:transparent}
[hidden]{display:none!important}
body{margin:0;background:var(--bg);color:var(--light);font:15px/1.45 system-ui,-apple-system,sans-serif;font-variant-numeric:tabular-nums}
main{max-width:944px;margin:auto;padding:0 14px calc(132px + env(safe-area-inset-bottom))}
header,nav,.row,.actions,.stat,.cup,.line,.graphHead,.tool,.scale,.steppers{display:flex;align-items:center;gap:9px}
header,.row,.actions,.graphHead,.scale{justify-content:space-between}
header{padding:15px 0 12px;gap:6px}header strong{font-size:17px;letter-spacing:.7px;font-weight:720}
header small{font:500 11px ui-monospace,monospace;color:var(--muted);letter-spacing:.1px}
#state{font-size:12px;color:var(--green);margin-left:auto;white-space:nowrap}
#sync{font:500 12px ui-monospace,monospace;border-left:1px solid var(--line);padding-left:9px}
svg{width:20px;height:20px;stroke:currentColor;stroke-width:1.8;stroke-linecap:round;stroke-linejoin:round;fill:none;flex-shrink:0}
header svg{color:var(--orange);width:26px;height:26px;stroke-width:2.1}
button,input,a,select{color:inherit;background:#29313a;border:1px solid #38424c;border-radius:10px;font:inherit;min-width:0;min-height:44px;padding:9px 12px;text-decoration:none;cursor:pointer;touch-action:manipulation}
button,a{font-weight:570}
button:disabled,input:disabled,select:disabled{opacity:.47;cursor:default}
button:not(:disabled):active,a:active{filter:brightness(1.26)}
:focus-visible{outline:2px solid var(--blue);outline-offset:2px}
input,select{font-size:16px;width:100%;margin:5px 0 9px;accent-color:var(--orange);background:#10151a}
button svg{vertical-align:middle}
nav{display:grid;grid-template-columns:1fr 1.38fr .93fr .93fr;gap:3px;border-bottom:1px solid var(--line);margin:0 0 14px}
nav button{background:none;border:0;border-radius:0;padding:6px 0 10px;display:flex;gap:6px;align-items:center;justify-content:center;position:relative;font-size:13px;white-space:nowrap;color:var(--muted)}
nav button[aria-pressed=true]{color:var(--orange)}
nav button[aria-pressed=true]:after{content:'';position:absolute;height:3px;bottom:-1px;background:currentColor;left:6%;right:6%;border-radius:4px}
nav svg{width:17px;height:17px}
h2,summary{font-size:16px;margin:0;font-weight:650}
p{margin:8px 0;overflow-wrap:anywhere}p:empty{display:none}
small,label,p{color:var(--muted);font-size:13px}
details,section.panel{padding:15px;margin:12px 0 0;background:var(--panel);border:1px solid var(--line);border-radius:14px}
summary{cursor:pointer;list-style:none;min-height:24px;overflow-wrap:anywhere}
summary::-webkit-details-marker{display:none}summary:after{content:'＋';color:var(--muted);float:right}details[open]>summary:after{content:'−'}details[open]>summary{margin-bottom:13px}
fieldset{margin:0;border:0;padding:0;min-width:0}article{margin:12px 0;border:1px solid var(--line);background:#20262e;padding:12px;border-radius:12px;counter-increment:steps}
article .row:before{content:counter(steps,decimal-leading-zero);font:600 14px monospace;color:var(--orange)}
article button,#list button+button,#erase{padding:8px;color:#ffa59e;background:none;border-color:transparent;font-size:13px;white-space:nowrap}
.grid{display:grid;grid-template-columns:repeat(2,minmax(0,1fr));gap:5px 12px}
#save,#gains{background:var(--orange);color:#24170b;border:0}#save{flex:1}
#debug{white-space:pre-line;overflow-wrap:anywhere;color:var(--muted);font-size:13px;margin:8px 0}
#profileBox{display:grid;grid-template-columns:minmax(0,1fr) auto;gap:9px}
.picker{position:relative;display:flex;align-items:center;gap:10px;min-width:0;background:var(--panel);border:1px solid var(--line);border-radius:12px;padding:0 12px;min-height:54px}
.picker span{min-width:0}.picker b{display:block;font-size:17px;overflow:hidden;text-overflow:ellipsis;white-space:nowrap;color:var(--light);line-height:1.25}
.picker small{font-size:10px;letter-spacing:1.5px;font-weight:700}.picker svg{color:var(--orange)}.picker svg:last-of-type{margin-left:auto;width:15px;color:var(--muted)}
.picker select{position:absolute;inset:0;width:100%;height:100%;margin:0;opacity:0}
.picker:focus-within{border-color:var(--blue)}
#tare{border-color:#345168;background:#1b303e;color:#a8dfff;font-size:13px;white-space:nowrap}
#preheatTime{display:flex;align-items:center;gap:5px;white-space:nowrap}
#preheatSeconds{width:64px;margin:0;padding:7px 5px;text-align:center;color:var(--light);background:var(--panel)}
#preheatSeconds[aria-invalid=true]{border-color:var(--orange)}
#tare svg{margin-right:4px;width:17px;vertical-align:-5px}
.metrics{display:grid;grid-template-columns:1.08fr 1fr 1fr .88fr;gap:0;margin:18px 0}
.metrics>div{min-width:0;text-align:center;border-left:1px solid var(--line)}
.metrics>div:first-child{border:0}
.metrics small{display:block;font-size:12px;line-height:1.3;color:inherit}.metrics small i{font-style:normal;opacity:.75;margin-left:3px}
.metrics b{display:block;line-height:1.25;font-size:clamp(23px,7.5vw,45px);letter-spacing:-1px;font-weight:590;margin-top:3px}
.mint,#instant,#mean{color:var(--green)}.blue{color:var(--blue)}.gold,#percent{color:var(--orange)}
.graph{background:#151a20;border:1px solid var(--line);border-radius:14px;padding:11px 10px 8px;overflow:hidden}
.graphHead{min-height:27px}.stat{gap:7px;min-width:0}#stage{font-size:14px;overflow:hidden;white-space:nowrap;text-overflow:ellipsis}
.stat:before{content:'';width:7px;height:7px;background:#93a0ae;border-radius:50%;flex:none}.running .stat:before{background:var(--green);box-shadow:0 0 9px #69ffc8a8}
#scopeLabel{font-size:11px;white-space:nowrap}
canvas{display:block;width:100%;height:clamp(165px,25svh,280px);margin:5px auto}
.key{display:flex;align-items:center;gap:12px;flex-wrap:wrap;padding-left:4px;font-size:12px}
.key span:before{content:'';display:inline-block;vertical-align:middle;margin:0 5px 2px 0;width:13px;border-top:2px solid currentColor}
.key .dash:before{border-top-style:dashed}
#manual{padding:8px 2px 0}#speed{margin:0;cursor:pointer;min-width:0;border:0;flex:1;min-height:39px;padding:0}
.steppers button{width:44px;padding:0;font-size:19px;line-height:1}
.scale{padding:9px 0 0;flex-wrap:wrap}#ble{overflow-wrap:anywhere;color:var(--blue);flex:1}#fixedGoal{white-space:nowrap;font-size:13px;color:var(--blue)}
#brewInputs{display:flex;align-items:center;flex-wrap:wrap;gap:6px 10px;margin-top:9px;white-space:nowrap}
#doseRow{flex:auto;display:flex;align-items:center;justify-content:space-between;gap:5px;font-size:14px}
#brewInputs label{display:flex;align-items:center;gap:4px}
#grind,#dose{width:64px;margin:0;min-height:44px;padding:7px 6px;text-align:center;appearance:textfield;background:var(--panel);color:var(--light)}
#dose::-webkit-inner-spin-button{appearance:none}
#grind[aria-invalid=true],#dose[aria-invalid=true]{border-color:var(--orange)}
#ratioValue{color:var(--muted);font-variant-numeric:tabular-nums}
#goal{color:var(--blue);font-weight:650}
#finishFields{align-items:end}
#finishFields select{padding-inline:8px}
#finishFields.time{grid-template-columns:1fr}
#finishValue span{display:flex;gap:6px;align-items:baseline}
#finishPrefix{font-size:16px;color:var(--light);white-space:nowrap}
#brewInputs+.metrics{margin-top:13px}
@media(max-width:389px){#doseRow{font-size:13px}#dose,#grind{width:56px}#doseRow .blue{display:none}}
#desc{display:flex;overflow:auto;gap:5px;margin:10px 0 6px;scrollbar-width:thin}
#desc div{flex:1 0 55px;min-width:0;text-align:center;overflow-wrap:anywhere;border-radius:8px;border:1px solid var(--line);background:var(--panel);padding:6px 2px;color:var(--muted);font-size:12px}
#desc span{display:block;font-variant-numeric:tabular-nums}#desc b{display:block;font-size:13px;color:var(--light)}#desc div.now{color:var(--orange);border-color:var(--orange);background:#30251b}
#desc:empty{display:none}#progress{display:block;height:4px;background:#253544;border-radius:5px;margin:6px 0}
#progress i{display:block;height:100%;background:var(--blue);border-radius:5px}
#useGram{margin:8px 0}#warn,#notice,#rescueInfo,#recovery{color:#ffbf87}#saved{color:var(--green)}
#rescue{background:#30251c;border-radius:12px;padding:10px}#rescue button,#recovery a{display:block;width:100%;margin:7px 0;font-size:14px}#rescue button:first-child{background:var(--orange);color:#24170b}
#space{display:block;margin:10px 0}#list .row{border-top:1px solid var(--line);padding:9px 0}
#list button:first-child{flex:1;text-align:left}#name{color:var(--light)}#download{font-size:14px;color:var(--blue)}
#list small{display:block;margin-top:2px;font-weight:400}#detail{scroll-margin-top:12px;padding-bottom:12px}
#shotNotes{padding:12px 0;margin-bottom:12px;border-block:1px solid var(--line)}
#shotNotes label{display:flex;align-items:center;gap:8px;white-space:nowrap;min-width:0}
#grindNote{margin:0;color:var(--light)}#saveNotes{flex:none;color:var(--blue);font-size:14px}
#taste{display:block;width:100%;resize:vertical;font-family:inherit;font-size:16px;line-height:1.4;margin-top:8px;padding:9px 12px;background:#10151a;color:var(--light);border:1px solid #38424c;border-radius:10px}
#status{color:#ffd493;padding:8px;background:#30251c;border-radius:8px}
footer{position:fixed;z-index:4;bottom:0;left:50%;transform:translateX(-50%);width:min(944px,100%);padding:7px 14px calc(12px + env(safe-area-inset-bottom));background:#101317fa;border-top:1px solid var(--line)}
#reason{margin:0 auto 7px;text-align:center;min-height:18px;font-size:13px;line-height:1.38;color:#ffc68f}
#reason.ok{color:var(--green)}#reason:empty{display:none}
.actions button{font-size:17px;display:flex;justify-content:center;align-items:center;gap:10px;min-height:54px;border-radius:12px;border:0;font-weight:700}
#start{flex:1;background:var(--orange);color:#24170b}#stop{width:36%;background:#dc433e;color:white}
#start:disabled,#stop:disabled{background:#222831;color:#87929d;opacity:1;border:1px solid #2e363f}
#stop:enabled{flex:1.45}#start:disabled:before{opacity:.75}
.actions svg{width:17px;height:17px;fill:currentColor;stroke:currentColor}
#jump{margin:8px 0 0;width:100%;color:var(--orange)}
#editFields>p:first-child{margin-top:0}
@media(max-width:369px){#desc span{font-size:11px}main{padding-inline:10px}nav button{gap:4px;font-size:12px}nav svg{width:15px}header small{font-size:10px}header strong{font-size:15px}.metrics small{font-size:11px}.key{gap:8px;font-size:11px}.picker{gap:6px}.picker b{font-size:15px}#tare svg{display:none}#sync{font-size:11px}header{gap:4px}}
@media(max-height:745px){header{padding:9px 0 4px}nav{margin-bottom:9px}.metrics{margin:12px 0}.graph canvas{height:clamp(128px,22svh,165px)}.picker{min-height:48px}.actions button{min-height:48px}}
@media(min-width:740px){main{padding-inline:24px}nav button{font-size:15px}nav{max-width:590px;margin:0 auto 18px}.deck{display:grid;grid-template-columns:minmax(0,1.85fr) minmax(235px,1fr);gap:18px}.graph{grid-column:1;grid-row:1 / span 3}.graph canvas{height:clamp(225px,36svh,344px)}#desc{flex-direction:column;margin:0}#desc div{flex:auto;display:flex;align-items:center;justify-content:space-between;gap:6px;padding:8px}#desc span{flex-shrink:0}#desc{margin-block:10px}.metrics b{font-size:42px}footer{padding-inline:24px}#steps{display:grid;grid-template-columns:1fr 1fr;gap:12px}}
@media(max-height:500px) and (orientation:landscape){nav{margin-bottom:4px}header{padding:4px 0}footer{padding-block:5px}footer button{min-height:42px}.metrics{margin:5px 0}.metrics b{font-size:23px}.picker{min-height:40px}}
@media(max-width:739px) and (max-height:855px){header{padding:10px 0 7px}nav{margin-bottom:10px}.metrics{margin:14px 0}.graph canvas{height:clamp(120px,calc(100svh - 644px),210px)}}
@media(max-height:745px){header{padding:7px 0 3px}.metrics{margin:9px 0}.graph canvas{height:clamp(120px,calc(100svh - 605px),165px)}}
#hydro h3{font-size:14px;margin:18px 0 6px;color:var(--blue)}
#calRefresh{white-space:nowrap}#saveHydro{background:var(--orange);color:#24170b}
#hydro .grid button,#hydro .row button{font-size:14px;padding:8px}
#curve{height:175px}#modelInfo,#fitNotice,#hydroMsg{color:#ffca89}
#trialPanel{border:1px solid #465461;padding:12px;margin:12px 0;border-radius:12px;background:#13191f}
#trialPanel h3{margin:0 0 6px;font-size:15px}#trialPanel input{padding:0;min-height:32px;margin:2px auto}
#trialPanel output{float:right;color:var(--light);font-weight:650}
#trialPanel .grid div{font-size:12px;color:var(--muted)}
#trialPanel .grid b{display:block;color:var(--light);font-size:18px}
#trialPanel .key{gap:8px}#trialReadout{min-height:2.8em}
#trialImpact{padding:9px 10px;border-radius:8px;background:#222d34;color:#e4f3ff}
#fitRows p{border-top:1px solid var(--line);padding-top:7px}
#fitRows b{display:inline-block;min-width:2em}#fitRows small{display:block;margin-top:2px}
.violet{color:#c4a4ff}#estimates{display:grid;grid-template-columns:repeat(4,minmax(0,1fr));gap:4px;margin:0 0 10px;text-align:center}
#estimates small{font-size:11px}#estimates b{display:block;font-weight:580;font-size:14px}
#calWarning{color:var(--orange);display:flex;align-items:center;gap:10px;margin-bottom:12px}
#calAck{width:22px;flex:none;margin:0}
#trialSaved,#trialOffer{border-left:3px solid var(--orange);padding:3px 12px 10px;margin:12px 0;background:#222a30}
#quickApply{width:100%;background:var(--orange);color:#24170b;border:0;margin-top:8px}
#quickFields>div{border-bottom:1px solid var(--line);padding:6px 0}
#quickFields .row button{background:none;border-color:var(--line);color:var(--blue);padding-inline:12px}
#quickFields .row span{display:block;font-weight:600;font-size:15px}
#quickFields small{display:block}
#quickFields select{margin-top:10px}
#quickFields textarea{width:100%;min-height:88px;resize:vertical;border-radius:10px;border:1px solid var(--line);background:var(--bg);color:var(--light);font:16px monospace;padding:10px}
#quickFields input[type=file]{font-size:13px}
#extraCal,#advancedCal{background:none;border:0;padding:0;margin-top:12px}
#extraCal summary,#advancedCal summary{font-size:14px;color:var(--muted);padding:6px 0}
#advancedCal{border-top:1px solid var(--line);padding-top:8px}
#returnCal{margin:0 0 10px;width:100%}
#recipeHelp{padding:0;border:none;margin:0}
#recipeHelp summary{color:var(--muted);font-size:13px}
#steps .grid{grid-template-columns:minmax(0,1.65fr) minmax(0,1fr)}
#steps select{padding-inline:6px;font-size:14px}
#steps .modeInfo{grid-column:1/-1;display:block;margin:-7px 0 4px;line-height:1.5}
#steps .modeInfo:empty{display:none}
#capHelp{border:none;padding:0;margin:0 0 12px}
#capHelp summary{font-size:13px;color:var(--muted);font-weight:500}
#steps .wide{grid-column:1/-1}
#steps input[aria-invalid=true]{border-color:var(--orange)}
#saveTrial{color:#b5edff;background:#1a3344;border-color:#345168}
#saveTrial{width:100%}
#network h3{font-size:15px;margin:20px 0 7px;color:var(--blue)}
#network .grid button,#network .row button{padding:8px;font-size:14px}
#network a{display:inline-block;color:var(--blue);max-width:100%;overflow-wrap:anywhere}
#netCode{font:14px monospace;user-select:all}
#netStatus{white-space:pre-line}
#netRefresh{flex:none}
#updateAckLabel{display:flex;align-items:center;gap:9px;color:var(--orange);margin:10px 0}
#updateAck{flex:none;width:22px;margin:0}
#updateStart,#updateProgress,#homeJoin{width:100%}
#updateStart:enabled,#homeJoin:enabled{background:var(--orange);color:#24170b}
#updateProgress{accent-color:var(--green)}
</style>
<main>
<header><svg viewBox="0 0 28 28" aria-hidden="true"><path d="M3 13h17v4a8.5 8.5 0 0 1-17 0zM20 14h2a3.5 3.5 0 0 1 0 7h-2M7 9l3-5 3 5 3-6"/></svg><strong>ECP3220J</strong><small>DOT v4.0</small><span id="state">接続中…</span><small id="sync">Z-C —</small></header>
<nav aria-label="画面">
<button data-screen="brew" aria-pressed="true"><svg viewBox="0 0 24 24"><path d="M3 9h14v5a7 7 0 0 1-14 0zM17 10h2a3 3 0 0 1 0 6h-2M7 3v2m5-2v2"/></svg>抽出</button>
<button data-screen="recipes" aria-pressed="false"><svg viewBox="0 0 24 24"><path d="M3 4v16h18M5 16l4-7 5-1 5 5 2-1"/></svg>プロファイル</button>
<button data-screen="history" aria-pressed="false"><svg viewBox="0 0 24 24"><path d="M3 4v5h5M3.5 9a9 9 0 1 1 .5 8M12 7v5l4 2"/></svg>履歴</button>
<button data-screen="settings" aria-pressed="false"><svg viewBox="0 0 24 24"><path d="M4 6h5m4 0h7M4 12h10m4 0h2M4 18h2m4 0h10"/><circle cx="11" cy="6" r="2"/><circle cx="16" cy="12" r="2"/><circle cx="8" cy="18" r="2"/></svg>設定</button>
</nav>
<div id="brew" class="screen">
<div id="profileBox">
<label class="picker"><svg viewBox="0 0 24 24"><path d="M3 17h3l3-10h6l4 7h2"/></svg><span><small>PROFILE</small><b id="picked">手動</b></span>
<svg viewBox="0 0 24 24"><path d="M5 9l7 7 7-7"/></svg><select id="mode" aria-label="抽出モード"><option value="-1">手動</option></select></label>
<button id="tare" disabled><svg viewBox="0 0 24 24"><path d="M3 7h18M6 7l-3 12h18L18 7M10 12h4"/></svg>風袋引き</button>
<label id="preheatTime" hidden>通水<input type="number" id="preheatSeconds" inputmode="numeric" min="1" max="30" step="1" required value="5" aria-label="予熱の通水時間（秒）">秒</label>
</div>
<div id="brewInputs" hidden>
<label>挽き目<input id="grind" maxlength="24" autocomplete="off" spellcheck="false" placeholder="任意"></label>
<div id="doseRow" hidden>
<label>粉量<input type="number" id="dose" inputmode="decimal" min="1" max="100" step="0.1" required value="14" aria-label="粉量 g">g</label>
<span id="ratioValue"></span><span aria-hidden="true" class="blue">→</span><output id="goal" for="dose"></output>
</div>
</div>
<div class="metrics">
<div class="mint"><small><span id="valueLabel">実測圧</span><i>bar</i></small><b id="value">—</b></div>
<div class="blue"><small>重量<i>g</i></small><b id="grams">—</b></div>
<div><small>時間<i>s</i></small><b id="elapsed">0.0</b></div>
<div class="gold"><small>出力<i>%</i></small><b id="power">—</b></div>
</div>
<div id="estimates" hidden>
<small>上流実測 bar<b id="upstream" class="mint">—</b></small>
<small>損失 bar<b id="loss">—</b></small>
<small>推定供給 g/s<b id="flow">—</b></small>
<small>カップ g/s<b id="cupFlow" class="blue">—</b></small>
</div>
<p id="rangeStatus" class="gold"></p>
<label id="calWarning" hidden><input type="checkbox" id="calAck"><span id="calConsent"></span></label>
<button id="returnCal" hidden>校正画面に戻る</button>
<div class="deck">
<div class="graph">
<div class="graphHead"><div class="stat"><h2 id="stage">待機中</h2></div><small id="scopeLabel">直近 60 秒</small></div>
<canvas id="live" aria-label="抽出グラフ"></canvas>
<div class="key"><span class="mint" id="pressureKey">上流圧 bar</span><span class="gold">出力 %</span><span class="blue" id="massKey">重量 g</span><span class="dash" id="targetKey">上流目標</span><span class="violet" id="puckKey" hidden>推定パック圧</span></div>
</div>
<div>
<div class="scale"><small id="ble">DOT を検索中</small><span id="fixedGoal"></span></div>
<div id="progress" hidden><i></i></div>
<button id="useGram" hidden>DOT を g に設定して再確認</button>
<div id="manual"><div class="row"><label for="speed">手動出力</label><b id="percent">0 %</b></div>
<div class="steppers"><button id="less" aria-label="出力を1%下げる">−</button><input type="range" min="0" max="100" value="0" id="speed"><button id="more" aria-label="出力を1%上げる">＋</button></div></div>
<div id="desc" aria-label="抽出フェーズ"></div>
<div class="row" id="recipeInfo" hidden><small id="summary"></small><button id="switchView">目標を見る</button></div>
</div></div>
<p id="warn" role="alert"></p>
<p id="saved"></p>
<div id="rescue" hidden><button data-act="download">未保存のショットをJSONで保存</button><button data-act="retry">本体への保存を再試行</button><button data-act="discard">RAMの記録を破棄</button><p id="rescueInfo"></p></div>
</div>
<div class="screen" id="recipes" hidden>
<details id="editor" open><summary>プロファイル編集</summary>
<fieldset id="editFields">
<select aria-label="編集するプロファイル" id="editPick"></select>
<label>プロファイル名<input id="pname" maxlength="20"></label>
<div id="finishFields" class="grid">
<label>終了条件<select id="finishKind"><option value="ratio">レシオ</option><option value="weight">固定重量</option><option value="time">時間</option></select></label>
<label id="finishValue"><b id="finishLabel">粉量と抽出量</b><span><strong id="finishPrefix">1 :</strong><input type="number" id="finishGoal" inputmode="decimal" step=".01" min=".1" max="10" value="2"></span></label>
</div>
<div id="steps"></div>
<p><button id="add">＋ フェーズ</button></p>
<details id="recipeHelp"><summary>設定のヒント</summary><small>レシオの目標は粉量 × 倍率です。レシオと固定重量では、どの工程でも目標から滴下補正を引いた重量で停止します。最終工程の秒数は上限です。予熱などは「時間」を選びます。最大8件、各8段階、合計120秒まで。</small></details>
<p class="row"><button id="save">保存</button><button id="copy">複製</button><button id="erase">削除</button></p>
</fieldset></details>
<button id="jump">抽出画面に戻る</button></div>
<div class="screen" id="history" hidden>
<section class="panel">
<div class="row"><h2>ショット履歴</h2><button id="reload">更新</button></div>
<small id="space">空き容量を確認中…</small><div id="recovery"></div>
<div id="detail" hidden><small id="shotWhen" class="blue"></small><p id="name"></p><p id="stopDetail" class="gold"></p>
<fieldset id="shotNotes">
<div class="row"><label>挽き目<input id="grindNote" maxlength="24" autocomplete="off"></label><button id="saveNotes" disabled>メモを保存</button></div>
<textarea id="taste" rows="2" maxlength="240" aria-label="味メモ" placeholder="味メモ"></textarea>
</fieldset>
<p id="notesStatus" class="gold" role="status"></p>
<small><span class="mint">━ 圧力 bar</span>　<span class="gold">━ 出力 %</span>　<span class="blue">━ 重量 g（0〜100）</span></small><canvas id="plot"></canvas><p id="archiveKey" class="violet"></p>
<div class="row"><a id="download" download>JSONを保存</a><button id="close">閉じる</button></div></div>
<div id="list"></div>
</section>
</div>
<div class="screen" id="settings" hidden>
<details id="hydro"><summary>圧力の校正 <small id="hydroState">未校正</small></summary>
<fieldset id="hydroFields" disabled>
<fieldset id="quickFields">
<div id="freeRow"><div class="row"><div><span>1　空流し</span><small>ホルダーなし · 56秒</small></div><button id="runFree">抽出へ</button></div></div>
<div id="loadRow"><div class="row"><div><span>2　負荷測定</span><small>加圧バスケット・粉なし<br>出力100% · 20秒</small></div><button id="runLoad">抽出へ</button></div></div>
<details id="extraCal"><summary>最大出力に別の空流しを使う</summary><div id="maxRow"></div></details>
<button id="quickApply">解析して校正を保存</button>
</fieldset>
<p id="quickMsg" class="gold" role="status"></p>
<details id="advancedCal"><summary>詳細設定・手動解析</summary>
<details id="capHelp" hidden><summary>校正範囲と圧力の上限</summary><p id="capReason"></p></details>
<p>校正は全プロファイルの「圧力」に適用します。開始条件と過圧停止はセンサーの実測値で判定します。</p>
<div id="trialSaved" hidden>
<p id="trialState" class="gold"></p>
<button id="clearTrial">暫定値を解除</button>
</div>
<p id="trialMsg" role="status" class="gold"></p>
<label>固定補正（bar）<input type="number" min="0.1" max="10" step="any" id="fixed" placeholder="未設定"></label>
<p>固定補正だけなら、この値だけ入力して保存できます。空欄で無効になります。</p>
<h3>1　空流しの記録</h3>
<p>「抽出」画面で「バルブ校正」を選べます。ポルタフィルターなしで、実測目標 4〜6.5 bar の6段階と出力100%を各8秒。</p>
<p>水タンクの水量と取り付けを確認してください。校正後はこの画面で完了した専用記録を選びます。</p>
<div class="row"><select aria-label="解析するショット" id="calShot"></select><button id="calRefresh">更新</button></div>
<label>最大出力の履歴（空流しのみ・任意）<select id="calMaxShot"><option value="">同じ履歴を使う</option></select></label>
<p>最大出力だけ別の履歴を使う場合は、バルブ・ポンプ・センサーと設定が同じ記録を選びます。低・中流量の2点は上の履歴から取得します。</p>
<div class="grid"><button id="fitValve">空流しを解析</button><button id="fitLoad">負荷を解析</button></div>
<p id="fitNotice" role="status"></p>
<div id="trialOffer" hidden>
<p id="trialCandidate" class="gold"></p>
<p>戻り水の量は未確認です。カップの流量をそのまま使います。比較用のスライダーは保存値に影響しません。</p>
<button id="saveTrial">本体に暫定校正を保存</button>
</div>
<div id="trialPanel" hidden>
<h3>固定と動的の比較　<span class="gold">試算のみ</span></h3>
<p id="trialSource"></p>
<div class="grid"><div>負荷時の平均圧<b id="trialPressure"></b></div><div>カップ流量<b id="trialFlow"></b></div></div>
<p id="trialSpread"></p>
<label>比較する履歴（同じ機材・設定）<select id="trialShot"></select></label>
<div class="key"><span class="blue dash" id="trialFixed">固定</span><span class="mint">動的</span>推定圧 bar</div>
<canvas id="trialPlot" aria-label="固定補正と動的補正で推定したバルブ下流の圧力"></canvas>
<label>記録時刻 <output id="trialTime" for="trialCursor"></output><input id="trialCursor" type="range" min="0" max="0" step="1" value="0"></label>
<p id="trialReadout"></p>
<small>同じ上流圧と出力履歴から再計算。別の制御で抽出した結果や、粉にかかった実測圧ではありません。推定できない区間は空白です。</small>
<h3 style="margin-top:16px">2 bar 蒸らしへの影響</h3>
<label>想定する出力指令 <output id="trialDutyValue" for="trialDuty"></output><input id="trialDuty" type="range" min="1" max="100" value="60"></label>
<label>負荷測定時の戻り流 <output id="trialRate" for="trialReturn"></output><input id="trialReturn" type="range" min="0" max="2" step="0.1" value="1"></label>
<p id="trialImpact"></p>
<small>負荷測定のときだけ戻り水があると仮定した定常計算です。実機の誤差の上限は分かりません。スライダーは比較専用です。</small>
</div>
<div id="fitRows"></div>
<canvas id="curve" hidden aria-label="流量と圧力損失の推定曲線"></canvas>
<p id="equation"></p>
<details><summary>バルブの測定値</summary>
<p>圧力は実測の bar、流量は g/s、出力はディマーの % です。測定点を変更すると負荷の再入力が必要です。</p>
<div id="valveData" class="grid"></div>
</details>
<h3>2　負荷時の独立した測定</h3>
<p>圧力の揺れで通常判定を通らない場合、最後の8秒間の平均圧と流量が安定していれば試算を表示します。同じ画面で空流しを解析済みなら、完了した負荷記録から暫定校正を保存できます。</p>
<p>空流しとは別に、一定の負荷で出力100%が4秒以上安定した記録を上で選び「負荷を解析」。既知の測定値も入力できます。通常の粉を使ったショット、閉塞・バイパスがある条件は不適切です。測定できない場合は空欄のまま固定補正を使えます。</p>
<div id="loadData" class="grid"></div>
<p id="modelInfo"></p>
<p>スプリング・ポンプ・センサーの変更後は通常補正と暫定値の両方を解除して再校正してください。推定値には開弁時や流量変化時に誤差があります。</p>
<div class="row"><button id="saveHydro">補正値を保存</button><button id="clearHydro">通常補正を解除</button></div>
<p id="hydroMsg" role="status"></p>
</details></fieldset></details>
<details id="pressureDiag"><summary>圧力の確認 <small id="pBrief">接続待ち</small></summary>
<div class="row"><small>瞬時値</small><b id="instant">—</b></div>
<div class="row"><small>直近5点の平均</small><b id="mean">—</b></div>
<div class="row"><small>センサー出力 / ゼロ点</small><small id="volts">—</small></div>
<p><small>抽出開始には瞬時値と平均値が両方とも2.00 bar未満である必要があります。温まった状態や圧力が残った状態でゼロ点校正しないでください。</small></p>
<button id="saveTrace" disabled>直近60秒の圧力をJSONで保存</button>
</details>
<details id="zc"><summary>Z-C フィルター <small id="zBrief">接続待ち</small></summary>
<small id="zInfo" style="white-space:pre-line;overflow-wrap:anywhere"></small>
<p><small>起動時のテストは保存済みの96区間を使います。実機の配線や絶縁は判定できません。USB単独で信号待ちになるのは正常です。</small></p></details>
<details id="diagnose"><summary>DOT 接続診断</summary><div id="debug"></div><button id="refreshDot">診断を更新</button></details>
<details><summary>圧力制御・スケール設定</summary>
<fieldset id="tuning"><div class="grid"><label>比例 Kp<input id="kp" type="number" step=".1" min="0" max="30"></label>
<label>積分 Ki<input id="ki" type="number" step=".1" min="0" max="20"></label></div>
<label>滴下補正（g）<input id="drip" type="number" step=".1" min="0" max="10"></label>
<button id="gains">設定を保存</button>
<p>DOT を g 表示にして他のアプリから切断してください。重量停止は、カップを載せて風袋引き後に使用します。</p>
<div class="row"><small>無負荷・残圧なしで実行</small><button id="zero">ゼロ点校正</button></div>
<p id="notice" role="status"></p></fieldset></details>
<details id="network"><summary>Wi-Fi とファームウェア更新</summary>
<div class="row"><p id="netStatus" role="status">接続先を確認しています</p><button id="netRefresh">再確認</button></div>
<p id="netHint" class="gold" role="status"></p>
<div id="netLinks" hidden><p>スマホを自宅 Wi-Fi に接続して開いてください。名前で開けないときは IP アドレスを使えます。</p>
<a id="netHost" href="http://espresso.local/" rel="noreferrer">espresso.local</a>
<a id="netAddress" rel="noreferrer"></a></div>
<p id="netHelp" hidden>Wi-Fi の変更や接続コードの確認は、本体の Wi-Fi「espresso」に接続し 192.168.4.1 を開いてください。</p>
<div id="apControls" hidden>
<fieldset id="apJoin" disabled>
<h3>自宅 Wi-Fi に接続</h3>
<p>2.4 GHz の WPA2 に対応。通信は HTTP です。信頼できるネットワークでのみ使い、外部には公開しないでください。</p>
<form id="join" autocomplete="off">
<label>ネットワーク名（SSID、32 バイトまで）<input id="homeSsid" required maxlength="32" autocapitalize="none" spellcheck="false"></label>
<label>自宅 Wi-Fi のパスワード<input id="homeKey" type="password" required minlength="8" maxlength="63" autocomplete="new-password" placeholder="半角英数字・記号 8〜63 文字"></label>
<button id="homeJoin">保存して接続</button></form>
<p>本体の Wi-Fi「espresso」は接続先を変更したあとも使えます。</p>
<div id="netManage" class="grid" hidden><button id="showCode">接続コードを表示</button><button id="netForget">自宅設定を削除</button></div>
</fieldset>
<div id="pairBox" hidden>
<p class="gold">自宅 Wi-Fi で初めて開くときの接続コードです。切り替える前にコピーし、他人と共有しないでください。</p>
<input id="netCode" readonly aria-label="接続コード" autocomplete="off">
<div class="grid"><button id="copyCode">コードをコピー</button><button id="hideCode">隠す</button></div></div>
<p id="netMsg" class="gold" role="status"></p>
<fieldset id="apPassword" disabled>
<h3>本体の Wi-Fi「espresso」</h3>
<form id="form"><p>espresso の新しいパスワードは次回起動時から有効です。</p>
<label>半角英数字・記号 8〜63文字<input id="key" type="password" required minlength="8" maxlength="63" autocomplete="new-password" pattern="[ -~]{8,63}"></label>
<button>保存</button></form></fieldset></div>
<h3>ファームウェア更新（OTA）</h3>
<p id="buildInfo"></p>
<p>リリースから「-OTA.bin」で終わるファイルを取得してください。「-0x0.bin」は USB 書き込み専用です。</p>
<a href="https://github.com/kterui9019/esp32resso/releases/latest" target="_blank" rel="noopener noreferrer">最新リリースを開く ↗</a>
<fieldset id="updateFields" disabled>
<label>更新ファイル<input id="updateFile" type="file" accept=".bin"></label>
<label id="updateAckLabel"><input id="updateAck" type="checkbox">マシンの AC プラグを抜きました。再起動が終わるまで ESP32 の USB 給電を維持します。</label>
<button id="updateStart" disabled>更新して再起動</button></fieldset>
<progress id="updateProgress" aria-label="送信の進み具合" value="0" max="100" hidden></progress>
<p id="updateWhy"></p><p id="updateMsg" role="status" class="gold"></p></details>
</div>
<footer>
<p id="status" role="alert"></p><p id="reason" role="status"></p>
<div class="actions"><button id="start" disabled><svg viewBox="0 0 24 24"><path d="M5 3L21 12 5 21Z"/></svg><span>抽出開始</span></button><button id="stop" disabled><svg viewBox="0 0 24 24"><rect x="4" y="4" width="16" height="16" rx="2"/></svg>停止</button></div>
</footer>
</main>
<script>
const $=id=>document.getElementById(id)
let points=[],stored=[],lastId,selected,lastUpdate=0
let screen='brew',preview=false,trace=[],holdUntil=0,phaseKey='',plotStamp=0
function go(name){
  if(name!=='settings')$('network').open=false
  if(name!=='brew')$('calAck').checked=false
  if(name==='recipes'&&screen!==name&&!dirty&&cfg?.profiles[+$('mode').value]&&$('editPick').value!==$('mode').value){
    $('editPick').value=$('mode').value;edit()
  }
  screen=name
  if(name==='settings'&&$('hydro').open){refreshCal();requestAnimationFrame(showModel)}
  for(const section of document.querySelectorAll('.screen'))section.hidden=section.id!==name
  for(const b of document.querySelectorAll('[data-screen]'))b.setAttribute('aria-pressed',b.dataset.screen===name)
  if(name==='history'){list();storage()}
  window.scrollTo(0,0);render();redraw()
}
for(const b of document.querySelectorAll('[data-screen]'))b.onclick=()=>go(b.dataset.screen)
function draw(id,rows,from,to,planned=false){
 const el=$(id),w=el.clientWidth,h=el.clientHeight,d=Math.min(devicePixelRatio||1,3)
 if(!w||!h)return
 if(el.width!==Math.round(w*d)||el.height!==Math.round(h*d)){el.width=Math.round(w*d);el.height=Math.round(h*d)}
 const c=el.getContext('2d');c.setTransform(d,0,0,d,0,0);c.clearRect(0,0,w,h)
 const l=25,r=w-27,top=15,b=h-24,x=t=>l+(r-l)*(t-from)/Math.max(1,to-from),y=p=>b-(b-top)*p/16
 const line=(x1,y1,x2,y2,color)=>{c.beginPath();c.moveTo(x1,y1);c.lineTo(x2,y2);c.strokeStyle=color;c.stroke()}
 c.font='11px system-ui';c.lineWidth=1;c.setLineDash([])
 for(let j=0;j<=4;j++){
   const yy=y(4*j)
   line(l,yy,r,yy,'#323b44')
   c.fillStyle='#8acdb3';c.textAlign='right';c.fillText(j*4,l-7,yy+3)
   c.fillStyle='#d7b28a';c.textAlign='left';c.fillText(j*25,r+5,yy+3)
 }
 const div=w<340?4:6
 c.textAlign='center';c.fillStyle='#9daab8'
 for(let i=0;i<=div;i++){
   let t=from+(to-from)*i/div
   line(x(t),top,x(t),b,'#262f39')
   c.fillText(+(t/1000).toFixed(1)+'s',x(t),h-4)
 }
 c.save();c.beginPath();c.rect(l-1,top-3,r-l+2,b-top+6);c.clip()
 const colors=['','#61e1ac','#ffad52','#70caff','#e3e8ef','#c4a4ff']
 for(let col of [2,3,1,4,5]){
   let last=null,xx,yy
   c.beginPath();c.lineWidth=col===4?1.5:2;c.lineJoin='round';c.lineCap='round';c.setLineDash(col===4?[4,5]:[])
   for(const a of rows){
     const t=a[0],v=a[col]
     if(v==null||t<from||t>to){last=null;continue}
     xx=x(t);yy=y(col===1||col>=4?v:Math.max(0,Math.min(100,v))*.16)
     if(last===null||(!planned&&t-last>250))c.moveTo(xx,yy)
     else c.lineTo(xx,yy)
     last=t
   }
   c.strokeStyle=colors[col];c.stroke()
   if(!planned&&last!=null&&col!==4){c.fillStyle=colors[col];c.beginPath();c.arc(xx,yy,3,0,7);c.fill()}
 }
 c.restore()
}
const puckStage=s=>s.mode==='fixed'||s.mode==='dynamic'||s.mode==='trial'
function plannedRows(p){
 let time=0,prev,rows=[]
 for(const s of p.steps){
  let v=s.ramp?(prev&&s.bar===prev.bar&&s.mode===prev.mode?prev.value:null):s.value
  const puck=puckStage(s)
  if(s.ramp&&puck&&v!=null){
    const range=pressureRange(s.mode)
    if(range)v=Math.min(v,s.extended?9:range.limit)
  }
  const point=q=>[time,s.bar&&!puck?q:null,s.bar?null:q,null,null,puck?q:null]
  rows.push(point(v??(prev?null:0)))
  time+=s.ms;rows.push(point(s.value))
  prev=s
 }
 return rows
}
function redraw(){
 const end=points.at(-1)?.[0]||0,p=current()
 if(screen==='brew'){
  const plan=preview&&p&&!frame?.owner&&!frame?.post
  const showingShot=!plan&&trace.length>0
  $('targetKey').hidden=!showingShot||!trace.some(a=>a[4]!=null)
  $('pressureKey').hidden=plan&&!p.steps.some(s=>s.bar&&!puckStage(s))
  $('pressureKey').textContent=plan?'上流目標':'上流圧 bar'
  $('massKey').hidden=!!plan
  $('puckKey').hidden=plan?!p.steps.some(puckStage):!showingShot||!trace.some(a=>a[5]!=null)
  $('puckKey').textContent=plan?'パック圧目標':'推定パック圧'
  if(plan){
    const rows=plannedRows(p)
    $('scopeLabel').textContent='目標曲線 · 上限時間で表示'
    draw('live',rows,0,rows.at(-1)[0],true)
  }else if(showingShot){
    const right=Math.min(125000,Math.max(30000,Math.ceil((trace.at(-1)[0]+1)/15000)*15000))
    $('scopeLabel').textContent=preheatTrace?(frame?.owner?'予熱経過 · 秒':'前回の予熱 · 秒'):(frame?.owner?'抽出経過 · 秒':'前回の抽出 · 秒')
    draw('live',trace,0,right)
  }else{
    $('scopeLabel').textContent='直近 60 秒'
    draw('live',points.map(([t,p,o],i)=>[t-end,p,o,masses[i]]),-60000,0)
  }
 }else if(screen==='history'&&stored.length)draw('plot',stored,0,stored.at(-1)[0]||1)
}
let masses=[]
window.onresize=()=>{redraw();if($('hydro').open){showModel();trial.draw()}}
async function api(path,options={}){
  const response=await fetch(path,{cache:'no-store',...options})
  if(response.status===422)throw Error('校正値・補正後の上限と、圧力 0.1〜9 bar、出力 0〜100%、重量 1〜500 g、滴下補正 0〜10 g と各入力値を確認してください。')
  if(!response.ok)throw Error('操作できません。接続・記録状態・空き容量を確認してください。')
  return response
}
const saveReasons={mount:'保存領域を開けません',open:'一時ファイルを開けません',write:'書き込みが完了しませんでした',verify:'保存サイズの確認に失敗しました',rename:'履歴ファイル名を確定できません',conflict:'既存の履歴と番号が重なっています',encode:'履歴をJSONに変換できません',empty:'記録データがありません'}
let job=false,lastStorage='',storageSeq=0
const kb=n=>(n/1024).toFixed(1)+' KiB'
$('saveTrace').onclick=()=>{
  if(!points.length)return
  const report={fw:'DOT v4.0',columns:['uptime_ms','mean_bar','power_pct','instant_bar','sensor_V','zero_V','hz'],samples:points}
  fileDownload(new Blob([JSON.stringify(report)],{type:'application/json'}),'pressure-'+Date.now()+'.json')
}
function fileDownload(blob,name){
 const a=document.createElement('a'),url=URL.createObjectURL(blob)
 a.href=url;a.download=name;document.body.append(a);a.click();a.remove()
 setTimeout(()=>URL.revokeObjectURL(url),30000)
}
async function storage(){
 const seq=++storageSeq
 if(frame?.rec||frame?.owner){$('space').textContent='記録終了後に更新できます。';return}
 try{
  const d=await (await api('/storage')).json()
  if(seq!==storageSeq)return
  $('space').textContent=d.mounted?'空き目安 '+kb(Math.max(0,d.total-d.used))+' ／ 全体 '+kb(d.total):'本体の保存領域を開けません'
  const el=$('recovery');el.replaceChildren()
  if(d.files.length)el.textContent='以前の一時ファイルが残っています。途中までの記録の可能性があります。'
  for(const [id,size] of d.files){
   const a=document.createElement('a')
   a.href='/recover?id='+id;a.download='recovery-'+id+'.tmp'
   a.textContent=(id?'一時ファイル #'+id:'旧版の一時ファイル')+' を保存　'+kb(size)
   el.append(a)
  }
 }catch(e){if(seq===storageSeq)$('space').textContent='容量を取得できません。記録終了後に更新してください。'}
}
function storageState(f){
 const tag=[f.held,f.saved,f.save,f.err].join('/')
 if(!f.rec&&!f.owner&&tag!==lastStorage){lastStorage=tag;storage()}
 $('warn').textContent=[f.err===1?'設定を読み込めません。履歴を退避して空き容量を確認し、再起動してください。':f.err===2?'保存領域を開けません。':'',
  f.held?'本体に未保存。'+(saveReasons[f.save]||'保存に失敗しました')+'。':f.save==='empty'?saveReasons.empty:''].filter(Boolean).join(' ')
 $('saved').textContent=f.held?'電源を切るとRAM内の記録が消えます。先にスマホへ保存してください。':
  f.post?'停止後のデータを記録中です。':f.rec?'':f.saved?'ショット #'+f.saved+' を本体に保存しました'+(f.partial?'（測定中断まで）':''):''
 $('rescue').hidden=!f.held
}
async function recoveryAction(action){
 const key=frame?.held
 if(!key||job||!fresh())return
 if(action==='discard'&&!confirm('未保存のRAM記録を破棄しますか？ スマホにファイルが保存されたことを確認してください。'))return
 job=true
 const buttons=$('rescue').querySelectorAll('button')
 buttons.forEach(b=>b.disabled=true)
 try{
  if(action==='download'){
   let doc,rows=[]
   do{
    const data=await (await api('/unsaved?key='+key+'&from='+rows.length)).json()
    if(!doc)doc=data
    if(!Array.isArray(data.samples)||!data.samples.length||!Number.isInteger(data.count)||data.count!==doc.count||data.count>2700)throw Error()
    rows.push(...data.samples)
    $('rescueInfo').textContent=rows.length+' / '+doc.count+' 点を取得'
   }while(rows.length<doc.count)
   if(rows.length!==doc.count)throw Error()
   doc.samples=rows
   fileDownload(new Blob([JSON.stringify(doc)],{type:'application/json'}),'shot-unsaved-'+key+'.json')
   $('rescueInfo').textContent='ダウンロード先で確認してください。RAMにも残しています。'
  }else{
   await api('/unsaved',{method:'POST',body:new URLSearchParams({key,action})})
   $('rescueInfo').textContent=''
   storage()
  }
 }catch(e){$('rescueInfo').textContent=action==='download'?'取得できません。再接続してもう一度お試しください。':'処理に失敗しました。履歴欄で空き容量を確認してください。';storage()}
 finally{job=false;buttons.forEach(b=>b.disabled=false)}
}
for(const b of $('rescue').querySelectorAll('button'))b.onclick=()=>recoveryAction(b.dataset.act)

function shotStopDetail(d){
  const z=d.zc
  if(d.stop==='sync'&&z){
    const causes={extra:'短い信号が連続',interval:'信号間隔が範囲外',frequency:'周期の切り替わり',missing:'次の信号が届かず',refresh:'出力更新の遅れ',duration:'運転時間の上限',invalid:'出力指令を受理できず'}
    const gap=['extra','interval','frequency','missing'].includes(z.reason)
    return (causes[z.reason]||'同期異常')+(gap?' · 基準から '+z.interval_us+' µs（通常 '+z.period_us+' µs）':'')
  }
  if(d.stop==='pressure'&&Number.isFinite(d.stop_raw_bar)&&Number.isFinite(d.stop_avg_bar))
    return '停止時の瞬時圧 '+num(d.stop_raw_bar,3)+' bar · 5点平均 '+num(d.stop_avg_bar,3)+' bar'
  if(Number.isFinite(d.high_ms)&&Number.isFinite(d.high_raw_bar)&&Number.isFinite(d.high_avg_bar))
    return '上流圧 14 bar 到達 · '+num(d.high_ms/1000,3)+'秒（瞬時 '+num(d.high_raw_bar,3)+' / 平均 '+num(d.high_avg_bar,3)+' bar）'
  return ''
}
function shotWhen(unix){
  if(!Number.isInteger(unix)||unix<=0)return ''
  const d=new Date(unix*1000),two=v=>String(v).padStart(2,'0')
  return d.getFullYear()+'/'+two(d.getMonth()+1)+'/'+two(d.getDate())+' '+two(d.getHours())+':'+two(d.getMinutes())
}
let shotData=null,shotSeq=0,listSeq=0,savingNotes=false
function notesChanged(){
  return shotData&&($('grindNote').value!==(shotData.grind??'')||$('taste').value!==(shotData.taste??''))
}
function noteIssue(){
  const enc=new TextEncoder()
  if(enc.encode($('grindNote').value).length>24)return '挽き目は半角24文字、全角8文字程度までです。'
  if(enc.encode($('taste').value).length>240)return '味メモは半角240文字、全角80文字程度までです。'
  return ''
}
function updateExport(){
  const link=$('download')
  if(link.href)URL.revokeObjectURL(link.href)
  link.href=URL.createObjectURL(new Blob([JSON.stringify(shotData)],{type:'application/json'}))
  link.download='shot-'+selected+'.json'
}
$('grindNote').oninput=$('taste').oninput=()=>{
  const issue=noteIssue()
  $('notesStatus').textContent=issue
  $('saveNotes').disabled=!!issue||!notesChanged()
}
$('saveNotes').onclick=async()=>{
  if(savingNotes||!notesChanged()||noteIssue())return
  const notes={grind:$('grindNote').value,taste:$('taste').value}
  savingNotes=$('shotNotes').disabled=$('close').disabled=true
  $('notesStatus').textContent='保存中…'
  try{
    await api('/notes?id='+selected,{method:'POST',body:new URLSearchParams(notes)})
    Object.assign(shotData,notes)
    updateExport()
    $('saveNotes').disabled=true
    $('notesStatus').textContent='保存しました'
    storage()
  }catch(e){$('notesStatus').textContent='保存できませんでした。抽出終了後に接続と空き容量を確認してください。'}
  finally{savingNotes=$('shotNotes').disabled=$('close').disabled=false}
}
function closeShot(){
  ++shotSeq
  stored=[];selected=shotData=null
  $('detail').hidden=true
  const link=$('download')
  if(link.href)URL.revokeObjectURL(link.href)
  link.removeAttribute('href')
}
function leaveShot(){
  if(savingNotes||(notesChanged()&&!confirm('未保存のメモを破棄しますか？')))return false
  closeShot()
  return true
}
async function show(id){
  if(!leaveShot())return
  const seq=shotSeq
  selected=id
  const data=await (await api('/shot?id='+id)).json()
  if(seq!==shotSeq)return
  const notes=await api('/notes?id='+id).then(r=>r.json()).catch(()=>null)
  if(seq!==shotSeq)return
  if(notes){
    if(typeof notes.grind==='string')data.grind=notes.grind
    if(typeof notes.taste==='string')data.taste=notes.taste
  }
  shotData=data;stored=data.samples
  $('shotWhen').textContent=shotWhen(data.started_at)||'抽出日時の記録なし'
  $('grindNote').value=data.grind??''
  $('taste').value=data.taste??''
  $('shotNotes').disabled=!notes
  $('saveNotes').disabled=true
  $('notesStatus').textContent=notes?'':'メモを取得できません。JSONには元の記録だけが含まれます。'
  $('archiveKey').textContent=data.estimates?'紫は推定パック圧、白破線はパック圧目標です。':''
  if(data.estimates){
    const goal=stored.reduce((max,s)=>Math.max(max,s[4]||0),0)
    const peak=stored.reduce((max,s)=>s[4]===goal&&Number.isFinite(s[5])?Math.max(max,s[5]):max,-Infinity)
    if(goal>0)$('archiveKey').textContent+=' 目標 '+num(goal,1)+' bar 時の推定最高圧 '+(Number.isFinite(peak)?num(peak,1)+' bar':'—')
  }
  $('detail').hidden=false
  $('stopDetail').textContent=shotStopDetail(data)
  const duration=Number.isFinite(data.stop_ms)?'停止 '+(data.stop_ms/1000).toFixed(3)+'秒':'記録 '+(stored[stored.length-1][0]/1000).toFixed(1)+'秒'
  $('name').textContent='ショット #'+id+'　'+duration+'　上流最大（平均） '+stored.reduce((m,r)=>Math.max(m,r[1]),0).toFixed(2)+' bar'+(data.final_g!=null?'　最終 '+data.final_g.toFixed(1)+' g':'')+'　'+(data.name||'')+' '+(reasons[data.stop]||'')
  if(data.dose_g>0&&data.ratio>0&&data.target_g>0){
    const final=Number.isFinite(data.final_g)?' · 実績 1:'+num(data.final_g/data.dose_g,2):''
    $('name').textContent+='　粉量 '+Number(data.dose_g.toFixed(1))+' g · 1:'+Number(data.ratio.toFixed(2))+' → 目標 '+Number(data.target_g.toFixed(1))+' g'+final
  }
  updateExport()
  redraw();$('detail').scrollIntoView({block:'start'})
}
$('close').onclick=leaveShot
async function list(){
  const el=$('list'),seq=++listSeq
  try{
    const rows=await (await api('/shots?summary=1')).json()
    if(seq!==listSeq)return
    el.textContent=rows.length?'':'記録はまだありません'
    const entries=rows.map(r=>Array.isArray(r)?r:[r])
    for(const [id,started,ms] of entries.sort((a,b)=>b[0]-a[0])){
      const row=document.createElement('div');row.className='row'
      const open=document.createElement('button'),del=document.createElement('button')
      open.textContent='ショット #'+id;del.textContent='削除'
      const info=[shotWhen(started),Number.isFinite(ms)?(ms/1000).toFixed(1)+'秒':''].filter(Boolean)
      if(info.length){
        const meta=document.createElement('small')
        meta.textContent=info.join(' · ')
        open.append(meta)
      }
      open.onclick=()=>show(id).catch(e=>alert(e.message))
      del.onclick=async()=>{
        if(savingNotes||!confirm('ショット #'+id+' とメモを削除しますか？'))return
        try{
          await api('/shot?id='+id,{method:'DELETE'})
          if(selected===id)closeShot()
          list();storage()
        }catch(e){alert(e.message)}
      }
      row.append(open,del);el.append(row)
    }
  }catch(e){if(seq===listSeq)el.textContent='履歴を読み込めません'}
}
$('reload').onclick=()=>{list();storage()}
$('zero').onclick=async()=>{
  if(!confirm('ポンプ停止・残圧なしを確認しましたか？'))return
  try{await api('/zero',{method:'POST'});$('notice').textContent='ゼロ点を保存しました'}
  catch(e){$('notice').textContent='校正できません。無負荷でセンサーの接続と出力を確認してください。'}
}
let cfg,ws,me=0,frame,requested=0
const reasons={dose:'粉量と抽出目標を確認してください',dry:'通水を確認できず最大出力の前に停止',model:'補正値または上限を確認してください',calibration:'校正の圧力・重量上限で停止',partial:"測定中断までの記録",stop:'停止しました',sensor:'センサー異常で停止',pressure:'14 bar 到達で停止',time:'120秒で停止',sync:'Z-C同期・出力制御の異常で停止',stale:'制御遅延で停止',offline:'通信切断で停止',threshold:'目標未到達のため時間上限で停止',done:'抽出完了',weight:'目標重量で停止',scale:'重量を確認できず停止',
  scaleLost:'DOT 切断で停止',scaleUnit:'DOT の g 表示を確認できず停止',
  scaleOver:'DOT 過負荷で停止',scaleRange:'重量が計測範囲外のため停止',
  scaleTimeout:'重量の更新が600 ms途絶えたため停止',scaleData:'重量データが無効のため停止',
  scaleNegative:'重量が−1 g未満の状態が続き停止',scaleDrop:'ピークから2 g超の重量低下が続き停止'}
const bleLabels={search:'DOT を検索中',unit:'DOT 単位を確認中',oz:'DOT を g に変更してください',wait:'DOT 計測待ち',tare:'風袋引き中',fail:'風袋引き失敗',ok:'DOT 接続中',invalid:'DOT データ異常'}
const links={init:'Bluetooth 初期化中',scan:'DOT を検索中',unnamed:'名前なしの機器あり。DOT を白の高速点滅にしてください',missing:'DOT 未検出',connect:'DOT に接続中',model:'機種を確認中',noModel:'機種を読み取れません',other:'型番が TES017 と異なります',gatt:'通信機能を確認中',noService:'FFF0 が見つかりません',noChar:'FFF1 / FFF2 が見つかりません',subscribe:'通知を準備中',noNotify:'通知の登録に失敗',stream:'DOT 通知待ち',silent:'通知が15秒間ありません',write:'コマンド送信失敗',lost:'Bluetooth 切断',memory:'Bluetooth 起動失敗',retry:'接続失敗・再試行中'}
const issues=['なし','CRC 不一致','過負荷','風袋引き失敗','長さ不正','測定範囲外','単位応答異常','ヘッダー不正']
async function diagnose(){
  try{
    const d=await (await api('/dot')).json()
    $('debug').textContent=[
      d.version+' · '+(d.stage==='stream'&&d.notifications?'DOT 通知を受信':(links[d.stage]||d.stage)),
      '検索 '+d.scans+' 回　周辺 '+d.devices+' 台　接続試行 '+d.attempts+' 回',
      '通知 '+d.notifications+' 件　重量 '+d.weights+' 件　単位 '+d.unit+'　末尾 '+d.trailer,
      '受信エラー '+d.errors+' 件　直近 '+(issues[d.lastError]||'なし'),
      d.rejected?'受信値 '+d.rejected:'',
      d.failure?'前回の接続エラー '+(links[d.failure]||d.failure)+' '+(d.code||''):''
    ].filter(Boolean).join('\n')
  }catch(e){$('debug').textContent='診断を取得できません。Wi-Fi 接続を確認してください。'}
}
$('diagnose').ontoggle=()=>{if($('diagnose').open)diagnose()}
$('refreshDot').onclick=diagnose
$('useGram').onclick=()=>send('grams')
const fresh=()=>frame&&ws?.readyState===1&&Date.now()-lastUpdate<800
const networkEnabled=true
let netInfo=null,netBusy=false,netPoll=0,netGeneration=0,uploading=false
function netBlocked(){
  if(!networkEnabled||!fresh())return '本体の接続待ち'
  if(requested||frame.owner||frame.rec||frame.post||frame.held)return '抽出・履歴の保存が完了してから操作してください。'
  if(uploading||(frame.updating??netInfo?.updating))return 'ファームウェア更新中'
  if(!netInfo||netBusy)return '接続先を確認しています'
  return ''
}
function updateBlocked(){
  return netBlocked()||(frame.hz!==0||frame.otaQuiet!==true?'マシンの AC プラグを抜き、USB 給電だけで1秒以上待ってください。':
    !Number.isFinite(frame.p)||!Number.isFinite(frame.instant)?'圧力センサーを確認してください。':'')
}
function networkButtons(){
  if(!$('network').open)return
  // Changing radio channels may temporarily drop the AP. Keep copy/hide available.
  $('apJoin').disabled=$('apPassword').disabled=!netInfo?.ap||!!netBlocked()
  $('netRefresh').disabled=netBusy||uploading
  const why=updateBlocked()
  $('updateFields').disabled=!!why
  if(why&&!netBusy&&!uploading)$('updateAck').checked=false
  $('updateStart').disabled=!!why||!$('updateAck').checked||!$('updateFile').files.length
  if($('updateWhy').textContent!==why)$('updateWhy').textContent=why
}
function hideCode(){
  $('netCode').value=''
  $('pairBox').hidden=true
}
function clearNetwork(){
  clearTimeout(netPoll)
  ++netGeneration
  hideCode()
  $('join').reset()
  $('key').value=$('netMsg').textContent=''
  $('updateAck').checked=false
  if(!uploading)$('updateFile').value=''
}
function wifiHint({wifiState,wifiReason,attempts}){
  if(wifiState==='applying')return '設定を反映しています。'
  if(wifiState==='connecting')return 'ルーターに接続中です。'
  if(wifiState==='waiting_ip')return 'ルーターに接続しました。IP アドレスを取得できない状態が続く場合は、ルーターの DHCP 設定を確認してください。'
  if(wifiState==='ip_conflict')return '本体と自宅のネットワークが重複しています。192.168.4.x を使わない Wi-Fi を選んでください。'
  if(wifiState==='start_failed')return '接続を開始できませんでした。自動再試行後に「再確認」を押してください。'
  if(wifiState!=='failed')return ''
  const hint={
    201:'接続先が見つかりません。2.4 GHz の SSID と電波の強さを確認してください。',
    202:'認証に失敗しました。パスワードとルーターの WPA2 設定を確認してください。',
    203:'ルーターへの接続に失敗しました。接続台数の上限やアクセス制限を確認してください。'
  }[wifiReason]||([15,204].includes(wifiReason)?
    '鍵の交換がタイムアウトしました。パスワードと電波の強さを確認してください。':
    '接続できません。ルーターの状態と電波の強さを確認してください。')
  return hint+(wifiReason?'（理由 '+wifiReason+'）':'')+(attempts?'　試行 '+attempts+' 回':'')
}
async function readNetwork(retries=10){
  if(!networkEnabled||netBusy||uploading||!$('network').open)return
  clearTimeout(netPoll)
  netBusy=true;networkButtons()
  try{
    const r=await fetch('/network',{cache:'no-store'})
    if(!r.ok)throw Error()
    netInfo=await r.json()
    const {ap,configured,ip,mdns,build}=netInfo
    const connected=netInfo.connected&&netInfo.wifiState!=='ip_conflict'
    $('apControls').hidden=!ap
    $('netHelp').hidden=ap
    $('netManage').hidden=!configured
    if(!ap||!configured)hideCode()
    $('netStatus').textContent=(ap?'本体に直接接続':'自宅 Wi-Fi 経由')+'\n自宅 Wi-Fi　'+(connected?'接続済み':configured?'未接続':'未設定')
    $('netHint').textContent=ap&&configured&&!connected?wifiHint(netInfo):''
    $('netLinks').hidden=!connected
    $('netHost').hidden=!mdns
    $('netAddress').hidden=!connected||!/^(\d{1,3}\.){3}\d{1,3}$/.test(ip)
    if(!$('netAddress').hidden){
      $('netAddress').href='http://'+ip+'/'
      $('netAddress').textContent=ip
    }
    $('buildInfo').textContent='現在のビルド　'+build
  }catch{
    netInfo=null
    $('netHint').textContent=''
    $('netLinks').hidden=true
    $('netStatus').textContent='接続を確認し、画面を再読み込みしてログインし直してください。'
  }finally{
    netBusy=false;networkButtons()
    // Cover the station's 30 s retry without interrupting edits or OTA.
    if(retries>0&&$('network').open&&(!netInfo||(netInfo.ap&&netInfo.configured&&!netInfo.connected&&netInfo.wifiState!=='ip_conflict'))){
      netPoll=setTimeout(()=>{
        if(!$('network').querySelector('input:focus')&&!$('updateFile').files.length)readNetwork(retries-1)
      },4000)
    }
  }
}
$('network').ontoggle=()=>{
  if($('network').open)readNetwork()
  else clearNetwork()
}
addEventListener('pagehide',clearNetwork)
$('netRefresh').onclick=()=>readNetwork()
$('hideCode').onclick=hideCode
$('copyCode').onclick=async()=>{
  const value=$('netCode').value
  if(!value)return
  $('netCode').select()
  try{
    if(navigator.clipboard)await navigator.clipboard.writeText(value)
    else if(!document.execCommand('copy'))throw Error()
    $('netMsg').textContent='コードをコピーしました。'
  }catch{$('netMsg').textContent='コードを長押ししてコピーしてください。'}
}
async function networkPost(path,params){
  if(!netInfo?.ap||netBlocked())return
  const generation=netGeneration,forget=!!params.forget
  if(forget&&!confirm('自宅 Wi-Fi の設定と接続コードを本体から削除しますか？'))return
  if(path==='/network'&&!forget&&netInfo.configured&&!confirm('自宅 Wi-Fi の設定を変更しますか？ 接続コードをもう一度確認してください。'))return
  clearTimeout(netPoll);hideCode()
  netBusy=true;networkButtons()
  $('netMsg').textContent='処理中…'
  try{
    const response=await fetch(path,{method:'POST',body:new URLSearchParams(params),cache:'no-store'})
    if(!response.ok)throw Error()
    if(generation!==netGeneration)return
    if(path==='/password')$('netMsg').textContent='本体のパスワードを保存しました。次回の起動から有効です。'
    else if(forget)$('netMsg').textContent='自宅 Wi-Fi の設定を削除しました。'
    else{
      const {code}=await response.json()
      if(generation!==netGeneration)return
      if(!/^[a-f0-9]{32}$/i.test(code))throw Error()
      $('netCode').value=code
      $('pairBox').hidden=false
      $('netMsg').textContent='自宅 Wi-Fi の接続状況は上の「再確認」で確認できます。'
      $('pairBox').scrollIntoView({block:'center'})
    }
  }catch{
    $('netMsg').textContent='操作を確認できません。「espresso」に接続して再確認してください。'
  }finally{
    $('join').reset();$('key').value=''
    netBusy=false;networkButtons()
    if(path==='/network')netPoll=setTimeout(()=>readNetwork(forget?0:10),1500)
  }
}
$('form').onsubmit=e=>{e.preventDefault();networkPost('/password',{key:$('key').value})}
$('showCode').onclick=()=>networkPost('/pairing',{})
$('netForget').onclick=()=>networkPost('/network',{forget:'1'})
$('join').onsubmit=e=>{
  e.preventDefault()
  const ssid=$('homeSsid').value,key=$('homeKey').value
  if(!ssid||new TextEncoder().encode(ssid).length>32||!/^[ -~]{8,63}$/.test(key)){
    $('netMsg').textContent='SSID は32バイト以内、パスワードは半角英数字・記号で8〜63文字です。'
    return
  }
  networkPost('/network',{ssid,key})
}
$('updateFile').onchange=()=>{
  $('updateAck').checked=false
  $('updateMsg').textContent=''
  $('updateProgress').hidden=true
  networkButtons()
}
$('updateAck').onchange=networkButtons
function upload(file){
  return new Promise((resolve,reject)=>{
    const xhr=new XMLHttpRequest()
    xhr.open('POST','/ota')
    xhr.setRequestHeader('Content-Type','application/octet-stream')
    xhr.setRequestHeader('X-Espresso-Update','1')
    xhr.timeout=180000
    xhr.upload.onprogress=e=>{
      if(!e.lengthComputable)return
      const pc=Math.floor(e.loaded*100/e.total)
      $('updateProgress').value=pc
      $('updateMsg').textContent=pc===100?'本体で検証中…':'送信中　'+pc+' %'
    }
    xhr.onerror=xhr.onabort=xhr.ontimeout=()=>reject(Error('通信が途切れました。再接続後に本体のビルドを確認してください。'))
    xhr.onload=()=>{
      if(xhr.status===200)return resolve()
      const why={403:'ログインと更新権限を確認してください。',409:'抽出や記録、AC 電源など、更新条件を確認してください。',422:'ファイルが無効です。公式リリースから再取得してください。',503:'本体が書き込めませんでした。'}
      reject(Error(why[xhr.status]||'更新を確認できません。本体のビルドを確認してください。'))
    }
    xhr.send(file)
  })
}
async function waitForRestart(tries=12){
  if(!tries){
    $('updateMsg').textContent='本体に再接続して画面を再読み込みし、設定でビルドを確認してください。'
    return
  }
  try{
    const r=await fetch('/network',{cache:'no-store'})
    if(r.ok&&(await r.json()).updating)return setTimeout(()=>waitForRestart(tries-1),2500)
    if(r.ok||r.status===401||r.status===403)return location.reload()
  }catch{}
  $('updateMsg').textContent='本体の再接続待ちです。接続後に画面が戻らない場合は再読み込みしてください。'
  setTimeout(()=>waitForRestart(tries-1),3500)
}
$('updateStart').onclick=async()=>{
  if($('updateStart').disabled||updateBlocked())return
  const file=$('updateFile').files[0]
  if(!file||!$('updateAck').checked)return
  const msg=$('updateMsg')
  try{
    const header=await file.slice(0,52).arrayBuffer()
    if(header.byteLength!==52||new TextDecoder().decode(header.slice(0,16))!=='ECP3220J-DOT-OTA'||
       file.size<=52||file.size>0x330000+52||new DataView(header).getUint32(16,true)!==file.size-52)
      throw Error('更新専用の -OTA.bin を選んでください。')
    if(updateBlocked()||!$('updateAck').checked||$('updateFile').files[0]!==file)return
    uploading=true;render()
    msg.textContent='送信を開始します。画面を閉じないでください。'
    $('updateProgress').hidden=false;$('updateProgress').value=0
    await upload(file)
    msg.textContent='書き込み完了。再起動後、設定でビルドを確認してください。'
    setTimeout(waitForRestart,5000)
  }catch(e){
    uploading=false
    $('updateAck').checked=false
    $('updateProgress').hidden=true
    msg.textContent=e.message;render()
  }
}
// The analyzer is shared with host tests. Keep its source in scripts/valve-analysis.js.
// BEGIN ANALYZER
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
// END ANALYZER
const trial=createTrialPanel(async id=>(await api('/shot?id='+id)).json())
const calKeys=['p1','q1','u1','p2','q2','u2','pMax','qMax','pLoad','qLoad']
const names=['低流量点 bar','低流量点 g/s','出力① %','中流量点 bar','中流量点 g/s','出力② %','空流し最大 bar','最大時 g/s','負荷時 bar','負荷時 g/s']
const num=(x,n=2)=>Number.isFinite(x)?x.toFixed(n):'—'
for(const [i,key] of calKeys.entries()){
  const l=document.createElement('label'),input=document.createElement('input')
  input.type='number';input.id=key;input.step='any';input.min='0'
  l.textContent=names[i];l.append(input)
  $(i<8?'valveData':'loadData').append(l)
  input.oninput=()=>{
    clearFit()
    if(i<8){
      valveSource=null
      $('pLoad').value=$('qLoad').value=''
    }
    showModel()
  }
}
$('fixed').oninput=()=>{clearFit();showModel()}
function candidate(){
  return Object.fromEntries(['fixed',...calKeys].map(k=>[k,$(k).validity.badInput?NaN:+$(k).value]))
}
function modelIssue(h){
  const {fixed,p1,p2,q1,q2,u1,u2,pMax,qMax,pLoad,qLoad}=h
  if(!Object.values(h).every(Number.isFinite))return '数値を確認してください'
  if(fixed!==0&&!(fixed>=.1&&fixed<=10))return '固定補正は 0.1〜10 bar です'
  if(!calKeys.some(k=>h[k]))return ''
  const m=(p2-p1)/(q2-q1),b=p1-m*q1
  if(!(q1>=.1&&q2>=q1+.5&&q2<=qMax&&qMax<=15&&p1>0&&p2>=p1+.3&&pMax>=p2&&pMax<=10&&
       m>=.05&&m<=3&&b>=1&&b<=8&&u1>0&&u2>u1&&u2<100))return '空流しの圧力・流量・出力の組み合わせを確認してください'
  if(!pLoad&&!qLoad)return ''
  if(!(pLoad>=pMax+1&&pLoad<=13&&qLoad>0&&qLoad<qMax))
    return '負荷時は空流し最大より1 bar以上高く13 bar以下、流量は最大時未満が必要です'
  const capacity=p=>qLoad+(pLoad-p)*(qMax-qLoad)/(pLoad-pMax)
  if(!(q1/capacity(p1)<q2/capacity(p2)&&q2/capacity(p2)<=1))return '出力と供給流量の関係を確認してください'
  return ''
}
// The shared calibration is read from /plans, never from unsaved input fields.
const sharedModel=()=>cfg?.trial?.hydraulics
const barLimit=value=>num(Math.floor((value+1e-6)*10)/10,1)
const capText=h=>barLimit(h.pLoad-h.pMax)
function pressureRange(mode){
  const h=mode==='trial'?sharedModel():cfg?.hydraulics
  if(mode==='sensor')return {mode,max:9}
  if(mode==='fixed')return h?.fixed?{mode,limit:9,max:9,maxDrop:h.fixed}:null
  if(!h?.pLoad)return null
  return {mode,limit:h.pLoad-h.pMax,max:9,maxDrop:h.pMax,model:h}
}
function recipePressure(){
  return pressureRange('trial')||pressureRange('dynamic')||pressureRange('fixed')||
    (cfg?.needsCalibration?{mode:'dynamic',max:9}:pressureRange('sensor'))
}
const outside=(value,r)=>r&&value>r.limit+1e-6
function stepIssue(steps){
  for(const s of steps||[]){
    if(!puckStage(s))continue
    const r=pressureRange(s.mode)
    if(!r)return '圧力が未校正です。設定で校正を保存してください'
    if(!(s.value>=.1&&s.value<=9))return '圧力は 0.1 bar 以上、上限 9 bar です'
    // Adjacent pressure steps use one calibration, so both ramp endpoints are checked.
    if(s.value+r.maxDrop>16+1e-6)return '補正後の目標がセンサーの測定範囲（16 bar）を超えます。設定圧を下げてください'
  }
  return ''
}
function rangeNote(s){
  if(!s?.extended)return ''
  const r=pressureRange(s.mode)
  return r?.model&&outside(s.value,r)?barLimit(r.limit)+' bar 超は参考値です。':''
}
function pressureStatus(p,f,run){
  if(!run)return p?.steps.map(rangeNote).find(Boolean)||''
  if(f.puckTarget==null)return ''
  const below=f.puck!=null&&f.puck<f.puckTarget
  if(f.power===100&&below)return '出力上限 100% · パック圧未達'
  const stage=p?.steps[f.phaseId]
  return stage?.extended&&outside(f.puckTarget,pressureRange(stage.mode))?'校正範囲を超えた推定値です':''
}
function showModel(){
  $('hydroMsg').textContent=''
  const h=candidate(),why=modelIssue(h)
  $('saveHydro').disabled=!!why
  $('modelInfo').textContent=why||(h.pLoad?'動的補正の目安 '+capText(h)+' bar':'動的補正は負荷の測定後に使用できます')
  $('equation').textContent=''
  const cv=$('curve')
  cv.hidden=!h.qMax||!!modelIssue({...h,pLoad:0,qLoad:0})
  if(cv.hidden)return
  const m=(h.p2-h.p1)/(h.q2-h.q1),b=h.p1-m*h.q1
  $('equation').textContent='推定損失 '+num(b)+' ＋ '+num(m)+' × 流量（上限 '+num(h.pMax)+' bar）'
  if(!cv.clientWidth)return
  const w=cv.clientWidth,H=cv.clientHeight,d=Math.min(devicePixelRatio||1,3)
  cv.width=w*d;cv.height=H*d
  const c=cv.getContext('2d'),x=q=>36+(w-55)*q/h.qMax,y=p=>H-30-(H-54)*p/h.pMax
  c.scale(d,d);c.font='11px system-ui';c.fillStyle='#a7b1bd'
  c.fillText('圧力損失 bar',4,12);c.fillText('流量 g/s',w-54,H-2)
  for(let j=0;j<=4;j++){
    const p=h.pMax*j/4,q=h.qMax*j/4
    c.fillText(num(p,1),2,y(p)+4);c.fillText(num(q,1),x(q)-8,H-16)
    c.fillStyle='#38424c';c.fillRect(x(0),y(p),w-55,1);c.fillStyle='#a7b1bd'
  }
  c.strokeStyle='#61e1ac';c.lineWidth=2;c.beginPath()
  for(let j=0;j<=100;j++){const q=h.qMax*j/100;c.lineTo(x(q),y(Math.min(h.pMax,b+m*q)))}
  c.stroke()
  for(const [q,p] of [[h.q1,h.p1],[h.q2,h.p2],[h.qMax,h.pMax]]){
    c.beginPath();c.arc(x(q),y(p),4,0,Math.PI*2);c.fillStyle='#ffb05e';c.fill()
  }
}
function loadModel(){
  const h=cfg.hydraulics||{}
  valveSource=null
  $('trialSaved').hidden=!cfg.trial
  $('trialMsg').textContent=''
  const shared=sharedModel()
  $('trialState').textContent=shared?'共通の暫定校正 · 校正範囲の目安 '+capText(shared)+' bar　'+trialLabel(cfg.trial):''
  const {model}=recipePressure()
  $('capHelp').hidden=!model
  $('capReason').textContent=model?'負荷時の上流圧 '+num(model.pLoad)+' bar から空流しの最大損失 '+num(model.pMax)+' bar を引くと、校正範囲の目安は '+capText(model)+' bar です。指定した圧力に弁の推定損失を足して制御します。出力は100%までです。':''
  $('hydroState').textContent=[h.fixed?'固定 '+num(h.fixed)+' bar':'',h.pLoad?'動的利用可':h.pMax?'空流し済み':'',cfg.trial?'暫定あり':''].filter(Boolean).join(' · ')||'未校正'
  for(const k of ['fixed',...calKeys])$(k).value=h[k]||''
  clearFit()
  showModel()
}
// Keep the source across the change from the valve to the load selector.
// Never attribute manually edited numbers to a measured shot.
let fitVersion=0,valveSource=null,trialDraft=null
const sourceText=id=>id==='json'?'JSON':'#'+id
function trialLabel(t){
  const cap=t.source===t.maxSource?'':'・最大 '+sourceText(t.maxSource)
  return '空流し '+sourceText(t.source)+cap+'・負荷 '+sourceText(t.loadSource)+'（'+num(t.hydraulics.pLoad)+' bar / '+num(t.hydraulics.qLoad,4)+' g/s）'
}
function clearFit(){
  fitVersion++
  trialDraft=null
  $('trialOffer').hidden=true
  trial.clear()
  $('fitRows').replaceChildren();$('fitNotice').textContent=''
}
let refreshGeneration=0
async function refreshCal(){
  const generation=++refreshGeneration
  try{
    const ids=await (await api('/shots')).json()
    if(generation!==refreshGeneration)return
    ids.sort((a,b)=>b-a)
    for(const input of quickSources)input.refresh(ids)
    for(const [key,label] of [['calShot','履歴を選択'],['calMaxShot','同じ履歴を使う']])
      $(key).replaceChildren(new Option(label,''),...ids.map(i=>new Option('ショット #'+i,i)))
    clearFit()
  }catch(e){
    if(generation!==refreshGeneration)return
    $('fitNotice').textContent=e.message
    $('quickMsg').textContent='履歴を取得できません。JSONからも校正できます。'
  }
}
$('hydro').ontoggle=()=>{if($('hydro').open){showModel();refreshCal()}}
$('advancedCal').ontoggle=()=>{if($('advancedCal').open){showModel();trial.draw()}}
$('calRefresh').onclick=refreshCal
$('calShot').onchange=()=>{$('calMaxShot').value='';clearFit()}
$('calMaxShot').onchange=clearFit
async function fit(load){
  const id=$('calShot').value,rev=cfg.rev
  const maxId=load?'':$('calMaxShot').value
  clearFit()
  const version=fitVersion
  const stale=()=>version!==fitVersion||rev!==cfg?.rev||$('hydroFields').disabled
  try{
    if(!id)throw Error('解析するショットを選択してください')
    if(maxId===id)throw Error('最大出力には別の履歴を指定するか「同じ履歴を使う」を選択してください')
    const data=await (await api('/shot?id='+id)).json()
    if(stale())return
    if(data.partial||!['done','stop'].includes(data.stop))throw Error('重量停止・中断・異常停止の履歴は使えません')
    if(load){
      if(data.calibration)throw Error('空流しとは別の負荷記録を選択してください')
      if(data.estimates)throw Error('補正を使っていない負荷測定の記録が必要です')
      const r=analyzeLoad(data.samples)
      if(r.issue==='pressure' && data.partial===false && data.count===data.samples.length){
        const point=analyzeLoadTrial(data.samples)
        if(point.reason)throw Error(r.reason+'。8秒の試算でも '+point.reason)
        const h={...candidate(),pLoad:point.p,qLoad:point.q}
        if(!h.pMax)throw Error('先に同条件の空流しを解析してください')
        const why=modelIssue(h)
        if(why)throw Error(why)
        const ids=Array.from($('calShot').options,o=>o.value).filter(Boolean)
        trial.show(h,id,data,point,ids)
        const whyTrial=!valveSource?'暫定保存するには先にこの画面で空流しを解析してください。':
          data.stop!=='done'?'暫定保存には完了した負荷記録が必要です。':
          h.pMax+2>h.pLoad?'2 bar 蒸らしは負荷の測定範囲を超えます。':''
        if(!whyTrial){
          trialDraft={...valveSource,loadSource:+id,hydraulics:Object.fromEntries(calKeys.map(k=>[k,h[k]]))}
          $('trialCandidate').textContent=trialLabel(trialDraft)
          $('trialOffer').hidden=false
        }
        $('fitNotice').textContent='圧力の揺れが大きいため末尾8秒で試算しました。通常の負荷欄は変更していません。'+whyTrial
        return
      }
      if(r.reason)throw Error(r.reason)
      if(!confirm('ショット #'+id+' は、粉を使わず、一定の負荷でバイパス流のない独立した測定ですか？'))return
      $('pLoad').value=r.p;$('qLoad').value=r.q
    }else{
      valveSource=null
      if(!data.calibration||data.stop!=='done'||data.estimates)throw Error('完了したバルブ校正の履歴を選択してください')
      const maximum=maxId?await (await api('/shot?id='+maxId)).json():null
      if(stale())return
      const a=maxId?analyzeValvePair(data,maximum):analyzeValve(data.samples)
      if(maxId&&a.valve&&!confirm('#'+id+' の低・中流量と #'+maxId+' の最大出力を使います。バルブ・ポンプ・センサーと設定は同じですか？ 反映すると負荷の入力欄は空になります。'))return
      for(const [i,r] of a.rows.entries()){
        const e=document.createElement('p'),n=document.createElement('b'),note=document.createElement('small')
        n.textContent=String(i+1)
        const status=r.reason?'除外 · '+(r.reason===a.reason?'上記の理由で最大値を保留':r.reason):
          (r.selected?'採用':'候補')+(r.alternating?' · 交互の揺れを確認':r.pulsing?' · 脈動あり、平均圧は安定':'')
        note.textContent=(maxId?'#'+(i===6?maxId:id)+'　':'')+status+(Number.isFinite(r.sd)?'　圧力の標準偏差 '+num(r.sd)+' bar':'')
        e.append(n,num(r.p)+' bar　'+num(r.q)+' g/s　'+num(r.power,1)+' %',note)
        if(!r.reason)e.className='mint'
        $('fitRows').append(e)
      }
      if(!a.valve)throw Error(a.reason)
      for(const k of calKeys)$(k).value=a.valve[k]||''
      if(data.partial===false&&data.count===data.samples.length)
        valveSource={source:+id,maxSource:+(maxId||id)}
    }
    const source=maxId?'#'+id+' の低・中流量と #'+maxId+' の最大出力':'#'+id+' の'+(load?'負荷':'空流し')
    $('fitNotice').textContent=source+'を反映しました。まだ保存していません。'
    showModel()
  }catch(e){if(!stale())$('fitNotice').textContent=e.message+'。入力値は変更していません。'}
}
$('fitValve').onclick=()=>fit(false)
$('fitLoad').onclick=()=>fit(true)
let writingTrial=false
async function changeTrial(save,quick=null){
  if(writingTrial||loading||!cfg||$('hydroFields').disabled)return
  const item=quick||(save?trialDraft:cfg.trial)
  if(!item)return
  const message=save?trialLabel(item)+'\n粉を入れず、同じ機材と設定で測定しましたか？ 戻り水は未確認です。本体の暫定校正を'+(cfg.trial?'上書き':'保存')+'します。':
    '暫定校正を解除します。'
  const effect=save?'全プロファイルの圧力に反映します。':
    (cfg.hydraulics?.pLoad||cfg.hydraulics?.fixed?'全プロファイルに通常補正を使います。':'再校正するまで圧力を使うプロファイルは開始できません。')
  if(!confirm(message+effect+(dirty?'\nプロファイルの未保存の編集は破棄されます。':'')))return false
  const body={v:4,rev:cfg.rev,op:save?'saveTrial':'clearTrial'}
  if(save)Object.assign(body,{trial:item,trialAck:true})
  writingTrial=true
  render()
  try{
    await api('/plans',{method:'POST',body:new URLSearchParams({change:JSON.stringify(body)})})
    await load()
    if(cfg?.rev!==((body.rev+1)>>>0)||!!cfg?.trial!==save)throw Error('画面を再読み込みして暫定値を確認してください。')
    $('trialMsg').textContent=save?'暫定保存しました。全プロファイルに適用しました。':'暫定値を解除しました。'
    $('quickMsg').textContent=quick?'校正を保存しました。全プロファイルに適用しました。':''
    return true
  }catch(e){
    if(quick)throw e
    $('trialMsg').textContent=e.message
  }
  finally{
    writingTrial=false
    render()
    if(!quick)$(save&&cfg?.trial?'trialSaved':'trialMsg').scrollIntoView({block:'center'})
  }
}
$('saveTrial').onclick=()=>changeTrial(true)
$('clearTrial').onclick=()=>changeTrial(false)
async function saveModel(op){
  try{
    if(dirty&&!confirm('プロファイル編集中の変更は破棄されます。続けますか？'))return
    if(op==='clear'&&!confirm('通常の補正値を解除しますか？ 暫定値は別に解除してください。'))return
    const body={v:4,op:'hydraulics',rev:cfg.rev,hydraulics:op==='clear'?{}:candidate()}
    if(op!=='clear'&&modelIssue(body.hydraulics))throw Error(modelIssue(body.hydraulics))
    await api('/plans',{method:'POST',body:new URLSearchParams({change:JSON.stringify(body)})})
    await load()
    $('hydroMsg').textContent=op==='clear'?'補正値を解除しました。':'補正値を保存しました。'
  }catch(e){$('hydroMsg').textContent=e.message}
}
$('saveHydro').onclick=()=>saveModel('save')
$('clearHydro').onclick=()=>saveModel('clear')

const preheatId=-2
let preheatTrace=false
const isPreheat=()=>+$('mode').value===preheatId
const calibrationId=8,loadId=10 // reserved outside the eight editable slots
const measuring=p=>!!(p?.calibration||p?.loadTest)
const profileAt=i=>i===loadId?cfg?.loadProfile:i===calibrationId?cfg?.calibrationProfile:cfg?.profiles[i]
const current=()=>profileAt(+$('mode').value)
// Keep raw imports on the phone. Only the fit and source labels go to /plans.
function calibrationSource(key,label,optional=false){
  const row=$(key+'Row'),pick=document.createElement('select'),box=document.createElement('div')
  pick.id=key+'Source';pick.setAttribute('aria-label',label+'の記録')
  box.hidden=true
  box.innerHTML='<textarea rows="3" spellcheck="false" placeholder="ショットのJSONを貼り付け"></textarea><input type="file" accept=".json,application/json">'
  const [paste,file]=box.children
  paste.setAttribute('aria-label',label+'のJSON')
  file.setAttribute('aria-label',label+'のファイル')
  const maxBytes=256*1024
  paste.maxLength=maxBytes
  row.append(pick,box)
  const clear=()=>{$('quickMsg').textContent=''}
  pick.onchange=()=>{box.hidden=pick.value!=='json';clear()}
  paste.oninput=()=>{file.value='';clear()}
  file.onchange=()=>{paste.value='';clear()}
  function refresh(ids){
    const value=pick.value
    pick.replaceChildren(new Option(optional?'1の空流しと同じ':'記録を選択',''),new Option('JSONを貼る・読み込む','json'),
      ...ids.map(id=>new Option('ショット #'+id,id)))
    if(value==='json'||ids.includes(+value))pick.value=value
    box.hidden=pick.value!=='json'
  }
  refresh([])
  function selectShot(id){
    if(!Array.from(pick.options).some(o=>o.value===String(id)))pick.add(new Option('ショット #'+id,id))
    pick.value=String(id);pick.onchange()
  }
  async function read(){
    const value=pick.value
    if(!value){
      if(optional)return null
      throw Error(label+'の記録を選んでください')
    }
    if(value!=='json'){
      try{return {id:+value,shot:await (await api('/shot?id='+value)).json()}}
      catch(e){throw Error(label+'の履歴を取得できません。再選択してください')}
    }
    const selected=file.files[0]
    if(selected?.size>maxBytes||paste.value.length>maxBytes)throw Error(label+'のファイルが大きすぎます')
    let shot
    try{
      const text=selected?await selected.text():paste.value
      shot=JSON.parse(text.trim())
    }catch(e){throw Error(label+'のJSONを確認してください')}
    if(networkEnabled&&shot?.demo)throw Error('デモの記録は実機に使用できません')
    return {id:'json',shot}
  }
  return {refresh,read,selectShot,reset(){pick.value=paste.value=file.value='';box.hidden=true}}
}
const quickFree=calibrationSource('free','空流し')
const quickLoad=calibrationSource('load','負荷測定')
const quickMax=calibrationSource('max','最大出力',true)
const quickSources=[quickFree,quickLoad,quickMax]
let pendingMeasurement=null
function trackCalibration(f){
  if(f.owner){
    if(f.owner!==me||!me||![calibrationId,loadId].includes(f.profileId)){pendingMeasurement=null;return}
    if(!pendingMeasurement)pendingMeasurement={profile:f.profileId,last:f.id}
    return
  }
  if(!pendingMeasurement||f.rec)return
  const {profile,last}=pendingMeasurement
  pendingMeasurement=null
  if(f.save==='saved'&&f.why==='done'&&f.saved>last&&f.saved===f.id){
    ++refreshGeneration
    const field=profile===loadId?quickLoad:quickFree
    field.selectShot(f.saved)
  }
}
function selectMeasurement(id){
  if(!profileAt(id)||$('mode').disabled)return
  $('mode').value=id
  $('mode').onchange()
  go('brew')
}
$('runFree').onclick=()=>selectMeasurement(calibrationId)
$('runLoad').onclick=()=>selectMeasurement(loadId)
$('returnCal').onclick=()=>{go('settings');$('hydro').open=true}
$('quickApply').onclick=async()=>{
  if(loading||writingTrial||$('hydroFields').disabled||$('quickFields').disabled)return
  const rev=cfg.rev
  const current=()=>cfg?.rev===rev&&screen==='settings'&&$('hydro').open&&
    !$('hydroFields').disabled&&!writingTrial&&!loading
  $('quickFields').disabled=true
  $('quickMsg').textContent='記録を確認中…'
  try{
    // Serialize reads to keep peak memory use on the ESP32 low.
    const free=await quickFree.read(),load=await quickLoad.read()
    const max=$('extraCal').open?await quickMax.read():null
    if(!current())throw Error('設定または接続を確認し、もう一度操作してください')
    const hydraulics=fitCalibration(free.shot,load.shot,max?.shot)
    const why=modelIssue({...hydraulics,fixed:0})
    if(why)throw Error(why)
    const saved=await changeTrial(true,{source:free.id,maxSource:max?.id??free.id,loadSource:load.id,hydraulics})
    if(saved){
      for(const source of quickSources)source.reset()
      $('extraCal').open=false
    }else $('quickMsg').textContent='保存を取り消しました。'
  }catch(e){$('quickMsg').textContent=e.message}
  finally{$('quickFields').disabled=false}
}

function send(cmd,extra={}){
  if(!ws||ws.readyState!==1||(!fresh()&&cmd!=='stop'))return
  ws.send(JSON.stringify({cmd,t:frame?.t,token:frame?.token,...extra}))
}
// An optional grinder dial label, independent of pressure and stop logic.
try{$('grind').value=localStorage.getItem('lastGrind')||''}catch{}
function grindIssue(){
  const value=$('grind').value
  return new TextEncoder().encode(value).length>24||/[\x00-\x1f\x7f]/.test(value)
    ?'挽き目は半角24文字、全角8文字程度までです。':''
}
// Same integer rounding as Profile::goalFor. Only the dose determines a ratio goal.
function brewGoal(p,f){
  if(isPreheat()){
    const seconds=Number($('preheatSeconds').value)
    return validDecimal(seconds,1,30,1)?{seconds}:{issue:'通水時間を1〜30秒の整数で入力してください'}
  }
  const end=p?.steps.at(-1),ratio=end?.ratio||0
  if(!ratio)return {grams:end?.weight||0,ratio:0}
  const dose=Number($('dose').value)
  if(f.owner&&f.goalGrams>0)return {grams:Number(f.goalGrams.toFixed(1)),ratio,dose:f.dose}
  if(!validDecimal(dose,1,100,10))return {ratio,issue:'粉量を1〜100 gの範囲で0.1 g単位で入力してください'}
  const grams=Math.floor((Math.round(dose*10)*Math.round(ratio*100)+50)/100)/10
  if(grams>500||grams<1||grams<=cfg.drip+.5)return {ratio,issue:'粉量・レシオと滴下補正を確認してください'}
  return {ratio,dose,grams}
}
function validDecimal(value,min,max,scale){
  return Number.isFinite(value)&&value>=min&&value<=max&&Math.round(value*scale)/scale===value
}
$('grind').oninput=$('preheatSeconds').oninput=$('dose').oninput=()=>render()
function dashboard(f,run,own,manual,p,goal){
 const {grams:w=0,ratio}=goal
 const busy=run||!!requested
 document.body.classList.toggle('running',run)
 $('mode').disabled=busy||!!f.rec||!cfg
 const heat=isPreheat()
 $('preheatTime').hidden=!heat
 $('preheatSeconds').disabled=!heat||busy||!!f.rec||!cfg
 $('preheatSeconds').setAttribute('aria-invalid',String(heat&&!!goal.issue))
 $('tare').hidden=$('ble').hidden=heat
 $('saved').hidden=(heat||preheatTrace)&&!f.held
 $('useGram').hidden=heat||!!f.rec||f.link!=='stream'||f.unit===0||f.rx<5
 $('manual').hidden=!manual
 $('speed').disabled=(run&&(!own||f.profileId>=0||f.stage!=='手動'))||!!requested||!!f.post
 $('less').disabled=$('speed').disabled||+$('speed').value<=0
 $('more').disabled=$('speed').disabled||+$('speed').value>=100
 $('percent').textContent=$('speed').value+' %'
 $('picked').textContent=heat?'予熱':p?.name||(manual?'手動':'読み込み中…')
 $('recipeInfo').hidden=!p
 $('switchView').hidden=busy||!!f.post
 $('switchView').textContent=preview?(trace.length?'前回の抽出に戻る':'実測に戻る'):'目標を見る'
 $('brewInputs').hidden=heat||measuring(p)||!cfg
 $('grind').disabled=busy||!!f.rec||$('brewInputs').hidden
 $('grind').setAttribute('aria-invalid',String(!$('brewInputs').hidden&&!!grindIssue()))
 $('doseRow').hidden=!ratio
 $('dose').disabled=busy||!!f.rec||!ratio||!cfg
 $('dose').setAttribute('aria-invalid',String(!!goal.issue))
 if(ratio){
   const label='目標 '+(w?w+' g':'—')
   if($('goal').textContent!==label)$('goal').textContent=label
   $('ratioValue').textContent='1:'+Number(ratio.toFixed(2))
 }
 $('fixedGoal').textContent=heat?'出力100% · DOT不要':!ratio&&w?'目標 '+w+' g':''
 $('progress').hidden=!w
 $('progress').firstElementChild.style.width=(w?Math.min(100,Math.max(0,(f.g||0)*100/w)):0)+'%'
 const key=[w,cfg?.rev,$('mode').value,run?f.phaseId:-1,p?.name].join('|')
 if(key!==phaseKey){
   phaseKey=key;$('desc').replaceChildren()
   if(p){
    let time=0
    p.steps.forEach((s,i)=>{
      const el=document.createElement('div'),b=document.createElement('b')
      b.textContent=s.name
      const set=document.createElement('span'),limit=document.createElement('span')
      const target=s.value+(s.bar?' bar':'%')
      set.textContent=(s.ramp?'→':'')+target
      limit.textContent=(s.weight||s.ratio?'最大':'')+s.ms/1000+'秒'
      el.append(b,set,limit)
      el.title=[s.name,set.textContent,limit.textContent,s.ratio?'1:'+s.ratio:s.weight?s.weight+' g':''].filter(Boolean).join(' · ')
      if(run&&i===f.phaseId)el.className='now'
      $('desc').append(el);time+=s.ms
    })
    $('summary').textContent=(p.steps.some(s=>s.weight||s.ratio)?'最長 ':'合計 ')+time/1000+'秒'+(w?' · 停止判定 '+Number((w-cfg.drip).toFixed(1))+' g':'')
    $('calConsent').textContent=(p.loadTest?'負荷測定 · 100%で20秒。粉なしの加圧バスケットを装着し、':'空流し · 56秒、最後は100%。ホルダーを外し、')+'給水・受け容器・DOTを確認しました。'
    const active=$('desc').querySelector('.now')
    if(active)$('desc').scrollLeft=active.offsetLeft-$('desc').offsetLeft
   }
 }
 $('rangeStatus').textContent=fresh()?pressureStatus(p,f,run):''
 $('returnCal').hidden=$('calWarning').hidden=!measuring(p)||busy||!!f.rec
 if($('calWarning').hidden||!fresh()||screen!=='brew')$('calAck').checked=false
 $('hydroFields').disabled=$('editFields').disabled=$('tuning').disabled=busy||!!f.rec||!cfg||writingTrial
 // Keep stop reachable through zero-output phases and stale telemetry,
 // even on a second phone. Post-shot logging by itself is not a run.
 $('stop').disabled=!(ws?.readyState===1&&busy)
 $('stop').parentElement.hidden=screen!=='brew'&&!busy
 $('tare').disabled=heat||busy||!!f.rec||!fresh()||!['ok','fail'].includes(f.ble)
}
function render(){
  const f=frame||{},own=f.owner===me&&me!==0,run=!!f.owner,manual=$('mode').value==='-1'
  networkButtons()
  const p=current(),goal=brewGoal(p,f),w=goal.grams
  const issue=goal.issue||(!isPreheat()&&!measuring(p)&&grindIssue())||stepIssue(p?.steps)
  dashboard(f,run,own,manual,p,goal)
  const blocked=f.startState==='pressure'
  const pressureReason='圧力待ち　'+(f.instant>=2&&f.p>=2?'瞬時値・平均値':f.instant>=2?'瞬時値':'平均値')+'が2.00 bar以上'
  $('zero').disabled=!fresh()||run||!!f.rec||blocked||f.instant>=.5||f.p>=.5||f.startState==='samples'||f.p==null||f.instant==null
  let problem=uploading||f.updating?'ファームウェア更新中':!fresh()?'接続待ち':f.held?'未保存の履歴を確認してください':!f.zInit||!f.zTest?'Z-C 初期化エラー':f.p==null||f.startState==='sensor'?'圧力センサーを確認してください':
    f.post?'停止後の記録を保存中':f.startState==='samples'?'圧力測定の安定待ち':blocked?pressureReason+(!f.hz?' · ゼロクロス信号待ち':''):!f.hz?'ゼロクロス信号待ち':!cfg||cfg.rev!==f.rev?'設定を読み込み中':
    f.rec?'記録中':!f.ready?'残圧または測定の安定待ち':issue?issue:(w||measuring(p))&&(f.ble!=='ok'||f.g==null||Math.abs(f.g)>.3)?'DOT 接続後、風袋引きしてください':manual&&!+$('speed').value?'設定出力を選んでください':''
  if(!problem&&measuring(p)&&!$('calAck').checked)problem=(p.loadTest?'負荷測定':'空流し')+'の準備を確認してください'
  $('start').disabled=screen!=='brew'||!!problem||run||!!requested||writingTrial||!me
  const link=ws?.readyState===1
  const heat=isPreheat(),activity=heat?'予熱中':'抽出中'
  const active=heat?(goal.seconds?'予熱中 · 残り '+Math.max(0,Math.ceil(goal.seconds-f.elapsed/1000))+'秒':'予熱中'):
    p&&f.phaseId>=0?'フェーズ '+(f.phaseId+1)+' / '+p.steps.length+'　'+f.stage:'手動抽出中'
  const last=preheatTrace&&f.why==='done'?'予熱完了':reasons[f.why]
  const note=run?(!fresh()?'通信遅延 · 抽出状態を確認':own?active:'ほかの端末で'+activity):requested?'開始を確認中…':
    screen==='brew'?[last,problem].filter(Boolean).join(' · ')||(heat?'予熱準備完了':'抽出準備完了'):''
  $('reason').textContent=link?note:'再接続中 · 機器の状態を確認してください'
  $('reason').classList.toggle('ok',link&&fresh()&&!problem&&!requested&&!reasons[f.why])
  $('start').querySelector('span').textContent=run?activity:requested?'確認中…':heat?'予熱開始':'抽出開始'
  document.querySelector('footer').hidden=screen!=='brew'&&!run&&!requested&&!$('status').textContent&&link

}
$('calAck').onchange=render
$('mode').onchange=()=>{$('calAck').checked=false;preview=false;render();redraw()}
$('jump').onclick=()=>go('brew')
$('switchView').onclick=()=>{preview=!preview;render();redraw()}
for(const [id,d] of [['less',-1],['more',1]])$(id).onclick=()=>{
  if($('speed').disabled)return
  $('speed').value=+$('speed').value+d
  $('speed').oninput()
}
$('speed').oninput=()=>{
  render()
  if(frame?.owner===me&&me)send('set',{power:+$('speed').value})
}
$('start').onclick=()=>{
  if($('start').disabled||!fresh())return
  if(measuring(current())&&!$('calAck').checked)return
  const index=+$('mode').value
  const goal=brewGoal(current(),frame)
  if(goal.issue)return render()
  const coffee=!isPreheat()&&!measuring(current())
  if(coffee&&grindIssue())return render()
  const grind=coffee?$('grind').value.trim():''
  if(coffee)try{localStorage.setItem('lastGrind',grind)}catch{}
  preview=false
  send('start',{v:4,recipeVersion:3,index,rev:cfg.rev,calAck:$('calAck').checked,
    ...(goal.seconds?{seconds:goal.seconds,power:100}:{power:+$('speed').value,started_at:Math.floor(Date.now()/1000)}),
    ...(goal.ratio?{dose:goal.dose}:{}),...(grind?{grind}:{})})
  requested=Date.now();$('status').textContent='';render()
}
$('stop').onclick=()=>{
  if($('stop').disabled)return
  send('stop')
  // Ignore in-flight samples after a click. Resume plotting if the pump
  // still reports running after a second; freezing is not a stop signal.
  if(frame?.owner)holdUntil=performance.now()+1000
  requested=0;$('speed').value=0;render()
}
$('tare').onclick=()=>send('tare')
// Termination belongs to the whole shot. Editing stages moves the time
// limit to the new final stage without losing the selected ratio.
function labelDurations(){
  const labels=$('steps').querySelectorAll('.durationLabel')
  labels.forEach((el,i)=>el.textContent=i===labels.length-1&&$('finishKind').value!=='time'?'上限秒数':'秒数')
}
function editFinish(p){
  const last=p?.steps.at(-1),kind=$('finishKind'),goal=$('finishGoal')
  const drafts={ratio:Number(last?.ratio?.toFixed(2))||2,weight:Number(last?.weight?.toFixed(1))||36,time:''}
  let current=kind.value=!last||last.ratio?'ratio':last.weight?'weight':'time'
  function show(){
    const timed=current==='time',byRatio=current==='ratio'
    $('finishFields').classList.toggle('time',timed)
    $('finishValue').hidden=goal.disabled=timed
    $('finishLabel').textContent=byRatio?'粉量と抽出量':'目標重量 g'
    $('finishPrefix').hidden=!byRatio
    goal.setAttribute('aria-label',byRatio?'抽出レシオの倍率':'目標重量 g')
    goal.min=byRatio?'.1':'1';goal.max=byRatio?'10':'500';goal.step=byRatio?'.01':'.1'
    goal.value=drafts[current]
    labelDurations()
  }
  kind.onchange=()=>{drafts[current]=goal.value;current=kind.value;show()}
  show()
}
function setFinish(last){
  const kind=$('finishKind').value,value=+$('finishGoal').value
  if(kind==='ratio'){
    if(!validDecimal(value,.1,10,100))throw Error('レシオは0.1〜10の範囲で小数第2位まで入力してください。')
    last.ratio=value
  }else if(kind==='weight'){
    if(!validDecimal(value,1,500,10)||value<=cfg.drip+.5)throw Error('目標重量は1〜500 gで、滴下補正より0.5 gを超えて大きい値にしてください。')
    last.weight=value
  }
}
function addStage(s){
  if($('steps').childElementCount>=8)return
  const range=recipePressure(),{mode,max}=range,calibrated=mode!=='sensor'
  s??={name:'抽出',bar:true,mode,value:9,ms:40000}
  const el=document.createElement('article')
  el.innerHTML='<div class="row"><input aria-label="フェーズ名" maxlength="16"><button type="button">削除</button></div>'+
    '<div class="grid"><label>制御<select></select></label><label>設定値<input type="number" step=".1"></label>'+
    '<small class="modeInfo" role="status"></small>'+
    '<label>遷移<select><option>即時</option><option>直線</option></select></label><label><span class="durationLabel">秒数</span><input type="number" inputmode="decimal" min=".5" max="120" step=".1"></label></div>'
  const [name,bar,v,ramp,sec]=el.querySelectorAll('input,select')
  const info=el.querySelector('.modeInfo')
  bar.add(new Option(calibrated?'圧力 bar':'実測圧 bar','pressure'))
  bar.add(new Option('出力 %','output'))
  let control=bar.value=s.bar?'pressure':'output'
  name.value=s.name;ramp.selectedIndex=s.ramp?1:0;sec.value=s.ms/1000
  const drafts={pressure:'',output:0}
  v.value=drafts[control]=s.value
  function targetFields(){
    const value=+v.value
    if(control==='output')return {mode:'sensor',value}
    return outside(value,range)?{mode,value,extended:true}:{mode,value}
  }
  function explain(){
    const power=control==='output'
    v.min=power?'0':'0.1';v.max=power?'100':max
    const fields=targetFields()
    const why=!v.value?'':stepIssue([fields])||
      ((+v.value<+v.min||+v.value>+v.max)?'設定範囲は '+v.min+'〜'+v.max+(power?' %':' bar')+' です':'')
    const note=rangeNote(fields)
    info.className='modeInfo '+(why||note?'gold':'violet')
    info.textContent=why||note
    v.setAttribute('aria-invalid',String(!!why))
    return why
  }
  bar.onchange=()=>{
    drafts[control]=v.value
    control=bar.value;v.value=drafts[control]
    explain()
  }
  v.oninput=explain
  explain()
  el.querySelector('button').onclick=()=>{el.remove();labelDurations()}
  el.read=()=>{
    if(!name.value.trim()||!v.value||!sec.value||+sec.value<.5)throw Error('フェーズ名、設定値、秒数を確認してください。')
    const why=explain()
    if(why)throw Error(why)
    return {name:name.value.trim(),bar:control!=='output',...targetFields(),ramp:!!ramp.selectedIndex,ms:Math.round(+sec.value*1000),weight:0}
  }
  $('steps').append(el);labelDurations()
}
let dirty=false
$('editFields').addEventListener('input',e=>{if(e.target!==$('editPick'))dirty=true})
$('editFields').addEventListener('click',e=>{if(e.target.closest('#add,#copy,article button'))dirty=true})
function edit(){
  dirty=false
  const p=cfg?.profiles[+$('editPick').value]
  $('pname').value=p?.name||'';$('steps').replaceChildren()
  editFinish(p)
  if(p)p.steps.forEach(addStage);else addStage()
  $('copy').disabled=!p||cfg.profiles.length>=8;$('erase').disabled=!p
}
$('add').onclick=()=>addStage();$('editPick').onchange=edit
let loading=false
async function load(index){
  if(loading)return
  loading=true
  try{
    const data=await (await api('/plans')).json()
    const mode=index??+$('mode').value
    cfg=data;$('calAck').checked=false;loadModel()
    $('mode').replaceChildren(new Option('手動','-1'),new Option('予熱',preheatId));$('editPick').replaceChildren()
    cfg.profiles.forEach((p,i)=>{for(const id of ['mode','editPick'])$(id).add(new Option(p.name,i))})
    const tools=document.createElement('optgroup')
    tools.label='校正用'
    if(cfg.calibrationProfile)tools.append(new Option(cfg.calibrationProfile.name,calibrationId))
    if(cfg.loadProfile)tools.append(new Option(cfg.loadProfile.name,loadId))
    $('mode').append(tools)
    if(cfg.profiles.length<8)$('editPick').add(new Option('＋ 新規作成',cfg.profiles.length))
    if(mode===preheatId||profileAt(mode))$('mode').value=mode
    if(cfg.profiles[mode])$('editPick').value=mode
    for(const key of ['kp','ki','drip'])$(key).value=cfg[key]
    phaseKey='';edit();render();redraw()
  } catch(e){$('status').textContent=e.message;render()}
  finally{loading=false}
}
async function change(op){
  try{
    let i=+$('editPick').value,body={v:4,recipeVersion:3,op,rev:cfg.rev,i}
    if(op==='save'){
      const steps=Array.from($('steps').children,e=>e.read())
      if(!steps.length||!$('pname').value.trim()||steps.reduce((v,s)=>v+s.ms,0)>120000)throw Error('名前・フェーズ・合計秒数を確認してください。')
      setFinish(steps.at(-1))
      if(stepIssue(steps))throw Error(stepIssue(steps))
      body.p={name:$('pname').value.trim(),steps}
    }
    if(op==='erase'&&!confirm('このプロファイルを削除しますか？'))return
    if(op==='gains')for(const key of ['kp','ki','drip']){if(!$(key).value)throw Error('設定を入力してください');body[key]=+$(key).value}
    await api('/plans',{method:'POST',body:new URLSearchParams({change:JSON.stringify(body)})})
    await load(op==='gains'?undefined:op==='erase'?-1:i)
    $('status').textContent='設定を保存しました';render();setTimeout(()=>{$('status').textContent='';render()},2200)
  }catch(e){$('status').textContent=e.message;render()}
}
for(const key of ['save','erase','gains'])$(key).onclick=()=>change(key)
$('copy').onclick=()=>{$('editPick').value=cfg.profiles.length;$('pname').value=$('pname').value.slice(0,16)+' 複製';$('copy').disabled=$('erase').disabled=true;$('pname').focus()}
function connect(){
  cfg=null;load()
  ws=new WebSocket('ws://'+location.host+'/ws')
  lastUpdate=Date.now()
  const timer=setInterval(()=>{
    if(Date.now()-lastUpdate>2000)ws.close()
    if(frame?.owner===me&&me)send('beat')
    if(requested&&Date.now()-requested>1400){requested=0;send('stop');$('status').textContent='開始できません。接続と測定値を確認してください。'}
    if(!writingTrial&&(!cfg||(fresh()&&cfg.rev!==frame.rev)))load()
    render()
  },500)
  ws.onmessage=e=>{
    const f=JSON.parse(e.data)
    if(f.client){me=f.client;return}
    if(f.owner)requested=0
    if(f.owner&&Number.isFinite(f.dose)&&f.dose>0&&+$('dose').value!==f.dose)$('dose').value=Number(f.dose.toFixed(1))
    trackCalibration(f)
    const justStopped=frame?.owner&&!f.owner
    if(justStopped)$('speed').value=0
    if(f.owner && !frame?.owner){
      holdUntil=0;trace=[];preview=false
      if(screen!=='brew')go('brew')
    }
    if(f.owner)preheatTrace=f.profileId===preheatId
    if(f.owner&&!preheatTrace&&![calibrationId,loadId].includes(f.profileId)&&$('grind').value!==(f.grind??''))
      $('grind').value=f.grind??''
    if(f.owner&&Number.isInteger(f.profileId)&&(f.profileId===-1||f.profileId===preheatId||profileAt(f.profileId))){
      $('mode').value=f.profileId
      if(f.profileId===preheatId&&validDecimal(f.seconds,1,30,1)&&+$('preheatSeconds').value!==f.seconds)$('preheatSeconds').value=f.seconds
    }
    // Post-shot logging continues on the ESP32. Keep both plotted samples
    // and their time axis independent of that log and the live diagnostics.
    if(f.owner&&performance.now()>=holdUntil)
      trace.push([f.elapsed,f.p,f.power,f.g,f.target,f.puck])
    frame=f;lastUpdate=Date.now()
    const {t,p,rec,err,id}=f
    if(points.length&&t<points[points.length-1][0]){points=[];masses=[]}
    points.push([t,p,f.power,f.instant,f.sensorV,f.zeroV,f.hz])
    masses.push(f.g)
    while(points.length&&t-points[0][0]>60000){points.shift();masses.shift()}
    const bar=v=>Number.isFinite(v)?v.toFixed(3)+' bar':'—'
    $('instant').textContent=bar(f.instant)
    $('mean').textContent=bar(p)
    $('volts').textContent=f.sensorV==null||f.zeroV==null?'—':f.sensorV.toFixed(4)+' / '+f.zeroV.toFixed(4)+' V'
    $('pBrief').textContent=f.owner?'抽出中':f.post?'停止後':p==null?'センサー確認':f.startState==='pressure'?'2.00 bar以上':f.startState==='samples'?'測定中':''
    $('saveTrace').disabled=!points.length
    const estimating=!!f.owner&&f.puckTarget!=null
    $('valueLabel').textContent=estimating?'推定圧':'実測圧'
    $('value').parentElement.className=estimating?'violet':'mint'
    $('value').textContent=num(estimating?f.puck:p)
    $('state').textContent=f.owner&&preheatTrace?'● 予熱中':rec?'● 記録中':'● 接続中'
    $('power').textContent=f.power
    $('elapsed').textContent=(f.elapsed/1000).toFixed(1)
    $('sync').textContent=f.hz?'Z-C '+f.hz+' Hz':'Z-C —'
    $('zBrief').textContent=!f.zTest||!f.zInit?'初期化エラー':'有効 · 除外 '+f.zSkip+' 件'
    $('zInfo').textContent=[
      '記録再生テスト　'+(f.zTest?'OK':'未完了または失敗')+'　初期化 '+(f.zInit?'OK':'失敗'),
      '実入力 '+f.zRaw+' 件　除外 '+f.zSkip+' 件',
      '直近の除外間隔 '+(f.zSkip?f.zLast+' µs':'—'),
      '異常間隔 '+f.zFault+' 件　同期喪失 '+f.zLoss+' 回',
      '基準から2 ms未満の重複は2件まで除外。運転中は1 ms未満の3件目も、前の半周期に3件なければ除外します。'
    ].join('\n')
    $('ble').textContent=f.ble==='search'?(links[f.link]||bleLabels.search):f.ble==='invalid'?'DOT · '+(issues[f.fault]||'データ異常'):bleLabels[f.ble]
    $('grams').textContent=f.g==null?'—':f.g.toFixed(1)
    $('estimates').hidden=!estimating
    $('upstream').textContent=num(p);$('loss').textContent=num(f.drop);$('flow').textContent=num(f.flow)
    const prior=trace.length>1?trace[Math.max(0,trace.length-21)]:null
    const span=prior?f.elapsed-prior[0]:0
    $('cupFlow').textContent=num(prior&&span>=800&&span<=1300&&prior[3]!=null&&f.g!=null?(f.g-prior[3])*1000/span:null)
    $('stage').textContent=(f.stage||(f.post?'停止後の記録':f.startState==='pressure'?'圧力待ち':'待機中'))+(f.puckTarget!=null?' · パック目標 '+num(f.puckTarget,1)+' bar':f.target!=null?' · 実測目標 '+f.target.toFixed(1)+' bar':'')
    storageState(f)
    if(id!==lastId){lastId=id;if(screen==='history')list()}
    render()
    if(screen==='brew'&&(justStopped||((f.owner||!trace.length)&&performance.now()-plotStamp>70))){plotStamp=performance.now();redraw()}
  }
  ws.onclose=()=>{
    pendingMeasurement=null
    clearInterval(timer);me=requested=0;frame=null
    $('saveTrace').disabled=true;
    $('estimates').hidden=true
    $('state').textContent='再接続中…';$('stage').textContent='状態不明'
    for(const id of ['value','power','grams','sync','ble','zBrief','zInfo','instant','mean','volts','pBrief'])$(id).textContent='—'
    $('useGram').hidden=true;lastId=undefined;lastStorage='';points=[];masses=[];preview=false;phaseKey='';render();redraw();setTimeout(connect,1000)
  }
}
addEventListener('pagehide',()=>{if(requested||me&&frame?.owner===me)send('stop');ws?.close()})
connect()
</script></html>)HTML";
