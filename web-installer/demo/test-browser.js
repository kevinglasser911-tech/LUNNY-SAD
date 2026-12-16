'use strict';
const {chromium}=require('playwright');
const assert=require('node:assert/strict'),http=require('node:http'),fs=require('node:fs'),path=require('node:path');
const root=path.resolve(process.argv[2]||'site');
const setupSource=fs.readFileSync(process.argv[3]||'Lunny_Sad_v15_Green/setup_page.h','utf8');
const embedded={};
for(const name of ['UPDATE_WEB','SETUP_WEB']){
 const start=setupSource.indexOf('const char '+name+'[] PROGMEM = R"LUNNY('),end=setupSource.indexOf(')LUNNY";',start);
 assert.ok(start>=0&&end>start,'missing '+name);
 embedded[name]=setupSource.slice(setupSource.indexOf('<!doctype html>',start),end);
}
const server=http.createServer((req,res)=>{
 let f=path.resolve(root,'.'+new URL(req.url,'http://localhost').pathname);
 if(!f.startsWith(root+path.sep)&&f!==root){res.writeHead(403);return res.end()}
 if(fs.existsSync(f)&&fs.statSync(f).isDirectory())f=path.join(f,'index.html');
 if(!fs.existsSync(f)){res.writeHead(404);return res.end()}
 const type={'.html':'text/html; charset=utf-8','.js':'text/javascript; charset=utf-8','.json':'application/json','.svg':'image/svg+xml','.bin':'application/octet-stream'}[path.extname(f)]||'application/octet-stream';
 res.writeHead(200,{'Content-Type':type,'Content-Length':fs.statSync(f).size});if(req.method==='HEAD')return res.end();fs.createReadStream(f).pipe(res);
});
// Compare the actual C++ glyph renderer with the web preview at both resolutions.
// Use a separate page so the simulated sensor states cannot affect navigation tests.
async function checkOledFrames(browser,url){
 const firmware=path.dirname(process.argv[3]||'Lunny_Sad_v15_Green/setup_page.h');
 const {execFileSync}=require('node:child_process');
 const reference=execFileSync('python3',['tests/oled_frames.py',firmware],{encoding:'utf8'}).trim().split('\n');
 const page=await browser.newPage();
 try{
  await page.goto(url+'/demo/');
  await page.waitForFunction(()=>controllerConnected);
  const frames=await page.evaluate(()=>{
   dirtyControls.add('oledSize');
   Object.assign(state,{r1:true,r2:false,oledTimerSec:59,time:'12:40:00',usedMin1:205,usedMin2:125,
    maxMin1:480,maxMin2:420,lux:3240,pressure:1012,airTemp:23.5,airHumidity:56});
   const frames=[];
   for(const height of [32,64])for(const page of [0,1,2])for(let mask=0;mask<16;mask++){
    $('oledSize').value=height===64?1:0;
    previewOverride=page;
    state.ahtDataValid=!!(mask&1);
    state.bmpDataValid=!!(mask&2);
    state.sensor=!!(mask&4);
    $('oledSkipMissing').checked=!!(mask&8);
    updateOledPreview();
    const pixels=$('oledPreview').getContext('2d').getImageData(0,0,128,height).data;
    let bits='';
    for(let i=0;i<pixels.length;i+=4)bits+=pixels[i]>30?'1':'0';
    frames.push({height,page,mask,bits});
   }
   return frames;
  });
  assert.equal(reference.length,96);
  assert.equal(frames.length,reference.length);
  frames.forEach(({height,page,mask,bits},i)=>{
   assert.ok(bits===reference[i],'OLED mismatch at 128x'+height+' page '+page+' mask '+mask);
  });
  console.log('OLED firmware and browser preview match for all 96 frames');
 }finally{await page.close()}
}
async function main(){
 await new Promise(resolve=>server.listen(0,'127.0.0.1',resolve));
 const url='http://127.0.0.1:'+server.address().port;
 const browser=await chromium.launch({headless:true});
 try{
 await checkOledFrames(browser,url);
 for(const width of [320,390,430,768,1024,1280]){
  const context=await browser.newContext({viewport:{width,height:width>=1000?900:844},hasTouch:width<850});
  const page=await context.newPage(),errors=[];
  page.on('pageerror',e=>errors.push(e.message));
  // No Internet or real device access required during the test.
  await page.route('**/*',route=>route.request().url().startsWith(url)?route.continue():route.abort());
  await page.addInitScript(()=>{try{Object.defineProperty(navigator,'serial',{value:undefined});}catch(e){}});
  async function layout(name){
   const v=await page.evaluate(()=>({width:document.documentElement.clientWidth,scroll:document.documentElement.scrollWidth}));
   assert.ok(v.scroll<=v.width+2,name+' '+width+'px horizontal overflow '+JSON.stringify(v));
  }
  await page.goto(url+'/demo/');
  await page.waitForFunction(()=>typeof controllerConnected!=='undefined'&&controllerConnected);
  assert.equal(await page.locator('#home #lightExplain').count(),0);
  assert.equal(await page.locator('#setting-light #lightExplain').count(),1);
  assert.equal(await page.locator('#projectHideLight').count(),0);
  await page.evaluate(()=>location.hash='#settings/light');
  await page.locator('#setting-light').waitFor({state:'visible'});
  assert.equal(await page.locator('#lightExplain').evaluate(e=>e.open),false);
  await page.locator('#lightExplain summary').click();
  assert.ok((await page.locator('#lightRawValue').textContent()).includes('лк'));
  assert.ok((await page.locator('#lightLeaf1Value').textContent()).includes('лк'));
  await layout('light calculation details');
  await page.locator('#lightExplain summary').click();
  await page.evaluate(()=>location.hash='#home');await page.locator('#home.active').waitFor();
  await page.evaluate(()=>{document.getElementById('otaDoneText').textContent='Обновление успешно установлено · 19.0.14';document.getElementById('otaDoneBanner').hidden=false;document.getElementById('linkBanner').classList.add('show')});
  const banner=await page.locator('.banner-stack').boundingBox(),home=await page.locator('#home').boundingBox();
  assert.ok(banner.y+banner.height<=home.y+2,'banner overlaps home '+width);
  await page.locator('#otaDoneBanner button').click();
  await page.evaluate(()=>document.getElementById('linkBanner').classList.remove('show'));
  await layout('OTA and connection banners');
  if(width<=850){
   const nav=await page.locator('.tabs').boundingBox();assert.ok(nav.height>=60,'mobile nav touch area');
   await page.locator('.tab[data-page="settings"]').click();await page.locator('#settings.active').waitFor();
   await page.locator('.tab[data-page="home"]').click();await page.locator('#home.active').waitFor();
  }
  // Use actual menu buttons, including the compact settings layout on tablets.
  await page.locator('.tab[data-page="settings"]').click();
  await page.locator('[data-setting="display"]').click();
  await page.locator('#setting-display').waitFor();
  if(width<=1050){
   await page.locator('#settingsBack').click();
   await page.locator('#settingsMenu').waitFor();
  }
  await page.locator('.tab[data-page="home"]').click();
  await page.locator('#home.active').waitFor();
  const command=async(ch,cmd)=>page.evaluate(async ([ch,cmd])=>{await relay(ch,cmd);return $('modeShort').textContent},[ch,cmd]);
  assert.equal(await command(1,'OFF'),'Смешанное');
  assert.equal(await command(2,'OFF'),'Ручное');
  await command(1,'AUTO');
  assert.equal(await command(2,'AUTO'),'Автоматика');
  await page.evaluate(async()=>{await req('/api/lights',{state:'OFF'});await refreshNow()});
  assert.equal(await page.locator('#modeShort').textContent(),'Пауза');
  assert.equal(await page.locator('#eveningHomeText').textContent(),'Общая пауза');
  await page.evaluate(async()=>{await req('/api/lights',{state:'RESUME'});await refreshNow()});
  assert.equal(await page.locator('#pressure').textContent(),'759 мм рт. ст.');
  assert.equal(await page.locator('#demoPressureOut').textContent(),'759 мм рт. ст.');
  assert.equal(await page.evaluate(()=>pressureMmHg(1013.25)),760);
  await page.evaluate(()=>{$('historyPanel').open=true});
  await page.waitForSelector('#historyCharts .history-label');
  assert.equal(await page.locator('#historyCharts .history-label small').last().textContent(),'758.3–759.1 мм рт. ст.');
  await layout('pressure history');
  await page.evaluate(()=>{$('historyPanel').open=false});
  // Changing the offset in mmHg must preserve the controller's hPa API.
  for(const [offset,hPa,value] of [['-1.5',-2,'758'],['0',0,'759']]){
   const result=await page.evaluate(async offset=>{
    $('calPressure').value=offset;
    await savePreferences();
    return [state.calPressure,$('calPressure').value,$('pressure').textContent];
   },offset);
   assert.deepEqual(result,[hPa,offset,value+' мм рт. ст.']);
  }
  assert.equal(await page.locator('#pressureNote').textContent(),'Давление воздуха');
  assert.equal(await page.locator('#tempNote').textContent(),'Температура воздуха');
  await page.evaluate(async()=>{demo.setEnvironment('bmp',false);await refreshNow()});
  assert.equal(await page.locator('#pressure').textContent(),'—');
  assert.equal(await page.locator('#pressureNote').textContent(),'Нет связи с датчиком');
  await page.evaluate(async()=>{demo.setEnvironment('bmp',true);await refreshNow()});
  assert.equal(await page.locator('#pressureNote').textContent(),'Давление воздуха');
  for(const route of ['home','plants','schedule','events','settings','settings/display','settings/light','settings/time','settings/network','settings/ha','settings/update','settings/system','settings/admin','settings/theme']){
   await page.evaluate(r=>location.hash='#'+r,route);
   const id=route.split('/')[0];
   await page.locator('#'+id+'.active').waitFor();
   if(route.includes('/'))await page.locator('#setting-'+route.split('/')[1]).waitFor({state:'visible'});
   await layout(route);
  }
  await page.evaluate(()=>location.hash='#settings/ha');await page.locator('#haEnabled').waitFor({state:'visible'});await page.waitForFunction(()=>!document.getElementById('haEnabled').disabled);assert.equal(await page.locator('#setting-ha a').filter({hasText:'Открыть в HACS / Marketplace'}).getAttribute('href'),'https://my.home-assistant.io/redirect/hacs_repository/?owner=kevinglasser911-tech&repository=LUNNY-SAD&category=integration');await page.locator('#setting-ha summary').filter({hasText:'Добавить вручную'}).click();assert.equal(await page.locator('#haRepo').inputValue(),'https://github.com/kevinglasser911-tech/LUNNY-SAD');await page.locator('#haEnabled').check();await page.waitForFunction(()=>!document.getElementById('haEnabled').disabled&&document.getElementById('haKey').value.length===32);await page.getByRole('button',{name:'Проверить подключение'}).click();await page.waitForFunction(()=>document.getElementById('haTest').textContent.includes('Проверка пройдена'));await page.locator('#haEnabled').uncheck();await page.locator('#haRemoteUrl').fill('http://example.test');assert.equal(await page.locator('#haRemoteOpen').isDisabled(),true);await page.locator('#haRemoteUrl').fill('https://user:pass@example.test');assert.equal(await page.locator('#haRemoteOpen').isDisabled(),true);await page.locator('#haRemoteUrl').fill('https://homeassistant.example.ts.net');assert.equal(await page.locator('#haRemoteOpen').isDisabled(),false);await page.getByRole('button',{name:'Сохранить адрес',exact:true}).click();assert.equal(await page.evaluate(()=>localStorage.getItem('demo-lunny-ha-remote-v1')),'https://homeassistant.example.ts.net');await page.waitForFunction(()=>!document.getElementById('haEnabled').disabled&&!document.getElementById('haEnabled').checked);await page.evaluate(()=>location.hash='#settings/theme');await page.locator('#setting-theme').waitFor({state:'visible'});
  for(const theme of ['graphite','forest','ocean','violet','amber','orchid']){
   await page.locator('[data-theme-choice="'+theme+'"]').click();
   await page.waitForFunction(()=>!themeSaving);
   assert.equal(await page.locator('html').getAttribute('data-theme'),theme);
   await layout('theme '+theme);
  }
  // Simulate another client writing the controller's authoritative theme.
  await page.evaluate(async()=>{await req('/api/theme',{theme:'2'});await refreshNow()});
  assert.equal(await page.locator('html').getAttribute('data-theme'),'ocean');
  assert.equal(await page.locator('[data-theme-choice="ocean"]').getAttribute('aria-pressed'),'true');
  await page.evaluate(()=>location.hash='#settings/display');
  await page.locator('#setting-display').waitFor({state:'visible'});
  await page.waitForFunction(()=>oledLive!==null);
  await page.locator('[data-preview="2"]').click();
  await page.waitForFunction(()=>oledLive?.page===2&&oledLive?.hold>0);
  assert.equal(await page.locator('[data-preview="2"]').getAttribute('aria-pressed'),'true');
  await page.locator('button[onclick="previewPage(3)"]').click();
  await page.waitForFunction(()=>oledLive?.hold===0&&oledLive?.page===0);
  await page.locator('button[onclick="previewPage(4)"]').click();
  await page.waitForFunction(()=>oledLive?.splash===true);
  assert.equal(await page.locator('#oledPreview').evaluate(c=>c.getContext('2d').getImageData(64,1,1,1).data[0]>100),true,'framed splash');
  await page.waitForFunction(()=>oledLive?.splash===false);
  await page.locator('[data-preview="0"]').click();
  await page.waitForFunction(()=>oledLive?.page===0&&oledLive?.hold>0);
  assert.equal(await page.locator('#oledPreview').evaluate(c=>{const y=c.height===64?14:0,d=c.getContext('2d').getImageData(64,y,12,16).data;return [...d].filter((v,i)=>i%4===0).every(v=>v<30)}),true,'seconds digits removed');
  await page.locator('button[onclick="previewPage(3)"]').click();
  await page.waitForFunction(()=>oledLive?.hold===0);
  await page.locator('#oledSize').selectOption('2');
  assert.equal(await page.locator('.oled-preview-actions button:enabled').count(),0);
  assert.equal(await page.locator('#wakeOledBtn').isVisible(),false);
  assert.equal(await page.locator('#oledPreviewNote').textContent(),'Без дисплея');
  await page.locator('#oledSize').selectOption('1');
  await page.locator('[data-preview="2"]').click();
  assert.equal(await page.locator('#oledPreview').getAttribute('height'),'64');
  await layout('OLED 128x64 draft');
  await page.locator('#oledSaveBtn').click();
  await page.waitForFunction(()=>state.oledSize===1&&!actionPending);
  await page.evaluate(()=>location.hash='#schedule');
  await page.locator('#scheduleCard1').waitFor();
  const start=page.locator('#start1'),old=await start.inputValue();
  const handle=page.locator('[data-time-input="start1"]');
  await handle.click();
  assert.equal(await start.inputValue(),old,'tap must not move schedule');
  await handle.press('ArrowRight');
  assert.notEqual(await start.inputValue(),old,'keyboard must move schedule');
  const draft=await start.inputValue();
  await page.locator('#scheduleTab2').click();await page.locator('#scheduleCard2').waitFor();
  await page.locator('#scheduleTab1').click();assert.equal(await start.inputValue(),draft,'draft preserved');
  await page.locator('#scheduleSaveBtn').click();
  await page.waitForFunction(v=>state.start1===v&&!actionPending,draft);
  assert.equal(await page.locator('#scheduleSaveBtn').isDisabled(),true);
  await page.locator('#limitH1').fill('5');await page.locator('#limitM1').fill('30');
  assert.equal(await page.locator('#max1').inputValue(),'330');
  await page.locator('#scheduleSaveBtn').click();
  await page.waitForFunction(()=>state.maxMin1===330&&!actionPending);
  await layout('schedule after save');
  assert.deepEqual(errors,[],'browser errors '+width);
  await page.evaluate(()=>location.hash='#settings/admin');
  await page.locator('#setting-admin').waitFor({state:'visible'});
  await page.locator('#projectTitle').fill('Домашний климат');
  await page.locator('#setting-admin summary').filter({hasText:'Главный экран и меню'}).click();
  await page.locator('[data-project-width="1"]').selectOption('1');
  await page.locator('[data-project-visible="0"]').uncheck();
  await page.locator('button[aria-label="Переместить Температура выше"]').click();
  assert.equal(await page.locator('#projectMetricPreview .admin-preview-metric').count(),3);
  assert.equal(await page.locator('#projectMetricPreview .admin-preview-metric').first().locator('span').textContent(),'Температура');
  assert.equal(await page.locator('#projectMetricPreview .admin-preview-metric').first().evaluate(e=>e.classList.contains('project-wide')),true);
  await layout('administrator card editor');
  await page.locator('#projectSaveBtn').click();
  await page.waitForFunction(()=>currentProject.title==='Домашний климат'&&!actionPending);
  assert.equal(await page.locator('#projectBrandTitle').textContent(),'Домашний климат');
  assert.equal(await page.evaluate(()=>currentProject.hidden&1),1);
  assert.equal(await page.evaluate(()=>currentProject.wide&2),2);
  assert.equal(await page.evaluate(()=>currentProject.order),'1023');
  await page.evaluate(()=>location.hash='#home');
  await page.locator('#home.active').waitFor();
  assert.equal(await page.locator('#lux').isVisible(),false);
  assert.equal(await page.locator('#temp').evaluate(e=>e.closest('.metric').classList.contains('project-wide')),true);
  await page.evaluate(()=>location.hash='#settings/theme');
  await page.locator('#setting-theme').waitFor({state:'visible'});
  assert.equal(await page.locator('[data-metric="0"]').isDisabled(),true);
  assert.equal(await page.locator('#metricAdminLink').isVisible(),true);
  assert.equal(await page.locator('[data-metric="1"]').getAttribute('role'),'switch');
  await page.locator('[data-metric="1"]').uncheck();
  await page.locator('[data-metric="2"]').uncheck();
  assert.ok((await page.locator('#metricChoiceStatus').textContent()).includes('Показано 1 из 3'));
  await page.evaluate(()=>location.hash='#home');
  await page.locator('#home.active').waitFor();
  assert.equal(await page.locator('#temp').isVisible(),false);
  assert.equal(await page.locator('#humidity').isVisible(),false);
  await page.evaluate(()=>location.hash='#settings/theme');
  await page.locator('#setting-theme').waitFor({state:'visible'});
  await page.locator('button[onclick="resetMetricChoices()"]').click();
  assert.equal(await page.locator('[data-metric="0"]').isChecked(),false);
  for(const id of [1,2,3])assert.equal(await page.locator('[data-metric="'+id+'"]').isChecked(),true);
  assert.ok((await page.locator('#metricChoiceStatus').textContent()).includes('Показано 3 из 3'));
  assert.equal(await page.evaluate(()=>localStorage.getItem('demo-lunny-metrics-v1')),'0');
  await page.evaluate(()=>location.hash='#home');await page.locator('#home.active').waitFor();
  assert.equal(await page.locator('#lux').isVisible(),false);
  for(const id of ['temp','humidity','pressure'])assert.equal(await page.locator('#'+id).isVisible(),true);
  assert.equal(await page.locator('.settings-menu .setting-row').last().getAttribute('data-setting'),'update');
  await page.evaluate(()=>location.hash='#settings/theme');await page.locator('#setting-theme').waitFor({state:'visible'});
  // All locally permitted cards can be hidden and recovered even when storage writes fail.
  await page.evaluate(()=>{const original=Storage.prototype.setItem;Storage.prototype.setItem=function(k,v){if(k==='demo-lunny-metrics-v1')throw Error('Storage disabled');return original.call(this,k,v)}});
  for(const id of [1,2,3])await page.locator('[data-metric="'+id+'"]').uncheck();
  assert.ok((await page.locator('#metricChoiceStatus').textContent()).includes('Показано 0 из 3'));
  assert.equal(await page.locator('#homeMetrics').evaluate(e=>e.hidden),true);
  await page.locator('button[onclick="resetMetricChoices()"]').click();
  assert.equal(await page.locator('#homeMetrics').evaluate(e=>e.hidden),false);
  assert.ok((await page.locator('#metricChoiceStatus').textContent()).includes('Показано 3 из 3'));
  await page.evaluate(()=>location.hash='#settings/admin');
  await page.locator('#setting-admin').waitFor({state:'visible'});
  await page.locator('button[onclick="projectPreset(\'weather\')"]').click();
  page.once('dialog',dialog=>dialog.accept());
  await page.locator('#projectSaveBtn').click();
  await page.waitForFunction(()=>currentProject.channels===0&&!actionPending);
  assert.equal(await page.locator('.tab[data-page="plants"]').isVisible(),false);
  assert.equal(await page.locator('.tab[data-page="schedule"]').isVisible(),false);
  await layout('administrator weather');
  // On mobile the settings menu is intentionally hidden while a panel is open.
  await page.evaluate(()=>location.hash='#settings');
  await page.locator('[data-setting="admin"]').waitFor({state:'visible'});
  await page.locator('[data-setting="admin"]').click();
  await page.locator('#setting-admin').waitFor({state:'visible'});
  assert.equal(await page.locator('#projectTitle').inputValue(),'Метеостанция');
  await page.evaluate(()=>location.hash='#home');
  await page.locator('#home.active').waitFor();
  assert.equal(await page.locator('.lamp-card').first().isVisible(),false);
  assert.equal(await page.locator('#modeShort').textContent(),'Мониторинг');
  await layout('weather home');
  assert.deepEqual(errors,[],'admin browser errors '+width);
  // Installer works even if Web Serial or its external script is unavailable.
  await page.goto(url+'/');
  await page.locator('#download').waitFor({state:'visible'});
  const manifest=JSON.parse(fs.readFileSync(path.join(root,'manifest.json'),'utf8'));
  const name='lunny-sad-esp8266-v'+manifest.version.replace(/ /g,'-')+'.bin';
  assert.equal(await page.locator('#version').textContent(),'v'+manifest.version);
  assert.equal(await page.locator('#releaseChannel').textContent(),/beta/i.test(manifest.version)?'Тестовая сборка':'Стабильная версия');
  assert.equal(await page.locator('#download').getAttribute('href'),'./firmware/'+name);
  assert.equal(await page.locator('#download').getAttribute('download'),name);
  assert.equal(await page.locator('#fileName').textContent(),name);
  assert.deepEqual(fs.readFileSync(path.join(root,'firmware',name)),fs.readFileSync(path.join(root,'firmware','lunny-sad-esp8266.bin')));
  const downloading=page.waitForEvent('download');
  await page.locator('#download').click();
  const file=await downloading;
  assert.equal(file.suggestedFilename(),name);
  assert.equal(await file.failure(),null);
  assert.equal(await page.locator('#flashAddress').textContent(),'0x0000');
  await layout('installer');
  assert.deepEqual(errors,[],'installer browser errors '+width);
  // Test actual embedded setup and OTA HTML, not a second hand-made demo.
  await page.route(url+'/local-update',r=>r.fulfill({contentType:'text/html; charset=utf-8',body:embedded.UPDATE_WEB}));
  await page.route(url+'/local-setup',r=>r.fulfill({contentType:'text/html; charset=utf-8',body:embedded.SETUP_WEB}));
  await page.route(url+'/api/setup/status',r=>r.fulfill({json:{version:manifest.version,free:1335296,boot:42,bench:true,finished:true,station:true,rtc:true,theme:1,result:'connected',ip:'192.168.1.164'}}));
  await page.route(url+'/api/setup/scan',r=>r.fulfill({json:{ok:true}}));
  await page.route(url+'/api/setup/networks',r=>r.fulfill({json:{busy:false,failed:false,networks:[{ssid:'Домашняя сеть с длинным названием',rssi:-52,open:false,ch:6}],next:-1}}));
  await page.goto(url+'/local-update');
  await page.waitForFunction(()=>document.getElementById('free').textContent.includes('КБ'));
  assert.equal(await page.locator('#version').textContent(),manifest.version);
  assert.equal(await page.locator('html').getAttribute('data-theme'),'forest');
  await layout('embedded OTA');
  await page.evaluate(()=>{document.getElementById('progressBox').hidden=false;document.getElementById('otaStatus').textContent='Обновление успешно установлено · '+document.getElementById('version').textContent;document.getElementById('otaHome').hidden=false});
  await layout('embedded OTA completion');
  await page.goto(url+'/local-setup');
  await page.locator('.network').first().waitFor({state:'visible'});
  await page.locator('.network').first().click();
  await layout('embedded Wi-Fi setup');
  assert.deepEqual(errors,[],'embedded web pages browser errors '+width);
  await context.close();
  console.log('Browser layout/navigation/schedule/download OK:',width+'px');
 }
 }finally{await browser.close()}
}
main().catch(e=>{console.error(e);process.exitCode=1}).finally(()=>server.close());
