/* Browser-only LUNNY-SAD demonstration. No network, USB, or controller access. */
(function(root){
'use strict';
const clone=v=>JSON.parse(JSON.stringify(v));
const clamp=(v,lo,hi)=>Math.min(hi,Math.max(lo,v));
const pad=n=>String(n).padStart(2,'0');
const minute=s=>Number(s.slice(0,2))*60+Number(s.slice(3,5));
const round=(v,n=1)=>Math.round(v*10**n)/10**n;
const clean=v=>String(v??'').trim();
const num=(v,lo,hi,integer=false)=>{
 const n=Number(v);if(v===''||v===null||v===undefined||!Number.isFinite(n)||n<lo||n>hi||(integer&&!Number.isInteger(n)))throw Error('Проверьте диапазон значений');return n;
};
const flag=v=>num(v,0,1,true);
const localDate=d=>new Date(d.getTime()-d.getTimezoneOffset()*60000).toISOString().slice(0,19);
const clockText=d=>[d.getHours(),d.getMinutes(),d.getSeconds()].map(pad).join(':');
const defaultProject=()=>({title:'',subtitle:'',version:'',plantsLabel:'',scheduleLabel:'',eventsLabel:'',name1:'',name2:'',hidden:0,channels:3,plants:1,icon:0,icon1:1,icon2:1,wide:0,order:'0123'});
function validateProject(data){const p={};for(const [k,max] of Object.entries({title:47,subtitle:71,version:19,plantsLabel:23,scheduleLabel:23,eventsLabel:23,name1:47,name2:47})){const v=data[k];if(typeof v!=='string'||new TextEncoder().encode(v.trim()).length>max||/[\x00-\x1f]/.test(v))throw Error('Неверное название');p[k]=v.trim()}for(const [k,max] of Object.entries({hidden:255,channels:3,plants:1,icon:11,icon1:11,icon2:11,wide:15}))p[k]=num(data[k],0,max,true);if(typeof data.order!=='string'||[...data.order].sort().join('')!=='0123')throw Error('Порядок карточек');p.order=data.order;return p}
function initial(now,legacy=false){
 const start=new Date(2026,5,15,12,40,0).getTime();
 return {v:1,boot:now,updated:now,virtual:start,rawLux:3240,roomLux:0,duskAt:null,physicalSpill1:1500,physicalSpill2:800,test:{stage:0,error:0,mask:0,sample:0,base:0,spill1:0,spill2:0,at:0,beat:0,background:0},rawTemp:23.5,rawHumidity:56,rawPressure:1012,
   connected:{sensor:true,aht:true,bmp:true,rtc:true,oled:true},nextId:4,
   cfg:{project:defaultProject(),profileRev:1,theme:0,ip:'192.0.2.18',wifi:'HOME+NET',ssid:'LUNNY-DEMO',tz:'MSK-3',rtc:true,clockMode:0,clockSource:1,
     sensor:true,oled:true,rtcFound:true,rtcValid:true,weekday:1,lux:3240,ahtOK:true,bmpOK:true,
     climateValid:true,ahtDataValid:true,bmpDataValid:true,airTemp:23.5,airHumidity:56,pressure:1012,
     allLightsPaused:false,r1:true,r2:false,days1:127,days2:127,
     start1:'08:00',end1:'22:00',start2:'09:00',end2:legacy?'18:00':'22:00',
     modeSmart1:true,modeSmart2:true,autoMode1:legacy?0:2,autoMode2:legacy?0:2,mode1:legacy?'SMART':'EVENING',mode2:legacy?'SMART':'EVENING',eveningEarliest:900,eveningLatest:1080,eveningThreshold:300,eveningConfirm:15,eveningLatched:false,
     manual1:false,manual2:false,manualOn1:false,manualOn2:false,manualUntil1:0,manualUntil2:0,
     luxOn1:4000,luxOff1:5500,luxOn2:2500,luxOff2:3500,maxMin1:480,maxMin2:420,
     usedMin1:205,usedMin2:125,timer1:0,timer2:0,reason1:'Недостаточно света · досвет',reason2:'Естественного света достаточно',
     oledCountdown:1,oledBrightness:180,oledSplash:1,oledAwake:true,oledPageMode:0,oledCurrentPage:0,
     oledRotateSeconds:7,oledSleepMinutes:0,oledNightEnabled:1,oledNightBrightness:24,oledNightStart:22,oledNightEnd:7,
     oledTimerSec:0,oledSize:0,oledAddress:0,oledShowIP:1,oledFlip:0,oledSkipMissing:1,oledI2cErrors:0,oledNightActive:false,
     ambientPercent:100,spill1:1500,spill2:800,spillCalibrated:3,windowLux:3240,ambientLux:3240,windowValid:true,lightTest:0,lampLux1:8000,lampLux2:6000,plantLux1:11240,plantLux2:3240,
     lampName1:'',lampName2:'',calLux:100,calTemp:0,calHumidity:0,calPressure:0,resetReason:'Виртуальный запуск',
     loopMax:32,uptime:0,wifiReconnects:0,eepromCommits:0,heapBlock:21824,heapFrag:5,rssi:-54,seenSensors:31,
     panelMask:0,heapLevel:0,freeHeap:26352,minFreeHeap:24768,sensorAge:0,sensorErrors:0,
     plants:[
       {id:1,name:'Фикус Бенджамина',goal:84000,dose:43600,factor:1,channel:1,active:true,percent:52},
       {id:2,name:'Фиалка (сенполия)',goal:90000,dose:61200,factor:1,channel:2,active:true,percent:68},
       {id:3,name:'Орхидея фаленопсис',goal:78000,dose:38200,factor:1,channel:1,active:true,percent:49}
     ]},
   pauseDay:null,timers:[0,0],used:[205*60,125*60],demand:[true,false],clockValid:true,
   journal:[[16,0,Math.floor(start/1000)],[1,0,Math.floor(start/1000)],[5,0,Math.floor(start/1000)],[11,0,Math.floor(start/1000)]],
   history:Array.from({length:24},(_,i)=>[i*1800,Math.round((1200+4200*Math.max(0,Math.sin(i/23*Math.PI)))/10),Math.round(220+18*Math.sin(i/23*Math.PI)),Math.round(58-8*Math.sin(i/23*Math.PI)),1011+Math.round(Math.sin(i/7)),15]),
   lastHistory:0,oledTouch:now,oledView:null,oledViewAt:now,oledSplashUntil:0,oledRotateAt:now,day:localDate(new Date(start)).slice(0,10)};
}
function create(options={}){
 const now=options.now||Date.now;
 let m=initial(now(),!!options.legacy);
 const uptime=()=>Math.floor((now()-m.boot)/1000)+43200;
 const event=code=>{m.journal.unshift([code,uptime(),m.clockValid?Math.floor(m.virtual/1000):0]);m.journal.length=Math.min(24,m.journal.length)};
 const schedule=(ch,d)=>{
  const c=m.cfg,mask=c['days'+ch],a=minute(c['start'+ch]),b=minute(c['end'+ch]),t=d.getHours()*60+d.getMinutes(),day=d.getDay();
  if(a===b)return !!(mask&(1<<day));
  if(a<b)return !!(mask&(1<<day))&&t>=a&&t<b;
  return (t>=a&&!!(mask&(1<<day)))||(t<b&&!!(mask&(1<<((day+6)%7))));
 };
 // Match the controller's wall-clock overrides and independent duration timers.
 function boundary(ch,d){
  const c=m.cfg,start=minute(c['start'+ch]),end=minute(c['end'+ch]);
  const nowMin=d.getHours()*60+d.getMinutes();
  const delta=v=>(v-nowMin+1440)%1440||1440;
  const minutes=start===end?1440-nowMin:Math.min(delta(start),delta(end));
  return Math.floor(d.getTime()/1000)+minutes*60-d.getSeconds();
 }
 function clearManual(ch){
  const c=m.cfg;
  c['manual'+ch]=c['manualOn'+ch]=false;
  c['manualUntil'+ch]=m.timers[ch-1]=0;
 }
 function inheritedOvernight(ch,d){
  const c=m.cfg,start=minute(c['start'+ch]),end=minute(c['end'+ch]);
  return start>end&&d.getHours()*60+d.getMinutes()<end&&schedule(ch,d);
 }
 function tick(){
  const t=now(),dt=Math.max(0,Math.min(120,(t-m.updated)/1000));
  m.virtual+=Math.max(0,t-m.updated);m.updated=t;
  const c=m.cfg,d=new Date(m.virtual);
  const day=localDate(d).slice(0,10);if(m.clockValid&&day>m.day){m.day=day;m.used=[0,0];c.plants.forEach(p=>p.dose=0);m.demand=[false,false];c.eveningLatched=false;m.duskAt=null}
  if(m.clockValid&&c.allLightsPaused&&m.pauseDay&&day>m.pauseDay&&![1,2].some(ch=>inheritedOvernight(ch,d))){
   c.allLightsPaused=false;m.pauseDay=null;event(14);
  }
  c.manualResume=c.allLightsPaused&&!m.pauseDay;
  c.rtc=m.clockValid;c.time=m.clockValid?clockText(d):'--:--:--';c.weekday=d.getDay();
  c.rtcFound=m.connected.rtc;c.rtcValid=m.connected.rtc&&m.clockValid;
  c.clockSource=!m.clockValid?0:c.clockMode===1?3:c.clockMode===2?2:c.clockMode===3?1:m.connected.rtc?1:c.wifi==='HOME+NET'?2:3;
  c.sensor=m.connected.sensor;c.ahtOK=c.ahtDataValid=m.connected.aht;c.bmpOK=c.bmpDataValid=m.connected.bmp;c.climateValid=c.ahtDataValid&&c.bmpDataValid;
  c.oled=m.connected.oled&&c.oledSize!==2;
  const test=m.test;
  if(test.stage>=1&&test.stage<=7){
    if(t-test.beat>12000||!c.sensor||c.allLightsPaused){test.stage=9;test.error=1}
    else if(Math.abs(m.rawLux+m.roomLux-test.background)>Math.max(50,test.background*.08)){test.stage=9;test.error=4}
    else {test.stage=Math.min(8,1+Math.floor((t-test.at)/4000));if(test.stage===8){test.spill1=test.mask&1?m.physicalSpill1:0;test.spill2=test.mask&2?m.physicalSpill2:0}}
  }
  const active=test.stage>=1&&test.stage<=7;
  const phaseMask=test.stage===2?test.mask&1:test.stage===4?test.mask&2:test.stage===6?test.mask:0;
  c.lightTest=test.stage;
  if(active){c.r1=!!(phaseMask&1);c.r2=!!(phaseMask&2)}
  c.lux=c.sensor?round(clamp((m.rawLux+m.roomLux+(c.r1?m.physicalSpill1:0)+(c.r2?m.physicalSpill2:0))*c.calLux/100,0,99999)):0;
  test.sample=m.rawLux+m.roomLux+(c.r1?m.physicalSpill1:0)+(c.r2?m.physicalSpill2:0);
  if(active&&test.sample>=54000){test.stage=9;test.error=3}
  c.windowValid=c.sensor&&!active&&test.sample<54000;
  c.windowLux=c.windowValid?round(Math.max(0,c.lux-(c.r1?c.spill1*c.calLux/100:0)-(c.r2?c.spill2*c.calLux/100:0))):0;
  c.ambientLux=c.windowLux*c.ambientPercent/100;
  const mins=d.getHours()*60+d.getMinutes();
  if(m.clockValid&&day===m.day&&!active&&!c.eveningLatched&&[c.autoMode1,c.autoMode2].includes(2)){if(mins>=c.eveningLatest)c.eveningLatched=true;else if(mins>=c.eveningEarliest&&c.windowValid&&!c.r1&&!c.r2&&c.windowLux<=c.eveningThreshold){if(m.duskAt===null)m.duskAt=t;if(t-m.duskAt>=c.eveningConfirm*60000)c.eveningLatched=true}else m.duskAt=null;}else m.duskAt=null;
  const oldOn=[c.r1,c.r2];
  c.airTemp=round(clamp(m.rawTemp+c.calTemp,-40,85));c.airHumidity=round(clamp(m.rawHumidity+c.calHumidity,0,100));c.pressure=round(m.rawPressure+c.calPressure);
  c.sensorAge=c.sensor?0:999999;c.uptime=uptime();c.seenSensors=31;
  c.rssi=c.wifi==='AP'?0:-54;
  c.oledNightActive=!!c.oledNightEnabled&&m.clockValid&&c.oledNightStart!==c.oledNightEnd&&(c.oledNightStart<c.oledNightEnd?(d.getHours()>=c.oledNightStart&&d.getHours()<c.oledNightEnd):(d.getHours()>=c.oledNightStart||d.getHours()<c.oledNightEnd));
  if(c.oledSleepMinutes&&t-m.oledTouch>=c.oledSleepMinutes*60000)c.oledAwake=false;
  const pages=c.oledSkipMissing?[0,...(c.sensor?[1]:[]),...(c.ahtOK||c.bmpOK?[2]:[])]:[0,1,2];
  if(m.oledView!==null&&t-m.oledViewAt>=60000){m.oledView=null;m.oledRotateAt=t}
  c.oledCurrentPage=m.oledView!==null?m.oledView:c.oledPageMode===3?pages[Math.floor((t-m.oledRotateAt)/1000/c.oledRotateSeconds)%pages.length]:c.oledPageMode;
  for(let ch=1;ch<=2;ch++){
   const i=ch-1;
   if(c['r'+ch])m.used[i]+=dt;
   c['usedMin'+ch]=Math.floor(m.used[i]/60);
   const until=c['manualUntil'+ch];
   if((m.timers[i]&&t>=m.timers[i])||(m.clockValid&&until&&m.virtual>=until*1000))clearManual(ch);
   c['timer'+ch]=m.timers[i]?Math.max(0,Math.ceil((m.timers[i]-t)/1000)):0;
   const limit=c['maxMin'+ch]>0&&m.used[i]>=c['maxMin'+ch]*60;
   const mode=c['autoMode'+ch],smart=mode===0,manual=c['manual'+ch];
   const ambient=mode===2&&(c.eveningLatched||oldOn.some(Boolean)||!schedule(ch,d)||day!==m.day)?0:c.ambientLux;
   if(ambient<=c['luxOn'+ch])m.demand[i]=true;
   else if(ambient>=c['luxOff'+ch])m.demand[i]=false;
   const need=c.plants.some(p=>p.channel===ch&&p.active&&p.dose<p.goal);
   let on=false,reason='';
   if(!(c.project.channels&(1<<i)))reason='Канал отключён администратором';
   else if(active&&test.stage<8){on=!!(phaseMask&(1<<i));reason='Проверка засветки датчика'}
   else if(c.allLightsPaused)reason='Общая пауза освещения';
   else if(limit)reason='Дневной лимит достигнут';
   else if(manual){on=c['manualOn'+ch];reason=on?'Ручное включение':'Ручное выключение'}
   else if(!m.clockValid)reason='Установите время';
   else if(!schedule(ch,d))reason='Вне расписания';
   else if(!c.project.plants&&mode!==1)reason='Модуль растений отключён — выберите расписание';
   else if(mode===2){on=c.eveningLatched&&day===m.day&&need&&c['lampLux'+ch]>0;reason=!c.eveningLatched?'Дневной цикл: ожидание сумерек':!need?'Норма растений набрана':on?'Вечерний досвет: датчик не влияет':'Укажите вклад лампы'}
   else if(!smart){on=true;reason='Работа по расписанию'}
   else if(!c.sensor||!c.windowValid)reason='Нет данных BH1750';
   else if(!need)reason='Норма растений выполнена';
   else {on=m.demand[i];reason=on?'Недостаточно света · досвет':'Естественного света достаточно'}
   c['r'+ch]=on;c['reason'+ch]=reason;
   c['mode'+ch]=manual?(c['manualOn'+ch]?'MANUAL ON':'MANUAL OFF'):(mode===2?'EVENING':smart?'SMART':'SCHEDULE');
   c['plantLux'+ch]=round(ambient+(on?c['lampLux'+ch]:0));
  }
  for(const p of c.plants){
   if(c.project.plants&&(c.project.channels&(1<<(p.channel-1)))&&p.active&&m.clockValid&&day===m.day&&!active)p.dose=Math.min(200000000,round(p.dose+c['plantLux'+p.channel]*p.factor*dt/3600));
   p.percent=clamp(Math.round(p.dose/p.goal*100),0,100);
  }
  const ends=[1,2].filter(ch=>c['r'+ch]).map(ch=>{
   if(c['timer'+ch])return c['timer'+ch];
   if(!m.clockValid)return 0;
   return (c['manual'+ch]?c['manualUntil'+ch]:boundary(ch,d))-Math.floor(m.virtual/1000);
  }).filter(v=>v>0);
  c.oledTimerSec=ends.length?Math.min(...ends):0;
  c.lux=c.sensor?round(clamp((m.rawLux+m.roomLux+(c.r1?m.physicalSpill1:0)+(c.r2?m.physicalSpill2:0))*c.calLux/100,0,99999)):0;
  c.count=c.plants.length;
 }
 function changed(){m.cfg.eepromCommits++;tick();return 'Демо: настройки сохранены'}
 function plantData(data){
  const name=clean(data.name);if(!name||new TextEncoder().encode(name).length>63)throw Error('Проверьте название растения');
  return {name,goal:num(data.goal,1000,2000000,true),factor:num(data.factor,.2,5),channel:num(data.channel,1,2,true),active:data.active===undefined?true:!!flag(data.active)};
 }
 function snapshot(){
  // Demo backup is intentionally NOT compatible with device .lsb files.
  const data=clone(m.cfg);return JSON.stringify({format:'lunny-demo-v1',config:data});
 }
 function request(path,data){
  tick();const c=m.cfg;const [url,query='']=path.split('?');
  if(m.test.stage>0&&m.test.stage<8&&data&&url!=='/api/light-test'&&!(url==='/api/lights'&&data.state==='OFF'))throw Error('Сначала завершите проверку');
  if(data&&!c.project.plants&&(url.startsWith('/api/plant/')||url==='/api/light-estimate'))throw Error('Модуль растений отключён');
  switch(url){
   case '/api/project':{
     if(!data)return JSON.stringify({...c.project,name1:c.lampName1,name2:c.lampName2});
     const p=validateProject(data),change=p.channels!==c.project.channels||p.plants!==c.project.plants;
     if(change&&String(data.confirm)!=='1')throw Error('Подтвердите остановку оборудования');
     if(change){c.allLightsPaused=true;m.pauseDay=null;clearManual(1);clearManual(2);m.test.stage=0;m.duskAt=null;}
     c.project=p;c.lampName1=p.name1;c.lampName2=p.name2;c.profileRev++;changed();return JSON.stringify(p);
   }
   case '/api/light-test':{
     const test=m.test;
     if(!data){test.beat=now();return JSON.stringify(test)}
     if(data.action==='start'){
       if(!c.sensor||c.allLightsPaused||test.stage>0&&test.stage<8)throw Error('Датчик недоступен или проверка уже идёт');
       const mask=num(data.mask,1,3,true);if(!c.project.plants||(mask&c.project.channels)!==mask)throw Error('Модуль или канал отключён');for(let i=0;i<2;i++)if(mask&(1<<i)&&c['maxMin'+(i+1)]&&m.used[i]+25>c['maxMin'+(i+1)]*60)throw Error('Суточный лимит');
       m.test={stage:1,error:0,mask,sample:m.rawLux+m.roomLux,base:m.rawLux+m.roomLux,spill1:0,spill2:0,at:now(),beat:now(),background:m.rawLux+m.roomLux};tick();
     }else if(data.action==='cancel'){test.stage=9;test.error=5;tick()}
     else if(data.action==='apply'){
       if(test.stage!==8)throw Error('Нет результата');
       const ambient=num(data.ambientPercent,0,100,true),lamp1=num(data.lampLux1,0,30000,true),lamp2=num(data.lampLux2,0,30000,true);
       if(test.mask&1)c.spill1=test.spill1;if(test.mask&2)c.spill2=test.spill2;c.spillCalibrated|=test.mask;
       Object.assign(c,{ambientPercent:ambient,lampLux1:lamp1,lampLux2:lamp2});test.stage=0;changed();
     }else throw Error('Команда');
     return JSON.stringify(m.test);
   }
   case '/api/ha/status':{if(!c.haEnabled)throw Error('Интеграция выключена');return JSON.stringify({api:1,id:'abcdef',luxValid:!!c.sensor,ahtValid:!!c.ahtDataValid,bmpValid:!!c.bmpDataValid})}
   case '/api/ha/config':{if(data){c.haEnabled=String(data.enabled)==='1';c.haKey=data.key||c.haKey||'';}return JSON.stringify({enabled:!!c.haEnabled,key:c.haKey||'',ready:true,seen:false,age:0})}
   case '/api/theme':{if(!data||!/^[0-5]$/.test(String(data.theme)))throw Error('Неизвестная тема');c.theme=Number(data.theme);return JSON.stringify({theme:c.theme})}
   case '/api/status':{const out=clone(c);if(new URLSearchParams(query).get('summary')==='1')delete out.plants;return JSON.stringify(out)}
   case '/api/events':return JSON.stringify(m.journal);
   case '/api/history':return JSON.stringify(m.history);
   case '/api/relay':{
    const ch=num(data.ch,1,2,true),cmd=data.state;if(!['ON','OFF','AUTO'].includes(cmd))throw Error('Неизвестная команда');
    if(!(c.project.channels&(1<<(ch-1)))&&cmd!=='OFF')throw Error('Канал отключён');if(cmd==='ON'&&c.allLightsPaused)throw Error('Сначала снимите общую паузу');
    if(cmd==='ON'&&c['maxMin'+ch]&&m.used[ch-1]>=c['maxMin'+ch]*60)throw Error('Суточный лимит достигнут');
    const mins=num(data.minutes??0,0,120,true);
    clearManual(ch);
    if(cmd!=='AUTO'){
     c['manual'+ch]=true;c['manualOn'+ch]=cmd==='ON';
     if(cmd==='ON'&&mins)m.timers[ch-1]=now()+mins*60000;
     else if(m.clockValid)c['manualUntil'+ch]=boundary(ch,new Date(m.virtual));
    }
    tick();return 'Демо: команда выполнена';
   }
   case '/api/lights':if(!['OFF','RESUME'].includes(data.state))throw Error('Команда');c.allLightsPaused=data.state==='OFF';m.pauseDay=c.allLightsPaused&&m.clockValid?localDate(new Date(m.virtual)).slice(0,10):null;
    clearManual(1);clearManual(2);event(c.allLightsPaused?15:14);return changed();
   case '/api/plant/add':if(c.plants.length>=30)throw Error('Достигнут лимит 30 растений');c.plants.push({id:m.nextId++,...plantData(data),dose:0,percent:0});return changed();
   case '/api/plant/edit':{const p=c.plants.find(x=>x.id===Number(data.id));if(!p)throw Error('Растение не найдено');Object.assign(p,plantData(data));return changed()}
   case '/api/plant/delete':{const id=Number(data.id);if(!c.plants.some(x=>x.id===id))throw Error('Растение не найдено');c.plants=c.plants.filter(p=>p.id!==id);return changed()}
   case '/api/evening':{const earliest=num(data.earliest,0,1438,true),latest=num(data.latest,1,1439,true),threshold=num(data.threshold,20,5000,true),confirm=num(data.confirm,1,60,true);if(earliest>=latest)throw Error('Проверьте время');for(let ch=1;ch<=2;ch++)if(c['autoMode'+ch]===2&&(minute(c['start'+ch])>latest||minute(c['end'+ch])<=latest))throw Error('Крайнее время должно входить в расписание');Object.assign(c,{eveningEarliest:earliest,eveningLatest:latest,eveningThreshold:threshold,eveningConfirm:confirm});m.duskAt=null;return changed()}
   case '/api/schedule':{if(!c.project.plants&&Number(data.mode)!==1)throw Error('Выберите расписание');
    const ch=num(data.ch,1,2,true),re=/^(?:[01]\d|2[0-3]):[0-5]\d$/;
    if(!re.test(data.start)||!re.test(data.end))throw Error('Некорректное время');
    const on=num(data.luxOn,50,30000,true),off=num(data.luxOff,on+1,40000,true),mode=num(data.mode,0,2,true);if(mode===2&&(minute(data.start)>c.eveningLatest||minute(data.end)<=c.eveningLatest))throw Error('Интервал должен включать крайнее время досвета');
    Object.assign(c,{['start'+ch]:data.start,['end'+ch]:data.end,['days'+ch]:num(data.days,0,127,true),['luxOn'+ch]:on,['luxOff'+ch]:off,['maxMin'+ch]:num(data.maxMinutes,0,1440,true),['modeSmart'+ch]:mode!==1,['autoMode'+ch]:mode});
    clearManual(ch);m.demand[ch-1]=false;
    return changed();
   }
   case '/api/oled':{
    const defs={size:[0,2],address:[0,2],showIP:[0,1],flip:[0,1],skipMissing:[0,1],countdown:[0,1],brightness:[1,255],splash:[0,1],pageMode:[0,3],rotateSeconds:[4,30],sleepMinutes:[0,120],nightEnabled:[0,1],nightBrightness:[1,255],nightStart:[0,23],nightEnd:[0,23]};
    const patch={};for(const [k,[lo,hi]] of Object.entries(defs))patch['oled'+k[0].toUpperCase()+k.slice(1)]=num(data[k],lo,hi,true);
    Object.assign(c,patch);c.oledAwake=true;m.oledTouch=now();m.oledView=null;m.oledSplashUntil=0;m.oledRotateAt=now();return changed();
   }
   case '/api/oled/view':{
    if(data){if(!c.oled)throw Error('OLED не подключён');const page=num(data.page,0,4,true);m.oledView=page<3?page:null;m.oledViewAt=now();m.oledRotateAt=now();m.oledSplashUntil=page===4?now()+3500:0;c.oledAwake=true;m.oledTouch=now();tick()}
    return JSON.stringify({ip:c.ip,sta:c.wifi!=='AP',page:c.oledCurrentPage,hold:m.oledView===null?0:Math.max(0,Math.ceil((60000-(now()-m.oledViewAt))/1000)),awake:c.oledAwake,night:c.oledNightActive,timer:c.oledTimerSec,splash:now()<m.oledSplashUntil,setup:false,second:new Date(m.virtual).getSeconds(),time:c.time,valid:c.rtc});
   }
   case '/api/oled/wake':if(!c.oled)throw Error('OLED не подключён');c.oledAwake=true;m.oledTouch=now();return 'Демо: экран включён';
   case '/api/light-estimate':{const a=num(data.spill1??c.spill1,0,99999,true),b=num(data.spill2??c.spill2,0,99999,true);if(a!==c.spill1)c.spillCalibrated&=~1;if(b!==c.spill2)c.spillCalibrated&=~2;Object.assign(c,{ambientPercent:num(data.ambientPercent,0,100),lampLux1:num(data.lampLux1,0,30000),lampLux2:num(data.lampLux2,0,30000),spill1:a,spill2:b});return changed();}
   case '/api/clockmode':c.clockMode=num(data.mode,0,3,true);m.clockValid=c.clockMode!==3||m.connected.rtc;return changed();
   case '/api/clock':{const d=new Date(data.local);if(!Number.isFinite(d.getTime()))throw Error('Некорректное время');m.virtual=d.getTime();m.clockValid=true;c.clockMode=1;return changed()}
   case '/api/timezone':c.tz=clean(data.tz);return changed();
   case '/api/preferences':{
    const names=[clean(data.name1),clean(data.name2)];if(names.some(n=>new TextEncoder().encode(n).length>47))throw Error('Название слишком длинное');
    Object.assign(c,{lampName1:names[0],lampName2:names[1],calLux:num(data.lux,25,200,true),calTemp:num(data.temp,-10,10),calHumidity:num(data.humidity,-20,20),calPressure:num(data.pressure,-50,50)});return changed();
   }
   case '/api/reboot':clearManual(1);clearManual(2);m.boot=now();m.journal=[];m.history=[];c.resetReason='Демо: программный перезапуск';event(16);tick();return 'Демо: перезапуск';
   case '/api/factory-reset':if(data?.confirm!=='RESET')throw Error('Сброс не подтверждён');m=initial(now(),!!options.legacy);return 'Демо: исходные данные восстановлены';
   case '/api/backup':return snapshot();
   default:throw Error('Эта функция не подключена в деморежиме');
  }
 }
 function restoreDemo(raw){
  if(typeof raw!=='string'||raw.length>100000)throw Error('Неверный размер');
  let file;try{file=JSON.parse(raw)}catch(e){throw Error('Выберите резервную копию демоверсии .json')}
  const p=file?.config;if(file?.format!=='lunny-demo-v1'||!p||!Array.isArray(p.plants)||p.plants.length>30)throw Error('Несовместимый файл демо');
  // Validate all mutable fields through the same virtual API before replacing the current model.
  const old=clone(m);
  try{
   const fresh=create({now,legacy:true});fresh.request('/api/evening',{earliest:p.eveningEarliest??900,latest:p.eveningLatest??1080,threshold:p.eveningThreshold??300,confirm:p.eveningConfirm??15});for(let ch=1;ch<=2;ch++)fresh.request('/api/schedule',{ch,start:p['start'+ch],end:p['end'+ch],days:p['days'+ch],luxOn:p['luxOn'+ch],luxOff:p['luxOff'+ch],maxMinutes:p['maxMin'+ch],mode:p['autoMode'+ch]??(p['modeSmart'+ch]?0:1)});
   fresh.request('/api/preferences',{name1:p.lampName1,name2:p.lampName2,lux:p.calLux,temp:p.calTemp,humidity:p.calHumidity,pressure:p.calPressure});
   fresh.request('/api/light-estimate',{ambientPercent:p.ambientPercent,lampLux1:p.lampLux1,lampLux2:p.lampLux2,spill1:p.spill1??0,spill2:p.spill2??0});
   const oled={};for(const k of ['size','address','showIP','flip','skipMissing','countdown','brightness','splash','pageMode','rotateSeconds','sleepMinutes','nightEnabled','nightBrightness','nightStart','nightEnd'])oled[k]=p['oled'+k[0].toUpperCase()+k.slice(1)];
   fresh.request('/api/oled',oled);fresh.request('/api/clockmode',{mode:p.clockMode});fresh.request('/api/timezone',{tz:p.tz});
   for(const plant of JSON.parse(fresh.request('/api/status')).plants)fresh.request('/api/plant/delete',{id:plant.id});
   for(const plant of p.plants){fresh.request('/api/plant/add',plant);const s=JSON.parse(fresh.request('/api/status'));fresh.request('/api/plant/edit',{...plant,id:s.plants.at(-1).id,active:plant.active?1:0})}
   const restored=JSON.parse(fresh.request('/api/status'));const c=m.cfg;
   const keys=['eveningEarliest','eveningLatest','eveningThreshold','eveningConfirm','ambientPercent','lampLux1','lampLux2','spill1','spill2','spillCalibrated','lampName1','lampName2','calLux','calTemp','calHumidity','calPressure','clockMode','tz','plants'];
   for(let ch=1;ch<=2;ch++)for(const k of ['start','end','days','luxOn','luxOff','maxMin','modeSmart','autoMode'])keys.push(k+ch);
   for(const k of Object.keys(oled))keys.push('oled'+k[0].toUpperCase()+k.slice(1));
   for(const k of keys)c[k]=restored[k];if(p.project){const next=validateProject({...p.project,name1:c.lampName1,name2:c.lampName2});if(next.channels!==c.project.channels||next.plants!==c.project.plants){c.allLightsPaused=true;m.pauseDay=null;}c.project=next;c.profileRev++}m.nextId=Math.max(0,...c.plants.map(x=>x.id))+1;clearManual(1);clearManual(2);changed();return 'Демо: резервная копия восстановлена';
  }catch(e){m=old;throw e}
 }
 function setEnvironment(key,value){
  tick();const c=m.cfg;
  const limits={rawLux:[0,20000],roomLux:[0,30000],physicalSpill1:[0,30000],physicalSpill2:[0,30000],rawTemp:[0,40],rawHumidity:[0,100],rawPressure:[950,1050]};
  if(limits[key])m[key]=num(value,...limits[key]);
  else if(key==='timeMinute'){const d=new Date(m.virtual),v=num(value,0,1439,true);d.setHours(Math.floor(v/60),v%60,0,0);m.virtual=d.getTime();m.duskAt=null;}
  else if(Object.hasOwn(m.connected,key)){const on=!!value;if(m.connected[key]!==on){m.connected[key]=on;const code={sensor:0,aht:2,bmp:4,rtc:6,oled:8}[key];event(code+(on?1:0));if(key==='sensor'&&!on)c.sensorErrors++;if(key==='rtc'&&c.clockMode===3)m.clockValid=on}}
  else if(key==='clockValid'){const v=!!value;if(m.clockValid!==v){m.clockValid=v;event(v?13:12)}}
  else if(key==='wifi'){if(!['HOME+NET','HOME','AP'].includes(value))throw Error('Режим Wi-Fi');c.wifi=value;c.ssid=value==='AP'?'LUNNY-SAD':'LUNNY-DEMO';c.ip=value==='AP'?'192.168.4.1':'192.0.2.18';event(value==='AP'?10:11)}
  else throw Error('Неизвестный параметр');
  tick();
 }
 return {request,restoreDemo,setEnvironment,environment:()=>({rawLux:m.rawLux,roomLux:m.roomLux,physicalSpill1:m.physicalSpill1,physicalSpill2:m.physicalSpill2,rawTemp:m.rawTemp,rawHumidity:m.rawHumidity,rawPressure:m.rawPressure,...m.connected,clockValid:m.clockValid,wifi:m.cfg.wifi}),reset:()=>{m=initial(now(),!!options.legacy)}};
}
root.LunnyDemo={create};
})(globalThis);
