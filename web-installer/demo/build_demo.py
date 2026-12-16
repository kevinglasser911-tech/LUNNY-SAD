#!/usr/bin/env python3
"""Build a demo from the *same pinned firmware UI* used by the installer."""
import pathlib, re, sys, shutil, subprocess
source = pathlib.Path(sys.argv[1])
dest = pathlib.Path(sys.argv[2])
assets = pathlib.Path(__file__).parent
raw = source.read_text(encoding="utf-8")
match = re.search(r'const char WEB\[\] PROGMEM = R"HTML\((.*?)\)HTML";', raw, re.S)
assert match, "Missing firmware UI"
html = match.group(1)
def replace(old, new):
    global html
    assert old in html, old[:100]
    html = html.replace(old,new,1)
replace('<title>Лунный сад — умное освещение</title>', '<title>Лунный сад · Интерактивное демо</title><link rel="icon" href="../icon.svg">')
# Demo has separate browser presentation settings; it cannot change the hardware.
for key in ('lunny-theme-v2','lunny-metrics-v1','lunny-economy','lunny-ha-remote-v1'):
    html = html.replace(key, 'demo-'+key)
# The project brand is now supplied by the virtual profile.
replace('</style>', '''
.demo-intro{grid-column:1/-1;margin:0 0 16px;padding:13px 15px;border:1px solid var(--accent-border);background:var(--green2);border-radius:12px;display:flex;align-items:center;justify-content:space-between;gap:12px}
.demo-intro strong{font-size:13px;color:var(--green)}.demo-intro p{font-size:12px;margin:3px 0 0;color:var(--ink)}.demo-intro a{font-size:12px;color:var(--green);white-space:nowrap;font-weight:650}
.demo-controls{margin:0 0 14px;padding:12px 15px}.demo-controls summary{cursor:pointer;font-weight:650;font-size:13px;color:var(--green)}
.demo-range{display:grid;grid-template-columns:1fr auto;gap:4px 8px;align-items:center;margin-top:12px}.demo-range label,.demo-range output{font-size:12px}.demo-range output{color:var(--green);font-variant-numeric:tabular-nums}.demo-range input{grid-column:1/-1;width:100%;accent-color:var(--green);padding:0;min-height:28px}
.demo-checks{display:grid;grid-template-columns:repeat(2,minmax(0,1fr));gap:7px;margin:12px 0}.demo-checks label{display:flex;align-items:center;gap:7px;background:var(--surface2);padding:8px;border-radius:8px;font-size:12px;min-height:38px}.demo-checks input{width:18px;height:18px;accent-color:var(--green)}
.demo-shortcuts{display:flex;flex-wrap:wrap;gap:7px;margin-top:12px}.demo-shortcuts .btn{flex:1;min-width:100px;font-size:12px}.demo-explanation{font-size:12px;color:var(--muted);margin:8px 0}
@media(max-width:850px){.demo-intro{align-items:flex-start;padding:11px 12px;margin-bottom:12px}.demo-intro p{font-size:11px}.demo-intro a{font-size:11px}.demo-controls{padding:10px 12px}}
</style>''')
replace('<div class="link-banner" id="linkBanner"', '''<div class="demo-intro" role="note"><div><strong>ДЕМО · ВИРТУАЛЬНЫЙ КОНТРОЛЛЕР</strong><p>Все показания и действия условные. Плата не требуется.</p></div><a href="../">Установка ↗</a></div>
<div class="link-banner" id="linkBanner"''')
replace('<div class="clock-reminder" id="clockReminder"', '''
<details class="card demo-controls" id="demoControls">
 <summary>Управлять виртуальной оранжереей</summary>
 <p class="demo-explanation">Меняйте освещённость и климат, отключайте датчики и наблюдайте работу интерфейса и автоматики.</p>
 <div class="demo-range"><label for="demoLux">Дневной свет у окна (без ламп)</label><output id="demoLuxOut">3240 лк</output><input id="demoLux" type="range" min="0" max="20000" step="50" value="3240" data-env="rawLux" data-unit=" лк"></div>
 <div class="demo-range"><label for="demoTemp">Температура</label><output id="demoTempOut">23.5 °C</output><input id="demoTemp" type="range" min="0" max="40" step=".1" value="23.5" data-env="rawTemp" data-unit=" °C"></div>
 <div class="demo-range"><label for="demoHumidity">Влажность</label><output id="demoHumidityOut">56%</output><input id="demoHumidity" type="range" min="0" max="100" step="1" value="56" data-env="rawHumidity" data-unit="%"></div>
 <div class="demo-range"><label for="demoPressure">Давление</label><output id="demoPressureOut">759 мм рт. ст.</output><input id="demoPressure" type="range" min="950" max="1050" value="1012" data-env="rawPressure" data-unit=" мм рт. ст."></div>
 <div class="demo-range"><label for="demoSpill1">Засветка от лампы 1</label><output id="demoSpill1Out">1500 лк</output><input id="demoSpill1" type="range" min="0" max="30000" step="100" value="1500" data-env="physicalSpill1" data-unit=" лк"></div><div class="demo-range"><label for="demoSpill2">Засветка от лампы 2</label><output id="demoSpill2Out">800 лк</output><input id="demoSpill2" type="range" min="0" max="30000" step="100" value="800" data-env="physicalSpill2" data-unit=" лк"></div>
 <div class="demo-range"><label for="demoRoom">Обычный свет в комнате</label><output id="demoRoomOut">0 лк</output><input id="demoRoom" type="range" min="0" max="30000" step="100" value="0" data-env="roomLux" data-unit=" лк"></div>
 <div class="demo-checks">
 <label><input type="checkbox" data-env="sensor" checked>BH1750</label><label><input type="checkbox" data-env="aht" checked>AHT20</label>
 <label><input type="checkbox" data-env="bmp" checked>BMP280</label><label><input type="checkbox" data-env="rtc" checked>DS3231</label>
 <label><input type="checkbox" data-env="oled" checked>OLED</label><label><input type="checkbox" data-env="clockValid" checked>Время доступно</label>
 </div>
 <div class="demo-shortcuts"><button class="btn outline" type="button" onclick="demoScenario('sun')">Яркий день</button><button class="btn outline" type="button" onclick="demoScenario('cloud')">Пасмурно</button><button class="btn outline" type="button" onclick="demoScenario(\'evening\')">Вечер 18:00</button><button class="btn outline" type="button" onclick="demoScenario(\'room\')">Включить люстру</button><button class="btn outline" type="button" onclick="resetDemo()">Сброс демо</button></div>
</details><div class="clock-reminder" id="clockReminder"''')
replace('<a class="btn" href="/setup">Изменить сеть</a>', '''<button class="btn" type="button" onclick="demoNetwork()">Изменить режим</button>''')
replace('<p class="desc">Домашняя сеть или автономная работа</p>', '''<p class="desc">Виртуальная сеть. Реальные сети и пароли не используются.</p><div class="field"><label for="demoWifi">Режим подключения</label><select id="demoWifi"><option value="HOME+NET">Домашняя сеть с интернетом</option><option value="HOME">Домашняя сеть без интернета</option><option value="AP">Автономная точка доступа</option></select></div>''')
replace('<a class="btn" href="/update">Проверить обновления</a>', '''<button class="btn outline" type="button" onclick="notify('Демо: у вас актуальная версия · 19.0.14')">Проверить обновления</button><a class="btn" href="../">Открыть веб-прошивальщик</a>''')
replace('<p class="hint">Во время записи не отключайте питание контроллера.</p>', '<p class="hint">В демо запись прошивки отключена. Для реальной установки откройте веб-прошивальщик.</p>')
replace('accept=".lsb,text/plain"', 'accept=".json,application/json"')
replace('Пароли Wi-Fi и суточные накопления не включаются.', 'Демо-файл JSON предназначен только для этой страницы и несовместим с резервными копиями физической платы.')
replace('Заводской сброс удаляет Wi-Fi, растения и настройки. После сброса выполните первичную настройку заново.', 'В демоверсии сброс восстанавливает только виртуальные данные. Реальные устройства не затрагиваются.')
if 'const req=(path,data,extraHeaders={})=>' in html:
    replace('const req=(path,data,extraHeaders={})=>', 'const realReqRemoved=(path,data,extraHeaders={})=>')
else:
    replace('const req=(path,data)=>', 'const realReqRemoved=(path,data)=>')
# Remove the original transport entirely; even an unsupported path must never contact hardware.
a=html.index('const realReqRemoved=')
b=html.index('\n',a)
html=html[:a]+'''const demo=LunnyDemo.create();
const req=(path,data)=>{const run=()=>Promise.resolve().then(()=>demo.request(path,data));const task=requestQueue.then(run,run);requestQueue=task.then(()=>undefined,()=>undefined);return task};
function demoRangeOutput(el){
 const value=el.dataset.env==='rawPressure'?pressureMmHg(el.value):el.value;
 const text=value+el.dataset.unit;
 $(el.id+'Out').value=text;
 el.setAttribute('aria-valuetext',text);
}
function syncDemoControls(){const e=demo.environment();document.querySelectorAll('[data-env]').forEach(el=>{const v=e[el.dataset.env];if(el.type==='checkbox')el.checked=!!v;else{el.value=v;demoRangeOutput(el)}});$('demoWifi').value=e.wifi}
function demoRefresh(){return refreshNow().catch(e=>notify(e.message,true))}
function demoScenario(kind){if(kind==='evening'){demo.setEnvironment('rawLux',100);demo.setEnvironment('timeMinute',1080)}else if(kind==='room'){demo.setEnvironment('roomLux',30000)}else{demo.setEnvironment('rawLux',kind==='sun'?12000:1200)}syncDemoControls();demoRefresh()}
function demoNetwork(){demo.setEnvironment('wifi',$('demoWifi').value);demoRefresh();notify('Виртуальный режим сети изменён')}
function resetDemo(){if(!confirm('Вернуть исходное состояние демоверсии?'))return;demo.reset();projectRev=null;projectDraft=null;dirtyControls.clear();dirtyPlants.clear();plantHomeKey=plantEditKey=historyKey=graphsKey='';syncDemoControls();demoRefresh();notify('Демо сброшено')}
let envTimer=null;document.querySelectorAll('[data-env]').forEach(el=>el.addEventListener('input',()=>{if(el.type!=='checkbox')demoRangeOutput(el);demo.setEnvironment(el.dataset.env,el.type==='checkbox'?el.checked:Number(el.value));clearTimeout(envTimer);envTimer=setTimeout(demoRefresh,80)}));
'''+html[b:]
# Dedicated demo backup actions; never fetch or send controller data.
a=html.index('async function downloadBackup(){')
b=html.index('const eventNames=',a)
html=html[:a]+'''async function downloadBackup(){try{const data=await req('/api/backup');const blob=new Blob([data],{type:'application/json'}),url=URL.createObjectURL(blob),a=document.createElement('a');a.href=url;a.download='lunny-sad-demo.json';a.click();setTimeout(()=>URL.revokeObjectURL(url),1000);notify('Демо-копия сформирована')}catch(e){notify(e.message,true)}}
async function restoreBackup(input){const f=input.files?.[0];input.value='';if(!f)return;if(f.size>100000)return notify('Файл слишком большой',true);if(!confirm('Восстановить только виртуальные настройки?'))return;try{const result=demo.restoreDemo(await f.text());dirtyControls.clear();dirtyPlants.clear();plantHomeKey=plantEditKey='';syncDemoControls();await demoRefresh();notify(result)}catch(e){notify(e.message,true)}}
'''+html[b:]
a=html.index('async function factoryReset(){')
b=html.index('function pollInterval()',a)
html=html[:a]+'''async function factoryReset(){resetDemo()}
'''+html[b:]
replace("buildDays();initTimelines();loadEconomy();applyMetricChoices();", "buildDays();initTimelines();loadEconomy();applyMetricChoices();syncDemoControls();")
replace("<script>\nconst $=id", '<script src="simulator.js"></script>\n<script>\nconst $=id')
# Ensure no external command or network endpoint remains in the generated page.
assert not re.search(r'\bfetch\s*\(',html), "Real fetch remains"
assert not re.search(r'href="/(?:setup|update|api/)',html), "Real route remains"
replace('showOtaCompletion();refresh();','refresh();')
assert html.count('data-theme-choice=')==6
dest.mkdir(parents=True,exist_ok=True)
(dest/'index.html').write_text(html,encoding='utf-8')
shutil.copyfile(assets/'simulator.js',dest/'simulator.js')
subprocess.run(['node','--check',str(dest/'simulator.js')],check=True)
for i, script in enumerate(re.findall(r'<script>(.*?)</script>',html,re.S)):
    subprocess.run(['node','--check'],input=script,text=True,check=True)
print('Demo generated from pinned firmware:',len(html.encode('utf-8')),'bytes')
