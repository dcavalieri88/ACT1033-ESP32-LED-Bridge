#pragma once
#include <Arduino.h>
static const char PAGE_HTML[] PROGMEM = R"HTML(
<!doctype html>
<html lang="it"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1,viewport-fit=cover">
<meta name="theme-color" content="#eef3f7">
<meta name="mobile-web-app-capable" content="yes">
<meta name="apple-mobile-web-app-capable" content="yes">
<meta name="apple-mobile-web-app-title" content="Pannello LED">
<title>Pannello LED</title>
<link rel="manifest" href="/manifest.webmanifest">
<link rel="apple-touch-icon" href="/icon.webp">
<link rel="icon" type="image/webp" href="/icon.webp">
<style>
*{box-sizing:border-box}html,body{margin:0;overflow-x:hidden;-webkit-text-size-adjust:100%}img,svg{max-width:100%}.wic{display:inline-block;vertical-align:-3px;flex:none}
:root{--logo:url("data:image/webp;base64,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");--bg:#eef3f7;--card:#fff;--ink:#14202e;--mut:#5c6b7a;--line:#dde6ee;--teal:#0b7a6e;--teal2:#0a5f56;--blue:#1769d6;--amber:#b45309;--red:#b42318;--ok:#067647;--r:16px}
body{font-family:system-ui,-apple-system,"Segoe UI",Roboto,sans-serif;background:var(--bg);color:var(--ink);font-size:16px}
header{position:sticky;top:0;z-index:20;background:rgba(255,255,255,.96);border-bottom:1px solid var(--line);padding:calc(10px + env(safe-area-inset-top)) 16px 10px}
.hrow{display:flex;align-items:center;gap:10px;max-width:1100px;margin:auto;min-width:0}.hrow>div{min-width:0}h1{white-space:nowrap;overflow:hidden;text-overflow:ellipsis}
.logo{width:38px;height:38px;flex:none;border-radius:10px;border:1px solid var(--line);background:var(--logo) center/cover no-repeat}
h1{font-size:19px;margin:0}.sub{font-size:12.5px;color:var(--mut)}
.chips{display:flex;gap:6px;flex-wrap:wrap;margin-left:auto;justify-content:flex-end}
.chip{font-size:12px;font-weight:650;padding:5px 9px;border-radius:999px;background:#e8f5f1;color:var(--teal2);border:1px solid #bfe3d9;white-space:nowrap}
.chip.warn{background:#fff4e5;color:var(--amber);border-color:#f3d3a6}
.layout{max-width:1280px;margin:auto;padding:16px 14px 96px}
main{min-width:0}
.burger{width:52px;height:52px;flex:none;display:grid;place-items:center;background:#eef3f7;border:1px solid var(--line);border-radius:14px;padding:0}
.burger span{display:block;width:24px;height:3px;border-radius:2px;background:var(--ink);margin:2.5px 0}
.burger:hover{background:#e2ecf3}
.overlay{position:fixed;inset:0;background:rgba(10,18,28,.48);z-index:50;opacity:0;pointer-events:none;transition:opacity .2s}
.overlay.on{opacity:1;pointer-events:auto}
.drawer{position:fixed;top:0;left:0;bottom:0;height:100dvh;width:min(320px,88vw);background:#fff;z-index:60;transform:translateX(-105%);transition:transform .22s ease;box-shadow:8px 0 34px rgba(10,18,28,.25);display:flex;flex-direction:column;padding:calc(14px + env(safe-area-inset-top)) 14px calc(14px + env(safe-area-inset-bottom));overflow-y:auto;overscroll-behavior:contain;scrollbar-gutter:stable}
.drawer.on{transform:none}
.drawerHead{display:flex;align-items:center;gap:10px;padding:4px 2px 14px;border-bottom:1px solid var(--line);margin-bottom:12px}
.drawerHead b{font-size:18px;flex:1}
.closeBtn{width:48px;height:48px;flex:none;background:#eef3f7;border-radius:12px;font-size:22px;padding:0;line-height:1}
.drawer nav{display:flex;flex-direction:column;gap:6px}
.drawer nav button{display:flex;align-items:center;gap:13px;width:100%;min-height:60px;text-align:left;background:none;color:var(--ink);font-size:17px;border-radius:14px;padding:12px 14px}
.drawer nav button .ic{width:34px;height:34px;flex:none;display:grid;place-items:center;background:#eef3f7;border-radius:10px;font-size:19px}
.drawer nav button small{display:block;font-size:12.5px;color:var(--mut);font-weight:550;margin-top:1px}
.drawer nav button.on{background:#e8f5f1;color:var(--teal2);box-shadow:inset 0 0 0 1.5px #9fd4c5}
.drawer nav button.on .ic{background:#cdeee2}
.drawerFoot{margin-top:auto;padding-top:12px}.drawer nav button .ic svg{display:block}
.modStatus{background:#f4f8fa;border:1px solid var(--line);border-radius:12px;padding:11px 12px;font-size:12.5px;line-height:1.5;color:var(--mut)}
.modStatus b{color:var(--ink);font-size:12px;letter-spacing:.05em;text-transform:uppercase}
.modStatus .msRow{display:flex;justify-content:space-between;gap:8px;padding:2.5px 0}
.modStatus .msRow span:last-child{color:var(--ink);font-weight:650;text-align:right}
.modStatus .ok{color:var(--ok)!important}
.cols{display:grid;gap:12px}.cols>.card{margin:0}
@media(min-width:640px){#tab-timer,#tab-treni{display:grid;grid-template-columns:1fr 1fr;gap:12px;align-items:start}
#tab-timer .rule,#tab-treni .rule{margin:0}#tab-treni .hint{grid-column:1/-1}}
body.lock{overflow:hidden}
section.page{display:none}section.page.on{display:block;animation:f .18s ease}
@keyframes f{from{opacity:0;transform:translateY(4px)}to{opacity:1}}
h2{font-size:21px;margin:2px 0 4px}.hint{color:var(--mut);font-size:14px;margin:0 0 14px}
.card{background:var(--card);border:1px solid var(--line);border-radius:var(--r);padding:16px;margin-bottom:12px}
.grid{display:grid;grid-template-columns:1fr 1fr;gap:12px}
.grid .card{margin:0}
.k{font-size:12px;font-weight:700;letter-spacing:.06em;text-transform:uppercase;color:var(--mut)}
.big{font-size:30px;font-weight:800;margin:4px 0 2px}.small{font-size:13.5px;color:var(--mut)}
.dot{display:inline-block;width:9px;height:9px;border-radius:50%;background:#12b76a;margin-right:6px}
.led.rot180 .ledInner{transform:rotate(180deg)}
.led{background:#0b0f14;border-radius:14px;padding:12px 14px 10px;text-align:center;margin-bottom:12px}
.led .t1{color:#fff;font-family:ui-monospace,monospace;font-weight:700;font-size:clamp(17px,5.4vw,26px);letter-spacing:2px}
.led .t2{color:#ffd23f;font-family:ui-monospace,monospace;font-weight:700;font-size:clamp(15px,4.6vw,22px);letter-spacing:2px;margin-top:4px}
.led .cap{color:#aebfcf;font-size:12px;margin-top:6px}
.train{display:flex;justify-content:space-between;gap:8px;padding:9px 0;border-bottom:1px solid var(--line);font-size:15px}
.train:last-child{border:0}.train b{font-variant-numeric:tabular-nums}
.badge{font-size:12px;font-weight:700;padding:2px 8px;border-radius:999px;background:#e8f5f1;color:var(--ok)}
.badge.late{background:#fff4e5;color:var(--amber)}
button{font:inherit;cursor:pointer;border:0;border-radius:12px;min-height:50px;padding:12px 18px;font-weight:700}
.btn{background:var(--teal);color:#fff}.btn:active{background:var(--teal2)}
.btn2{background:#e9eff5;color:var(--ink)}.btnDanger{background:#fdeceb;color:var(--red)}
.btn:disabled,.btn2:disabled{opacity:.45;cursor:default}
.row{display:flex;gap:10px;flex-wrap:wrap}.row>*{flex:1}
.switch{position:relative;width:62px;height:46px;flex:none;display:block}
.switch input{opacity:0;width:100%;height:100%;position:absolute;margin:0;cursor:pointer;z-index:2}
.switch i{position:absolute;left:2px;right:2px;top:6px;bottom:6px;background:#cbd5e1;border-radius:999px;transition:.15s}
.switch i:after{content:"";position:absolute;width:28px;height:28px;border-radius:50%;background:#fff;top:3px;left:3px;transition:.15s;box-shadow:0 1px 3px rgba(0,0,0,.25)}
.switch input:checked+i{background:var(--teal)}.switch input:checked+i:after{left:27px}
.line{display:flex;align-items:center;justify-content:space-between;gap:12px;min-width:0;padding:13px 0;border-bottom:1px solid var(--line)}.line>div{min-width:0;overflow-wrap:anywhere}
.line:last-child{border:0}.line .lab{font-weight:650}.line .des{font-size:13px;color:var(--mut)}
input[type=text],input[type=password],input[type=time],select{font:inherit;font-size:16px;width:100%;min-width:0;min-height:50px;border:1.5px solid #c6d3df;border-radius:12px;padding:10px 12px;background:#fff;color:var(--ink)}
input[type=range]{width:100%;height:44px;accent-color:var(--teal)}
label.f{display:block;font-size:13px;font-weight:650;color:var(--mut);margin:0 0 6px}
.seg{display:flex;background:#e3ebf2;border-radius:13px;padding:4px;gap:4px;margin-bottom:12px}
.seg button{flex:1;min-height:46px;background:transparent;border-radius:10px;color:var(--mut);padding:8px 4px;font-size:14.5px}
.seg button.on{background:#fff;color:var(--ink);box-shadow:0 1px 4px rgba(20,32,46,.15)}
.rule{border:1px solid var(--line);border-radius:14px;margin-bottom:10px;background:#fbfcfe;overflow:hidden}
.ruleHead{display:flex;align-items:center;gap:10px;padding:12px 14px;min-height:58px;cursor:pointer}
.ruleHead .sum{flex:1;min-width:0}.ruleHead .sum b{display:block;font-size:15.5px}
.ruleHead .sum span{font-size:13px;color:var(--mut);white-space:nowrap;overflow:hidden;text-overflow:ellipsis;display:block}
.chev{color:var(--mut);font-size:20px;transition:.15s}.rule.open .chev{transform:rotate(90deg)}
.ruleBody{display:none;padding:4px 14px 14px;border-top:1px solid var(--line)}
.rule.open .ruleBody{display:block}
.days{display:flex;gap:6px;margin:10px 0}
.days button{flex:1;min-height:46px;padding:6px 0;border-radius:11px;background:#eef2f6;color:var(--mut);font-size:14px}
.days button.on{background:var(--teal);color:#fff}
.times{display:grid;grid-template-columns:1fr 1fr;gap:10px;margin-bottom:10px}
.savebar{position:fixed;left:12px;right:12px;bottom:calc(12px + env(safe-area-inset-bottom) + var(--kb,0px));z-index:30;background:#14202e;color:#fff;border-radius:16px;padding:12px 14px;display:none;align-items:center;gap:12px;box-shadow:0 10px 30px rgba(0,0,0,.3);max-width:640px;margin:auto}
.savebar.on{display:flex}.savebar span{flex:1;font-size:14.5px;font-weight:600}
.savebar .btn{min-height:48px}
.toast{position:fixed;left:50%;transform:translate(-50%,20px);bottom:calc(96px + env(safe-area-inset-bottom) + var(--kb,0px));z-index:40;background:var(--ok);color:#fff;font-weight:700;padding:13px 20px;border-radius:999px;opacity:0;pointer-events:none;transition:.2s;max-width:92vw;text-align:center}
.toast.on{opacity:1;transform:translate(-50%,0)}
.list .item{display:flex;align-items:center;gap:10px;padding:12px 0;border-bottom:1px solid var(--line)}
.list .item:last-child{border:0}.item .grow{flex:1;min-width:0}
.item b{display:block;white-space:nowrap;overflow:hidden;text-overflow:ellipsis}
.sig{font-size:13px;color:var(--mut);white-space:nowrap}
.pill{font-size:11.5px;font-weight:750;padding:3px 8px;border-radius:999px;background:#e8f5f1;color:var(--teal2)}
.pill.grey{background:#eef2f6;color:var(--mut)}
.bar{height:16px;background:#e3ebf2;border-radius:999px;overflow:hidden;margin:10px 0}
.bar i{display:block;height:100%;width:0;background:linear-gradient(90deg,var(--teal),#12b76a);border-radius:999px;transition:width .25s}
.pct{font-size:44px;font-weight:850;text-align:center;font-variant-numeric:tabular-nums}
.phase{display:flex;gap:10px;align-items:center;padding:9px 0;color:var(--mut);font-weight:600}
.phase .n{width:28px;height:28px;border-radius:50%;background:#e3ebf2;display:grid;place-items:center;font-size:13px;flex:none}
.phase.act{color:var(--ink)}.phase.act .n{background:var(--teal);color:#fff}
.phase.done{color:var(--ok)}.phase.done .n{background:#d3f2e3;color:var(--ok)}
.count{font-size:64px;font-weight:850;text-align:center;font-variant-numeric:tabular-nums;line-height:1.1}
.err{background:#fff8ec;border:1px solid #f3d3a6;color:#7a3c06;border-radius:14px;padding:13px 15px;font-size:14.5px;margin-bottom:12px}
.diag{font-family:ui-monospace,monospace;font-size:13px;line-height:1.75;white-space:pre-wrap;word-break:break-word}
.mock{font-size:12px;color:var(--mut);text-align:center;margin-top:16px}
/* Smartphone: colonna singola, schede stato affiancate a due */
@media(max-width:639px){
 .chips{display:none}.sub{display:none}h1{font-size:17px}
 header{padding-left:10px;padding-right:10px}.hrow{gap:8px}.logo{width:34px;height:34px}
 .burger{width:50px;height:50px} .layout{padding:14px 10px 110px}.card{padding:14px}
 .grid{grid-template-columns:1fr 1fr;gap:10px}.grid .card:last-child{grid-column:1/-1}
 .big{font-size:25px}.train{flex-wrap:wrap}
 .days{flex-wrap:wrap}.days button{flex:1 1 21%;min-height:48px}
 .times{gap:8px}.seg button{font-size:13.5px;min-height:48px;padding:8px 2px}
 .row{gap:8px}.row>*{min-width:0}
 .savebar{gap:8px;padding:10px}.savebar span{font-size:13px;line-height:1.25}
 .savebar button{padding:10px 13px;min-height:48px;flex:none}
 .item .btn2{flex:none;padding:10px 12px}.sig{white-space:normal;text-align:right}
 .count{font-size:54px}.pct{font-size:38px}
}
@media(max-width:380px){.grid .card{padding:12px}.big{font-size:23px}}
/* Tablet: contenuto piu largo, griglie a due colonne */
@media(min-width:640px) and (max-width:1023px){
 .layout{max-width:920px;padding:20px 22px 96px}
 .grid{grid-template-columns:repeat(3,1fr)}
 .cols{grid-template-columns:1fr 1fr;align-items:start}
 .drawer{width:340px}.seg button{min-height:48px}
}
/* PC (stile GEEM): menu laterale fisso sempre visibile, niente burger.
   Burger e menu a scomparsa solo sotto 1024px (tablet e smartphone). */
@media(min-width:1024px){
 .burger{display:none}
 .overlay{display:none}
 .closeBtn{display:none}
 body.lock{overflow:auto}
 .drawer{display:flex!important;visibility:visible!important;opacity:1!important;transform:none!important;left:0;width:220px;box-shadow:none;border-right:1px solid var(--line);z-index:60;padding:12px 10px}
 .drawerHead{padding:2px 4px 10px;margin-bottom:8px}.drawerHead .logo{width:32px;height:32px}.drawerHead b{font-size:16px}
 .drawer nav{gap:3px}
 .drawer nav button{min-height:44px;padding:8px 10px;gap:10px;font-size:15px;border-radius:10px}
 .drawer nav button .ic{width:26px;height:26px;font-size:15px;border-radius:8px}
 .drawer nav button small{display:none}
 header{margin-left:220px;padding:12px 22px}.hrow{max-width:1280px}
 /* Niente duplicazioni su PC: stato modulo solo nel riquadro sidebar,
    intestazione con solo titolo. Chip e sottotitolo restano su mobile/tablet. */
 .chips{display:none}header .sub{display:none}header .logo{display:none}
 .dupPc{display:none}
 .layout{margin-left:220px;padding:24px 26px 96px;max-width:1332px}
 .grid{grid-template-columns:repeat(3,1fr)}
 .cols{grid-template-columns:1fr 1fr;align-items:start}
 .cols.wide{grid-template-columns:3fr 2fr}
 h2{font-size:24px}
 .savebar{bottom:22px;left:auto;right:26px;margin:0;width:520px}
 .toast{left:calc(220px + (100vw - 220px)/2)}
}

/* SOLO mobile/tablet (<1024px): burger compatto e scorrimento pagina bloccato.
   Su PC restano sidebar fissa 220px, intestazione deduplicata, griglie e
   scorrimento normale approvati: nessuna di queste regole lo tocca. */
@media(max-width:1023px){
/* Burger compatto: tre linee vicine, proporzionate nel pulsante */
.burger{display:flex;flex-direction:column;align-items:center;justify-content:center;gap:4px}
.burger span{width:20px;height:2.5px;margin:0;border-radius:2px}
/* Layout app a viewport fisso: la pagina non scorre mai nel complesso.
   Intestazione e menu fermi; scorrono solo i riquadri interni lunghi. */
html,body{height:100dvh;overflow:hidden;overscroll-behavior:none}
body{display:flex;flex-direction:column}
header{position:relative;flex:none}
.layout{flex:1;min-height:0;width:100%;padding-bottom:12px}
main{height:100%;min-height:0;display:flex;flex-direction:column}
main>.mock{flex:none;margin:8px 0 0}
section.page.on{display:flex;flex-direction:column;height:100%;min-height:0;overflow:hidden}
section.page>*{flex:none;min-height:0}
#p-stato>.card:last-of-type{flex:none;overflow:hidden;margin-bottom:0}
#p-controlli>.cols{flex:none;overflow:hidden;align-content:start}
#tab-timer,#tab-treni,#tab-schermate{flex:1;min-height:0;overflow-y:auto;overscroll-behavior:contain;scrollbar-gutter:stable;padding:2px 2px 12px;align-content:start}
#tab-wifi,#tab-bt{flex:1;min-height:0;display:flex;flex-direction:column}
#tab-wifi>.card:first-child{flex:none}
#tab-wifi>.card:last-child{flex:1;min-height:0;overflow-y:auto;overscroll-behavior:contain;scrollbar-gutter:stable;padding-bottom:12px;margin-bottom:0}
#tab-bt>.card{flex:1;min-height:0;overflow-y:auto;overscroll-behavior:contain;scrollbar-gutter:stable;padding-bottom:12px;margin-bottom:0}
#tab-ota,#tab-app,#tab-tec,#tab-sic{flex:1;min-height:0;overflow-y:auto;overscroll-behavior:contain;scrollbar-gutter:stable;padding:2px 2px 12px}
body.dirty body.dirty #tab-timer,body.dirty #tab-treni,body.dirty #tab-schermate,body.dirty #tab-wifi>.card:last-child,body.dirty #tab-bt>.card,body.dirty #tab-ota,body.dirty #tab-app,body.dirty #tab-tec,body.dirty #tab-sic{padding-bottom:84px}
/* Smartphone: compattazione leggera, solo quanto basta per Stato e Controlli interi */
@media(max-width:639px){
 .layout{padding-top:10px;padding-bottom:8px}
 h2{font-size:20px;margin:0 0 2px}.hint{font-size:13.5px;margin-bottom:10px}
 .led{padding:13px 10px;margin-bottom:10px}.led .cap{margin-top:6px;font-size:11.5px}
 .grid{gap:9px}.grid .card{padding:12px}.big{font-size:24px;margin:2px 0 1px}.small{font-size:13px}
 #p-stato>.card:last-of-type{margin-top:9px!important;padding:12px 14px}
 .train{padding:7px 0;font-size:14px;flex-wrap:nowrap}.train span:first-child{min-width:0}
 .mock{display:none}
 #p-controlli .cols{gap:10px}#p-controlli .card{padding:13px 14px;margin-bottom:0}
 #p-controlli .line{padding:10px 0}
 #p-controlli input[type=range]{height:38px}
 #p-controlli .row button{min-height:52px;padding:10px 12px}
 /* Automazioni > Schermate: 5 righe intere in schermata, niente scroll */
 #tab-schermate,body.dirty #tab-schermate{overflow:hidden;padding:0}
 #tab-schermate .card{padding:4px 14px;margin-bottom:8px}
 #tab-schermate .line{padding:9px 0}
 #tab-schermate .hint{margin:0}

 /* Controlli smartphone: tutto visibile senza taglio, PC invariato */
 #p-controlli .hint{font-size:13px;line-height:1.3;margin-bottom:7px}
 #p-controlli .cols{gap:8px}
 #p-controlli .card{padding:10px 12px}
 #p-controlli .line{padding:6px 0;gap:10px}
 #p-controlli .lab{font-size:15px;line-height:1.2}
 #p-controlli .des{font-size:12.5px;line-height:1.25}
 #p-controlli .switch{width:54px;height:38px}
 #p-controlli .switch i{top:3px;bottom:3px}
 #p-controlli .switch i:after{width:26px;height:26px;top:3px}
 #p-controlli .switch input:checked+i:after{left:22px}
 #p-controlli #rot180Btn{flex:none;white-space:nowrap;min-height:42px;padding:8px 11px;font-size:14px;border-radius:11px}
 #p-controlli .orientHelp{font-size:12.5px;line-height:1.25;color:var(--mut);padding:3px 0 1px}
 #p-controlli .briWrap{padding-top:6px!important}
 #p-controlli .briWrap label.f{margin-bottom:1px}
 #p-controlli input[type=range]{height:30px}
 #p-controlli .quickCard label.f{margin-bottom:4px}
 #p-controlli #quick{min-height:44px;padding:8px 11px}
 #p-controlli .quickCard .row{margin-top:8px!important}
 #p-controlli .quickCard .row button{min-height:46px;padding:8px 10px;font-size:14.5px}
}
@media(max-height:720px){
 .led{padding:12px 10px}.led .cap{margin-top:6px}
 .hint{margin-bottom:10px}.card{padding:13px}
 .big{font-size:24px}h2{font-size:19px}
}
}
</style></head><body>
<svg width="0" height="0" style="position:absolute" aria-hidden="true"><defs>
<symbol id="i-wifi" viewBox="0 0 24 24"><g fill="none" stroke="currentColor" stroke-width="2.2" stroke-linecap="round"><path d="M2.5 9a15 15 0 0 1 19 0"/><path d="M5.6 12.6a10.5 10.5 0 0 1 12.8 0"/><path d="M8.8 16.1a6 6 0 0 1 6.4 0"/></g><circle cx="12" cy="19.2" r="1.7" fill="currentColor"/></symbol>
<symbol id="i-stato" viewBox="0 0 24 24"><g fill="none" stroke="currentColor" stroke-width="2"><circle cx="12" cy="12" r="8.5"/><circle cx="12" cy="12" r="3" fill="currentColor" stroke="none"/></g></symbol>
<symbol id="i-controlli" viewBox="0 0 24 24"><g fill="none" stroke="currentColor" stroke-width="2.2" stroke-linecap="round"><path d="M12 3v8"/><path d="M6.3 6.5a8 8 0 1 0 11.4 0"/></g></symbol>
<symbol id="i-auto" viewBox="0 0 24 24"><g fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round"><circle cx="12" cy="12" r="8.5"/><path d="M12 7.5V12l3.2 2"/></g></symbol>
<symbol id="i-sistema" viewBox="0 0 24 24"><g fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round"><circle cx="12" cy="12" r="3.2"/><path d="M12 2.8v3M12 18.2v3M2.8 12h3M18.2 12h3M5.5 5.5l2.1 2.1M16.4 16.4l2.1 2.1M18.5 5.5l-2.1 2.1M7.6 16.4l-2.1 2.1"/></g></symbol>
</defs></svg>
<header><div class="hrow">
 <button class="burger" id="burgerBtn" aria-label="Apri menu" aria-expanded="false" aria-controls="drawer"><span></span><span></span><span></span></button>
 <div class="logo" role="img" aria-label="Icona Pannello LED"></div>
 <div><h1>Pannello LED</h1><div class="sub">pannelloled.local · firmware <span id="fwVer">0.2.2</span></div></div>
 <div class="chips"><span class="chip" id="chipPanel">● Pannello …</span><span class="chip"><svg class="wic" width="14" height="14" aria-hidden="true"><use href="#i-wifi"/></svg> <span id="chipWifi">Wi-Fi …</span></span></div>
</div></header>

<div class="overlay" id="overlay"></div>
<aside class="drawer" id="drawer" aria-label="Menu principale">
 <div class="drawerHead"><div class="logo" role="img" aria-label="Icona Pannello LED"></div><b>Menu</b>
  <button class="closeBtn" id="closeBtn" aria-label="Chiudi menu">✕</button></div>
 <nav id="drawerNav" aria-label="Sezioni">
  <button type="button" data-p="stato" class="on"><span class="ic"><svg class="wic" width="21" height="21" aria-hidden="true"><use href="#i-stato"/></svg></span><span>Stato<small>Pannello, casa, meteo e treni</small></span></button>
  <button type="button" data-p="controlli"><span class="ic"><svg class="wic" width="21" height="21" aria-hidden="true"><use href="#i-controlli"/></svg></span><span>Controlli<small>Accensione, luminosità, testo rapido</small></span></button>
  <button type="button" data-p="auto"><span class="ic"><svg class="wic" width="21" height="21" aria-hidden="true"><use href="#i-auto"/></svg></span><span>Automazioni<small>Timer, fasce treni e schermate</small></span></button>
  <button type="button" data-p="rete"><span class="ic"><svg class="wic" width="21" height="21" aria-hidden="true"><use href="#i-wifi"/></svg></span><span>Rete<small>Wi-Fi e dispositivi Bluetooth</small></span></button>
  <button type="button" data-p="sistema"><span class="ic"><svg class="wic" width="21" height="21" aria-hidden="true"><use href="#i-sistema"/></svg></span><span>Sistema<small>Aggiornamento e diagnostica</small></span></button>
 </nav>
 <div class="drawerFoot"><div class="modStatus"><b>Modulo</b>
 <div class="msRow"><span>Pannello</span><span class="ok" id="msPanel">…</span></div>
 <div class="msRow"><span><svg class="wic" width="14" height="14" aria-hidden="true"><use href="#i-wifi"/></svg> Wi-Fi</span><span id="msWifi">…</span></div>
 <div class="msRow"><span>Indirizzo</span><span id="msIp">…</span></div>
 <div class="msRow"><span>Casa</span><span id="msHome">…</span></div>
 <div class="msRow"><span>Firmware</span><span id="fwVer3">0.2.2</span></div>
 <div class="msRow"><span>Prossimo cambio</span><span id="msNext">…</span></div>
 </div></div>
</aside>

<div class="layout">
<main>

<!-- STATO -->
<section class="page on" id="p-stato">
 <h2>Stato</h2><p class="hint">Tutto a colpo d'occhio. Aggiornato <span id="age">ora</span>.</p>
 <div class="led" id="ledPreview"><div class="ledInner"><div class="t1" id="led1">ROGOREDO B1</div><div class="t2" id="led2">07:45 OK</div>
 </div><div class="cap" id="ledCap">Rotazione attiva</div></div>
 <div class="grid">
  <div class="card"><div class="k">Casa · Govee</div><div class="big" id="homeTemp">…</div><div class="small" id="homeDet">In attesa del termometro</div></div>
  <div class="card"><div class="k">Meteo Vigevano</div><div class="big" id="wxTemp">…</div><div class="small" id="wxDet">In attesa meteo</div></div>
  <div class="card"><div class="k">Pannello</div><div class="big" style="font-size:22px;padding-top:6px" id="panelState">…</div><div class="small" id="panelDet">…</div></div>
 </div>
 <div class="card" style="margin-top:12px"><div class="k">Prossimi treni da Vigevano</div><div id="trainList"><div class="train"><span>In attesa dati treni…</span></div></div></div>
 <p class="err" id="statusError" style="display:none"></p>
</section>

<!-- CONTROLLI -->
<section class="page" id="p-controlli">
 <h2>Controlli</h2><p class="hint">Comandi immediati. Il timer riprende alla prossima fascia programmata.</p>
 <div class="cols"><div class="card">
  <div class="line"><div><div class="lab">Pannello</div><div class="des" id="powerDes">Acceso · fascia 05:00–07:30</div></div>
   <label class="switch"><input type="checkbox" id="power" checked><i></i></label></div>
  <div class="line"><div><div class="lab">Pausa rotazione</div><div class="des">Ferma la schermata corrente</div></div>
   <label class="switch"><input type="checkbox" id="pause"><i></i></label></div>
  <div class="line"><div><div class="lab">Orientamento pannello</div><div class="des" id="orientDes">Normale · presa USB a sinistra</div></div>
   <button type="button" class="btn" id="rot180Btn" aria-pressed="false">Ruota pannello 180°</button></div>
  <div class="des orientHelp">Se giri il pannello per spostare la presa USB.</div>
  <div class="briWrap" style="padding-top:12px"><label class="f">Luminosità · <span id="briVal">84%</span></label>
   <input type="range" id="bri" min="5" max="100" value="84"></div>
 </div>
 <div class="card quickCard"><label class="f">Testo rapido sul pannello</label>
  <input type="text" id="quick" maxlength="40" placeholder="Esempio: Buon compleanno">
  <div class="row" style="margin-top:12px"><button class="btn" id="sendQuick">Mostra sul pannello</button>
  <button class="btn2" id="resume">Riprendi rotazione</button></div>
 </div></div>
</section>

<!-- AUTOMAZIONI -->
<section class="page" id="p-auto">
 <h2>Automazioni</h2><p class="hint">Tocca una regola per aprirla. Le modifiche si salvano con il pulsante che compare in basso.</p>
 <div class="seg" id="autoSeg">
  <button class="on" data-t="timer">Timer pannello</button>
  <button data-t="treni">Treni</button>
  <button data-t="schermate">Schermate</button>
 </div>
 <div id="tab-timer"><div class="card" style="margin-bottom:12px"><div class="line" style="border:0;padding:0"><div><div class="lab">Temporizzatore pannello</div><div class="des" id="timerDes">Dentro le fasce acceso, fuori spento</div></div><label class="switch"><input type="checkbox" id="panelTimerEnabled"><i></i></label></div></div><div id="timerRules"></div></div>
 <div id="tab-treni" style="display:none"><div id="trainRules"></div><p class="hint">Fuori da queste fasce i treni non compaiono in rotazione, ma restano visibili nello Stato. Monitoraggio in pausa 00:00–05:00 salvo fascia programmata.</p></div>
 <div id="tab-schermate" style="display:none"><div class="card" id="screens"></div>
  <p class="hint">La batteria del termometro compare solo sotto il 10%, sempre.</p></div>
</section>

<!-- RETE -->
<section class="page" id="p-rete">
 <h2>Rete e Bluetooth</h2><p class="hint">Connessioni del modulo.</p>
 <div class="seg" id="reteSeg"><button class="on" data-t="wifi"><svg class="wic" width="16" height="16" aria-hidden="true"><use href="#i-wifi"/></svg> Wi-Fi</button><button data-t="bt">Bluetooth</button></div>
 <div id="tab-wifi">
  <div class="card"><div class="k">Rete attuale</div><div id="wifiCurrent"></div><div id="savedList"></div></div>
  <div class="card"><div class="row" style="align-items:center"><div style="flex:2"><b>Altre reti vicine</b><div class="small" id="scanInfo">Tocca Cerca reti per vedere le reti 2,4 GHz vicine.</div></div>
   <button class="btn2" id="scanBtn">Cerca reti</button></div>
   <div class="list" id="wifiList" style="margin-top:6px"></div>
   <div id="wifiForm" style="display:none;margin-top:12px">
    <label class="f" id="wifiFormLab">Password</label>
    <input type="password" id="wifiPass" placeholder="Password della rete" autocomplete="off"><details style="margin-top:10px"><summary>Rete nascosta</summary><input type="text" id="wifiManual" maxlength="32" placeholder="Nome rete nascosta" style="margin-top:8px"></details>
    <div class="row" style="margin-top:12px"><button class="btn" id="wifiJoin">Collega e salva</button>
    <button class="btn2" id="wifiCancel">Annulla</button></div>
    <p class="small">Il modulo si riavvia e prova la nuova rete. Se non riesce, torna da solo a quella attuale.</p>
   </div>
  </div>
 </div>
 <div id="tab-bt" style="display:none">
  <div class="card"><b>Dispositivi Bluetooth vicini</b>
   <div class="small" style="margin:4px 0 6px" id="btSummary">Pannello e Govee in cima, altri raggruppati.</div>
   <div class="list" id="btMain"></div><div class="list" id="btList" style="display:none"></div>
  </div>
 </div>
</section>

<!-- SISTEMA -->
<section class="page" id="p-sistema">
 <h2>Sistema</h2><p class="hint">Aggiornamento firmware e diagnostica.</p>
 <div class="seg" id="sisSeg"><button class="on" data-t="ota">Aggiornamento</button><button data-t="app">Web app</button><button data-t="tec">Tecnico</button><button data-t="sic">Sicurezza</button></div>
 <div id="tab-ota">
  <div class="card" id="otaStart">
   <div class="line"><div><div class="lab">Firmware attuale</div><div class="des">Versione <span id="fwVer2">0.2.2</span> · tutto funzionante</div></div><span class="pill">ok</span></div>
   <label class="f" style="margin-top:14px">File di aggiornamento (.bin)</label>
   <input type="file" id="otaFile" accept=".bin,application/octet-stream" style="padding:12px">
   <button class="btn" id="otaGo" style="width:100%;margin-top:14px">Carica e installa</button>
   <p class="small" style="margin:10px 0 0">Non spegnere il modulo durante l'aggiornamento. Impostazioni e reti Wi-Fi restano.</p>
  </div>
  <div class="card" id="otaRun" style="display:none">
   <div class="k" id="otaPhaseLab" style="text-align:center">Caricamento file sul modulo</div>
   <div class="pct" id="otaPct">0%</div>
   <div class="bar"><i id="otaBar"></i></div>
   <div class="small" id="otaDetail" style="text-align:center">0,0 MB di 2,2 MB</div>
   <div id="otaCountWrap" style="display:none">
     <div class="count" id="otaCount">15</div>
     <p class="small" style="text-align:center;margin:0">secondi al ritorno della pagina.<br>Il modulo si sta riavviando, il pannello resta fermo qualche secondo: è normale.</p>
   </div>
   <div style="margin-top:14px">
    <div class="phase" id="ph1"><span class="n">1</span>Caricamento file</div>
    <div class="phase" id="ph2"><span class="n">2</span>Installazione e verifica</div>
    <div class="phase" id="ph3"><span class="n">3</span>Riavvio del modulo</div>
    <div class="phase" id="ph4"><span class="n">4</span>Ritorno alla pagina</div>
   </div>
  </div>
  <div class="card" id="otaDone" style="display:none;text-align:center">
   <div style="font-size:44px;color:var(--ok)">✓</div>
   <b style="font-size:19px">Aggiornamento completato</b>
   <p class="small"><span id="otaDoneText">Modulo tornato online.</span></p>
   <button class="btn" id="otaHome" style="width:100%">Torna allo Stato</button>
  </div>
 </div>
 <div id="tab-app" style="display:none">
  <div class="card" style="text-align:center">
   <div class="logo" role="img" aria-label="Icona Pannello LED" style="width:84px;height:84px;margin:4px auto 12px;border-radius:20px"></div>
   <b style="font-size:20px">Installa la web app</b>
   <p class="small" style="margin:8px 0 14px">Un'icona sul telefono o sul PC per aprire Pannello LED senza digitare l'indirizzo ogni volta.</p>
   <button class="btn" id="installBtn" style="width:100%;min-height:56px;font-size:17px">Installa web app</button>
   <p class="small" id="installState" style="margin:10px 0 0">Se il browser lo consente, qui compare la richiesta di installazione.</p>
   <div id="installHelp" style="display:none;text-align:left;margin-top:14px">
    <div class="line"><div><div class="lab">Telefono Android, Chrome</div><div class="des">Menu ⋮ in alto a destra, poi “Aggiungi a schermata Home” o “Installa app”, conferma con Aggiungi.</div></div></div>
    <div class="line"><div><div class="lab">PC, Chrome o Edge</div><div class="des">Icona di installazione nella barra dell'indirizzo, oppure menu ⋮, poi “Installa Pannello LED”.</div></div></div>
    <div class="line"><div><div class="lab">iPhone e iPad, Safari</div><div class="des">Pulsante Condividi, poi “Aggiungi alla schermata Home”.</div></div></div>
   </div>
   <p class="small" style="margin:14px 0 0">Nota onesta: l'installazione completa come app richiede HTTPS. Su http://pannelloled.local Chrome può consentire solo una scorciatoia sulla schermata Home, che resta comunque comoda e apre subito la pagina.</p>
  </div>
 </div>
 <div id="tab-tec" style="display:none">
  <div class="card"><b>Diagnostica</b>
   <div class="diag" id="diag" style="margin-top:10px">Caricamento…</div>
   <div class="row" style="margin-top:14px"><button class="btn2" id="copyDiag">Copia diagnostica</button>
   <button class="btnDanger" id="reboot">Riavvia modulo</button></div><div id="matterBox" style="margin-top:14px"></div><div class="row" style="margin-top:12px"><button class="btn2" id="resetWifi">Reset Wi-Fi salvate</button><a class="btn2" href="/update" style="display:grid;place-items:center;text-decoration:none;color:var(--ink);border-radius:12px;font-weight:700">Pagina OTA classica</a></div>
  </div>
 </div>

 <div id="tab-sic" style="display:none">
  <div class="card"><b>Password di accesso</b>
   <p class="small">Protegge pagina, comandi, automazioni, rete, aggiornamento firmware e codice Google Home. La sessione dura 7 giorni su ogni dispositivo.</p>
   <label class="f">Password attuale</label><input id="pwCurrent" type="password" autocomplete="current-password" maxlength="128">
   <label class="f" style="margin-top:12px">Nuova password, almeno 8 caratteri</label><input id="pwNext" type="password" autocomplete="new-password" minlength="8" maxlength="128">
   <label class="f" style="margin-top:12px">Ripeti nuova password</label><input id="pwConfirm" type="password" autocomplete="new-password" minlength="8" maxlength="128">
   <button class="btn" id="changePassword" style="width:100%;margin-top:16px">Cambia password</button>
   <p class="small">Cambiandola, gli altri dispositivi vengono disconnessi. Questo resta collegato.</p>
  </div>
  <div class="card"><b>Sessioni</b>
   <div class="row" style="margin-top:12px"><button class="btn2" id="logout">Esci da questo dispositivo</button><button class="btnDanger" id="logoutAll">Esci da tutti i dispositivi</button></div>
  </div>
  <div class="card"><b>Password dimenticata</b>
   <p class="small">Recupero fisico: spegni il modulo. Accendilo, conta circa 5 secondi e spegnilo. Ripeti per la seconda accensione. Alla terza accensione lascialo acceso: la password e le sessioni vengono cancellate, mentre Wi-Fi, automazioni e Google Home restano. Poi apri la pagina e imposta una nuova password. Se lo lasci acceso più di 20 secondi, il conteggio si azzera.</p>
  </div>
 </div>
</section>

</main></div>

<div class="savebar" id="savebar"><span>Modifiche non salvate</span>
 <button class="btn2" id="discardBtn" style="min-height:48px">Annulla</button>
 <button class="btn" id="saveBtn">Salva</button></div>
<div class="toast" id="toast"></div>

<script>
const $=s=>document.querySelector(s),$$=s=>[...document.querySelectorAll(s)];
const esc=v=>{let d=document.createElement('div');d.textContent=v==null?'':v;return d.innerHTML};
const fmt=(v,d=1)=>v==null||isNaN(v)?'—':Number(v).toFixed(d).replace('.',',');
let S=null,dirty=false,autoRendered=false,scanActive=false,selectedSsid='',selectedSecure=true,deferredInstall=null,lastOk=0;
function toast(m){const t=$('#toast');t.textContent=m;t.classList.add('on');clearTimeout(t._h);t._h=setTimeout(()=>t.classList.remove('on'),2800)}
function openDrawer(o){if(innerWidth>=1024)o=false;$('#drawer').classList.toggle('on',o);$('#overlay').classList.toggle('on',o);$('#burgerBtn').setAttribute('aria-expanded',o);document.body.classList.toggle('lock',o)}
$('#burgerBtn').onclick=()=>openDrawer(true);$('#closeBtn').onclick=()=>openDrawer(false);$('#overlay').onclick=()=>openDrawer(false);
addEventListener('keydown',e=>{if(e.key==='Escape')openDrawer(false)});addEventListener('resize',()=>{if(innerWidth>=1024)openDrawer(false)});
function go(p){$$('.page').forEach(s=>s.classList.toggle('on',s.id==='p-'+p));$$('#drawerNav button').forEach(b=>b.classList.toggle('on',b.dataset.p===p));openDrawer(false)}
$$('#drawerNav button').forEach(b=>b.onclick=()=>go(b.dataset.p));
function seg(id){const el=$(id);el.querySelectorAll('button').forEach(b=>b.onclick=()=>{el.querySelectorAll('button').forEach(x=>x.classList.toggle('on',x===b));['timer','treni','schermate','wifi','bt','ota','app','tec','sic'].forEach(t=>{const n=$('#tab-'+t);if(n&&n.parentElement.contains(el))n.style.display=t===b.dataset.t?'':'none'})})}
seg('#autoSeg');seg('#reteSeg');seg('#sisSeg');
if(window.visualViewport){const kb=()=>{const v=visualViewport;document.documentElement.style.setProperty('--kb',Math.max(0,innerHeight-v.height-v.offsetTop)+'px')};visualViewport.addEventListener('resize',kb);visualViewport.addEventListener('scroll',kb);kb()}
async function post(u,body){let r=await fetch(u,{method:'POST',headers:body?{'Content-Type':'application/x-www-form-urlencoded'}:{},body:body||''});if(r.status===401){location.replace('/login');throw new Error('Accesso richiesto')}if(!r.ok){let j={};try{j=await r.clone().json()}catch(e){}throw new Error(j.error||('HTTP '+r.status))}return r}
function markDirty(){dirty=true;$('#savebar').classList.add('on');document.body.classList.add('dirty')}
function clearDirty(){dirty=false;$('#savebar').classList.remove('on');document.body.classList.remove('dirty')}
/* automazioni */
const DAYS=['Lun','Mar','Mer','Gio','Ven','Sab','Dom'],FEST=['Includi sempre','Escludi festivi (feriali)','Solo festivi'];
function dayLabel(mask){if(mask===127)return'Tutti i giorni';if(mask===31)return'Lun–Ven';if(mask===96)return'Sab–Dom';return DAYS.filter((d,i)=>mask>>i&1).join(' ')||'Nessun giorno'}
function ruleHTML(kind,i,r){const sum=r.enabled?dayLabel(r.days)+' · '+r.start+'–'+r.end:'Disattivata';
return `<div class="rule" data-kind="${kind}" data-i="${i}"><div class="ruleHead"><label class="switch" onclick="event.stopPropagation()"><input type="checkbox" class="rOn" ${r.enabled?'checked':''}><i></i></label><div class="sum"><b>Regola ${i+1}</b><span class="rSum">${esc(sum)}</span></div><span class="chev">›</span></div><div class="ruleBody"><div class="days">${DAYS.map((d,j)=>`<button type="button" class="${r.days>>j&1?'on':''}">${d}</button>`).join('')}</div><div class="times"><div><label class="f">Dalle</label><input type="time" class="rFrom" value="${r.start}"></div><div><label class="f">Alle</label><input type="time" class="rTo" value="${r.end}"></div></div><label class="f">Festivi italiani</label><select class="rFest">${FEST.map((f,j)=>`<option value="${j}" ${j==r.holidayMode?'selected':''}>${f}</option>`).join('')}</select></div></div>`}
function bindRules(){$$('.rule').forEach(rule=>{const upd=()=>{let mask=0;rule.querySelectorAll('.days button').forEach((b,j)=>{if(b.classList.contains('on'))mask|=1<<j});rule.querySelector('.rSum').textContent=rule.querySelector('.rOn').checked?dayLabel(mask)+' · '+rule.querySelector('.rFrom').value+'–'+rule.querySelector('.rTo').value:'Disattivata';markDirty()};
rule.querySelector('.ruleHead').onclick=()=>rule.classList.toggle('open');
rule.querySelectorAll('.days button').forEach(b=>b.onclick=()=>{b.classList.toggle('on');upd()});
rule.querySelectorAll('input,select').forEach(x=>x.onchange=upd)})}
const SCREENS=[['scrDateTime','dateTime','Data e ora','Sempre in rotazione'],['scrWeather','weather','Meteo Vigevano','Temperatura, pioggia, min e max'],['scrHomeTemp','homeTemp','Temperatura casa','Dal termometro Govee'],['scrHomeHumidity','homeHumidity','Umidità casa','Dal termometro Govee'],['scrTrains','trains','Treni','Solo nelle fasce programmate']];
function renderAutomations(s){if(autoRendered&&dirty)return;let a=s.automations||{};
$('#panelTimerEnabled').checked=!!a.panelTimerEnabled;
$('#timerRules').innerHTML=(a.panelRules||[]).map((r,i)=>ruleHTML('p',i,r)).join('');
$('#trainRules').innerHTML=(a.trainRules||[]).map((r,i)=>ruleHTML('t',i,r)).join('');
let scr=a.screens||{};$('#screens').innerHTML=SCREENS.map(x=>`<div class="line"><div><div class="lab">${x[2]}</div><div class="des">${x[3]}</div></div><label class="switch"><input type="checkbox" id="${x[0]}" ${scr[x[1]]!==false?'checked':''}><i></i></label></div>`).join('');
SCREENS.forEach(x=>$('#'+x[0]).onchange=markDirty);bindRules();autoRendered=true;clearDirty()}
$('#panelTimerEnabled').onchange=markDirty;
function collect(kind,body){$$('.rule[data-kind="'+kind+'"]').forEach(rule=>{let i=rule.dataset.i,mask=0;rule.querySelectorAll('.days button').forEach((b,j)=>{if(b.classList.contains('on'))mask|=1<<j});
body.append(kind+i+'enabled',rule.querySelector('.rOn').checked?'1':'0');body.append(kind+i+'days',mask);body.append(kind+i+'start',rule.querySelector('.rFrom').value);body.append(kind+i+'end',rule.querySelector('.rTo').value);body.append(kind+i+'hol',rule.querySelector('.rFest').value)})}
$('#saveBtn').onclick=async()=>{let body=new URLSearchParams();body.append('panelTimerEnabled',$('#panelTimerEnabled').checked?'1':'0');SCREENS.forEach(x=>body.append(x[0],$('#'+x[0]).checked?'1':'0'));collect('p',body);collect('t',body);
try{let r=await fetch('/automations',{method:'POST',headers:{'Content-Type':'application/x-www-form-urlencoded'},body});let j={};try{j=await r.json()}catch(e){}
if(!r.ok)throw new Error(j.error||('HTTP '+r.status));clearDirty();autoRendered=false;toast('✓ Salvato sul modulo');load()}catch(e){toast('Non salvato: '+e.message)}};
$('#discardBtn').onclick=()=>{clearDirty();autoRendered=false;if(S)renderAutomations(S);toast('Modifiche annullate')};
/* controlli */
$('#power').onchange=async e=>{try{await post('/power?on='+(e.target.checked?'1':'0'));toast(e.target.checked?'Pannello acceso':'Pannello spento');setTimeout(load,400)}catch(x){toast('Comando non riuscito')}};
$('#pause').onchange=async e=>{try{await post(e.target.checked?'/pause':'/resume');toast(e.target.checked?'Rotazione in pausa':'Rotazione ripresa')}catch(x){toast('Comando non riuscito')}};
let panelRotated=false;
$('#rot180Btn').onclick=async()=>{let next=!panelRotated;try{await post('/orientation?degrees='+(next?'180':'0'));applyOrientation(next);toast(next?'Pannello ruotato 180°':'Orientamento normale')}catch(x){toast('Orientamento non salvato')}};
function applyOrientation(r){panelRotated=!!r;let b=$('#rot180Btn');b.setAttribute('aria-pressed',r?'true':'false');b.textContent=r?'Ruota 180° · attivo':'Ruota pannello 180°';$('#ledPreview').classList.toggle('rot180',!!r);$('#orientDes').textContent=r?'Ruotato 180° · presa USB a destra':'Normale · presa USB a sinistra'}
$('#bri').oninput=e=>$('#briVal').textContent=e.target.value+'%';
$('#bri').onchange=async e=>{try{await post('/brightness?value='+e.target.value);toast('Luminosità '+e.target.value+'%')}catch(x){toast('Luminosità non impostata')}};
$('#sendQuick').onclick=async()=>{let v=$('#quick').value.trim();if(!v)return toast('Scrivi prima un testo');
try{await post('/text','text='+encodeURIComponent(v));$('#led1').textContent=v.toUpperCase().slice(0,18);$('#led2').textContent='';toast('Testo mostrato sul pannello')}catch(x){toast('Invio non riuscito')}};
$('#resume').onclick=async()=>{try{await post('/resume');$('#pause').checked=false;toast('Rotazione ripresa');setTimeout(load,400)}catch(x){toast('Comando non riuscito')}};
/* stato */
function trainRow(t){let st=t.cancelled?'<span class="badge late">soppresso</span>':t.delay>0?`<span class="badge late">+${t.delay} min</span>`:'<span class="badge">in orario</span>';
return `<div class="train"><span><b>${esc(t.time)}</b> · ${esc(t.destination)} · binario ${esc(t.platform||'—')}</span>${st}</div>`}
function render(s){S=s;let au=s.automations||{},h=s.home||{},w=s.weather||{},tr=s.trains||{},p=s.panel||{};
['fwVer','fwVer2','fwVer3'].forEach(id=>{let e=document.getElementById(id);if(e)e.textContent=s.version||'—'});
$('#chipPanel').textContent='● Pannello '+(s.panelConnected?'collegato':'non collegato');
$('#chipWifi').textContent='Wi-Fi '+(s.wifi?(s.ssid||'collegato'):'non collegato');
$('#msPanel').textContent=s.panelConnected?'● collegato':'○ non collegato';$('#msPanel').className=s.panelConnected?'ok':'';
$('#msWifi').textContent=s.wifi?(s.ssid||'collegato'):'—';$('#msIp').textContent=s.ip||'—';
$('#msHome').textContent=h.valid?fmt(h.temp)+'C° · '+fmt(h.humidity)+'%':'non sentito';
$('#msNext').textContent=au.panelTimerEnabled?((au.panelNextOn?'acceso ':'spento ')+(au.panelNextTransition||'')):'manuale';
$('#homeTemp').textContent=h.valid?fmt(h.temp)+'C°':'—';
$('#homeDet').textContent=h.valid?`Umidità ${fmt(h.humidity)}% · batteria ${h.battery}% · ${h.age}`:'Termometro non sentito di recente';
$('#wxTemp').textContent=w.valid?fmt(w.temp)+'C°':'—';
$('#wxDet').textContent=w.valid?`${w.condition} · min ${fmt(w.min)} · max ${fmt(w.max)} · pioggia ${w.precip}%`:'Meteo non disponibile'+(w.error?' · '+w.error:'');
$('#panelState').innerHTML='<span class="dot" style="background:'+(s.panelOn?'#12b76a':'#98a2b3')+'"></span>'+(s.panelOn?'Acceso':'Spento');
$('#panelDet').innerHTML=`Luminosità ${s.brightness}% · segnale ${s.panelLastSeenRssi||'—'} dBm<br>`+(au.panelTimerEnabled?`Prossimo cambio: ${esc(au.panelNextTransition)} ${au.panelNextOn?'acceso':'spento'}`:'Controllo manuale')+(s.panelConnected?'':'<br><span style="color:var(--red)">Bluetooth non collegato'+(s.panelError?' · '+esc(s.panelError):'')+'</span>');
let list=(tr.list||[]).slice(0,6);
$('#trainList').innerHTML=list.length?list.map(trainRow).join(''):'<div class="train"><span>Nessun treno disponibile'+(tr.error?' · '+esc(tr.error):'')+'</span></div>';
if(s.quickText){$('#led1').textContent=s.quickText.toUpperCase().slice(0,18);$('#led2').textContent=''}
else if(list.length){let t=list[0];$('#led1').textContent=(t.destination.toUpperCase().replace('MILANO ','')+' B'+(t.platform||'')).slice(0,18);$('#led2').textContent=t.time+' '+(t.cancelled?'SOPPR':t.delay>0?'+'+t.delay+'MIN':'OK')}
else{$('#led1').textContent=(s.time||'PANNELLO LED').slice(11,16)||'PANNELLO LED';$('#led2').textContent=''}
$('#ledCap').textContent=(s.paused?'Rotazione in pausa':'Rotazione attiva')+(tr.window?' · treni in fascia':' · treni fuori fascia')+(s.time?' · '+s.time:'');
applyOrientation(!!s.panelRotated180||s.orientation===180);$('#power').checked=!!s.panelOn;$('#pause').checked=!!s.paused&&!s.quickText;
$('#powerDes').textContent=(s.panelOn?'Acceso':'Spento')+(au.panelOverride?' · override manuale':au.panelTimerEnabled?' · temporizzatore':' · manuale');
if(document.activeElement!==$('#bri')){$('#bri').value=s.brightness;$('#briVal').textContent=s.brightness+'%'}
renderAutomations(s);renderWifiCurrent(s);renderBle(s);renderDiag(s);
if(s.setup&&!render._setup){render._setup=true;go('rete');scanWifi(true)}
}
function renderWifiCurrent(s){let cur=s.wifi?`<div class="line"><div><div class="lab">${esc(s.ssid)}</div><div class="des">${esc(s.ip)} · segnale ${s.rssi} dBm</div></div><span class="pill">collegata</span></div>`:'<div class="line"><div><div class="lab">Nessuna rete collegata</div><div class="des">Configurazione tramite PannelloLED-Setup</div></div><span class="pill grey">setup</span></div>';
$('#wifiCurrent').innerHTML=cur;
$('#savedList').innerHTML=(s.savedNetworks||[]).filter(n=>n!==s.ssid).map(n=>{let i=s.savedNetworks.indexOf(n);return `<div class="line"><div><div class="lab">${esc(n)}</div><div class="des">Rete salvata, usata se la principale manca</div></div><button class="btn2" style="min-height:44px" onclick="deleteSaved(${i},'${esc(n).replace(/'/g,"\\'")}')">Elimina</button></div>`}).join('')}
window.deleteSaved=async(i,n)=>{if(!confirm('Eliminare la rete salvata '+n+'?'))return;try{await post('/wifi-delete','index='+i);toast('Rete eliminata');setTimeout(load,500)}catch(e){toast('Eliminazione non riuscita')}};
function renderBle(s){let b=s.ble||{},list=b.devices||[];let main=list.filter(d=>d.type==='panel'||d.type==='govee'),other=list.filter(d=>d.type!=='panel'&&d.type!=='govee');
$('#btSummary').textContent=`Scan ${b.scanning?'attivo':'non attivo'} · ${b.deviceCount||0} dispositivi visti negli ultimi 2 minuti. Pannello e Govee in cima, altri raggruppati.`;
let row=d=>`<div class="item"><span class="pill ${d.type==='other'?'grey':''}">${d.type==='panel'?'Pannello':d.type==='govee'?'Govee':'Altro'}</span><div class="grow"><b>${esc(d.name||'Senza nome')}</b><span class="small">visto ${d.ageSec} s fa · …${esc(d.addressSuffix||'')}</span></div><span class="sig">${d.rssi} dBm</span></div>`;
$('#btMain').innerHTML=(main.map(row).join('')||'<div class="item"><div class="grow"><b>Nessun pannello o Govee visto</b><span class="small">Controlla alimentazione e distanza</span></div></div>')+
(other.length?`<div class="item"><span class="pill grey">Altri</span><div class="grow"><b>${other.length} dispositivi</b><span class="small">Telefoni, TV e altro, ignorati</span></div><button class="btn2" style="min-height:44px" id="btMore">${$('#btList').style.display==='none'?'Mostra':'Nascondi'}</button></div>`:'');
$('#btList').innerHTML=other.map(row).join('');
let more=$('#btMore');if(more)more.onclick=()=>{let open=$('#btList').style.display!=='none';$('#btList').style.display=open?'none':'';more.textContent=open?'Mostra':'Nascondi'}}
function renderDiag(s){let p=s.panel||{},f=p.frame||{},b=s.ble||{},m=s.matter;
$('#diag').textContent=`Firmware: ${s.version} · ${s.ip} · ${s.time||'ora non sincronizzata'}
Pannello: ${s.panelConnected?'collegato da '+Math.floor((p.connectedForMs||0)/1000)+' s':'non collegato'} · connessioni ${p.connectCount} · disconnessioni ${p.disconnectCount}
Bluetooth: servizi ${p.serviceUuids||'—'} · ${p.characteristicUuids||'—'}
Ultima schermata: ${f.lastAge||'—'} · ACK ${f.lastAck?'sì':'no'} · inviati ${f.okCount} · falliti ${f.failCount}
Govee: ${s.home.valid?fmt(s.home.temp)+'C° · '+fmt(s.home.humidity)+'% · batteria '+s.home.battery+'%':'non sentito'} · ${s.home.age||''}
Meteo: ${s.weather.age||'—'} · Treni: ${s.trains.age||'—'}${m?'\nMatter: '+(m.commissioned?'abbinato':m.commissioningBoot?'in attesa abbinamento Google Home':'non abbinato')+' · heap libero '+Math.round((m.freeHeap||0)/1024)+' KB':''}`;
let box=$('#matterBox');if(!m){box.innerHTML='';return}
box.innerHTML=`<div class="line"><div><div class="lab">Google Home · Matter</div><div class="des">${m.commissioned?'Abbinato'+(m.online?' e online':''):'In attesa di abbinamento dal Nest Hub'}${!m.commissioned&&m.pairingCode?'<br>Codice abbinamento: <b style="font-size:18px">'+esc(m.pairingCode)+'</b>':''}</div></div>${!m.commissioned&&m.qrUrl?`<a class="btn2" style="display:grid;place-items:center;text-decoration:none;color:var(--ink);border-radius:12px;font-weight:700;padding:0 14px;min-height:48px" target="_blank" rel="noopener" href="${esc(m.qrUrl)}">QR</a>`:''}</div><button class="btn2" id="matterReset" style="margin-top:10px">Riavvia abbinamento Matter</button>`;
$('#matterReset').onclick=async()=>{if(!confirm('Riavviare abbinamento Matter? Il modulo si riavvia in fase di pairing e il pannello resta fermo finché non completi Google Home o ricarichi il firmware.'))return;try{await post('/matter-reset');toast('Riavvio in fase abbinamento')}catch(e){toast('Comando non riuscito')}}}
async function load(){if(scanActive)return;let ctl=new AbortController(),timer=setTimeout(()=>ctl.abort(),4500);
try{let r=await fetch('/api/status?ts='+Date.now(),{cache:'no-store',signal:ctl.signal});if(r.status===401){location.replace('/login');return}if(!r.ok)throw new Error('HTTP '+r.status);let s=await r.json();lastOk=Date.now();$('#age').textContent='ora';$('#statusError').style.display='none';
try{render(s)}catch(e){$('#statusError').style.display='';$('#statusError').textContent='Dati ricevuti dal modulo, ma una sezione non si è aggiornata: '+e.message+'. Gli altri dati restano validi.'}
}catch(e){let sec=lastOk?Math.round((Date.now()-lastOk)/1000):null;$('#age').textContent=sec==null?'mai':'da '+sec+' s';
$('#statusError').style.display='';$('#statusError').textContent='Modulo non raggiungibile in questo momento'+(sec!=null?', mostro gli ultimi dati di '+sec+' s fa':'')+'. Controlla Wi-Fi e alimentazione, riprovo da solo ogni 5 secondi.'}
finally{clearTimeout(timer)}}
/* wifi scan: URL corretto con ? sempre */
function renderNetworks(networks){let box=$('#wifiList');
box.innerHTML=networks.length?networks.map(n=>`<div class="item"><svg class="wic" width="20" height="20" aria-hidden="true"><use href="#i-wifi"/></svg><div class="grow"><b>${esc(n.ssid)}</b><span class="small">${n.rssi} dBm · canale ${n.channel}${n.secure?' · protetta':' · aperta'}${S&&(S.savedNetworks||[]).includes(n.ssid)?' · salvata':''}</span></div><button class="btn2" style="min-height:46px" data-ssid="${esc(n.ssid)}" data-secure="${n.secure?1:0}">Collega</button></div>`).join(''):'<div class="item"><div class="grow"><b>Nessuna rete trovata</b><span class="small">Avvicina il modulo al router e riprova</span></div></div>';
box.querySelectorAll('button[data-ssid]').forEach(b=>b.onclick=()=>{selectedSsid=b.dataset.ssid;selectedSecure=b.dataset.secure==='1';$('#wifiForm').style.display='';$('#wifiFormLab').textContent='Password di '+selectedSsid;$('#wifiPass').disabled=!selectedSecure;$('#wifiPass').placeholder=selectedSecure?'Password della rete':'Rete aperta, nessuna password';if(selectedSecure)$('#wifiPass').focus()})}
async function scanWifi(force){if(scanActive)return;scanActive=true;let btn=$('#scanBtn');btn.disabled=true;btn.textContent='Ricerca…';let started=Date.now(),retries=0,nextForce=!!force;
try{while(Date.now()-started<50000){let r;try{let ctl=new AbortController(),timer=setTimeout(()=>ctl.abort(),5000);
try{let resp=await fetch('/api/wifi-scan?ts='+Date.now()+(nextForce?'&refresh=1':''),{cache:'no-store',signal:ctl.signal});if(!resp.ok)throw new Error('HTTP '+resp.status);r=await resp.json()}finally{clearTimeout(timer)}nextForce=false}
catch(e){if(retries<2){retries++;nextForce=true;$('#scanInfo').textContent='Modulo occupato durante la ricerca, riprovo automaticamente '+retries+'/2…';await new Promise(x=>setTimeout(x,1200));continue}
$('#scanInfo').textContent='Ricerca non riuscita: il modulo non ha risposto. La rete attuale resta collegata; tocca Cerca reti per riprovare.';return}
let nets=r.networks||[];if(nets.length)renderNetworks(nets);let el=Math.floor((Date.now()-started)/1000);
if(r.scanning){$('#scanInfo').textContent='Ricerca reti in corso… '+el+' s'+(nets.length?' · elenco precedente visibile':'');await new Promise(x=>setTimeout(x,800));continue}
if(r.state==='done'){renderNetworks(nets);$('#scanInfo').textContent=nets.length?nets.length+' reti trovate, dalla più forte alla più debole. Tocca Collega sulla rete scelta.':'Nessuna rete trovata. Avvicina il modulo al router e riprova.';return}
if(retries<2){retries++;nextForce=true;$('#scanInfo').textContent='Ricerca non completata, riprovo automaticamente '+retries+'/2…';await new Promise(x=>setTimeout(x,1200));continue}
$('#scanInfo').textContent='Ricerca non completata'+(r.error?' ('+r.error+')':'')+'. '+(nets.length?'Elenco precedente ancora visibile. ':'')+'Tocca Cerca reti per riprovare.';return}
$('#scanInfo').textContent='Ricerca troppo lunga. Tocca Cerca reti per riprovare.'}
finally{scanActive=false;btn.disabled=false;btn.textContent='Cerca reti';load()}}
$('#scanBtn').onclick=()=>scanWifi(true);
$('#wifiCancel').onclick=()=>{$('#wifiForm').style.display='none'};
$('#wifiJoin').onclick=async()=>{let ssid=$('#wifiManual').value.trim()||selectedSsid;if(!ssid)return toast('Tocca prima una rete dall’elenco');
if(selectedSecure&&!$('#wifiManual').value.trim()&&!$('#wifiPass').value)return toast('Inserisci la password');
if(!confirm('Salvare la rete '+ssid+' e riavviare il modulo?'))return;
try{await post('/wifi','ssid='+encodeURIComponent(ssid)+'&password='+encodeURIComponent($('#wifiPass').value));toast('Rete salvata, modulo in riavvio')}catch(e){toast('Salvataggio non riuscito')}};
/* tecnico */
$('#copyDiag').onclick=async()=>{try{await navigator.clipboard.writeText($('#diag').textContent);toast('Diagnostica copiata')}catch(e){toast('Copia non consentita dal browser')}};

$('#changePassword').onclick=async()=>{let cur=$('#pwCurrent').value,next=$('#pwNext').value;
if(next.length<8)return toast('Nuova password: almeno 8 caratteri');
if(next!==$('#pwConfirm').value)return toast('Le nuove password non coincidono');
try{await post('/change-password','current='+encodeURIComponent(cur)+'&next='+encodeURIComponent(next));
$('#pwCurrent').value=$('#pwNext').value=$('#pwConfirm').value='';toast('Password cambiata, altri dispositivi disconnessi')}catch(e){toast(e.message||'Cambio password non riuscito')}};
$('#logout').onclick=async()=>{try{await post('/logout')}catch(e){}location.replace('/login')};
$('#logoutAll').onclick=async()=>{if(!confirm('Disconnettere tutti i dispositivi?'))return;try{await post('/logout-all')}catch(e){}location.replace('/login')};
$('#reboot').onclick=async()=>{if(!confirm('Riavviare il modulo?'))return;try{await post('/reboot');toast('Modulo in riavvio')}catch(e){toast('Riavvio non riuscito')}};
$('#resetWifi').onclick=async()=>{if(!confirm('Cancellare tutte le reti Wi-Fi salvate e riavviare in configurazione?'))return;try{await post('/reset-wifi');toast('Reset Wi-Fi, modulo in riavvio')}catch(e){toast('Reset non riuscito')}};
/* web app */
addEventListener('beforeinstallprompt',e=>{e.preventDefault();deferredInstall=e;$('#installState').textContent='Pronta: tocca Installa web app.'});
addEventListener('appinstalled',()=>{$('#installState').textContent='Web app installata.';deferredInstall=null});
if(matchMedia('(display-mode: standalone)').matches||navigator.standalone){$('#installBtn').disabled=true;$('#installBtn').textContent='Web app già installata';$('#installState').textContent='Stai già usando Pannello LED come app.'}
$('#installBtn').onclick=async()=>{if(deferredInstall){deferredInstall.prompt();let c=await deferredInstall.userChoice;$('#installState').textContent=c.outcome==='accepted'?'Installazione accettata.':'Installazione annullata, puoi riprovare.';deferredInstall=null}
else{$('#installHelp').style.display='';$('#installState').textContent='Su questa connessione HTTP il browser non offre installazione diretta: usa la scorciatoia in Home qui sotto.'}};
/* OTA reale */
function phase(n){[1,2,3,4].forEach(i=>{let p=$('#ph'+i);p.className='phase'+(i<n?' done':i===n?' act':'');p.querySelector('.n').textContent=i<n?'✓':i})}
function otaSet(pct,label,detail){$('#otaPct').textContent=Math.floor(pct)+'%';$('#otaBar').style.width=pct+'%';$('#otaPhaseLab').textContent=label;$('#otaDetail').textContent=detail}
$('#otaGo').onclick=()=>{let f=$('#otaFile').files[0];if(!f)return toast('Scegli prima il file .bin');
if(!/\.bin$/i.test(f.name))return toast('Il file deve essere .bin');
if(f.size<100000||f.size>3145728)return toast('Dimensione non valida per lo slot OTA, controlla di non aver scelto il factory');
if(!confirm('Installare '+f.name+'? Non spegnere il modulo.'))return;
$('#otaStart').style.display='none';$('#otaDone').style.display='none';$('#otaRun').style.display='';$('#otaCountWrap').style.display='none';$('#otaPct').style.display='';$('#otaBar').parentElement.style.display='';$('#otaDetail').style.display='';phase(1);
let xhr=new XMLHttpRequest(),form=new FormData();form.append('firmware',f,f.name);
xhr.upload.onprogress=e=>{if(e.lengthComputable){let p=e.loaded/e.total*100;otaSet(p,'Caricamento file sul modulo',(e.loaded/1048576).toFixed(1).replace('.',',')+' MB di '+(e.total/1048576).toFixed(1).replace('.',',')+' MB')}};
xhr.onload=()=>{let j={};try{j=JSON.parse(xhr.responseText)}catch(e){}
if(xhr.status>=200&&xhr.status<300&&j.ok!==false){phase(3);otaSet(100,'Installazione verificata','Il modulo si riavvia…');rebootWait()}
else{phase(1);otaSet(100,'Aggiornamento non riuscito',j.error||('Errore '+xhr.status));$('#otaStart').style.display=''}};
xhr.onerror=()=>{if(xhr.upload&&otaPctDone()){phase(3);rebootWait()}else{otaSet(100,'Caricamento interrotto','Controlla Wi-Fi e riprova.');$('#otaStart').style.display=''}};
function otaPctDone(){return $('#otaPct').textContent==='100%'}
function rebootWait(){phase(3);$('#otaPct').style.display='none';$('#otaBar').parentElement.style.display='none';$('#otaDetail').style.display='none';$('#otaCountWrap').style.display='';$('#otaPhaseLab').textContent='Riavvio del modulo';
let s=20;$('#otaCount').textContent=s;let started=Date.now();
let cd=setInterval(async()=>{s=Math.max(0,20-Math.floor((Date.now()-started)/1000));$('#otaCount').textContent=s;
if(Date.now()-started>6000){try{let ctl=new AbortController(),t=setTimeout(()=>ctl.abort(),2000);let r=await fetch('/api/status?ts='+Date.now(),{cache:'no-store',signal:ctl.signal});clearTimeout(t);
if(r.status===401){clearInterval(cd);location.replace('/login');return}if(r.ok){let st=await r.json();clearInterval(cd);phase(4);$('#otaRun').style.display='none';$('#otaDone').style.display='';$('#otaDoneText').textContent='Firmware '+st.version+' attivo · modulo tornato online.';load();return}}catch(e){}}
if(s<=0){clearInterval(cd);$('#otaPhaseLab').textContent='Attesa ritorno online';$('#otaCount').textContent='…';let poll=setInterval(async()=>{try{let r=await fetch('/api/status?ts='+Date.now(),{cache:'no-store'});if(r.status===401){clearInterval(poll);location.replace('/login');return}if(r.ok){clearInterval(poll);phase(4);$('#otaRun').style.display='none';$('#otaDone').style.display='';load()}}catch(e){}},3000)}},1000)}
xhr.open('POST','/update');xhr.send(form)};
$('#otaHome').onclick=()=>go('stato');
load();setInterval(load,5000);

</script></body></html>

)HTML";
static const char MANIFEST_JSON[] PROGMEM = R"JSON({"name":"Pannello LED","short_name":"Pannello LED","start_url":"/","scope":"/","display":"standalone","background_color":"#eef3f7","theme_color":"#eef3f7","icons":[{"src":"/icon.webp","sizes":"192x192","type":"image/webp","purpose":"any"}]})JSON";
static const uint8_t ICON_WEBP[] PROGMEM = {82,73,70,70,60,12,0,0,87,69,66,80,86,80,56,32,48,12,0,0,112,62,0,157,1,42,192,0,192,0,62,97,46,147,70,36,34,161,161,40,84,90,80,128,12,9,102,110,222,188,205,241,228,223,245,255,144,27,97,222,3,242,99,218,126,175,253,67,240,159,246,78,139,146,185,235,191,194,126,114,252,170,249,239,251,29,236,35,244,127,251,127,112,47,211,31,247,223,221,122,204,121,130,253,213,254,193,252,175,221,131,253,207,246,63,236,222,246,189,6,63,159,127,164,235,105,244,23,253,132,245,113,255,167,251,135,240,135,251,65,251,77,236,209,255,209,166,254,245,101,165,253,6,185,38,111,253,182,245,154,234,96,95,78,148,66,106,129,177,56,226,252,202,24,186,107,234,186,123,75,120,9,127,26,116,94,3,121,9,237,217,15,71,96,9,128,241,188,37,202,150,192,140,70,102,168,227,158,187,191,163,109,83,25,114,15,141,51,219,48,239,8,16,133,150,160,190,163,74,1,181,126,22,50,46,57,177,178,147,187,180,137,249,78,173,246,188,78,83,107,159,215,229,63,6,233,51,242,173,157,169,123,44,117,213,79,2,223,39,152,244,166,255,91,220,249,247,32,197,223,26,109,57,129,179,228,203,117,177,62,213,108,88,39,20,125,71,147,54,21,20,179,83,140,138,158,63,171,177,172,182,71,191,141,126,88,56,57,153,28,39,1,9,63,181,17,164,251,123,18,17,137,197,158,189,147,86,32,73,51,236,117,22,127,185,69,79,28,45,227,113,223,77,36,72,24,105,14,166,180,65,54,240,233,210,9,202,110,71,96,32,68,70,232,249,5,165,51,252,57,237,132,165,202,195,80,196,225,204,205,40,108,204,165,21,151,86,67,175,239,104,77,147,93,221,0,73,104,209,58,107,10,87,159,212,209,99,127,74,212,158,5,51,95,67,182,105,162,231,8,81,239,33,162,70,141,182,209,66,146,133,238,8,91,221,75,45,90,5,73,94,238,172,210,71,156,154,133,146,2,240,85,220,235,74,195,178,117,113,76,238,65,190,91,112,223,148,93,201,48,33,60,101,217,10,95,67,91,33,115,61,22,159,158,85,224,222,38,123,86,166,138,191,237,194,193,69,185,26,235,186,125,141,55,62,133,168,197,201,56,222,117,226,33,171,106,51,128,0,254,252,112,17,102,190,228,130,17,28,47,47,130,28,36,111,129,214,106,154,171,74,19,193,209,126,59,160,68,108,30,190,130,125,166,139,233,106,128,88,234,38,65,54,20,50,206,95,92,216,74,191,243,74,20,122,85,110,76,239,5,37,24,92,151,233,5,152,200,151,93,170,208,55,224,230,144,35,122,188,42,213,51,33,25,73,215,159,3,228,173,129,207,255,183,246,54,68,244,179,253,215,209,252,8,84,232,23,166,74,147,65,224,67,27,162,183,120,20,13,250,204,65,189,208,38,193,88,28,150,225,172,179,236,239,99,7,1,161,167,46,153,20,2,57,194,80,239,76,70,193,247,138,34,123,124,70,67,212,169,148,196,86,131,164,4,110,187,4,112,225,188,36,253,80,103,184,214,156,228,140,90,53,254,250,55,126,35,119,84,3,28,92,29,6,15,10,118,55,31,185,165,234,38,77,104,76,67,54,26,162,20,159,168,240,252,202,177,125,163,72,70,134,77,110,232,121,72,174,3,120,242,12,48,149,174,204,6,77,157,50,75,98,184,254,205,249,213,254,242,169,178,254,138,67,245,208,75,231,144,24,230,237,250,131,228,69,109,71,16,218,204,213,83,135,136,237,245,65,122,223,3,140,108,242,240,58,209,7,121,219,44,163,212,188,74,66,58,24,117,68,175,140,223,88,217,160,4,236,152,250,8,254,88,11,117,112,31,51,213,157,199,106,147,243,69,145,142,65,255,217,173,130,193,199,7,60,65,25,165,146,142,173,229,23,49,65,247,159,239,193,249,63,83,236,30,133,152,99,207,93,225,231,81,55,204,26,194,41,85,158,180,51,31,28,236,53,192,67,253,239,55,188,168,232,244,229,19,40,51,242,66,119,3,130,20,45,209,184,165,248,165,32,127,104,35,10,53,243,224,240,254,93,240,180,191,50,165,71,175,98,21,226,191,201,238,171,30,104,151,40,41,179,86,31,176,69,84,242,200,48,197,182,13,254,167,246,169,222,240,77,76,97,137,217,69,102,219,86,114,29,197,230,13,11,104,194,189,40,145,87,198,47,179,31,129,48,8,8,207,192,127,216,106,80,30,141,236,191,32,34,251,87,108,142,142,213,196,166,183,134,59,68,24,33,242,48,233,220,105,32,28,237,183,195,203,19,78,56,82,126,181,228,23,84,210,40,132,209,41,216,207,225,42,2,36,216,6,194,147,148,0,36,255,252,74,65,67,163,210,163,190,65,82,88,75,81,241,113,221,96,47,158,89,173,97,122,200,178,133,24,114,45,28,79,7,78,62,43,135,193,205,166,184,34,129,206,142,142,1,140,181,152,154,181,161,91,1,206,40,89,229,91,43,50,106,47,205,136,130,82,161,71,209,235,33,239,143,157,43,201,86,106,167,134,176,12,13,132,140,46,7,26,31,133,230,205,80,156,137,110,126,239,68,208,207,251,192,168,147,60,22,227,196,97,78,52,49,176,153,49,62,200,91,103,72,200,176,92,247,222,216,218,223,238,82,174,76,247,115,168,192,18,7,38,47,74,5,183,46,63,72,156,123,50,255,142,131,178,157,159,61,78,31,205,27,197,51,117,198,162,174,164,108,92,108,87,204,11,106,222,108,214,8,23,210,89,86,146,3,178,163,79,58,217,61,205,121,217,147,199,17,82,144,160,45,207,182,77,123,83,46,24,118,2,90,140,163,40,99,38,86,144,67,113,29,167,21,111,140,149,43,9,214,73,70,5,187,196,171,14,141,62,248,160,104,193,63,156,103,9,161,66,104,65,47,1,145,226,116,26,101,250,211,111,202,154,8,8,88,150,138,93,146,21,228,52,204,155,203,82,70,106,194,246,12,130,43,229,35,201,149,170,65,214,45,205,251,209,242,78,170,192,118,45,204,69,248,156,187,239,87,14,149,43,114,203,198,17,73,66,213,74,157,62,190,138,72,88,108,88,145,236,227,195,103,113,233,120,183,89,238,91,242,164,128,98,43,75,83,114,8,183,42,210,126,113,53,159,66,77,212,185,134,242,141,95,66,190,139,145,154,114,51,239,12,74,145,158,225,162,231,176,68,98,92,194,144,17,9,32,29,88,24,234,94,104,108,86,46,145,249,221,204,239,14,110,91,13,64,40,228,188,194,90,142,75,106,13,151,191,25,44,213,115,65,159,166,63,62,20,216,110,112,94,207,14,123,130,141,40,17,186,33,138,105,139,9,82,126,79,45,60,57,233,162,179,162,230,220,234,44,62,205,39,110,154,18,28,60,104,156,255,56,175,78,150,192,153,125,132,124,78,109,112,223,99,183,201,97,183,74,223,246,161,6,176,177,221,182,60,111,154,173,184,54,54,244,173,79,6,143,16,215,155,140,9,46,10,221,17,199,42,208,119,85,190,51,119,76,215,6,54,7,37,35,54,48,69,236,230,241,14,108,139,102,108,234,125,241,21,3,50,93,204,214,114,248,163,125,166,146,236,174,188,227,188,191,130,139,177,128,60,82,166,135,231,235,117,67,199,6,188,242,32,217,48,57,183,5,11,127,188,65,66,107,40,135,3,75,187,73,152,60,191,31,167,170,162,121,190,183,22,132,46,204,155,191,40,160,216,218,16,43,83,212,203,110,222,198,90,86,149,104,41,57,130,56,49,141,156,1,42,218,203,113,16,58,239,106,240,24,48,98,143,236,56,54,94,224,221,6,235,9,80,105,199,112,49,48,125,49,71,124,252,106,160,211,154,204,253,151,71,70,206,146,205,51,198,130,129,116,191,64,68,170,178,231,48,103,5,46,22,69,6,95,127,230,178,126,28,164,132,113,205,24,19,139,197,58,186,182,64,191,201,156,26,254,32,250,23,105,254,118,237,55,195,14,102,144,120,136,53,173,14,63,153,123,40,25,15,105,137,212,213,206,172,253,22,213,147,22,38,247,44,158,248,179,4,190,86,200,197,2,206,112,37,108,24,240,216,8,65,249,216,199,153,151,125,239,61,225,12,200,252,101,240,194,8,109,61,1,172,156,48,127,249,189,190,229,226,179,171,210,122,245,71,186,21,182,83,206,212,97,191,161,20,142,92,188,20,4,191,56,118,21,120,49,154,55,208,136,41,212,192,88,246,9,197,102,236,97,247,239,165,151,187,122,47,105,253,165,213,173,27,204,86,71,129,108,167,90,48,174,206,31,102,80,123,222,227,239,19,28,227,247,28,195,49,191,160,204,141,146,11,79,68,153,42,137,91,147,247,240,248,131,218,80,67,45,35,232,128,139,6,222,44,238,154,237,69,198,71,10,113,225,184,169,19,205,206,247,197,131,45,227,68,43,211,207,78,151,157,92,186,71,41,166,231,34,232,8,217,112,69,95,255,209,151,254,243,39,226,1,2,42,69,91,243,65,170,204,244,56,82,19,88,227,45,248,72,115,101,162,20,147,10,72,60,128,188,47,2,174,98,177,82,198,228,130,19,119,223,248,1,155,200,225,216,89,206,23,143,66,36,196,225,174,186,213,68,202,74,152,187,71,94,168,132,16,251,184,25,33,97,117,50,212,166,93,114,130,79,32,51,159,117,94,138,228,168,38,198,240,136,125,217,85,236,1,107,170,11,84,169,157,187,255,210,196,0,231,135,70,206,23,235,131,148,199,189,148,210,219,24,228,36,205,142,11,29,27,64,181,102,177,222,151,140,237,106,64,9,136,233,230,172,43,47,165,242,206,108,128,201,61,21,194,185,55,22,142,20,77,218,30,156,161,102,220,189,245,195,25,243,249,139,92,151,201,204,104,26,214,177,114,254,25,2,88,1,63,33,222,140,94,47,183,70,42,64,167,59,24,120,157,240,141,180,70,191,42,51,142,224,159,159,118,162,7,243,108,5,230,73,242,4,233,153,163,222,43,166,183,174,150,84,120,240,105,179,31,94,155,62,136,103,118,221,135,100,224,215,99,244,178,34,82,255,33,178,100,170,191,144,60,83,137,255,247,106,172,220,1,226,190,3,187,17,113,75,29,144,235,122,105,223,123,57,13,215,135,207,255,187,130,68,144,35,175,22,213,15,106,130,221,237,27,1,215,99,111,33,100,37,132,199,241,202,87,92,41,171,117,41,200,190,246,140,136,65,82,70,33,71,34,162,22,145,124,170,223,86,122,32,85,165,119,67,24,185,245,239,35,60,146,97,113,117,41,204,70,233,25,28,156,16,68,103,209,59,42,42,185,82,40,182,177,78,154,110,15,38,246,210,237,161,208,76,87,43,166,241,219,232,18,115,250,191,115,127,206,232,48,65,78,197,172,10,29,105,107,147,99,110,50,30,203,61,135,232,228,221,126,117,212,240,222,12,192,202,208,95,36,105,160,90,23,130,67,55,151,221,229,161,204,74,165,168,181,232,153,113,215,34,52,20,207,182,55,251,142,109,75,70,223,14,106,156,209,126,106,225,197,181,178,198,8,69,126,165,39,196,53,220,240,171,14,33,186,208,2,245,193,160,32,108,205,93,168,23,238,79,179,192,151,254,85,7,137,83,111,255,178,14,225,226,205,170,131,71,147,185,218,160,60,161,142,190,21,56,198,221,55,71,134,149,31,167,0,28,33,59,53,42,31,35,158,1,226,10,214,27,243,132,113,103,71,26,172,93,181,152,16,8,217,231,177,159,208,9,56,136,239,213,109,211,62,20,20,225,230,198,31,126,191,136,39,213,230,243,78,188,234,136,170,26,204,87,146,73,126,78,168,253,172,0,155,127,24,229,108,240,204,146,129,7,227,192,19,220,253,108,189,122,112,179,219,59,104,241,25,185,95,160,187,191,86,196,40,171,157,157,243,88,126,167,213,192,124,87,82,106,225,204,12,156,223,29,239,234,86,132,153,90,217,197,155,161,75,92,125,102,146,211,106,38,192,103,221,74,247,122,101,248,126,57,184,179,158,92,101,101,112,45,244,66,107,237,34,140,152,3,221,209,230,91,188,134,115,240,255,161,64,53,250,84,122,128,54,82,230,80,6,40,220,219,64,84,70,212,105,160,120,125,209,59,187,167,19,186,136,113,155,206,137,39,54,159,214,75,134,214,182,4,169,41,233,64,132,99,27,114,106,49,206,207,124,110,241,215,246,154,228,10,77,219,192,84,88,215,144,78,40,100,189,109,138,0,63,194,229,231,251,6,46,163,102,99,39,216,230,178,178,130,154,33,147,230,192,205,235,229,161,243,82,18,99,45,39,129,173,139,182,162,70,238,119,221,11,109,253,8,147,56,199,252,236,201,20,184,73,93,173,119,147,162,16,195,31,74,86,120,68,106,202,158,131,106,197,187,184,245,126,188,158,236,92,18,249,157,176,250,29,224,254,49,144,218,224,163,183,253,171,63,247,142,236,246,151,224,75,187,21,122,172,108,230,47,153,145,78,93,228,223,78,234,165,193,238,156,228,113,196,151,233,42,209,131,13,223,47,6,201,162,182,251,141,100,79,0,223,41,94,85,155,22,36,58,232,123,52,126,75,85,93,51,115,82,156,233,166,215,103,187,234,194,135,7,207,22,192,248,44,225,197,59,141,103,175,243,169,191,19,150,254,180,85,92,49,36,11,70,243,99,62,213,181,236,109,205,185,203,75,117,170,208,84,233,201,162,233,44,222,80,10,149,103,168,163,9,156,195,221,180,119,146,146,137,226,124,179,204,61,235,35,235,193,220,251,39,16,23,103,50,57,224,196,7,254,21,6,235,126,28,193,222,176,80,97,244,5,5,4,103,24,143,3,125,135,82,137,253,161,223,0,12,171,171,135,212,188,80,223,234,127,13,142,59,230,195,188,56,84,128,86,80,27,98,152,123,46,85,83,120,184,140,55,92,177,20,248,20,11,122,8,19,28,0,0,0};
static const size_t ICON_WEBP_LEN = sizeof(ICON_WEBP);
