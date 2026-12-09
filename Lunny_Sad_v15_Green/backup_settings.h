#pragma once
// Versioned settings backup for this ESP8266 firmware. No network passwords,
// daily lamp counters or plant doses are exported. Validate before mutating.
struct BackupV1 {
  uint32_t magic;uint16_t size;uint8_t plantCount;uint8_t reserved;
  char timezone[48];Plant plants[MAX_PLANTS];ChannelConfig channels[2];
  OledSettings oledSettings;OledAdvancedSettings advanced;WeeklySettings week;
  LightEstimateSettings estimate;uint16_t luxOn[2],luxOff[2],maxMinutes[2];uint8_t clockMode;UserPrefs prefs;
  uint32_t crc;
  SpillSettings spill;uint32_t fullCrc;
  EveningSettings eveningSettings;uint32_t eveningCrc;
  ProjectProfile profile;uint32_t profileCrc;
};
const uint32_t BACKUP_MAGIC=0x4C534231UL;
void backupExport(){
  if(!authorizeWeb())return;
  BackupV1* b=new(std::nothrow) BackupV1();if(!b){errorApi(503,"Недостаточно памяти для резервной копии");return;}
  memset(b,0,sizeof(*b));b->magic=BACKUP_MAGIC;b->size=sizeof(*b);b->plantCount=cfg.plantCount;
  memcpy(b->timezone,cfg.timezone,sizeof(b->timezone));
  for(uint8_t i=0;i<cfg.plantCount;i++){b->plants[i]=cfg.plants[i];b->plants[i].doseLuxHours=0;}
  memcpy(b->channels,cfg.channels,sizeof(b->channels));b->oledSettings=oledCfg;b->advanced=oledAdv;b->week=weekCfg;b->estimate=lightEstimate;b->clockMode=clockCfg.mode;b->prefs=userPrefs;b->prefs.crc=crc32bytes((const uint8_t*)&b->prefs,offsetof(UserPrefs,crc));
  memcpy(b->luxOn,smartCfg.luxOn,sizeof(b->luxOn));memcpy(b->luxOff,smartCfg.luxOff,sizeof(b->luxOff));memcpy(b->maxMinutes,smartCfg.maxMinutes,sizeof(b->maxMinutes));
  b->crc=crc32bytes((const uint8_t*)b,offsetof(BackupV1,crc));b->spill=spillCfg;b->spill.crc=crc32bytes((const uint8_t*)&b->spill,offsetof(SpillSettings,crc));b->fullCrc=crc32bytes((const uint8_t*)b,offsetof(BackupV1,fullCrc));b->eveningSettings=evening;b->eveningSettings.date=0;b->eveningSettings.latched=0;b->eveningSettings.crc=crc32bytes((const uint8_t*)&b->eveningSettings,offsetof(EveningSettings,crc));b->eveningCrc=crc32bytes((const uint8_t*)b,offsetof(BackupV1,eveningCrc));b->profile=project;b->profileCrc=crc32bytes((const uint8_t*)b,offsetof(BackupV1,profileCrc));
  server.sendHeader("Cache-Control","no-store");server.setContentLength(sizeof(*b)*2);server.send(200,"text/plain","");
  static const char hex[]="0123456789ABCDEF";char row[128];const uint8_t* src=(const uint8_t*)b;auto client=server.client();
  for(size_t offset=0;offset<sizeof(*b);offset+=64){size_t n=sizeof(*b)-offset;if(n>64)n=64;for(size_t i=0;i<n;i++){row[i*2]=hex[src[offset+i]>>4];row[i*2+1]=hex[src[offset+i]&15];}if(client.write((const uint8_t*)row,n*2)!=n*2)break;}
  delete b;
}
int hexDigit(char c){return c>='0'&&c<='9'?c-'0':c>='A'&&c<='F'?c-'A'+10:c>='a'&&c<='f'?c-'a'+10:-1;}
bool validBackup(const BackupV1& b){
  if(b.magic!=BACKUP_MAGIC||(b.size!=sizeof(b)&&b.size!=offsetof(BackupV1,spill)&&b.size!=offsetof(BackupV1,eveningSettings)&&b.size!=offsetof(BackupV1,profile))||b.plantCount>MAX_PLANTS||b.crc!=crc32bytes((const uint8_t*)&b,offsetof(BackupV1,crc))||!memchr(b.timezone,0,sizeof(b.timezone))||strlen(b.timezone)<3||b.clockMode>3||!validUserPrefs(b.prefs))return false;
  for(uint8_t i=0;i<b.plantCount;i++){const Plant& p=b.plants[i];if(!p.id||p.id==65535||!memchr(p.name,0,sizeof(p.name))||!p.name[0]||p.active>1||p.channel<1||p.channel>2||p.goalLuxHours<1000||p.goalLuxHours>2000000||!isfinite(p.factor)||p.factor<.2f||p.factor>5)return false;for(uint8_t j=0;j<i;j++)if(p.id==b.plants[j].id)return false;}
  for(uint8_t i=0;i<2;i++){const ChannelConfig& c=b.channels[i];if(c.mode>2||c.startHour>23||c.endHour>23||c.startMinute>59||c.endMinute>59||b.week.days[i]>127||b.luxOn[i]<50||b.luxOn[i]>30000||b.luxOff[i]<=b.luxOn[i]||b.luxOff[i]>40000||b.maxMinutes[i]>1440||b.estimate.lampLux[i]>30000)return false;}
  const OledSettings& o=b.oledSettings;const OledAdvancedSettings& a=b.advanced;
  return o.magic==OLED_SETTINGS_MAGIC&&o.showCountdown<=1&&o.splash<=1&&o.brightness&&((o.reserved&3)<=2)&&(((o.reserved>>2)&3)<=2)&&!(o.reserved&128)&&a.magic==OLED_ADV_MAGIC&&a.pageMode<=3&&a.rotateSeconds>=4&&a.rotateSeconds<=30&&a.sleepMinutes<=120&&a.nightEnabled<=1&&a.nightBrightness&&a.nightStart<=23&&a.nightEnd<=23&&b.week.magic==WEEKLY_SETTINGS_MAGIC&&b.estimate.magic==LIGHT_ESTIMATE_MAGIC&&b.estimate.ambientPercent<=100;
}
void backupImport(){
  if(!authorizeWeb())return;
  if(otaBusy||networkTesting||networkRequested||pendingReboot){errorApi(409,"Контроллер занят");return;}
  const String raw=server.arg("plain");const bool old=raw.length()==offsetof(BackupV1,spill)*2;const bool previous=raw.length()==offsetof(BackupV1,eveningSettings)*2;const bool beforeProject=raw.length()==offsetof(BackupV1,profile)*2;if(!old&&!previous&&!beforeProject&&raw.length()!=sizeof(BackupV1)*2){errorApi(400,"Неверный размер резервной копии");return;}
  BackupV1* b=new(std::nothrow) BackupV1();if(!b){errorApi(503,"Недостаточно памяти");return;}
  memset(b,0,sizeof(*b));uint8_t* dst=(uint8_t*)b;bool ok=true;for(size_t i=0;i<raw.length()/2;i++){int hi=hexDigit(raw[2*i]),lo=hexDigit(raw[2*i+1]);if(hi<0||lo<0){ok=false;break;}dst[i]=(hi<<4)|lo;}
  if(!ok||b->size!=raw.length()/2||!validBackup(*b)||(!old&&!previous&&!beforeProject&&(!validProject(b->profile)||b->profileCrc!=crc32bytes((const uint8_t*)b,offsetof(BackupV1,profileCrc))))||(!old&&!previous&&(!validEvening(b->eveningSettings)||b->eveningCrc!=crc32bytes((const uint8_t*)b,offsetof(BackupV1,eveningCrc))))||(!old&&(!validSpill(b->spill)||b->fullCrc!=crc32bytes((const uint8_t*)b,offsetof(BackupV1,fullCrc))))){delete b;errorApi(400,"Файл повреждён или несовместим");return;}
  for(uint8_t ch=0;ch<2;ch++)if(b->channels[ch].mode==2){const ChannelConfig& c=b->channels[ch];uint16_t latest=(!old&&!previous)?b->eveningSettings.latest:evening.latest;if(c.startHour*60U+c.startMinute>latest||c.endHour*60U+c.endMinute<=latest){delete b;errorApi(400,"Резервная копия содержит несовместимое вечернее расписание");return;}}
  accountRelays();allOff();clearManualOverride(0);clearManualOverride(1);
  cfg.plantCount=b->plantCount;cfg.nextPlantId=1;memset(cfg.plants,0,sizeof(cfg.plants));memset(doseRemainder,0,sizeof(doseRemainder));
  for(uint8_t i=0;i<cfg.plantCount;i++){cfg.plants[i]=b->plants[i];cfg.plants[i].doseLuxHours=0;if(cfg.nextPlantId<=cfg.plants[i].id)cfg.nextPlantId=cfg.plants[i].id+1;}
  memcpy(cfg.timezone,b->timezone,sizeof(cfg.timezone));memcpy(cfg.channels,b->channels,sizeof(cfg.channels));oledCfg=b->oledSettings;oledAdv=b->advanced;weekCfg=b->week;lightEstimate=b->estimate;clockCfg.mode=b->clockMode;userPrefs=b->prefs;prefsSavePending=true;
  memcpy(smartCfg.luxOn,b->luxOn,sizeof(smartCfg.luxOn));memcpy(smartCfg.luxOff,b->luxOff,sizeof(smartCfg.luxOff));memcpy(smartCfg.maxMinutes,b->maxMinutes,sizeof(smartCfg.maxMinutes));
  if(!old){spillCfg=b->spill;spillSavePending=true;}else{spillCfg={SPILL_MAGIC,{0,0},0,{0,0,0},0};spillSavePending=true;}if(!old&&!previous){evening.earliest=b->eveningSettings.earliest;evening.latest=b->eveningSettings.latest;evening.threshold=b->eveningSettings.threshold;evening.confirmMinutes=b->eveningSettings.confirmMinutes;eveningSavePending=true;duskTiming=false;}if(!old&&!previous&&!beforeProject)applyProject(b->profile);windowLightValid=false;delete b;luxValid=false;ahtDataValid=false;bmpDataValid=false;configureTime();clockModePending=true;oledReinitPending=true;oledSettingsDirty=true;oledAdvancedDirty=true;
  configSavePending=smartSavePending=weeklySavePending=clockSavePending=lightEstimateSavePending=true;automationPending=true;statusCacheDirty=true;luxDemand[0]=luxDemand[1]=false;
  server.send(200,"text/plain; charset=utf-8","Настройки приняты. Световая доза растений сброшена.");
}
