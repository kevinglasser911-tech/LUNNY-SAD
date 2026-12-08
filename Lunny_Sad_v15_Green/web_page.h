#pragma once

const char WEB[] PROGMEM = R"HTML(
<!doctype html>
<html lang="ru">
<head>
<meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1,viewport-fit=cover"><meta name="theme-color" content="#102b20">
<title>Лунный сад — умное освещение</title>
<script>try{document.documentElement.dataset.theme=localStorage.getItem('lunny-theme')==='light'?'light':'dark'}catch(e){document.documentElement.dataset.theme='dark'}</script><style>
:root{color-scheme:light;--bg:#f3f6ef;--surface:#fff;--surface2:#f7faf5;--ink:#20362a;--muted:#758579;--line:#e3eae0;--green:#26734c;--green2:#dff1e4;--mint:#b8e2c5;--amber:#a86c18;--amberbg:#fff3dc;--red:#a63e3e;--redbg:#fce9e7;--shadow:0 8px 28px rgba(30,57,38,.07);--radius:20px}
*{box-sizing:border-box}html{scroll-behavior:smooth}body{margin:0;background:var(--bg);color:var(--ink);font:15px/1.5 Inter,ui-sans-serif,system-ui,-apple-system,"Segoe UI",sans-serif;-webkit-font-smoothing:antialiased}button,input,select{font:inherit}button{cursor:pointer}button:focus-visible,input:focus-visible,select:focus-visible{outline:3px solid #9bd4aa;outline-offset:2px}.app{max-width:1180px;margin:auto;padding:22px 24px 50px}.topbar{display:flex;align-items:center;justify-content:space-between;gap:18px;margin-bottom:18px}.brand{display:flex;align-items:center;gap:12px}.brandmark{width:46px;height:46px;border-radius:15px;background:#e1f1e4;display:grid;place-items:center;color:var(--green)}.brandmark svg{width:28px;height:28px}.brand h1{font-size:21px;line-height:1.15;margin:0;letter-spacing:-.5px}.brand p{margin:4px 0 0;color:var(--muted);font-size:12px}.connection{display:flex;align-items:center;gap:9px;padding:9px 13px;background:var(--surface);border:1px solid var(--line);border-radius:999px;box-shadow:0 3px 12px rgba(30,57,38,.03);font-size:12px;color:var(--muted)}.dot{width:8px;height:8px;border-radius:50%;background:#d49b3f;box-shadow:0 0 0 3px #fff2d8}.connection.online .dot{background:#3c9a60;box-shadow:0 0 0 3px #e4f4e8}.connection.offline .dot{background:#c64e4e;box-shadow:0 0 0 3px #fce9e7}.hero{position:relative;overflow:hidden;display:grid;grid-template-columns:1.35fr .65fr;align-items:center;min-height:190px;padding:27px 32px;border-radius:26px;background:linear-gradient(115deg,#143d2b 0%,#1d5639 58%,#2b6947 100%);color:#f5fff6;box-shadow:0 14px 32px rgba(26,74,46,.16)}.hero:after{content:"";position:absolute;width:370px;height:370px;right:4%;top:-112px;border:1px solid rgba(231,255,236,.13);border-radius:50%;box-shadow:0 0 0 34px rgba(231,255,236,.035),0 0 0 70px rgba(231,255,236,.025)}.hero-copy{position:relative;z-index:1}.eyebrow{font-size:11px;text-transform:uppercase;letter-spacing:1.6px;color:#b9dfc4;font-weight:750}.hero h2{font-size:clamp(25px,3.2vw,36px);line-height:1.12;letter-spacing:-1px;margin:8px 0}.hero p{margin:0;color:#d1ead7;font-size:14px;max-width:490px}.hero-meta{display:flex;gap:20px;flex-wrap:wrap;margin-top:18px;color:#d4ead9;font-size:12px}.hero-meta span{display:flex;align-items:center;gap:6px}.hero-art{position:relative;z-index:1;justify-self:end;width:min(100%,250px);height:150px}.hero-art svg{width:100%;height:100%;overflow:visible}.ipline{margin-top:14px;display:flex;align-items:center;justify-content:space-between;gap:12px;color:var(--muted);font-size:12px}.ipline strong{color:var(--green);font-size:13px;letter-spacing:.2px}.tabs{display:flex;gap:7px;margin:22px 0 18px;padding:6px;background:#e9efe6;border:1px solid #e1e9dd;border-radius:16px;width:max-content;max-width:100%}.tab{display:flex;align-items:center;gap:8px;border:0;border-radius:11px;padding:10px 17px;background:transparent;color:#66776a;font-size:13px;font-weight:700;transition:.18s}.tab svg{width:17px;height:17px}.tab.active{background:#fff;color:var(--green);box-shadow:0 3px 10px rgba(33,72,43,.09)}.page{display:none}.page.active{display:block;animation:appear .22s ease}@keyframes appear{from{opacity:.45;transform:translateY(4px)}to{opacity:1;transform:none}}.section-head{display:flex;align-items:end;justify-content:space-between;gap:14px;margin:24px 0 13px}.section-head h2{font-size:19px;letter-spacing:-.35px;margin:0}.section-head p{font-size:12px;color:var(--muted);margin:4px 0 0}.grid{display:grid;grid-template-columns:repeat(2,minmax(0,1fr));gap:14px}.grid.metrics{grid-template-columns:repeat(4,minmax(0,1fr))}.card{background:var(--surface);border:1px solid var(--line);border-radius:var(--radius);padding:19px;box-shadow:var(--shadow);min-width:0}.metric{display:flex;align-items:center;gap:13px;min-height:102px}.metric-icon{width:43px;height:43px;border-radius:14px;background:#edf5ee;color:var(--green);display:grid;place-items:center;flex:none}.metric-icon svg{width:22px;height:22px}.metric-label{font-size:12px;color:var(--muted);font-weight:600}.metric-value{font-size:25px;font-weight:780;letter-spacing:-.8px;line-height:1.2;margin:4px 0 2px;color:#233b2d}.metric-note{font-size:11px;color:#8b998e}.card-title{display:flex;align-items:center;justify-content:space-between;gap:12px;margin-bottom:15px}.card-title h3{font-size:15px;margin:0;letter-spacing:-.2px}.card-title small{font-size:11px;color:var(--muted)}.master-card{display:flex;align-items:center;justify-content:space-between;gap:16px;background:#f9fcf8}.master-copy{display:flex;align-items:center;gap:12px}.master-icon{width:42px;height:42px;border-radius:14px;background:var(--green2);color:var(--green);display:grid;place-items:center}.master-icon svg{width:21px;height:21px}.master-copy strong{display:block;font-size:14px}.master-copy span{font-size:12px;color:var(--muted)}.btn{display:inline-flex;align-items:center;justify-content:center;gap:7px;min-height:42px;border:1px solid transparent;border-radius:12px;padding:10px 15px;background:var(--green);color:white;font-size:12px;font-weight:750;transition:filter .15s,transform .15s}.btn:hover{filter:brightness(1.06)}.btn:active{transform:scale(.98)}.btn svg{width:16px;height:16px}.btn.light{background:#edf5ee;color:var(--green);border-color:#e0ebe1}.btn.outline{background:#fff;color:#516356;border-color:var(--line)}.btn.danger{background:var(--redbg);color:var(--red);border-color:#f4d8d5}.btn.small{min-height:35px;padding:7px 10px;font-size:11px;border-radius:10px}.btn.full{width:100%}.lamp-card{padding:18px}.lamp-top{display:flex;align-items:center;justify-content:space-between;gap:12px}.lamp-name{display:flex;align-items:center;gap:10px}.lamp-icon{width:38px;height:38px;border-radius:13px;background:#fff3dc;color:#ad791e;display:grid;place-items:center}.lamp-icon svg{width:20px;height:20px}.lamp-name strong{font-size:15px}.lamp-name small{display:block;color:var(--muted);font-size:11px;margin-top:1px}.state-pill{padding:6px 10px;border-radius:999px;background:#edf1ed;color:#6d7a70;font-size:10px;font-weight:800;letter-spacing:.4px}.state-pill.on{background:#e2f4e6;color:#277548}.state-pill.off{background:#f0f2ef;color:#768278}.state-pill.warn{background:var(--amberbg);color:var(--amber)}.lamp-reason{font-size:11px;color:var(--muted);margin:13px 0 12px;min-height:18px}.lamp-actions{display:grid;grid-template-columns:repeat(4,minmax(0,1fr));gap:6px}.lamp-actions .btn{padding:8px 4px;font-size:10px;min-height:37px}.lamp-actions svg{width:14px;height:14px}.progress-list{display:grid;gap:14px}.progress-row{display:grid;grid-template-columns:minmax(0,1fr) auto;gap:5px 12px;align-items:center}.progress-row strong{font-size:12px}.progress-row small{font-size:11px;color:var(--muted)}.bar{height:8px;border-radius:99px;background:#edf2ec;overflow:hidden;grid-column:1/-1}.bar i{display:block;height:100%;width:0;background:linear-gradient(90deg,#6cb982,#2e8653);border-radius:99px;transition:width .35s}.health-list{display:grid;grid-template-columns:repeat(2,minmax(0,1fr));gap:9px}.health-item{display:flex;align-items:center;gap:9px;padding:10px 11px;border-radius:12px;background:var(--surface2);font-size:11px;color:#617165}.health-icon{width:25px;height:25px;border-radius:8px;background:#e7f2e8;color:var(--green);display:grid;place-items:center;flex:none}.health-icon svg{width:14px;height:14px}.health-item.bad .health-icon{background:var(--redbg);color:var(--red)}.health-item b{display:block;font-size:11px;color:var(--ink)}.muted{color:var(--muted)}.status{font-size:12px;color:var(--muted)}.panel{background:var(--surface);border:1px solid var(--line);border-radius:var(--radius);padding:20px;box-shadow:var(--shadow);margin-bottom:14px}.panel h2{font-size:17px;margin:0 0 5px;letter-spacing:-.3px}.panel-intro{font-size:12px;color:var(--muted);margin:0 0 16px}.form{display:grid;grid-template-columns:repeat(2,minmax(0,1fr));gap:12px}.field{min-width:0}.field label,.field-label{display:block;font-size:11px;color:#68796d;font-weight:700;margin:0 0 6px}.input, input,select{width:100%;min-height:43px;border:1px solid #dfe7dd;border-radius:11px;background:#fbfdf9;color:var(--ink);padding:10px 12px;font-size:13px}.input:focus,input:focus,select:focus{border-color:#80b993;outline:3px solid #e2f2e5}.hint{font-size:11px;color:#87958a;margin:7px 0 0;line-height:1.5}.plant-list{display:grid;grid-template-columns:repeat(2,minmax(0,1fr));gap:12px}.plant{border:1px solid var(--line);border-radius:16px;padding:15px;background:#fff;min-width:0}.plant-head{display:flex;justify-content:space-between;align-items:center;gap:8px;margin-bottom:12px}.plant-head b{font-size:14px;overflow-wrap:anywhere}.plant-badge{font-size:10px;font-weight:750;color:var(--green);background:#e8f5eb;padding:5px 8px;border-radius:999px;white-space:nowrap}.plant .form{gap:8px}.plant .field label{font-size:10px}.plant .input,.plant input,.plant select{min-height:38px;font-size:12px;padding:8px}.plant-actions{display:flex;gap:7px;margin-top:12px}.plant-actions .btn{flex:1}.days{display:flex;flex-wrap:wrap;gap:7px}.days label{display:flex;align-items:center;gap:5px;margin:0;padding:7px 10px;border:1px solid var(--line);border-radius:9px;background:#fafcf9;font-size:11px;color:#657569;font-weight:650}.days input{width:14px;min-height:14px;height:14px;accent-color:var(--green);padding:0;margin:0}.schedule-card{margin-bottom:14px}.schedule-head{display:flex;align-items:center;gap:12px;margin-bottom:16px}.schedule-number{width:38px;height:38px;display:grid;place-items:center;border-radius:13px;background:#fff1d9;color:#a87825;font-size:13px;font-weight:850}.schedule-head h3{margin:0;font-size:15px}.schedule-head p{margin:2px 0 0;font-size:11px;color:var(--muted)}.schedule-divider{height:1px;background:var(--line);margin:17px 0}.info-note{display:flex;gap:10px;padding:12px 14px;border-radius:13px;background:#eef5ed;color:#627366;font-size:11px;line-height:1.5}.info-note svg{width:17px;height:17px;color:var(--green);flex:none}.setting-grid{display:grid;grid-template-columns:repeat(2,minmax(0,1fr));gap:14px}.setting-card{background:var(--surface);border:1px solid var(--line);border-radius:18px;padding:18px;box-shadow:var(--shadow)}.setting-card h3{font-size:14px;margin:0 0 4px}.setting-card .desc{font-size:11px;color:var(--muted);margin:0 0 14px}.checkline{display:flex;align-items:center;gap:9px;font-size:12px;color:#526458;margin:10px 0}.checkline input{width:17px;height:17px;min-height:17px;accent-color:var(--green)}.setting-actions{margin-top:13px}.toast{position:fixed;left:50%;bottom:22px;transform:translateX(-50%) translateY(15px);opacity:0;pointer-events:none;background:#1e4931;color:#fff;padding:12px 17px;border-radius:13px;box-shadow:0 8px 28px rgba(0,0,0,.2);font-size:12px;z-index:50;transition:.2s;max-width:calc(100% - 28px);text-align:center}.toast.show{opacity:1;transform:translateX(-50%) translateY(0)}.toast.error{background:#873d3d}.empty{padding:25px 15px;text-align:center;color:var(--muted);font-size:12px;background:var(--surface2);border:1px dashed #dce6db;border-radius:14px}.empty svg{width:35px;height:35px;color:#8cb99a;margin-bottom:7px}.refreshing{opacity:.65}.footnote{font-size:10px;color:#96a297;text-align:center;padding:24px 0 0}
@media(max-width:760px){.app{padding:15px 15px calc(92px + env(safe-area-inset-bottom))}.topbar{margin-bottom:13px}.hero{min-height:172px;padding:23px 22px;grid-template-columns:1fr .5fr}.hero-art{width:160px;height:130px}.hero h2{font-size:27px}.grid.metrics{grid-template-columns:repeat(2,minmax(0,1fr))}.metric:last-child{grid-column:1/-1}.tabs{position:fixed;z-index:30;bottom:0;left:0;right:0;width:100%;margin:0;padding:8px 8px calc(8px + env(safe-area-inset-bottom));border:0;border-top:1px solid #e0e8de;border-radius:17px 17px 0 0;background:rgba(255,255,255,.96);backdrop-filter:blur(15px);justify-content:space-around;box-shadow:0 -5px 25px rgba(35,61,40,.09)}.tab{flex:1;flex-direction:column;gap:3px;padding:6px 2px;font-size:10px;border-radius:10px}.tab svg{width:19px;height:19px}.plant-list{grid-template-columns:1fr}.setting-grid{grid-template-columns:1fr}.health-list{grid-template-columns:1fr 1fr}.section-head{margin-top:19px}}
@media(max-width:480px){.app{padding-left:11px;padding-right:11px}.brand h1{font-size:18px}.brand p{font-size:10px}.brandmark{width:40px;height:40px}.connection{padding:8px 10px;font-size:10px}.hero{grid-template-columns:1fr;min-height:165px;padding:21px 19px}.hero-art{position:absolute;right:5px;bottom:2px;width:125px;height:105px;opacity:.72}.hero h2{max-width:250px;font-size:25px}.hero p{max-width:260px;font-size:12px}.hero-meta{gap:11px;margin-top:13px;font-size:10px}.ipline{font-size:10px}.grid.metrics{gap:8px}.metric{padding:11px;gap:8px;min-height:85px}.metric-icon{width:34px;height:34px;border-radius:11px}.metric-icon svg{width:18px;height:18px}.metric-value{font-size:20px}.metric-label{font-size:10px}.metric-note{font-size:9px}.card,.panel{padding:15px;border-radius:16px}.lamp-actions{grid-template-columns:repeat(2,minmax(0,1fr))}.lamp-actions .btn{font-size:11px}.master-card{align-items:flex-start;flex-direction:column}.master-card>.btn{width:100%}.form{grid-template-columns:1fr 1fr;gap:9px}.health-list{grid-template-columns:1fr}.section-head h2{font-size:17px}}
@media(prefers-reduced-motion:reduce){*,*:before,*:after{scroll-behavior:auto!important;animation:none!important;transition:none!important}}

/* Mobile-first refinements: touch targets, readable forms, translucent navigation */
@media(max-width:760px){.tabs{background:rgba(250,253,249,.88);-webkit-backdrop-filter:blur(20px) saturate(145%);backdrop-filter:blur(20px) saturate(145%)}.tab{min-height:52px}.btn{min-height:44px}.lamp-actions .btn{min-height:44px}.input,input,select{font-size:16px}.plant .input,.plant input,.plant select{font-size:16px;min-height:44px}.days label{min-height:44px;align-items:center}.days input{width:18px;height:18px;min-height:18px}.plant-actions .btn{min-height:44px}.toast{bottom:calc(82px + env(safe-area-inset-bottom));font-size:13px}.section-head{align-items:center}}
@media(max-width:480px){.hero-art{opacity:.48;pointer-events:none}.hero-copy{max-width:100%}.hero h2{max-width:285px}.hero p{max-width:275px}.form{grid-template-columns:1fr}.schedule-card>.form:first-of-type{grid-template-columns:repeat(2,minmax(0,1fr))}.metric{overflow-wrap:anywhere}.lamp-top{align-items:flex-start}.lamp-name{min-width:0}.state-pill{flex:none}.ipline{overflow-wrap:anywhere}.days{gap:6px}.days label{flex:1 0 22%;justify-content:center}.tab{font-size:10px}.tab svg{stroke-linecap:round;stroke-linejoin:round}}
@media(max-width:360px){.brand p{max-width:155px}.connection{max-width:105px}.connection span{overflow:hidden;text-overflow:ellipsis;white-space:nowrap}.hero-meta{gap:8px}.grid.metrics{grid-template-columns:1fr}.metric:last-child{grid-column:auto}.lamp-actions{grid-template-columns:repeat(2,minmax(0,1fr))}}
@supports not ((backdrop-filter:blur(1px)) or (-webkit-backdrop-filter:blur(1px))){@media(max-width:760px){.tabs{background:#f9fcf8}}}

/* --- Botanical Glass v2: compact dashboard, touch-first controls --- */
:root{--bg:#eff5ef;--surface:#fff;--surface2:#f5faf5;--ink:#1b3427;--muted:#5c7364;--line:#dce9de;--green:#1e6b45;--green2:#e1f4e7;--mint:#a9dfb9;--shadow:0 8px 28px rgba(17,63,37,.052);--radius:21px}
body{background:radial-gradient(ellipse at 12% 0%,#e0f1e5 0%,transparent 38%),linear-gradient(155deg,#f6faf5 0%,#edf5ee 100%);min-height:100vh}
.app{max-width:1140px;padding-top:24px}
.topbar{margin-bottom:15px}
.brandmark{background:linear-gradient(150deg,#d8f0df,#eaf8ec);border:1px solid rgba(68,140,87,.15);box-shadow:inset 0 1px 0 rgba(255,255,255,.7)}
.brand h1{font-size:22px;font-weight:820;letter-spacing:-.65px}.brand p{font-size:11px}
.connection{background:rgba(255,255,255,.74);-webkit-backdrop-filter:blur(14px);backdrop-filter:blur(14px);border-color:rgba(196,221,201,.75)}
.overview-strip{position:relative;overflow:hidden;display:flex;align-items:center;justify-content:space-between;gap:24px;min-height:126px;padding:20px 23px;border-radius:23px;color:#f2fff5;background:linear-gradient(110deg,#123d2b,#1c6040 65%,#267049);border:1px solid rgba(255,255,255,.12);box-shadow:0 14px 38px rgba(21,87,52,.14)}
.overview-strip:before{content:"";position:absolute;width:310px;height:310px;border-radius:50%;right:13%;top:-215px;border:1px solid rgba(210,251,221,.17);box-shadow:0 0 0 35px rgba(210,251,221,.045),0 0 0 75px rgba(210,251,221,.026);pointer-events:none}
.overview-main,.overview-facts{position:relative;z-index:1}
.overview-main{display:flex;align-items:center;gap:14px;min-width:0}
.overview-mark{width:51px;height:51px;flex:none;display:grid;place-items:center;border:1px solid rgba(221,255,230,.22);border-radius:17px;background:rgba(216,253,226,.13)}
.overview-mark svg{width:28px;height:28px;color:#c1eecf}
.overview-overline{text-transform:uppercase;letter-spacing:1.3px;font-size:10px;font-weight:750;color:#b3dfc0}
.overview-main h2{font-size:clamp(18px,2.1vw,25px);line-height:1.2;letter-spacing:-.45px;margin:3px 0 0;font-weight:760}
.overview-facts{display:flex;align-items:center;gap:8px}
.overview-fact{display:flex;align-items:center;gap:9px;min-width:115px;padding:12px 13px;border:1px solid rgba(236,255,240,.13);border-radius:14px;background:rgba(239,255,243,.09);-webkit-backdrop-filter:blur(6px);backdrop-filter:blur(6px)}
.overview-fact svg{width:18px;height:18px;flex:none;color:#bde8c9}
.overview-fact small{display:block;color:#c9e9d0;font-size:10px;line-height:1.2;white-space:nowrap}
.overview-fact strong{display:block;margin-top:4px;font-size:13px;font-weight:760;line-height:1.1;white-space:nowrap;max-width:142px;overflow:hidden;text-overflow:ellipsis}
.ipline{margin:9px 4px 0;font-size:11px}
.ipline>span{display:flex;align-items:center;gap:7px}.online-indicator{display:inline-block;width:6px;height:6px;border-radius:50%;background:#53a972}
.ipline strong{font-size:11px}
.tabs{background:rgba(225,238,225,.8);border-color:#dae8dc}.tab{min-height:43px;border-radius:12px}.tab.active{box-shadow:0 3px 12px rgba(23,92,50,.1)}
.tab svg{stroke-linecap:round;stroke-linejoin:round}
.card,.panel,.setting-card{background:rgba(255,255,255,.88);border-color:rgba(213,230,216,.9);box-shadow:var(--shadow)}
.metric-icon{background:#e7f4e9}.metric-value{color:#163c26}.master-card{background:linear-gradient(120deg,#f1faf2,#fff)}
.lamp-icon{background:#e8f4e8;color:#2b8050}.lamp-actions{grid-template-columns:repeat(4,minmax(0,1fr));gap:7px}.lamp-actions .btn{min-height:43px;padding:7px 4px;font-size:11px;flex-direction:column;gap:3px;line-height:1.1}.lamp-actions .btn svg{width:16px;height:16px;flex:none}
.btn{border-radius:12px}.btn:disabled{cursor:wait;opacity:.55;transform:none}.btn.small{min-height:40px}
.state-pill{white-space:nowrap}.plant{background:#fdfefd}
input:not([type=checkbox]):not([type=range]),select{background:#fcfefb}
.setting-grid{grid-template-columns:repeat(2,minmax(0,1fr))}.network-card{grid-column:1/-1}
/* OLED editor and accurate 4:1 device proportions */
.oled-studio{margin-bottom:15px;background:rgba(255,255,255,.91);border:1px solid #d4e7d9;border-radius:23px;padding:22px;box-shadow:var(--shadow)}
.oled-header{display:flex;justify-content:space-between;align-items:center;gap:12px;margin-bottom:22px}
.oled-heading{display:flex;align-items:center;gap:12px;min-width:0}.oled-heading-icon{height:45px;width:45px;flex:none;display:grid;place-items:center;border-radius:15px;background:linear-gradient(155deg,#e3f5e8,#d4eddd);color:#24744b}.oled-heading-icon svg{width:24px;height:24px}
.oled-heading h3{font-size:18px;line-height:1.2;letter-spacing:-.45px;margin:0}.oled-heading p{font-size:12px;color:var(--muted);margin:5px 0 0}
.oled-spec{display:inline-block;vertical-align:middle;font-size:10px;letter-spacing:.1px;font-weight:750;padding:4px 7px;margin-left:4px;background:#edf6ed;color:#5b8168;border-radius:7px}
.oled-connect{display:flex;align-items:center;gap:7px;flex:none;padding:7px 10px;border:1px solid #e0e9e1;background:#f2f6f1;border-radius:999px;font-size:11px;font-weight:700;color:#708070}.oled-connect.ready{background:#e8f6eb;border-color:#d1e9d7;color:#257247}.oled-connect.error{background:#fff2ed;border-color:#f0d9d1;color:#a34c40}.oled-status-dot{height:7px;width:7px;background:currentColor;border-radius:50%}
.oled-layout{display:grid;grid-template-columns:minmax(280px,.92fr) minmax(0,1.08fr);gap:30px;align-items:start}
.oled-preview-area{min-width:0;background:linear-gradient(158deg,#e8f3ea,#f2f8f0);padding:22px;border:1px solid #dfecdf;border-radius:19px;text-align:center}
.oled-device{width:100%;max-width:388px;margin:0 auto;padding:11px;background:linear-gradient(135deg,#292f2c,#101713);border:2px solid #404a43;border-radius:16px;box-shadow:inset 0 2px 2px #4d5750,0 9px 22px rgba(13,35,22,.18)}
.oled-screen{aspect-ratio:4/1;overflow:hidden;background:#010807;border:1px solid #435d4f;border-radius:5px;padding:3% 4%;text-align:left;color:#e2f9e9;box-shadow:inset 0 0 25px rgba(0,0,0,.85);font-family:ui-monospace,SFMono-Regular,Consolas,"Courier New",monospace;line-height:1;display:flex;flex-direction:column;justify-content:space-between;white-space:nowrap}
.oled-screen-time{font-size:clamp(18px,3.3vw,34px);font-weight:800;letter-spacing:2px;line-height:.9}
.oled-screen-ip,.oled-screen-bottom{font-size:clamp(7px,1.25vw,11px);line-height:1.05;letter-spacing:.4px;overflow:hidden;text-overflow:ellipsis}
.oled-preview-note{max-width:350px;margin:13px auto 10px;color:#718477;font-size:11px;line-height:1.5}.oled-wake{min-height:43px;font-size:12px;background:rgba(255,255,255,.82)}
.oled-controls{min-width:0}.oled-control-label{display:flex;justify-content:space-between;align-items:center;gap:8px}.oled-control-label strong{font-size:14px}.oled-control-label p{margin:3px 0 0;font-size:11px;color:var(--muted)}.oled-control-label output{background:#ebf6ee;color:#216c44;border-radius:9px;padding:7px 9px;font-size:12px;font-variant-numeric:tabular-nums;font-weight:800;white-space:nowrap}
.oled-slider{appearance:none;-webkit-appearance:none;display:block;width:100%;height:9px;min-height:9px;margin:23px 0 16px;padding:0;border:0;border-radius:50px;outline-offset:8px;background:linear-gradient(90deg,#61b782 var(--oled-percent,70%),#e6f1e8 var(--oled-percent,70%));cursor:pointer}
.oled-slider::-webkit-slider-thumb{-webkit-appearance:none;width:23px;height:23px;border:3px solid white;border-radius:50%;background:#237e4e;box-shadow:0 2px 9px rgba(14,62,32,.25)}
.oled-slider::-moz-range-thumb{width:17px;height:17px;border:3px solid white;border-radius:50%;background:#237e4e;box-shadow:0 2px 9px rgba(14,62,32,.25)}
.oled-presets{display:grid;grid-template-columns:repeat(3,minmax(0,1fr));gap:8px}
.oled-preset{min-height:39px;padding:7px 5px;border-radius:11px;border:1px solid #dbe8dd;background:#f7fbf7;color:#4a6f57;font-size:11px;font-weight:720}.oled-preset.selected{background:#e2f4e7;color:#175c38;border-color:#9cccaa}
.oled-divider{height:1px;background:#e2ebe2;margin:18px 0 6px}.oled-switch-row{display:flex;align-items:center;justify-content:space-between;gap:14px;min-height:69px;padding:12px 0;border-bottom:1px solid #edf1ec;cursor:pointer}.oled-switch-row strong{display:block;font-size:13px;color:var(--ink)}.oled-switch-row small{display:block;max-width:315px;margin-top:5px;font-size:11px;line-height:1.4;color:var(--muted)}
.oled-switch{position:relative;display:block;width:49px;height:29px;flex:none}.oled-switch input{position:absolute;inset:0;width:100%;height:100%;min-height:0;opacity:0;margin:0;cursor:pointer;z-index:1}.oled-switch-track{position:absolute;inset:0;border-radius:99px;background:#d6e1d7;transition:background .15s}.oled-switch-track:after{content:"";position:absolute;left:3px;top:3px;width:23px;height:23px;border-radius:50%;background:white;box-shadow:0 1px 4px rgba(24,54,31,.17);transition:transform .15s}.oled-switch input:checked+.oled-switch-track{background:#2a8a55}.oled-switch input:checked+.oled-switch-track:after{transform:translateX(20px)}.oled-switch input:focus-visible+.oled-switch-track{outline:3px solid #9bd4aa;outline-offset:3px}
.oled-save-row{display:flex;align-items:center;justify-content:space-between;gap:10px;margin-top:20px}.oled-save-hint{font-size:11px;color:#7e9181;line-height:1.35}.oled-save-btn{min-height:46px;white-space:nowrap;font-size:12px;padding-left:17px;padding-right:17px}
/* Display the page on small phones without zoom/overflow */
@media(max-width:920px){.overview-strip{align-items:flex-start;flex-direction:column;gap:15px}.overview-facts{width:100%}.overview-fact{flex:1;min-width:0}.oled-layout{grid-template-columns:1fr;gap:19px}.oled-preview-area{padding:17px}.oled-device{max-width:420px}.oled-screen-time{font-size:clamp(24px,5vw,36px)}.oled-screen-ip,.oled-screen-bottom{font-size:clamp(9px,2vw,13px)}}
@media(max-width:760px){.app{padding:15px 13px calc(95px + env(safe-area-inset-bottom))}.tabs{border-radius:21px 21px 0 0;background:rgba(246,252,246,.88);-webkit-backdrop-filter:blur(22px) saturate(150%);backdrop-filter:blur(22px) saturate(150%)}.tab{min-height:55px;gap:4px}.tab svg{width:21px;height:21px}.overview-strip{min-height:0;padding:20px 19px;border-radius:21px}.overview-mark{width:43px;height:43px;border-radius:14px}.overview-main h2{font-size:21px}.overview-facts{gap:7px}.overview-fact{padding:9px 10px;gap:7px}.overview-fact svg{width:17px;height:17px}.overview-fact small{font-size:9px}.overview-fact strong{font-size:12px}.setting-grid{grid-template-columns:1fr}.network-card{grid-column:auto}.oled-studio{padding:18px}.oled-preview-area{padding:20px}.oled-slider{touch-action:pan-y}.oled-save-row{align-items:stretch}.oled-save-btn{flex:none}.btn{min-height:44px}}
@media(max-width:760px){#home>.grid:not(.metrics){grid-template-columns:1fr}#home>.grid:not(.metrics) .lamp-card{padding:17px}#home>.grid:not(.metrics) .lamp-actions{gap:9px}#home>.grid:not(.metrics) .lamp-actions .btn{flex-direction:row;gap:6px;min-height:48px;font-size:12px}}
@media(max-width:480px){.app{padding-left:11px;padding-right:11px}.topbar{gap:8px}.brand{gap:9px}.brandmark{width:40px;height:40px}.brand h1{font-size:19px}.brand p{font-size:10px}.connection{padding:8px 9px;font-size:10px;max-width:132px}.connection span{white-space:nowrap;overflow:hidden;text-overflow:ellipsis}.overview-facts{display:grid;grid-template-columns:repeat(3,minmax(0,1fr))}.overview-fact{flex-direction:column;align-items:flex-start;gap:4px}.overview-fact svg{width:16px;height:16px}.overview-fact small{white-space:normal;min-height:21px}.overview-fact strong{max-width:100%;font-size:12px}.metric-value{font-size:20px}.lamp-actions{grid-template-columns:repeat(4,minmax(0,1fr))}.lamp-actions .btn{font-size:10px;min-height:49px;padding:7px 2px}.lamp-actions .btn svg{width:17px;height:17px}.oled-heading-icon{width:39px;height:39px}.oled-heading h3{font-size:16px}.oled-spec{font-size:9px;margin-left:1px}.oled-heading p{font-size:11px}.oled-connect{padding:6px 8px;font-size:10px}.oled-studio{padding:15px;border-radius:18px}.oled-header{align-items:flex-start;gap:8px;margin-bottom:15px}.oled-preview-area{padding:15px 12px}.oled-device{padding:9px;border-radius:14px}.oled-screen-time{font-size:clamp(23px,7vw,32px)}.oled-screen-ip,.oled-screen-bottom{font-size:clamp(8px,2.5vw,11px)}.oled-save-row{flex-direction:column}.oled-save-btn{width:100%}.oled-save-hint{text-align:center}.oled-switch-row{min-height:74px}.oled-presets{gap:6px}.oled-preset{font-size:10px;padding:5px 3px}.metric-note{font-size:10px}.tab{font-size:10px}.toast{bottom:calc(88px + env(safe-area-inset-bottom))}}
@media(max-width:360px){.overview-strip{padding:17px 14px}.overview-fact{padding:8px 6px}.overview-fact strong{font-size:11px}.overview-fact small{font-size:9px}.oled-header{flex-wrap:wrap}.oled-connect{margin-left:51px}}
@media(prefers-reduced-motion:reduce){.oled-switch-track,.oled-switch-track:after{transition:none}}
@supports not ((backdrop-filter:blur(1px)) or (-webkit-backdrop-filter:blur(1px))){.connection,.overview-fact,.tabs{background:#f9fcf8}.overview-fact{background:#286b48}}


/* v13: Mobile-first refinement and telemetry */
:root{--frost:rgba(255,255,255,.82)}
.app{max-width:1170px}.card,.setting-card,.panel,.oled-studio{box-shadow:0 7px 22px rgba(34,71,45,.055)}
.tab:focus-visible,.btn:focus-visible,.oled-preset:focus-visible{outline:3px solid #69b782;outline-offset:2px}
.lamp-meta{display:flex;align-items:center;justify-content:space-between;gap:8px;flex-wrap:wrap;margin:3px 0 12px}
.lamp-mode{font-size:11px;color:#376e4c;font-weight:800;padding:5px 9px;border-radius:20px;background:#e8f5eb}
.lamp-next{font-size:11px;color:#788a7e}
.lamp-runtime{display:flex;align-items:center;justify-content:space-between;font-size:11px;color:#5f7367;gap:10px;margin:9px 0 5px}
.lamp-runtime b{color:#245b3b;font-variant-numeric:tabular-nums}
.lamp-usage-track{height:6px;background:#e8efe9;border-radius:30px;overflow:hidden;margin-bottom:14px}
.lamp-usage-track span{height:100%;width:0;display:block;border-radius:30px;background:linear-gradient(90deg,#89cd99,#267c4c);transition:width .2s}
.cmd-active{box-shadow:inset 0 0 0 2px #1a7442!important;background:#e4f5e8!important;color:#165732!important}
.cmd-active.btn:not(.outline):not(.light){background:#26734c!important;color:#fff!important}
.sensor-detail{display:flex;justify-content:space-between;align-items:center;gap:9px;flex-wrap:wrap;padding:10px 13px;background:#edf5ee;border:1px solid #d8ebdc;border-radius:12px;font-size:12px;color:#496a52;margin:0 0 12px}
.sensor-detail.warning{background:#fff3e3;color:#975c1c;border-color:#f4dfbf}
.sensor-detail.bad{background:#fcebea;color:#934c46;border-color:#f3d8d4}
.sensor-detail strong{font-size:11px}.health-item.warn .health-icon{background:#fff3dc;color:#a86c18}
.health-item.warn{background:#fffaf1}
.schedule-presets{display:flex;flex-wrap:wrap;gap:6px;margin-top:8px}
.schedule-presets button{background:#eef6ef;color:#326747;border:1px solid #dcebdd;border-radius:9px;padding:6px 11px;font-size:11px;min-height:36px;font-weight:700}
.schedule-presets button:active{background:#d5eada}
.advanced-oled{margin-top:18px;padding-top:16px;border-top:1px solid #dfebe0}
.advanced-oled h4{font-size:13px;margin:0 0 9px;letter-spacing:-.1px}
.advanced-oled .form{gap:10px}
.advanced-oled .field label{font-size:12px}
.advanced-oled .field select,.advanced-oled .field input{background:rgba(248,252,248,.95);min-height:44px}
.advanced-oled .hint{margin-bottom:10px}
.oled-night-row{border-top:1px solid #edf3ec;margin-top:12px}
.oled-screen-time.compact{font-size:clamp(13px,2vw,17px);letter-spacing:0;line-height:1}
.oled-advanced-status{display:flex;gap:8px;flex-wrap:wrap;justify-content:center;margin:12px 0 0}
.oled-advanced-status span{font-size:10px;padding:5px 8px;background:#e1eee4;border-radius:12px;color:#506e57}
.connection{transition:color .2s,background .2s}
.connection.offline{color:#a2473e;background:#fff1ef;border-color:#f3d7d3}
.link-banner{display:none;margin:0 0 14px;padding:11px 14px;border:1px solid #f1c9c5;background:#fff0ed;border-radius:13px;color:#913b36;font-size:12px;font-weight:700}
.link-banner.show{display:flex;align-items:center;gap:8px}
body.action-pending button[onclick]{cursor:progress;opacity:.65;pointer-events:none}
body.action-pending .tab{opacity:1;pointer-events:auto}
button:disabled{cursor:not-allowed;opacity:.55!important}
@media(max-width:760px){.card,.setting-card,.oled-studio{backdrop-filter:saturate(130%)}.tabs{background:rgba(248,253,247,.88)}.btn,.lamp-actions .btn{min-height:44px}.lamp-actions .btn{font-size:12px}.lamp-meta{align-items:flex-start;flex-direction:column;gap:5px}}
@media(max-width:480px){.form{grid-template-columns:repeat(2,minmax(0,1fr))}.lamp-card{padding:15px}.lamp-reason{line-height:1.4;min-height:0}.lamp-actions{grid-template-columns:repeat(2,minmax(0,1fr))}.lamp-actions .btn{gap:6px;font-size:12px}.overview-fact strong{font-size:11px}.oled-presets button{min-height:44px}.setting-card,.panel{padding:16px}.sensor-detail{align-items:flex-start;flex-direction:column;gap:3px}.oled-save-row{flex-wrap:wrap}.oled-save-btn{width:100%}}
@media(max-width:370px){.lamp-top{align-items:flex-start;flex-direction:column}.lamp-card .state-pill{margin-left:46px}.advanced-oled .form{grid-template-columns:1fr 1fr}}

/* v14 — botanical analytics, live alerts, and compact presets */
.alerts-panel{margin:16px 0 8px;background:rgba(255,255,255,.83);border:1px solid #dce9dc;border-radius:19px;box-shadow:0 6px 24px rgba(28,77,48,.045);overflow:hidden;backdrop-filter:blur(14px)}
.alerts-panel summary{list-style:none;display:flex;align-items:center;gap:12px;padding:14px 17px;cursor:pointer;min-height:67px;user-select:none}
.alerts-panel summary::-webkit-details-marker{display:none}
.alerts-title{display:flex;align-items:center;gap:11px;flex:1;min-width:0}
.alerts-title strong{font-size:14px;display:block;color:#264a34}
.alerts-title small{font-size:11px;display:block;color:#738878;margin-top:2px}
.alert-icon-wrap{width:39px;height:39px;border-radius:13px;background:#e7f4e9;display:grid;place-items:center;flex:none;color:#337b51}
.alert-icon-wrap svg{width:22px;height:22px}.alerts-count{font-size:11px;white-space:nowrap;font-weight:800;color:#26734c;background:#e5f4e8;padding:7px 10px;border-radius:99px}.alerts-count.has-alerts{background:#fff0dc;color:#9b621c}
.alert-chevron{font-size:22px;line-height:1;color:#8da395;transition:transform .2s}.alerts-panel[open] .alert-chevron{transform:rotate(180deg)}
.alerts-content{border-top:1px solid #e5efe4;padding:11px 15px 15px}.alerts-list{display:grid;gap:8px}.alert-item{display:flex;align-items:flex-start;gap:10px;font-size:12px;line-height:1.5;padding:10px 12px;background:#f4f9f3;border:1px solid #e0ecde;border-radius:12px;color:#466b53}
.alert-item strong{display:block;color:#2e523a;font-size:12px}.alert-item span{display:block;color:#687e6d;font-size:11px}.alert-item .alert-glyph{display:grid;place-items:center;width:23px;height:23px;border-radius:8px;flex:none;background:#e1f1e5;color:#26734c;font-weight:800}
.alert-item.danger{background:#fff0ed;border-color:#f0d3cf}.alert-item.danger .alert-glyph{background:#f7dbd6;color:#a13a37}.alert-item.warning{background:#fff8eb;border-color:#f0dfc3}.alert-item.warning .alert-glyph{background:#ffecd1;color:#a46e20}
.alert-disclaimer{margin:10px 2px 0}
@media(max-width:480px){.alerts-panel summary{padding:12px 13px}.alerts-content{padding:10px}.alerts-title strong{font-size:13px}.alert-item{padding:9px;font-size:11px}}
@media(prefers-reduced-motion:reduce){.lamp-usage-track span{transition:none}}

/* v15 — four always-visible climate metrics and searchable plant library */
[hidden]{display:none!important}
.grid.metrics{grid-template-columns:repeat(4,minmax(0,1fr))}
.grid.metrics .metric{min-width:0;padding:15px;gap:10px}
.grid.metrics .metric-value{font-size:clamp(17px,2vw,25px);overflow-wrap:anywhere}
.humidity-icon{color:#247a75;background:#e0f2f1}
.plant-catalog{margin:16px 0 17px}
.catalog-top{display:flex;align-items:center;justify-content:space-between;gap:10px;margin-bottom:11px}
.catalog-top strong{font-size:14px;color:#274a35}.catalog-top span{font-size:11px;color:#6b8472}
.catalog-search{position:relative;margin-bottom:11px}
.catalog-search svg{position:absolute;left:14px;top:50%;transform:translateY(-50%);width:18px;height:18px;color:#718b78;pointer-events:none}
.catalog-search input{padding-left:42px;min-height:49px;border-radius:14px;background:#f9fdf8;width:100%;font-size:15px}
.catalog-filters{display:flex;gap:6px;overflow-x:auto;margin-bottom:13px;padding-bottom:3px;scrollbar-width:thin;overscroll-behavior-inline:contain}
.catalog-filter{white-space:nowrap;border:1px solid #d8e9dc;border-radius:99px;padding:9px 13px;min-height:41px;background:#f5faf5;color:#50735a;font-size:12px;font-weight:750}
.catalog-filter.selected{background:#1d7447;color:white;border-color:#1d7447}
.plant-presets{display:grid;grid-template-columns:repeat(3,minmax(0,1fr));gap:9px}
.plant-presets .catalog-card{display:flex;align-items:center;gap:11px;min-width:0;min-height:91px;text-align:left;padding:12px;background:linear-gradient(135deg,#f5fbf5,#fdfefb);border:1px solid #dceadd;border-radius:15px;color:#254a33;transition:background .15s,transform .15s,border-color .15s,box-shadow .15s}
.plant-presets .catalog-card:hover{background:#edf9ee;border-color:#a7d5b1}
.plant-presets .catalog-card.selected{border-color:#26894f;background:#e5f7e8;box-shadow:0 0 0 2px rgba(46,139,80,.12)}
.catalog-emoji{display:grid;place-items:center;width:47px;height:47px;flex:none;border-radius:14px;background:#e7f1e7;font-size:26px;line-height:1}
.catalog-card[data-level="bright"] .catalog-emoji{background:#fff0cf}
.catalog-card[data-level="sun"] .catalog-emoji{background:#ffe9df}
.catalog-card[data-level="low"] .catalog-emoji{background:#e2f1e6}
.catalog-card-copy{display:flex;flex-direction:column;min-width:0;gap:2px}
.catalog-card-name{font-size:13px;font-weight:800;line-height:1.22;overflow-wrap:anywhere}
.catalog-card-level{font-size:10px;font-weight:650;color:#79917b}
.catalog-card-lux{font-size:11px;color:#387553;font-weight:800;line-height:1.25}
.catalog-card-dose{font-size:10px;color:#819486;font-weight:700}
.catalog-empty{display:none;padding:17px 12px;border:1px dashed #cfe2d0;border-radius:13px;color:#6c8672;text-align:center;font-size:12px}
.catalog-empty.show{display:block}
.catalog-expand{width:100%;min-height:44px;margin-top:10px;border-radius:12px;border:1px solid #bbd9c1;background:#e8f5e9;color:#226f44;font-size:12px;font-weight:800}
.catalog-expand:hover{background:#dcf0e0}
.selected-catalog-info{display:flex;gap:9px;align-items:center;background:#e7f6e9;border:1px solid #cce6d2;padding:11px 12px;border-radius:13px;margin-bottom:13px;font-size:12px;color:#355e43}
.selected-catalog-info strong{font-weight:800;color:#246c3f}
.catalog-note{font-size:11px;line-height:1.55;color:#738a78;margin:11px 0}
.plant-entry-panel{border:1px solid #dbe8dc;background:rgba(245,251,245,.76);padding:16px;border-radius:16px;margin:15px 0 0;scroll-margin-top:15px}
.plant-entry-head{display:flex;align-items:center;gap:8px;margin-bottom:11px;color:#2e6240;font-size:13px;font-weight:800}
.plant-tag{display:inline-flex;align-items:center;gap:4px;font-size:10px;color:#638a6e;background:#e7f4e9;border-radius:99px;padding:3px 7px}
@media(max-width:1100px){.grid.metrics{grid-template-columns:repeat(2,minmax(0,1fr))}.grid.metrics .metric{min-height:92px}.grid.metrics .metric:last-child{grid-column:auto}}
@media(max-width:850px){.plant-presets{grid-template-columns:repeat(2,minmax(0,1fr))}}
@media(max-width:480px){.grid.metrics{grid-template-columns:repeat(2,minmax(0,1fr));gap:9px}.grid.metrics .metric{padding:12px 10px;min-height:96px}.grid.metrics .metric:last-child{grid-column:auto}.grid.metrics .metric-value{font-size:20px}.grid.metrics .metric-icon{width:35px;height:35px}.plant-presets{grid-template-columns:repeat(2,minmax(0,1fr));gap:8px}.plant-presets .catalog-card{padding:9px;gap:8px;min-height:100px;align-items:flex-start;flex-direction:column}.catalog-emoji{width:36px;height:36px;border-radius:11px;font-size:23px}.catalog-card-name{font-size:12px}.catalog-card-lux{font-size:10px}.catalog-card-level,.catalog-card-dose{font-size:10px}.catalog-filters{margin-right:-3px}.catalog-filter{font-size:11px;padding:9px 11px}.plant-entry-panel{padding:12px}}
@media(max-width:360px){.grid.metrics{grid-template-columns:repeat(2,minmax(0,1fr))}.grid.metrics .metric:last-child{grid-column:auto}.grid.metrics .metric{display:block;min-height:115px}.grid.metrics .metric-icon{margin-bottom:7px}.grid.metrics .metric-note{font-size:9px}.grid.metrics .metric-value{font-size:20px}}
/* v16.3: IP must fit even on narrow phones; settings actions remain tap-friendly. */
.ipline{min-width:0;gap:8px;flex-wrap:wrap}.ipline>span{min-width:0}.ipline strong{white-space:nowrap;flex-shrink:0;font-variant-numeric:tabular-nums;letter-spacing:0;font-size:15px}.network-summary{display:grid;grid-template-columns:repeat(2,minmax(0,1fr));gap:8px;margin:12px 0}.network-summary>div{background:#edf5ee;border-radius:12px;padding:12px;min-width:0}.network-summary small{display:block;color:var(--muted);font-size:11px;margin-bottom:5px}.network-summary strong{display:block;overflow-wrap:anywhere;font-size:14px;color:var(--green)}.network-summary .network-ip{grid-column:1/-1}.network-summary .network-ip strong{font-size:21px;font-variant-numeric:tabular-nums;white-space:nowrap}.network-actions{display:grid;grid-template-columns:repeat(2,minmax(0,1fr));gap:8px}.network-actions .btn{width:100%;min-height:44px;text-align:center;justify-content:center;text-decoration:none}.update-card .btn{text-decoration:none;justify-content:center;min-height:44px;width:100%}.update-card .version-line{display:flex;justify-content:space-between;align-items:center;padding:12px 0;font-size:13px;gap:10px}.update-card .version-line strong{color:var(--green);white-space:nowrap}@media(max-width:480px){.ipline{align-items:flex-start;flex-direction:column;gap:4px;padding:0 2px}.ipline strong{font-size:17px}.network-summary strong{font-size:13px}.network-summary .network-ip strong{font-size:22px}.network-actions .btn{padding:10px 6px;font-size:12px}}

/* v17: lunar botanical theme and tactile controls */
.settings-nav{margin-bottom:16px;display:grid;grid-template-columns:1fr auto;align-items:center;gap:12px}.settings-nav p{margin:3px 0}.theme-options,.settings-links{display:flex;flex-wrap:wrap;gap:7px}.settings-links{grid-column:1/-1}.settings-links a{text-decoration:none}.selected-theme{box-shadow:inset 0 0 0 2px var(--green)!important;color:var(--green)!important}.oled-hardware{margin-bottom:8px}.oled-screen.tall{aspect-ratio:2/1}.oled-screen.no-display{opacity:.22}.oled-screen.no-display>*{visibility:hidden}.oled-screen [hidden]{display:none!important}.oled-screen.tall .oled-screen-bottom{white-space:normal}.days{display:grid;grid-template-columns:repeat(7,minmax(0,1fr));gap:5px}.days label{position:relative;display:block;padding:0;min-height:44px;background:transparent!important;border:0!important}.days label input{position:absolute;inset:0;width:100%;height:100%;opacity:0;cursor:pointer;z-index:1}.days label span{min-height:44px;display:grid;place-items:center;border:1px solid var(--line);border-radius:11px;color:var(--muted);background:var(--surface2);font-weight:750}.days label input:checked+span{background:var(--green2);color:var(--green);border-color:var(--green)}.days label input:focus-visible+span{outline:2px solid var(--green);outline-offset:2px}.lamp-actions{grid-template-columns:repeat(3,minmax(0,1fr))!important}.lamp-actions .btn{min-width:0}.schedule-card{border-radius:20px}.schedule-presets button{min-height:40px}.tabs{gap:4px}.overview-strip{margin-bottom:0}.metric-value{font-variant-numeric:tabular-nums}.network-address,.network-summary strong{overflow-wrap:anywhere}
@media(max-width:480px){.settings-nav{grid-template-columns:1fr}.settings-links{grid-column:auto}.theme-options>.btn,.settings-links>.btn{flex:1}.days label span{font-size:11px}.tabs .tab{font-size:10px;padding-inline:1px}.lamp-actions .btn{font-size:11px!important}.lamp-actions .btn svg{width:15px;height:15px}.grid.metrics{grid-template-columns:repeat(2,minmax(0,1fr))}.metric{gap:7px;padding:12px;min-height:98px}.metric-icon{width:32px;height:32px}.metric-icon svg{width:18px;height:18px}.metric-label{font-size:11px}.metric-value{font-size:20px}}
html[data-theme=dark]{color-scheme:dark;--bg:#0e1713;--surface:#17241e;--surface2:#1d2c24;--ink:#e7f2e9;--muted:#a2b9a9;--line:#304438;--green:#8cdda0;--green2:#253e2e;--mint:#a7dfb4;--amber:#f0bb73;--amberbg:#44321e;--red:#f0a09b;--redbg:#422a29;--shadow:0 6px 22px #0002}
html[data-theme=dark] :is(.card,.panel,.setting-card,.oled-studio,.plant,.alerts-panel,.master-card,.plant-entry-panel){background:var(--surface);border-color:var(--line);box-shadow:var(--shadow)}
html[data-theme=dark] :is(.tabs,.connection,.network-summary>div,.health-item,.oled-preview-area,.selected-catalog-info,.sensor-detail,.info-note,.catalog-note,.plant-tag,.lamp-mode,.state-pill,.oled-preset,.oled-advanced-status span,.oled-control-label output,.schedule-presets button,.catalog-filter,.catalog-expand,.plant-badge){background:var(--surface2);border-color:var(--line);color:var(--muted)}
html[data-theme=dark] :is(.brandmark,.metric-icon,.master-icon,.lamp-icon,.health-icon,.oled-heading-icon,.alert-icon-wrap,.catalog-emoji,.schedule-number){background:var(--green2);color:var(--green);border-color:var(--line)}
html[data-theme=dark] :is(.metric-value,.health-item b,.lamp-runtime b,.alerts-title strong,.alert-item strong,.catalog-top strong,.catalog-card-lux,.catalog-card-dose,.selected-catalog-info strong,.plant-entry-head,.network-summary strong,.update-card .version-line strong,.oled-switch-row strong){color:var(--ink)}
html[data-theme=dark] :is(.metric-note,.lamp-next,.lamp-runtime,.lamp-name small,.schedule-head p,.oled-preview-note,.oled-save-hint,.alerts-title small,.alert-item span,.catalog-top span,.catalog-card-level,.catalog-note,.network-summary small,.oled-heading p,.catalog-empty,.empty,.footnote,.tab){color:var(--muted)}
html[data-theme=dark] :is(input:not([type=checkbox]):not([type=range]),select,.input,.catalog-search input){background:#111c16;color:var(--ink);border-color:var(--line);box-shadow:none}
html[data-theme=dark] :is(.btn,.btn.cmd-active){background:#36794f;color:#fff;border-color:#487e58}
html[data-theme=dark] :is(.btn.light,.btn.outline){background:var(--surface2);color:var(--green);border-color:var(--line)}
html[data-theme=dark] :is(.tab.active,.cmd-active,.oled-preset.selected,.catalog-filter.selected,.plant-presets .catalog-card.selected,.selected-theme){background:#294936!important;color:#b8f2c5!important;border-color:#548a62!important;box-shadow:none!important}
html[data-theme=dark] :is(.btn.danger,.connection.offline,.state-pill.warn,.sensor-detail.bad,.link-banner,.alert-item.danger,.health-item.bad .health-icon,.oled-connect.error){background:var(--redbg);color:var(--red);border-color:#69413e}
html[data-theme=dark] :is(.sensor-detail.warning,.health-item.warn,.alert-item.warning,.alerts-count.has-alerts){background:var(--amberbg);color:var(--amber);border-color:#664c31}
html[data-theme=dark] :is(.state-pill.on,.oled-connect.ready,.alerts-count,.alert-item .alert-glyph){background:var(--green2);color:var(--green);border-color:var(--line)}
html[data-theme=dark] :is(.plant-presets .catalog-card,.alert-item,.catalog-search,.catalog-expand){background:var(--surface2);color:var(--ink);border-color:var(--line)}
html[data-theme=dark] :is(.oled-divider,.schedule-divider,.bar,.lamp-usage-track){background:var(--line)}
html[data-theme=dark] :is(.oled-switch-row,.advanced-oled,.alerts-content,.plant-entry-panel,.oled-night-row){border-color:var(--line)}
html[data-theme=dark] .oled-slider{background:linear-gradient(90deg,#6bc687 var(--oled-percent,70%),#31483a var(--oled-percent,70%))}
html[data-theme=dark] .oled-switch-track{background:#40594a}html[data-theme=dark] .oled-switch input:checked+.oled-switch-track{background:#408e59}
html[data-theme=dark] .overview-strip{background:linear-gradient(120deg,#1d3d2c,#244b35);border-color:#3a6447;box-shadow:none}html[data-theme=dark] .overview-fact{background:#294b36;border-color:#41644b}
html[data-theme=dark] .toast{background:#315c40;color:#effff1}html[data-theme=dark] .toast.error{background:#6b3934;color:#fff}
html[data-theme=dark] .catalog-card:hover{border-color:var(--green)}html[data-theme=dark] .alert-item.danger strong{color:var(--red)}html[data-theme=dark] .alert-item.warning strong{color:var(--amber)}
@media(max-width:760px){html[data-theme=dark] .tabs{background:#15231df5;border-top:1px solid var(--line);backdrop-filter:none}}
@media(prefers-reduced-motion:reduce){*{animation:none!important;scroll-behavior:auto!important;transition:none!important}}
.settings-details{margin:0 0 12px;border:1px solid var(--line);border-radius:18px;background:var(--surface);min-width:0;overflow:hidden}.settings-details>summary{list-style:none;padding:17px 18px;font-size:15px;font-weight:750;cursor:pointer;display:flex;align-items:center;justify-content:space-between;color:var(--ink)}.settings-details>summary::-webkit-details-marker{display:none}.settings-details>summary::after{content:"＋";color:var(--green);font-size:18px}.settings-details[open]>summary::after{content:"−"}.settings-details>.oled-studio{margin:0;border:0;border-radius:0;box-shadow:none;padding-top:8px}.setting-inner{padding:0 18px 18px}.setting-grid{align-items:start;gap:12px}.setting-grid>.settings-details{margin:0}.event-filters{display:flex;flex-wrap:wrap;gap:6px;margin-bottom:12px}.event-filters>.btn{flex:1;min-width:65px}.tab.has-events{position:relative}.tab.has-events::after{content:"";position:absolute;right:5px;top:5px;width:7px;height:7px;border-radius:50%;background:#dfad67}.settings-nav{grid-template-columns:1fr auto}.settings-nav .settings-links{justify-content:flex-end}.setting-inner .network-actions a{text-decoration:none}.settings-details .section-head{margin-top:5px}@media(max-width:480px){.settings-nav{grid-template-columns:1fr}.settings-nav .settings-links{justify-content:stretch}.settings-details>summary{padding:15px}.setting-inner{padding:0 14px 14px}}</style>
</head>
<body><main class="app">
<div class="topbar"><div class="brand"><div class="brandmark"><svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.8" stroke-linecap="round" stroke-linejoin="round"><path d="M12 21v-8"/><path d="M12 13C4 13 3 7 4 3c5 0 9 2 8 10Z"/><path d="M12 16c0-6 4-9 9-9 1 6-2 10-9 9Z"/></svg></div><div><h1>Лунный сад</h1><p>Управление оранжереей</p></div></div><div class="connection" id="connection"><i class="dot"></i><span id="wifi">Подключение…</span></div></div>
<section class="overview-strip" aria-label="Сводка состояния">
  <div class="overview-main">
    <span class="overview-mark" aria-hidden="true"><svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.8" stroke-linecap="round" stroke-linejoin="round"><path d="M12 21v-8M12 13C4 13 3 7 4 3c5 0 9 2 8 10ZM12 16c0-6 4-9 9-9 1 6-2 10-9 9Z"/></svg></span>
    <div><span class="overview-overline">Панель управления</span><h2>Освещение растений</h2></div>
  </div>
  <div class="overview-facts">
    <div class="overview-fact"><svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.8" stroke-linecap="round"><circle cx="12" cy="12" r="9"/><path d="M12 7v5l3 2"/></svg><div><small>Время контроллера</small><strong id="clock">--:--:--</strong></div></div>
    <div class="overview-fact"><svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.8" stroke-linecap="round"><path d="M9 18h6m-5 3h4m-6-7a7 7 0 1 1 8 0c-.8.6-1 1.2-1 2H9c0-.8-.2-1.4-1-2Z"/></svg><div><small>Фитолампы</small><strong id="activeLamps">— из 2</strong></div></div>
    <div class="overview-fact"><svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.8" stroke-linecap="round"><path d="M12 3v3m7.1-1.1a9 9 0 1 1-14.2 0"/></svg><div><small>Управление</small><strong id="modeShort">Ожидание…</strong></div></div>
  </div>
</section>
<div class="link-banner" id="linkBanner" role="alert"><span aria-hidden="true">●</span><span>Связь с контроллером потеряна. Показания могут быть устаревшими.</span></div>
<div class="ipline"><span><span class="online-indicator" aria-hidden="true"></span>Локальный адрес контроллера</span><strong id="ip">0.0.0.0</strong></div>
<nav class="tabs" aria-label="Основная навигация">
<button class="tab active" data-page="home"><svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.8"><path d="m3 10 9-7 9 7v10a1 1 0 0 1-1 1h-5v-7H9v7H4a1 1 0 0 1-1-1Z"/></svg>Главная</button>
<button class="tab" data-page="plants"><svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.8"><path d="M12 21v-8M12 13C4 13 3 7 4 3c5 0 9 2 8 10ZM12 16c0-6 4-9 9-9 1 6-2 10-9 9Z"/></svg>Растения</button>
<button class="tab" data-page="schedule"><svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.8"><circle cx="12" cy="12" r="9"/><path d="M12 7v5l3 2"/></svg>Автоматика</button>
<button class="tab" data-page="events"><svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.8"><path d="M18 8a6 6 0 0 0-12 0c0 7-3 7-3 9h18c0-2-3-2-3-9M10 21h4"/></svg>События</button>
<button class="tab" data-page="settings"><svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.8"><circle cx="12" cy="12" r="3"/><path d="M10.3 2h3.4l.6 2.1 1.7.7 1.9-1.1 2.4 2.4-1.1 1.9.7 1.7L22 10.3v3.4l-2.1.6-.7 1.7 1.1 1.9-2.4 2.4-1.9-1.1-1.7.7-.6 2.1h-3.4l-.6-2.1-1.7-.7-1.9 1.1-2.4-2.4 1.1-1.9-.7-1.7L2 13.7v-3.4l2.1-.6.7-1.7-1.1-1.9 2.4-2.4 1.9 1.1 1.7-.7.6-2.1Z"/></svg>Настройки</button>
</nav>
<section id="home" class="page active">
<div class="grid metrics">
<div class="card metric"><div class="metric-icon"><svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.8"><circle cx="12" cy="12" r="4"/><path d="M12 2v2m0 16v2M4.93 4.93l1.42 1.42m11.3 11.3 1.42 1.42M2 12h2m16 0h2M4.93 19.07l1.42-1.42m11.3-11.3 1.42-1.42"/></svg></div><div><div class="metric-label">Освещённость</div><div class="metric-value" id="lux">—</div><div class="metric-note">BH1750 · люкс у датчика</div></div></div>
<div class="card metric"><div class="metric-icon"><svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.8" stroke-linecap="round" stroke-linejoin="round"><path d="M14 14.8V5a3 3 0 0 0-6 0v9.8a5 5 0 1 0 6 0Z"/><path d="M11 12v6"/></svg></div><div><div class="metric-label">Температура</div><div class="metric-value" id="temp">—</div><div class="metric-note">AHT20 · воздух</div></div></div>
<div class="card metric"><div class="metric-icon humidity-icon"><svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.8" stroke-linecap="round" stroke-linejoin="round"><path d="M12 2.7c-3.9 5-7 8.5-7 12.1a7 7 0 0 0 14 0c0-3.6-3.1-7.1-7-12.1Z"/><path d="M8.6 15.1c.2 1.7 1.3 2.8 3 3"/></svg></div><div><div class="metric-label">Влажность воздуха</div><div class="metric-value" id="humidity">—</div><div class="metric-note" id="humidityNote">AHT20 · относительная</div></div></div>
<div class="card metric"><div class="metric-icon"><svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.8"><path d="M3 17c3-4 5-4 8 0s5 4 10-2"/><path d="M3 7h18M5 11h14"/></svg></div><div><div class="metric-label">Атмосферное давление</div><div class="metric-value" id="pressure">—</div><div class="metric-note">BMP280 · если подключён</div></div></div>
</div>

<div class="section-head"><div><h2>Управление освещением</h2><p>Состояние каналов и быстрые команды</p></div></div>
<div class="card master-card"><div class="master-copy"><div class="master-icon"><svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.8"><path d="M12 2v10m7.1-7.1a9 9 0 1 1-14.2 0"/></svg></div><div><strong>Общий режим системы</strong><span id="masterState">Автоматика активна</span></div></div><button id="masterBtn" class="btn danger" onclick="toggleMaster()"><svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round"><circle cx="12" cy="12" r="9"/><path d="M5 19 19 5"/></svg><span id="masterBtnLabel">Остановить обе лампы</span></button></div>
<div class="grid" style="margin-top:13px">
<div class="card lamp-card"><div class="lamp-top"><div class="lamp-name"><div class="lamp-icon"><svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.8"><path d="M9 18h6m-5 3h4m-6-7a7 7 0 1 1 8 0c-.8.6-1 1.2-1 2H9c0-.8-.2-1.4-1-2Z"/></svg></div><div><strong>Фитолампа 1</strong><small>Канал D5 · реле 1</small></div></div><span id="r1" class="state-pill off">ВЫКЛЮЧЕНА</span></div><div id="reason1" class="lamp-reason">Ожидание данных…</div>
<div class="lamp-meta"><span class="lamp-mode" id="lampMode1">Проверяем режим</span><span class="lamp-next" id="lampNext1">—</span></div>
<div class="lamp-runtime"><span>Работа сегодня</span><b id="lampUsed1">—</b></div><div class="lamp-usage-track" aria-hidden="true"><span id="lampFill1"></span></div>
<div class="lamp-actions"><button class="btn" type="button" onclick="relay(1,'ON')"><svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round"><path d="M12 2v10m7.1-7.1a9 9 0 1 1-14.2 0"/></svg><span>Вкл.</span></button><button class="btn light" type="button" onclick="relay(1,'OFF')"><svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round"><circle cx="12" cy="12" r="9"/><path d="M5 19 19 5"/></svg><span>Выкл.</span></button><button class="btn outline" type="button" onclick="relay(1,'AUTO')"><svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round"><path d="M3 12a9 9 0 0 1 15-6l2 2M21 12a9 9 0 0 1-15 6l-2-2M20 3v5h-5M4 21v-5h5"/></svg><span>Авто</span></button></div></div>
<div class="card lamp-card"><div class="lamp-top"><div class="lamp-name"><div class="lamp-icon"><svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.8"><path d="M9 18h6m-5 3h4m-6-7a7 7 0 1 1 8 0c-.8.6-1 1.2-1 2H9c0-.8-.2-1.4-1-2Z"/></svg></div><div><strong>Фитолампа 2</strong><small>Канал D6 · реле 2</small></div></div><span id="r2" class="state-pill off">ВЫКЛЮЧЕНА</span></div><div id="reason2" class="lamp-reason">Ожидание данных…</div>
<div class="lamp-meta"><span class="lamp-mode" id="lampMode2">Проверяем режим</span><span class="lamp-next" id="lampNext2">—</span></div>
<div class="lamp-runtime"><span>Работа сегодня</span><b id="lampUsed2">—</b></div><div class="lamp-usage-track" aria-hidden="true"><span id="lampFill2"></span></div>
<div class="lamp-actions"><button class="btn" type="button" onclick="relay(2,'ON')"><svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round"><path d="M12 2v10m7.1-7.1a9 9 0 1 1-14.2 0"/></svg><span>Вкл.</span></button><button class="btn light" type="button" onclick="relay(2,'OFF')"><svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round"><circle cx="12" cy="12" r="9"/><path d="M5 19 19 5"/></svg><span>Выкл.</span></button><button class="btn outline" type="button" onclick="relay(2,'AUTO')"><svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round"><path d="M3 12a9 9 0 0 1 15-6l2 2M21 12a9 9 0 0 1-15 6l-2-2M20 3v5h-5M4 21v-5h5"/></svg><span>Авто</span></button></div></div>
</div>
<div class="section-head"><div><h2>Световая норма растений</h2><p>Оценка накопленной дозы за текущий день</p></div><button class="btn light small" onclick="showPage('plants')">Мои растения →</button></div>
<div class="card"><div id="homePlants" class="progress-list"><div class="empty">Загружаем список растений…</div></div><p class="hint">Расчёт основан на BH1750 и заданном в настройках вкладе ламп. Это ориентировочная оценка в lx·h, не измерение PPFD или DLI.</p></div>

</section>
<section id="plants" class="page">
<div class="section-head"><div><h2>Мои растения</h2><p>Добавляйте растения и задавайте индивидуальную дневную норму</p></div></div>
<div class="panel"><h2>Растения и свет</h2><p class="panel-intro">Выберите растение в каталоге — рекомендуемые стартовые значения подставятся в форму. Настройки можно изменить перед добавлением.</p>
<div class="plant-catalog" aria-labelledby="catalogHeading">
 <div class="catalog-top"><strong id="catalogHeading">Каталог комнатных растений</strong><span id="catalogCount">Загружаем…</span></div>
 <div class="catalog-search"><svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.8" stroke-linecap="round"><circle cx="10.5" cy="10.5" r="6.5"/><path d="m16 16 5 5"/></svg><input id="catalogSearch" type="search" placeholder="Найти растение, например фикус" autocomplete="off" aria-label="Поиск по каталогу"></div>
 <div class="catalog-filters" role="group" aria-label="Фильтр по требованию к свету"><button type="button" class="catalog-filter selected" data-filter="all">Все</button><button type="button" class="catalog-filter" data-filter="low">Неприхотливые</button><button type="button" class="catalog-filter" data-filter="medium">Умеренный свет</button><button type="button" class="catalog-filter" data-filter="bright">Яркий рассеянный</button><button type="button" class="catalog-filter" data-filter="sun">Много света</button></div>
 <div class="plant-presets" id="plantPresets" role="group" aria-label="Выбор вида растения"></div>
 <button class="catalog-expand" id="catalogExpand" type="button" onclick="toggleCatalogExpanded()">Показать все растения</button>
 <div class="catalog-empty" id="catalogEmpty">Ничего не нашлось. Попробуйте другое название или сбросьте фильтр.</div>
 <p class="catalog-note">В каждой карточке указаны ориентировочная освещённость <b>у листьев (lx)</b> и стартовая суточная цель <b>(lx·h)</b> для примерно 12 часов света. Это не фотосинтетическая доза DLI/PPFD: показатели зависят от спектра лампы, расстояния, сезона и вида растения.</p>
</div>
<div class="plant-entry-panel" id="plantEntry">
 <div class="plant-entry-head"><span aria-hidden="true">✳</span> Добавить в мою оранжерею</div>
 <div class="selected-catalog-info" id="selectedCatalogInfo" hidden><span id="selectedCatalogEmoji" aria-hidden="true">🌿</span><span><strong id="selectedCatalogName"></strong><span id="presetHint">Рекомендация ориентировочная</span></span></div>
 <div class="form"><div class="field"><label for="newName">Название растения</label><input id="newName" maxlength="63" placeholder="Выберите из каталога или введите своё"></div><div class="field"><label for="newGoal">Цель за день, lx·h</label><input id="newGoal" type="number" min="1000" max="2000000" value="84000"></div><div class="field"><label for="newFactor">Коэффициент освещения</label><input id="newFactor" type="number" min="0.2" max="5" step="0.05" value="1"></div><div class="field"><label for="newChannel">К какой лампе относится</label><select id="newChannel"><option value="1">Фитолампа 1</option><option value="2">Фитолампа 2</option></select></div></div>
 <p class="hint">Коэффициент учитывает положение растения относительно BH1750 и лампы. Начните с 1,0. Растение попадёт в расчёт только после нажатия «Добавить».</p>
 <div style="margin-top:14px"><button class="btn" onclick="addPlant()">Добавить растение</button></div>
</div></div>
<div class="section-head"><div><h2>Список растений</h2><p>Редактирование, включение в расчёт и удаление</p></div></div><div id="plantList" class="plant-list"><div class="empty">Загружаем список…</div></div>
</section>
<section id="schedule" class="page">
<div class="section-head"><div><h2>Автоматика и расписание</h2><p>Настройте часы, дни недели и умный досвет для каждой лампы</p></div></div>
<div class="card schedule-card"><div class="schedule-head"><div class="schedule-number">01</div><div><h3>Фитолампа 1</h3><p>Независимый канал освещения</p></div></div><div class="form"><div class="field"><label for="start1">Время включения</label><input id="start1" type="time"></div><div class="field"><label for="end1">Время выключения</label><input id="end1" type="time"></div></div><div class="schedule-divider"></div><div class="field"><label>Дни работы</label><div class="days" id="days1"></div><div class="schedule-presets">
<button type="button" onclick="setDays(1,'all')">Все дни</button><button type="button" onclick="setDays(1,'work')">Будни</button><button type="button" onclick="setDays(1,'weekend')">Выходные</button><button type="button" onclick="setDays(1,'none')">Ни одного</button>
</div></div><div class="field" style="margin-top:14px"><label for="mode1">Режим управления</label><select id="mode1"><option value="0">Умный досвет — учитывать освещённость</option><option value="1">Только расписание — без датчика света</option></select></div><div class="form" style="margin-top:12px"><div class="field"><label for="on1">Включать, если ниже (lx)</label><input id="on1" type="number" min="50" max="30000"></div><div class="field"><label for="off1">Выключать, если выше (lx)</label><input id="off1" type="number" min="51" max="40000"></div><div class="field"><label for="max1">Максимум в день, минут</label><input id="max1" type="number" min="0" max="1440"></div></div><p class="hint">Порог выключения должен быть выше порога включения. Ноль в лимите означает «без ограничения».</p><div style="margin-top:14px"><button class="btn" onclick="saveSchedule(1)">Сохранить лампу 1</button></div></div>
<div class="card schedule-card"><div class="schedule-head"><div class="schedule-number">02</div><div><h3>Фитолампа 2</h3><p>Независимый канал освещения</p></div></div><div class="form"><div class="field"><label for="start2">Время включения</label><input id="start2" type="time"></div><div class="field"><label for="end2">Время выключения</label><input id="end2" type="time"></div></div><div class="schedule-divider"></div><div class="field"><label>Дни работы</label><div class="days" id="days2"></div><div class="schedule-presets">
<button type="button" onclick="setDays(2,'all')">Все дни</button><button type="button" onclick="setDays(2,'work')">Будни</button><button type="button" onclick="setDays(2,'weekend')">Выходные</button><button type="button" onclick="setDays(2,'none')">Ни одного</button>
</div></div><div class="field" style="margin-top:14px"><label for="mode2">Режим управления</label><select id="mode2"><option value="0">Умный досвет — учитывать освещённость</option><option value="1">Только расписание — без датчика света</option></select></div><div class="form" style="margin-top:12px"><div class="field"><label for="on2">Включать, если ниже (lx)</label><input id="on2" type="number" min="50" max="30000"></div><div class="field"><label for="off2">Выключать, если выше (lx)</label><input id="off2" type="number" min="51" max="40000"></div><div class="field"><label for="max2">Максимум в день, минут</label><input id="max2" type="number" min="0" max="1440"></div></div><p class="hint">Порог выключения должен быть выше порога включения. Ноль в лимите означает «без ограничения».</p><div style="margin-top:14px"><button class="btn" onclick="saveSchedule(2)">Сохранить лампу 2</button><button class="btn light" style="margin-left:8px" onclick="copySchedule(1,2)">Копировать с лампы 1</button></div></div>
<div class="info-note"><svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.8"><circle cx="12" cy="12" r="9"/><path d="M12 11v5m0-8h.01"/></svg><span>Если не выбран ни один день, автоматическое расписание отключено. Если время включения совпадает со временем выключения, выбранная лампа работает весь указанный день. Интервал через полночь поддерживается. Ручное включение действует до ближайшего события расписания или до команды «Авто».</span></div>
</section>
<section id="events" class="page"><div class="section-head"><div><h2>События</h2><p>Текущие предупреждения и ошибки команд этой сессии</p></div></div><details class="alerts-panel" id="alertsPanel" open>
 <summary><span class="alerts-title"><span class="alert-icon-wrap" aria-hidden="true"><svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.8" stroke-linecap="round"><path d="M18 8a6 6 0 0 0-12 0c0 7-3 7-3 9h18c0-2-3-2-3-9M10 21h4"/></svg></span><span><strong>Центр уведомлений</strong><small id="alertsSubtitle">Проверяем состояние…</small></span></span><span class="alerts-count" id="alertsCount" aria-label="Количество предупреждений">—</span><span class="alert-chevron" aria-hidden="true">⌄</span></summary>
 <div class="alerts-content"><div class="event-filters" role="group" aria-label="Фильтр событий"><button type="button" class="btn light selected-theme" data-event="all" onclick="filterEvents('all')">Все</button><button type="button" class="btn light" data-event="danger" onclick="filterEvents('danger')">Ошибки</button><button type="button" class="btn light" data-event="warning" onclick="filterEvents('warning')">Важное</button><button type="button" class="btn light" data-event="info" onclick="filterEvents('info')">Система</button></div><div id="alertsList" class="alerts-list" aria-live="polite"><div class="alert-item info">Получаем состояние контроллера…</div></div><p class="hint alert-disclaimer">Показываются текущие предупреждения и ошибки команд этой сессии. Реле не имеют датчика обратной связи: фактическое включение лампы нужно проверять отдельно.</p></div>
</details></section>
<section id="settings" class="page">
<div class="section-head"><div><h2>Настройки</h2><p>Экран, расчёт освещения, часы и подключение</p></div></div>
<div class="card settings-nav"><div><strong>Оформление</strong><p class="hint">Тема сохраняется в этом браузере</p></div><div class="theme-options"><button type="button" class="btn outline" id="darkTheme" onclick="setTheme('dark')">Тёмная</button><button type="button" class="btn outline" id="lightTheme" onclick="setTheme('light')">Зелёная</button></div><div class="settings-links"><button class="btn light" type="button" onclick="showPage('schedule')">Расписание</button></div></div>
<!-- Экран вынесен отдельно, чтобы предпросмотр был одинаково удобен на телефоне и ПК. -->
<details class="settings-details" open><summary>Экран OLED</summary><section class="oled-studio" aria-labelledby="oledHeading">
  <div class="oled-header">
    <div class="oled-heading"><span class="oled-heading-icon" aria-hidden="true"><svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.7" stroke-linecap="round" stroke-linejoin="round"><rect x="2.5" y="4.5" width="19" height="14" rx="2.8"/><path d="M8 21h8M12 18.5V21M6.5 9h6M6.5 12h11"/></svg></span><div><h3 id="oledHeading">OLED-дисплей <span class="oled-spec" id="oledSpec">128 × 32</span></h3><p>Изображение, яркость и поведение экрана</p></div></div>
    <span class="oled-connect" id="oledConnection"><span class="oled-status-dot"></span>Проверяем</span>
  </div>
  <div class="oled-layout">
    <div class="oled-preview-area">
      <div class="oled-device"><div class="oled-screen" id="oledPreview" role="img" aria-label="Схематичный предпросмотр OLED-дисплея"><div class="oled-screen-time" id="oledPreviewTime">--:--</div><div class="oled-screen-ip" id="oledPreviewIP">IP: NO WIFI</div><div class="oled-screen-bottom" id="oledPreviewBottom">LIGHTS OFF</div><div class="oled-screen-bottom" id="oledPreviewExtra" hidden></div></div></div>
      <p class="oled-preview-note">Предпросмотр приблизительный. На физическом экране текст монохромный.</p>
      <button class="btn outline oled-wake" type="button" id="wakeOledBtn" onclick="wakeOLED()"><svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.8" stroke-linecap="round" stroke-linejoin="round"><path d="M12 2v10m7.1-7.1a9 9 0 1 1-14.2 0"/></svg>Пробудить дисплей</button>
    </div>
    <div class="oled-controls"><div class="form oled-hardware"><div class="field"><label for="oledSize">Размер дисплея</label><select id="oledSize"><option value="0">SSD1306 · 128 × 32</option><option value="1">SSD1306 · 128 × 64</option><option value="2">Без дисплея</option></select></div><div class="field"><label for="oledAddress">Адрес I²C</label><select id="oledAddress"><option value="0">Автоматически</option><option value="1">0x3C</option><option value="2">0x3D</option></select></div></div><p class="hint">Размер выбирается вручную: адрес I²C не определяет разрешение. После сохранения дисплей переинициализируется.</p>
      <div class="oled-control-label"><div><strong>Яркость дисплея</strong><p>Контрастность OLED, от мягкой до яркой</p></div><output id="brightnessReadout" for="brightness">180 / 255</output></div>
      <input id="brightness" class="oled-slider" type="range" min="1" max="255" step="1" value="180" aria-label="Яркость OLED">
      <div class="oled-presets"><button type="button" class="oled-preset" onclick="setOledBrightness(32)">Ночная</button><button type="button" class="oled-preset" onclick="setOledBrightness(140)">Комфортная</button><button type="button" class="oled-preset" onclick="setOledBrightness(240)">Яркая</button></div>
      <div class="oled-divider"></div>
      <label class="oled-switch-row" for="countdown"><span><strong>Обратный отсчёт</strong><small>До завершения работы ламп, когда расчёт возможен</small></span><span class="oled-switch"><input type="checkbox" id="countdown" role="switch"><span class="oled-switch-track"></span></span></label>
      <label class="oled-switch-row" for="splash"><span><strong>Заставка при включении</strong><small>Показывать «LUNNY SAD» при запуске контроллера</small></span><span class="oled-switch"><input type="checkbox" id="splash" role="switch"><span class="oled-switch-track"></span></span></label>
      <div class="advanced-oled">
        <h4>Информационные экраны</h4>
        <div class="form">
          <div class="field"><label for="oledPageMode">Что показывать</label><select id="oledPageMode"><option value="0">Часы и лампы</option><option value="1">Освещённость</option><option value="2">Температура и климат</option><option value="3">Чередовать экраны</option></select></div>
          <div class="field"><label for="oledRotateSeconds">Интервал смены</label><select id="oledRotateSeconds"><option value="4">4 секунды</option><option value="7">7 секунд</option><option value="10">10 секунд</option><option value="15">15 секунд</option><option value="30">30 секунд</option></select></div>
          <div class="field"><label for="oledSleepMinutes">Выключать экран через</label><select id="oledSleepMinutes"><option value="0">Никогда</option><option value="1">1 минуту</option><option value="5">5 минут</option><option value="15">15 минут</option><option value="30">30 минут</option><option value="60">1 час</option><option value="120">2 часа</option></select></div>
        </div>
        <p class="hint">При отключении дисплея реле продолжают работать. Включите дисплей кнопкой «Пробудить» в панели.</p>
        <label class="oled-switch-row oled-night-row" for="oledNightEnabled"><span><strong>Ночной режим OLED</strong><small>Автоматически уменьшать яркость по часам DS3231</small></span><span class="oled-switch"><input type="checkbox" id="oledNightEnabled" role="switch"><span class="oled-switch-track"></span></span></label>
        <div class="form" id="oledNightControls">
          <div class="field"><label for="oledNightStart">С какого часа</label><select id="oledNightStart"></select></div>
          <div class="field"><label for="oledNightEnd">До какого часа</label><select id="oledNightEnd"></select></div>
          <div class="field"><label for="oledNightBrightness">Ночная яркость (1–255)</label><input id="oledNightBrightness" type="number" min="1" max="255" value="24"></div>
        </div>
        <p class="hint">Если начальный и конечный часы совпадают, приглушение не включается. При неисправности RTC используется обычная яркость.</p>
        <div class="oled-advanced-status"><span id="oledPageStatus">Главный экран</span><span id="oledAwakeStatus">Экран включён</span></div>
      </div>
      <div class="oled-save-row"><span class="oled-save-hint">Изменения применяются после сохранения</span><button class="btn oled-save-btn" type="button" onclick="saveOled()"><svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.8" stroke-linecap="round" stroke-linejoin="round"><path d="M20 7 10 17l-5-5"/></svg>Сохранить экран</button></div>
    </div>
  </div>
</section></details>
<div class="setting-grid">
<details class="settings-details"><summary>Модель освещения</summary><div class="setting-inner"><p class="desc">Поправка на естественный свет и вклад фитоламп</p><div class="field"><label for="ambient">Доля естественного света от BH1750 (%)</label><input id="ambient" type="number" min="0" max="100"></div><div class="form" style="margin-top:9px"><div class="field"><label for="lamp1">Вклад лампы 1 (lx)</label><input id="lamp1" type="number" min="0" max="30000"></div><div class="field"><label for="lamp2">Вклад лампы 2 (lx)</label><input id="lamp2" type="number" min="0" max="30000"></div></div><p class="hint">Если датчик не видит фитолампу, задайте её примерный вклад на уровне листьев.</p><div class="setting-actions"><button class="btn" onclick="saveLightModel()">Сохранить модель</button></div></div></details>
<details class="settings-details"><summary>Дата и время</summary><div class="setting-inner"><p class="desc">Часы реального времени DS3231</p><div class="field"><label for="manualTime">Установить дату и время</label><input id="manualTime" type="datetime-local"></div><div class="setting-actions"><button class="btn light" onclick="setTime()">Установить часы</button></div><div class="field" style="margin-top:15px"><label for="tz">Часовой пояс</label><select id="tz"><option value="CET-1CEST,M3.5.0/2,M10.5.0/3">Центральная Европа</option><option value="GMT0BST,M3.5.0/1,M10.5.0">Лондон</option><option value="EET-2EEST,M3.5.0/3,M10.5.0/4">Восточная Европа</option><option value="MSK-3">Москва</option><option value="UTC0">UTC</option></select></div><div class="setting-actions"><button class="btn light" onclick="saveTimezone()">Сохранить часовой пояс</button></div></div></details>
<details class="settings-details"><summary>Сеть Wi-Fi</summary><div class="setting-inner"><p class="desc">Домашняя сеть или автономная работа</p><div class="network-summary"><div><small>Состояние</small><strong id="networkInfo">Получаем данные…</strong></div><div><small>Сеть</small><strong id="networkName">—</strong></div><div class="network-ip"><small>IP-адрес</small><strong id="networkAddress">—</strong></div></div><div class="network-actions"><a class="btn" href="/setup">Изменить сеть</a></div></div></details>
<details class="settings-details"><summary>Обновление прошивки</summary><div class="setting-inner"><p class="desc">Новая прошивка без USB-кабеля</p><div class="version-line"><span>Текущая версия</span><strong>17.0 beta</strong></div><a class="btn" href="/update">Обновление прошивки</a></div></details>
</div><details class="settings-details"><summary>Система и диагностика</summary><div class="setting-inner"><div class="section-head"><div><h2>Система и датчики</h2><p>Диагностика подключения и памяти</p></div></div>
<div class="sensor-detail" id="sensorDetail"><span>BH1750 · получаем измерения…</span></div>
<div class="card"><div id="health" class="health-list"><div class="empty">Проверяем состояние контроллера…</div></div></div><div class="setting-actions"><button class="btn outline" onclick="reboot()">Перезагрузить контроллер</button></div></div></details><p class="footnote">Лунный сад · локальная панель управления ESP8266</p>
</section>
</main><div id="toast" class="toast" role="status" aria-live="polite"></div>

<script>
const $=id=>document.getElementById(id);function setTheme(theme){document.documentElement.dataset.theme=theme;try{localStorage.setItem('lunny-theme',theme)}catch(e){}for(const t of ['dark','light']){const b=$(t+'Theme');if(b){b.classList.toggle('selected-theme',t===theme);b.setAttribute('aria-pressed',String(t===theme))}}}setTheme(document.documentElement.dataset.theme||'dark');let state=null,busy=false,refreshTimer=null,controllerConnected=false,actionPending=false;const dirtyControls=new Set(),dirtyPlants=new Set();
const commandErrors=[];let eventFilter='all';function filterEvents(kind){eventFilter=kind;document.querySelectorAll('[data-event]').forEach(b=>{b.classList.toggle('selected-theme',b.dataset.event===kind);b.setAttribute('aria-pressed',String(b.dataset.event===kind))});renderAlerts()}
const days=['Вс','Пн','Вт','Ср','Чт','Пт','Сб'];
const notify=(m,e=false)=>{const t=$('toast');t.textContent=m;t.classList.toggle('error',e);t.classList.add('show');clearTimeout(notify.timer);notify.timer=setTimeout(()=>t.classList.remove('show'),3200);if(e){commandErrors.unshift({message:String(m),time:new Date().toLocaleTimeString('ru-RU',{hour:'2-digit',minute:'2-digit'})});commandErrors.length=Math.min(4,commandErrors.length);renderAlerts()}};
let requestQueue=Promise.resolve();
const req=(path,data)=>{const run=async()=>{const controller=new AbortController(),timeout=setTimeout(()=>controller.abort(),9000);try{const r=await fetch(path,{method:data?'POST':'GET',headers:data?{'Content-Type':'application/x-www-form-urlencoded'}:{},body:data?new URLSearchParams(data):undefined,cache:'no-store',signal:controller.signal});const t=await r.text();if(!r.ok)throw Error(t||('HTTP '+r.status));return t}catch(e){if(e.name==='AbortError')throw Error('Контроллер не ответил за 9 секунд');throw e}finally{clearTimeout(timeout)}};const task=requestQueue.then(run,run);requestQueue=task.then(()=>undefined,()=>undefined);return task};
const safe=s=>String(s??'').replace(/[&<>"']/g,c=>({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;',"'":'&#39;'}[c]));
let catalogReady=false;
function showPage(id){if(!$(id))return;if(id==='plants'&&!catalogReady){renderPlantCatalog();catalogReady=true;}document.querySelectorAll('.page').forEach(x=>x.classList.toggle('active',x.id===id));document.querySelectorAll('.tab').forEach(x=>{const active=x.dataset.page===id;x.classList.toggle('active',active);x.setAttribute('aria-current',active?'page':'false')});window.scrollTo({top:0,behavior:'smooth'});}
document.querySelectorAll('.tab').forEach(b=>b.addEventListener('click',()=>showPage(b.dataset.page)));
function buildDays(){[1,2].forEach(ch=>{$('days'+ch).innerHTML=[1,2,3,4,5,6,0].map(i=>`<label><input type="checkbox" id="day${ch}_${i}" value="${i}" aria-label="${days[i]}" checked><span>${days[i]}</span></label>`).join('')})}
function setIfIdle(id,v){const el=$(id);if(el&&document.activeElement!==el&&!dirtyControls.has(id))el.value=v}
function healthItem(title,ok,detail){return `<div class="health-item ${ok===null?'warn':ok?'':'bad'}"><span class="health-icon">${ok===null?'·':ok?'✓':'!'}</span><span><b>${safe(title)}</b>${safe(detail)}</span></div>`}
function renderPlants(){if(!state)return;const sorted=[...(state.plants||[])].sort((a,b)=>a.name.localeCompare(b.name,'ru'));const active=sorted.filter(p=>p.active);const home=active.map(p=>{const pct=Math.min(100,Math.max(0,Number(p.percent)||0));return `<div class="progress-row"><strong>${plantIcon(p.name)} ${safe(p.name)} <small>· лампа ${p.channel}</small></strong><small>${pct}%</small><div class="bar"><i style="width:${pct}%"></i></div><small>${Math.round(p.dose).toLocaleString('ru-RU')} / ${Number(p.goal).toLocaleString('ru-RU')} lx·h</small><small>${pct>=100?'Норма выполнена':`Осталось ${Math.max(0,Math.round(Number(p.goal)-Number(p.dose))).toLocaleString('ru-RU')} lx·h`}</small></div>`}).join('');$('homePlants').innerHTML=home||'<div class="empty">🌱 Пока нет активных растений. Добавьте первое растение в разделе «Растения».</div>';
if($('plantList').contains(document.activeElement))return;if(dirtyPlants.size)return; $('plantList').innerHTML=sorted.length?sorted.map(p=>{const pct=Math.min(100,Math.max(0,Number(p.percent)||0));return `<article class="plant" data-plant-id="${p.id}"><div class="plant-head"><b>${plantIcon(p.name)} ${safe(p.name)}</b><span class="plant-badge">${p.active?'В расчёте':'Отключено'}</span></div><div class="progress-row" style="margin-bottom:12px"><small>${Math.round(p.dose).toLocaleString('ru-RU')} / ${Number(p.goal).toLocaleString('ru-RU')} lx·h</small><small>${pct}%</small><div class="bar"><i style="width:${pct}%"></i></div></div><div class="form"><div class="field"><label>Название</label><input id="pn${p.id}" class="input" value="${safe(p.name)}" maxlength="63"></div><div class="field"><label>Норма, lx·h</label><input id="pg${p.id}" class="input" type="number" min="1000" max="2000000" value="${p.goal}"></div><div class="field"><label>Коэффициент</label><input id="pf${p.id}" class="input" type="number" min="0.2" max="5" step="0.05" value="${p.factor}"></div><div class="field"><label>Лампа</label><select id="pc${p.id}" class="input"><option value="1" ${p.channel===1?'selected':''}>Фитолампа 1</option><option value="2" ${p.channel===2?'selected':''}>Фитолампа 2</option></select></div><div class="field"><label>Учитывать растение</label><select id="pa${p.id}" class="input"><option value="1" ${p.active?'selected':''}>Да</option><option value="0" ${!p.active?'selected':''}>Нет</option></select></div></div><div class="plant-actions"><button class="btn small" onclick="editPlant(${p.id})">Сохранить</button><button class="btn danger small" onclick="deletePlant(${p.id})">Удалить</button></div></article>`}).join(''):'<div class="empty">🌱 Список пока пуст. Добавьте растение выше — здесь появятся его настройки и прогресс.</div>'}
function render(){if(!state)return;const wifiOK=state.wifi==='HOME'||state.wifi==='HOME+NET'||state.wifi==='AP';
$('ip').textContent=state.ip||'—';$('wifi').textContent=({AP:'Автономно',HOME:'Локальная сеть','HOME+NET':'Wi-Fi + Интернет',OFFLINE:'Нет связи'}[state.wifi]||'Нет данных');$('connection').classList.toggle('online',wifiOK);$('connection').classList.toggle('offline',state.wifi==='OFFLINE');$('clock').textContent=state.rtc?state.time:'Нет времени';$('activeLamps').textContent=Number(!!state.r1)+Number(!!state.r2)+' из 2';$('modeShort').textContent=state.allLightsPaused?'Пауза':state.rtc?'Автоматика':'Нет времени';
$('lux').textContent=state.sensor?Math.round(state.lux).toLocaleString('ru-RU')+' lx':'Нет данных';$('temp').textContent=state.ahtOK&&state.ahtDataValid?Number(state.airTemp).toFixed(1)+' °C':'—';$('humidity').textContent=state.ahtOK&&state.ahtDataValid?Number(state.airHumidity).toFixed(0)+' %':'—';$('humidityNote').textContent=state.ahtOK?(state.ahtDataValid?'AHT20 · относительная':'Нет свежих данных'):'AHT20 не подключён';$('pressure').textContent=state.bmpOK&&state.bmpDataValid?Number(state.pressure).toFixed(0)+' hPa':'—';
[1,2].forEach(ch=>{const on=!!state['r'+ch];$('r'+ch).textContent=on?'ВКЛЮЧЕНА':'ВЫКЛЮЧЕНА';$('r'+ch).className='state-pill '+(on?'on':'off');$('reason'+ch).textContent=state['reason'+ch]||'Причина переключения не указана';
 const manual=!!state['manual'+ch],manualOn=!!state['manualOn'+ch],mode=state['mode'+ch];
 $('lampMode'+ch).textContent=manual?(manualOn?'Ручной · вкл.':'Ручной · выкл.'):(mode==='SCHEDULE'?'По расписанию':'Умный досвет');
 $('lampNext'+ch).textContent=nextScheduleLabel(ch);
 const used=Math.max(0,Number(state['usedMin'+ch])||0),cap=Math.max(0,Number(state['maxMin'+ch])||0);
 $('lampUsed'+ch).textContent=used+' / '+(cap||'∞')+' мин';
 $('lampFill'+ch).style.width=(cap?Math.min(100,Math.round(used/cap*100)):0)+'%';
 const buttons=document.querySelectorAll('.lamp-card:nth-child('+ch+') .lamp-actions button');
 buttons.forEach((b,i)=>b.classList.toggle('cmd-active',i<3&&(manual?(manualOn?i===0:i===1):i===2)));});
const paused=!!state.allLightsPaused;$('masterBtnLabel').textContent=paused?'Вернуть автоматику':'Остановить обе лампы';$('masterBtn').className='btn '+(paused?'':'danger');$('masterState').textContent=paused?'Лампы остановлены вручную до следующего дня':'Автоматическое управление активно';
const health=[];health.push(healthItem('Часы DS3231',!!state.rtc,state.rtc?'Время корректно':'Нет корректного времени'));const age=Number(state.sensorAge),err=Number(state.sensorErrors)||0;
 const sensorFresh=!!state.sensor&&Number.isFinite(age)&&age<=5;
 health.push(healthItem('Датчик света BH1750',sensorFresh,sensorFresh?`Измерение ${age} с назад · ошибок: ${err}`:`Измерение устарело · ошибок: ${err}`));
 const detail=$('sensorDetail');detail.className='sensor-detail '+(sensorFresh?(err?'warning':''):'bad');
 detail.innerHTML='<span><strong>BH1750 · '+(sensorFresh?'данные актуальны':'нет актуальных данных')+'</strong></span><span>Последнее измерение: '+(age<999999?age+' с назад':'нет данных')+' · Ошибок: '+err+'</span>';health.push(healthItem('OLED-дисплей',!!state.oled,state.oled?'Подключён · ошибок I²C: '+Number(state.oledI2cErrors||0):'Не обнаружен'));health.push(healthItem('Wi-Fi',wifiOK,state.wifi==='HOME+NET'?'Подключён, интернет доступен':state.wifi==='HOME'?'Домашняя сеть · интернет не подтверждён':state.wifi==='AP'?'Собственная точка доступа · автономно':'Нет подключения'));health.push(healthItem('Датчик давления BMP280',!!(state.bmpOK&&state.bmpDataValid),state.bmpOK?'BMP280 · данные доступны':'BMP280 не подключён'));health.push(healthItem('Климатический датчик',!!(state.ahtOK&&state.ahtDataValid),state.ahtOK?'AHT20 · данные доступны':'AHT20 не подключён'));health.push(healthItem('Свободная память',Number(state.freeHeap)>12000,`${Number(state.freeHeap||0).toLocaleString('ru-RU')} байт · минимум ${Number(state.minFreeHeap||0).toLocaleString('ru-RU')}`));$('health').innerHTML=health.join('');$('networkInfo').textContent=({AP:'Локальный режим',HOME:'Подключено','HOME+NET':'Подключено',OFFLINE:'Нет связи'}[state.wifi]||'—');$('networkName').textContent=state.wifi==='AP'?'LUNNY-SAD':state.ssid||'—';$('networkAddress').textContent=state.ip||'—';
renderPlants();setIfIdle('tz',state.tz);
[1,2].forEach(ch=>{$('days'+ch).querySelectorAll('input').forEach(x=>{if(document.activeElement!==x&&!dirtyControls.has('days'+ch))x.checked=!!(Number(state['days'+ch])&(1<<Number(x.value)))});setIfIdle('start'+ch,state['start'+ch]);setIfIdle('end'+ch,state['end'+ch]);setIfIdle('mode'+ch,state['modeSmart'+ch]?'0':'1');setIfIdle('on'+ch,state['luxOn'+ch]);setIfIdle('off'+ch,state['luxOff'+ch]);setIfIdle('max'+ch,state['maxMin'+ch]);});
['oledSize','oledAddress','countdown','brightness','splash','oledPageMode','oledRotateSeconds','oledSleepMinutes','oledNightEnabled','oledNightBrightness','oledNightStart','oledNightEnd','ambient','lamp1','lamp2'].forEach(id=>{const v={oledSize:state.oledSize??0,oledAddress:state.oledAddress??0,countdown:Number(state.oledCountdown)===1,brightness:state.oledBrightness,splash:Number(state.oledSplash)===1,oledPageMode:state.oledPageMode,oledRotateSeconds:state.oledRotateSeconds,oledSleepMinutes:state.oledSleepMinutes,oledNightEnabled:Number(state.oledNightEnabled)===1,oledNightBrightness:state.oledNightBrightness,oledNightStart:state.oledNightStart,oledNightEnd:state.oledNightEnd,ambient:state.ambientPercent,lamp1:state.lampLux1,lamp2:state.lampLux2}[id];if(document.activeElement!==$(id)&&!dirtyControls.has(id)){if(id==='countdown'||id==='splash'||id==='oledNightEnabled')$(id).checked=!!v;else $(id).value=v;}});updateOledPreview();const status=$('oledConnection');status.className='oled-connect '+(state.oled?'ready':'error');status.innerHTML='<span class="oled-status-dot"></span>'+(Number(state.oledSize)===2?'Отключён':state.oled?'Подключён':'Не найден');$('wakeOledBtn').disabled=!state.oled;$('oledAwakeStatus').textContent=!state.oledAwake?'Экран спит':state.oledNightActive?'Ночная яркость':'Экран включён';renderAlerts();
}
async function refresh(){if(busy)return;busy=true;$('connection').classList.add('refreshing');try{state=JSON.parse(await req('/api/status'));controllerConnected=true;$('linkBanner').classList.remove('show');render()}catch(e){controllerConnected=false;$('linkBanner').classList.add('show');$('wifi').textContent='Нет связи с контроллером';$('connection').classList.remove('online');$('connection').classList.add('offline');$('modeShort').textContent='Нет связи';renderAlerts()}finally{busy=false;$('connection').classList.remove('refreshing');clearTimeout(refreshTimer);refreshTimer=setTimeout(refresh,document.hidden?15000:8000)}}
async function relay(ch,cmd){try{await req('/api/relay',{ch,state:cmd});await refreshNow();notify(cmd==='AUTO'?'Автоматический режим включён':cmd==='ON'?'Команда включения отправлена':'Команда выключения отправлена')}catch(e){notify(e.message,true)}}
async function refreshNow(){try{state=JSON.parse(await req('/api/status'));controllerConnected=true;$('linkBanner').classList.remove('show');render()}catch(e){controllerConnected=false;$('linkBanner').classList.add('show');$('connection').classList.add('offline');throw e}}
async function toggleMaster(){if(!state)return;const action=state.allLightsPaused?'RESUME':'OFF';if(!confirm(action==='OFF'?'Выключить обе лампы и приостановить автоматику до следующего дня?':'Снять блокировку и вернуть автоматическое управление лампами?'))return;try{await req('/api/lights',{state:action});await refreshNow();notify('Общий режим обновлён')}catch(e){notify(e.message,true)}}
async function addPlant(){const data={name:$('newName').value.trim(),goal:$('newGoal').value,factor:$('newFactor').value,channel:$('newChannel').value};if(!data.name){notify('Введите название растения',true);return}if(!Number.isFinite(Number(data.goal))||!Number.isFinite(Number(data.factor))||Number(data.goal)<1000||Number(data.goal)>2000000||Number(data.factor)<.2||Number(data.factor)>5){notify('Проверьте норму и коэффициент',true);return}try{await req('/api/plant/add',data);$('newName').value='';selectedPreset='';$('selectedCatalogInfo').hidden=true;renderPlantCatalog();await refreshNow();notify('Растение добавлено')}catch(e){notify(e.message,true)}}
async function editPlant(id){const goal=Number($('pg'+id).value),factor=Number($('pf'+id).value);if(!$('pn'+id).value.trim()||!$('pg'+id).value||!$('pf'+id).value||!Number.isFinite(goal)||!Number.isFinite(factor)||goal<1000||goal>2000000||factor<.2||factor>5){notify('Проверьте название, норму и коэффициент',true);return}try{await req('/api/plant/edit',{id,name:$('pn'+id).value,goal:$('pg'+id).value,factor:$('pf'+id).value,channel:$('pc'+id).value,active:$('pa'+id).value});dirtyPlants.delete(Number(id));await refreshNow();notify('Изменения сохранены')}catch(e){notify(e.message,true)}}
async function deletePlant(id){if(!confirm('Удалить это растение и его накопленную дозу за сегодня?'))return;try{await req('/api/plant/delete',{id});dirtyPlants.delete(Number(id));document.querySelector('[data-plant-id="'+id+'"]')?.remove();await refreshNow();notify('Растение удалено')}catch(e){notify(e.message,true)}}
function setDays(ch,pattern){const mask=pattern==='all'?127:pattern==='work'?62:pattern==='weekend'?65:0; // Mon-Fri: 1..5, Sun+Sat: 0+6
 $('days'+ch).querySelectorAll('input').forEach(x=>x.checked=!!(mask&(1<<Number(x.value))));dirtyControls.add('days'+ch);
}
function copySchedule(from,to){
 for(const k of ['start','end','mode','on','off','max']){$(k+to).value=$(k+from).value;dirtyControls.add(k+to)}
 const mask=[...$('days'+from).querySelectorAll('input')].reduce((m,x)=>m|(x.checked?1<<Number(x.value):0),0);
 $('days'+to).querySelectorAll('input').forEach(x=>x.checked=!!(mask&(1<<Number(x.value))));dirtyControls.add('days'+to);
 notify('Настройки скопированы. Нажмите «Сохранить лампу '+to+'»');
}
function nextScheduleLabel(ch){
 if(!state?.rtc)return 'Нет времени RTC';
 const start=String(state['start'+ch]||''),end=String(state['end'+ch]||''),mask=Number(state['days'+ch])||0;
 if(!/^\d{2}:\d{2}$/.test(start)||!/^\d{2}:\d{2}$/.test(end)||!mask)return 'Нет расписания';
 if(start===end)return 'Круглосуточный интервал';
 const [h,m]=String(state.time||'00:00').split(':').map(Number),now=h*60+m,weekday=Number(state.weekday)||0;
 const a=Number(start.slice(0,2))*60+Number(start.slice(3)),b=Number(end.slice(0,2))*60+Number(end.slice(3));
 let best=null;
 for(let d=-1;d<8;d++){
  const day=(weekday+d+7)%7;if(!(mask&(1<<day)))continue;
  for(const item of [{at:d*1440+a,label:'Вкл.',time:start},{at:d*1440+b+(b<=a?1440:0),label:'Выкл.',time:end}]){
   if(item.at>now&&(!best||item.at<best.at))best=item;
  }
 }
 if(!best)return 'Нет ближайших событий';
 const delta=Math.floor(best.at/1440);const when=delta===0?'Сегодня':delta===1?'Завтра':days[(weekday+delta)%7];
 return 'Расписание · '+when+' '+best.time+(best.label==='Вкл.'?' (начало)':' (конец)');
}
async function saveSchedule(ch){
 let mask=0;$('days'+ch).querySelectorAll('input').forEach(x=>{if(x.checked)mask|=1<<Number(x.value)});
 // An empty week is a valid disabled automatic schedule.
 const start=$('start'+ch).value,end=$('end'+ch).value,on=Number($('on'+ch).value),off=Number($('off'+ch).value),max=Number($('max'+ch).value),mode=Number($('mode'+ch).value);
 if(!(start&&end&&$('on'+ch).value&&$('off'+ch).value&&$('max'+ch).value&&Number.isInteger(on)&&Number.isInteger(off)&&Number.isInteger(max)&&on>=50&&on<=30000&&off>on&&off<=40000&&max>=0&&max<=1440)){
  notify('Проверьте время, пороги света и дневной лимит',true);return
 }
 try{await req('/api/schedule',{ch,start,end,days:mask,luxOn:on,luxOff:off,maxMinutes:max,mode});['days','start','end','mode','on','off','max'].forEach(k=>dirtyControls.delete(k+ch));await refreshNow();notify('Расписание лампы '+ch+' сохранено')}catch(e){notify(e.message,true)}
}
async function saveOled(){
 const b=Number($('brightness').value),nightB=Number($('oledNightBrightness').value);
 const page=Number($('oledPageMode').value),rotate=Number($('oledRotateSeconds').value),sleep=Number($('oledSleepMinutes').value);
 const nightStart=Number($('oledNightStart').value),nightEnd=Number($('oledNightEnd').value);
 if(!Number.isInteger(b)||b<1||b>255||!Number.isInteger(nightB)||nightB<1||nightB>255||!Number.isInteger(nightStart)||nightStart<0||nightStart>23||!Number.isInteger(nightEnd)||nightEnd<0||nightEnd>23){notify('Проверьте яркость и часы ночного режима',true);return}
 const data={size:Number($('oledSize').value),address:Number($('oledAddress').value),countdown:$('countdown').checked?1:0,brightness:b,splash:$('splash').checked?1:0,pageMode:page,rotateSeconds:rotate,sleepMinutes:sleep,nightEnabled:$('oledNightEnabled').checked?1:0,nightBrightness:nightB,nightStart,nightEnd};
 try{await req('/api/oled',data);['oledSize','oledAddress','brightness','countdown','splash','oledPageMode','oledRotateSeconds','oledSleepMinutes','oledNightEnabled','oledNightBrightness','oledNightStart','oledNightEnd'].forEach(id=>dirtyControls.delete(id));await refreshNow();notify('Настройки OLED сохранены')}catch(e){notify(e.message,true)}
}
async function saveLightModel(){const a=Number($('ambient').value),l1=Number($('lamp1').value),l2=Number($('lamp2').value);if(![$('ambient').value,$('lamp1').value,$('lamp2').value].every(Boolean)||![a,l1,l2].every(Number.isFinite)||a<0||a>100||l1<0||l1>30000||l2<0||l2>30000){notify('Проверьте значения модели освещения',true);return}try{await req('/api/light-estimate',{ambientPercent:a,lampLux1:l1,lampLux2:l2});['ambient','lamp1','lamp2'].forEach(id=>dirtyControls.delete(id));await refreshNow();notify('Модель освещения сохранена')}catch(e){notify(e.message,true)}}
async function setTime(){const v=$('manualTime').value;if(!v||!Number.isFinite(new Date(v).getTime())){notify('Укажите корректную дату и время',true);return}try{await req('/api/clock',{local:v+':00'});notify('Команда установки времени принята');setTimeout(refreshNow,1000)}catch(e){notify(e.message,true)}}
async function saveTimezone(){const v=$('tz').value;try{await req('/api/timezone',{tz:v});dirtyControls.delete('tz');notify('Часовой пояс сохранён')}catch(e){notify(e.message,true)}}
async function reboot(){if(!confirm('Перезагрузить контроллер? Управление на несколько секунд станет недоступно.'))return;try{await req('/api/reboot',{});notify('Контроллер перезагружается')}catch(e){notify('Связь прервана — контроллер может перезагружаться')}}

/* v14 — live warnings: state-derived, not a durable event log. */
function renderAlerts(){
 const alerts=[];
 const add=(kind,title,desc)=>alerts.push({kind,title,desc});
 if(!controllerConnected||!state){add('danger','Нет связи с контроллером','Команды недоступны, последние показания могли устареть.');}
 else{
  if(!state.rtc)add('danger','Часы DS3231 не готовы','Проверьте подключение и установите дату/время; расписание требует корректного RTC.');
  if(!state.sensor||Number(state.sensorAge)>5)add('danger','Нет актуальных измерений BH1750','Умный досвет блокируется при отсутствии актуальных показаний.');
  if(state.allLightsPaused)add('warning','Общая пауза освещения','Обе лампы отключены общей командой до снятия блокировки или наступления следующего дня.');
  for(let ch=1;ch<=2;ch++){
   const cap=Number(state['maxMin'+ch])||0,used=Number(state['usedMin'+ch])||0;
   if(cap>0&&used>=cap)add('warning','Лампа '+ch+': дневной лимит достигнут','Использовано '+used+' из '+cap+' минут.');
  }
  if(Number(state.freeHeap)<12000)add('warning','Мало свободной памяти','Доступно '+Math.round(Number(state.freeHeap)||0).toLocaleString('ru-RU')+' байт.');
  if(Number(state.oledI2cErrors)>0)add('warning','OLED: ошибки передачи I²C','Зафиксировано '+Number(state.oledI2cErrors)+' ошибок с момента включения.');
  if(!state.oled&&Number(state.oledSize)!==2)add('info','OLED не обнаружен','Если дисплей установлен, проверьте проводку и адрес I²C.');
 }
 for(const e of commandErrors)add('warning','Ошибка команды · '+e.time,e.message);
 const severe=alerts.filter(x=>x.kind!=='info').length;
 $('alertsCount').textContent=severe?severe+' предупрежд.':'OK';
 $('alertsCount').classList.toggle('has-alerts',severe>0);const eventTab=document.querySelector('[data-page=events]');eventTab.classList.toggle('has-events',severe>0);eventTab.setAttribute('aria-label',severe?'События: '+severe+' предупреждений':'События');
 $('alertsSubtitle').textContent=severe?severe+' активных предупреждений':'Критических проблем не обнаружено';
 const visible=eventFilter==='all'?alerts:alerts.filter(x=>x.kind===eventFilter);
 $('alertsList').innerHTML=visible.length?visible.map(x=>'<div class="alert-item '+x.kind+'"><span class="alert-glyph" aria-hidden="true">'+(x.kind==='danger'?'!':x.kind==='warning'?'!':'i')+'</span><div><strong>'+safe(x.title)+'</strong><span>'+safe(x.desc)+'</span></div></div>').join(''):'<div class="alert-item"><span class="alert-glyph" aria-hidden="true">✓</span><div><strong>Нет событий</strong><span>В выбранной категории ничего нет.</span></div></div>';
}
const plantPresetData={
 ficus_benjamina:{"name":"Фикус Бенджамина","icon":"🌳","level":"bright","low":5000,"high":9000,"goal":84000,"desc":"Яркий рассеянный, без резких перестановок"},
 ficus_elastica:{"name":"Фикус каучуконосный","icon":"🌿","level":"medium","low":3500,"high":7500,"goal":66000,"desc":"Рассеянный свет, избегать полуденного ожога"},
 pilea:{"name":"Пилея (пелея)","icon":"🍀","level":"bright","low":4500,"high":8500,"goal":78000,"desc":"Поворачивайте горшок для ровной кроны"},
 oxalis:{"name":"Кислица (оксалис)","icon":"☘️","level":"bright","low":6000,"high":11000,"goal":102000,"desc":"Для ярких листьев и цветения"},
 violet:{"name":"Фиалка (сенполия)","icon":"🌸","level":"bright","low":5000,"high":10000,"goal":90000,"desc":"Яркий рассеянный без прямого солнца"},
 gloxinia:{"name":"Глоксиния","icon":"🌺","level":"bright","low":5500,"high":11000,"goal":99000,"desc":"Во время роста и цветения; в покое норму пересматривают"},
 begonia:{"name":"Бегония","icon":"🌷","level":"medium","low":3500,"high":7500,"goal":66000,"desc":"Виды отличаются: цветущим нужно больше света"},
 geranium:{"name":"Герань (пеларгония)","icon":"🌼","level":"sun","low":9500,"high":16000,"goal":153000,"desc":"Светолюбива, больше света для цветения"},
 coleus:{"name":"Колеус (калеус)","icon":"🍁","level":"bright","low":6500,"high":12000,"goal":111000,"desc":"Окраска листьев ярче при хорошем освещении"},
 dracaena:{"name":"Драцена","icon":"🌴","level":"medium","low":2500,"high":5500,"goal":48000,"desc":"Подходит умеренный рассеянный свет"},
 lime:{"name":"Лайм (комнатный цитрус)","icon":"🍋","level":"sun","low":12000,"high":19000,"goal":186000,"desc":"Цитрусу нужно много света, зимой часто требуется досвет"},
 monstera:{"name":"Монстера","icon":"🌿","level":"medium","low":3500,"high":7500,"goal":66000,"desc":"Без жёсткого полуденного солнца"},
 spathi:{"name":"Спатифиллум","icon":"🤍","level":"low","low":1800,"high":4500,"goal":36000,"desc":"Переносит полутень, цветёт лучше при большем свете"},
 sansev:{"name":"Сансевиерия","icon":"🪴","level":"low","low":1700,"high":4500,"goal":36000,"desc":"Теневынослива, активный рост при достаточном свете"},
 orchid:{"name":"Орхидея фаленопсис","icon":"🌸","level":"medium","low":4000,"high":8500,"goal":75000,"desc":"Большинство домашних фаленопсисов любит яркий рассеянный"},
 philodendron:{"name":"Филодендрон","icon":"🍃","level":"medium","low":3000,"high":7000,"goal":60000,"desc":"Средний рассеянный свет"},
 pothos:{"name":"Эпипремнум (потос)","icon":"🌱","level":"low","low":2000,"high":6000,"goal":48000,"desc":"Переносит полутень, пестролистным нужен свет"},
 zz:{"name":"Замиокулькас","icon":"🌿","level":"low","low":1500,"high":4500,"goal":36000,"desc":"Теневынослив, избегать перелива"},
 aglaonema:{"name":"Аглаонема","icon":"🌾","level":"low","low":1800,"high":5000,"goal":42000,"desc":"Умеренный свет, пёстрым сортам нужен ярче"},
 chlorophytum:{"name":"Хлорофитум","icon":"🌱","level":"medium","low":3000,"high":7000,"goal":60000,"desc":"Хорошо растёт при рассеянном освещении"},
 aloe:{"name":"Алоэ","icon":"🌵","level":"sun","low":8500,"high":16000,"goal":147000,"desc":"Светолюбивый суккулент"},
 cactus:{"name":"Кактус","icon":"🌵","level":"sun","low":10000,"high":18000,"goal":168000,"desc":"Для большинства пустынных кактусов; лесные отличаются"},
 succulent:{"name":"Суккуленты (эхеверия)","icon":"🪴","level":"sun","low":8000,"high":16000,"goal":144000,"desc":"Для плотной формы часто нужно много света"},
 alocasia:{"name":"Алоказия","icon":"🌿","level":"bright","low":5000,"high":9500,"goal":87000,"desc":"Яркий рассеянный, без ожогов"},
 calathea:{"name":"Калатея","icon":"🍃","level":"low","low":2000,"high":5500,"goal":45000,"desc":"Рассеянный свет, беречь от прямых лучей"},
 anthurium:{"name":"Антуриум","icon":"❤️","level":"bright","low":4500,"high":8500,"goal":78000,"desc":"Яркий рассеянный для цветения"},
 tradescantia:{"name":"Традесканция","icon":"💜","level":"medium","low":3500,"high":7500,"goal":66000,"desc":"Разноцветным сортам больше света"},
 ivy:{"name":"Плющ (хедера)","icon":"🍀","level":"medium","low":3500,"high":8000,"goal":69000,"desc":"Рассеянный свет, прохладнее летом"},
 schefflera:{"name":"Шеффлера","icon":"🌳","level":"medium","low":3500,"high":7500,"goal":66000,"desc":"Зелёные формы выносят среднее освещение"},
 ficus_lyrata:{"name":"Фикус лировидный","icon":"🌳","level":"bright","low":5500,"high":10500,"goal":96000,"desc":"Яркий рассеянный свет"},
 lemon:{"name":"Лимон комнатный","icon":"🍋","level":"sun","low":12000,"high":19000,"goal":186000,"desc":"Цитрус любит много света, особенно зимой"},
 hibiscus:{"name":"Гибискус","icon":"🌺","level":"sun","low":10000,"high":19000,"goal":174000,"desc":"Много света для бутонов"},
 peperomia:{"name":"Пеперомия","icon":"🌿","level":"medium","low":3000,"high":6500,"goal":57000,"desc":"Рассеянный свет без перегрева"},
 dieffenbachia:{"name":"Диффенбахия","icon":"🍃","level":"medium","low":2500,"high":6000,"goal":51000,"desc":"Средний рассеянный свет"},
 nephrolepis:{"name":"Нефролепис (папоротник)","icon":"🌿","level":"low","low":2000,"high":5000,"goal":42000,"desc":"Рассеянный свет и комфортная влажность"},
 hoya:{"name":"Хойя (восковой плющ)","icon":"🌼","level":"bright","low":5000,"high":9500,"goal":87000,"desc":"Для цветения полезен более яркий свет"},
 kalanchoe:{"name":"Каланхоэ","icon":"🌼","level":"sun","low":8000,"high":15000,"goal":138000,"desc":"Цветущее суккулентное растение"},
 cyclamen:{"name":"Цикламен","icon":"🌸","level":"medium","low":3500,"high":7500,"goal":66000,"desc":"Яркий рассеянный, прохладное содержание"},
 pachira:{"name":"Пахира","icon":"🌳","level":"medium","low":4000,"high":8500,"goal":75000,"desc":"Яркий рассеянный, без перегрева"},
 seedling:{"name":"Рассада","icon":"🌱","level":"sun","low":8500,"high":16000,"goal":147000,"desc":"Сильно зависит от культуры и возраста"}
};
const presetLevelLabels={low:'Теневыносливое',medium:'Умеренный свет',bright:'Яркий рассеянный',sun:'Много света'};
const plantNameAliases={'фикус':'ficus_benjamina','орхидея':'orchid','сансевиерия':'sansev','фиалка':'violet','драцена':'dracaena'};
const catalogSearchAliases={ficus_benjamina:'бенджамена',pilea:'пелея',gloxinia:'глаксиния',coleus:'калеус',geranium:'герань',lime:'цитрус лайм'};
let catalogFilter='all',selectedPreset='',catalogExpanded=false;
const fmtRU=n=>Number(n).toLocaleString('ru-RU');
function plantPresetFromName(name){
 const normalized=String(name||'').toLocaleLowerCase('ru-RU').replace(/ё/g,'е').trim();
 if(plantNameAliases[normalized])return plantPresetData[plantNameAliases[normalized]];
 return Object.values(plantPresetData).find(p=>p.name.toLocaleLowerCase('ru-RU').replace(/ё/g,'е')===normalized)||null;
}
function plantIcon(name){return plantPresetFromName(name)?.icon||'🪴'}
function renderPlantCatalog(){
 const search=$('catalogSearch').value.toLocaleLowerCase('ru-RU').replace(/ё/g,'е').trim();
 const list=Object.entries(plantPresetData).filter(([key,p])=>{
  const text=(p.name+' '+p.desc+' '+key+' '+(catalogSearchAliases[key]||'')).toLocaleLowerCase('ru-RU').replace(/ё/g,'е');
  return (catalogFilter==='all'||p.level===catalogFilter)&&(!search||text.includes(search))
 });
 const shown=(catalogExpanded||search||catalogFilter!=='all')?list:list.slice(0,12);
 $('catalogCount').textContent=shown.length+' из '+list.length;
 $('catalogExpand').hidden=!!search||catalogFilter!=='all'||list.length<=12;
 $('catalogExpand').textContent=catalogExpanded?'Свернуть каталог':'Показать все '+list.length+' растений';
 $('catalogEmpty').classList.toggle('show',!list.length);
 $('plantPresets').innerHTML=shown.map(([key,p])=>'<button type="button" class="catalog-card '+(key===selectedPreset?'selected':'')+'" data-level="'+p.level+'" data-preset="'+key+'" aria-pressed="'+(key===selectedPreset)+'"><span class="catalog-emoji" aria-hidden="true">'+p.icon+'</span><span class="catalog-card-copy"><span class="catalog-card-name">'+safe(p.name)+'</span><span class="catalog-card-level">'+presetLevelLabels[p.level]+'</span><span class="catalog-card-lux">'+fmtRU(p.low)+'–'+fmtRU(p.high)+' lx</span><span class="catalog-card-dose">Цель: '+fmtRU(p.goal)+' lx·h/день</span></span></button>').join('');
}
function toggleCatalogExpanded(){catalogExpanded=!catalogExpanded;renderPlantCatalog();if(!catalogExpanded)$('catalogHeading').scrollIntoView({behavior:'smooth',block:'start'})}
function applyPlantPreset(key){
 const p=plantPresetData[key];if(!p)return;
 selectedPreset=key;
 $('newName').value=p.name;$('newGoal').value=p.goal;$('newFactor').value='1';
 $('selectedCatalogInfo').hidden=false;$('selectedCatalogEmoji').textContent=p.icon;$('selectedCatalogName').textContent=p.name+' · '+fmtRU(p.goal)+' lx·h';
 $('presetHint').textContent=p.desc+'. Свет у листьев: '+fmtRU(p.low)+'–'+fmtRU(p.high)+' lx.';
 renderPlantCatalog();
 $('plantEntry').scrollIntoView({behavior:window.matchMedia('(prefers-reduced-motion: reduce)').matches?'auto':'smooth',block:'center'});
}
$('catalogSearch').addEventListener('input',renderPlantCatalog);
$('plantPresets').addEventListener('click',e=>{const btn=e.target.closest('button[data-preset]');if(btn)applyPlantPreset(btn.dataset.preset)});
document.querySelectorAll('.catalog-filter').forEach(btn=>btn.addEventListener('click',()=>{catalogFilter=btn.dataset.filter;document.querySelectorAll('.catalog-filter').forEach(b=>b.classList.toggle('selected',b===btn));renderPlantCatalog()}));
/* OLED editor:/* OLED editor: local visual preview, real device changes only after Save. */
function updateOledPreview(){
 const b=Number($('brightness').value)||1;
 $('brightnessReadout').textContent=b+' / 255';
 $('brightness').style.setProperty('--oled-percent',((b-1)/254*100).toFixed(1)+'%');
 const screen=$('oledPreview');screen.style.color='rgba(226,249,233,'+(0.30+0.70*b/255).toFixed(2)+')';
 const size=Number($('oledSize').value);screen.classList.toggle('tall',size===1);screen.classList.toggle('no-display',size===2);$('oledSpec').textContent=size===2?'Без дисплея':size===1?'128 × 64':'128 × 32';const extra=$('oledPreviewExtra');extra.hidden=size!==1;extra.textContent=state?.sensor?'LUX '+Math.round(state.lux)+' · '+(state.r1?'1 ON':'1 OFF')+' / '+(state.r2?'2 ON':'2 OFF'):'LUX --';
 const selected=Number($('oledPageMode').value);
 const page=selected===3?(Number(state?.oledCurrentPage)||0):selected;
 const top=$('oledPreviewTime'),ip=$('oledPreviewIP'),bottom=$('oledPreviewBottom');
 top.classList.toggle('compact',page!==0);
 if(page===0){
  top.textContent=state?.rtc?String(state.time).slice(0,5):'--:--';
  ip.textContent='IP: '+(state&&(state.wifi==='HOME'||state.wifi==='HOME+NET'||state.wifi==='AP')?state.ip||'0.0.0.0':'NO WIFI');
  bottom.textContent=!$('countdown').checked?'':!state||(!state.r1&&!state.r2)?'LIGHTS OFF':'ON / TIMER';
 }else if(page===1){
  top.textContent='LIGHT / BH1750';
  ip.textContent=state?.sensor?'LUX: '+Math.round(Number(state.lux)||0):'LUX: NO DATA';
  bottom.textContent=state?'L1: '+(state.r1?'ON':'OFF')+'   L2: '+(state.r2?'ON':'OFF'):'LIGHTS OFF';
 }else{
  top.textContent='CLIMATE / SENSORS';
  ip.textContent=state?.ahtDataValid?'TEMP: '+Number(state.airTemp).toFixed(1)+' C  HUM: '+Number(state.airHumidity).toFixed(0)+'%':'TEMP: NO DATA';
  bottom.textContent=state?.bmpDataValid?'PRESS: '+Number(state.pressure).toFixed(0)+' hPa':'PRESS: NO DATA';
 }
 $('oledPageStatus').textContent=['Главный экран','Освещённость','Климат','Чередование экранов'][selected]||'Главный экран';
 $('oledRotateSeconds').disabled=selected!==3;
 for(const id of ['oledNightStart','oledNightEnd','oledNightBrightness'])$(id).disabled=!$('oledNightEnabled').checked;
 document.querySelectorAll('.oled-preset').forEach((btn,i)=>btn.classList.toggle('selected',b===[32,140,240][i]));
}
function setOledBrightness(value){$('brightness').value=value;dirtyControls.add('brightness');updateOledPreview()}
async function wakeOLED(){if(!state||!state.oled){notify('OLED не обнаружен',true);return}try{await req('/api/oled/wake',{});notify('Команда пробуждения дисплея отправлена')}catch(e){notify(e.message,true)}}
// Preserve unsaved inputs across background /api/status polling, including blurred fields.
document.addEventListener('input',markDirty);document.addEventListener('change',markDirty);
function markDirty(e){const el=e.target;if(!el||!el.id)return;const plant=el.closest('#plantList .plant');if(plant){dirtyPlants.add(Number(plant.dataset.plantId));return}const id=el.closest('.days')?.id||el.id;dirtyControls.add(id);if(['oledSize','oledAddress','brightness','countdown','splash','oledPageMode','oledRotateSeconds','oledSleepMinutes','oledNightEnabled','oledNightBrightness','oledNightStart','oledNightEnd'].includes(id))updateOledPreview()}

// Shared write lock prevents double taps and accidental conflicting relay commands.
const mutationNames=['relay','toggleMaster','addPlant','editPlant','deletePlant','saveSchedule','saveOled','saveLightModel','setTime','saveTimezone','reboot','wakeOLED'];
mutationNames.forEach(name=>{
 const original=window[name];
 window[name]=async (...args)=>{
  if(actionPending)return;
  if(!controllerConnected){notify('Нет актуальной связи с контроллером',true);return}
  actionPending=true;document.body.classList.add('action-pending');
  try{await original(...args)}finally{actionPending=false;document.body.classList.remove('action-pending')}
 };
});
for(const id of ['oledNightStart','oledNightEnd']){
 $(id).innerHTML=Array.from({length:24},(_,h)=>'<option value="'+h+'">'+String(h).padStart(2,'0')+':00</option>').join('');
}
$('oledNightStart').value='22';$('oledNightEnd').value='7';
document.querySelectorAll('.tab').forEach(b=>b.setAttribute('aria-current' ,b.classList.contains('active')?'page':'false'));buildDays();refresh();if(location.hash==='#settings')showPage('settings');updateOledPreview();document.addEventListener('visibilitychange',()=>{if(!document.hidden)refresh()});
</script>
</body></html>
)HTML";
