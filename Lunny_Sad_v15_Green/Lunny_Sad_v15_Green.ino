/*
  Лунный сад v15.0 STA — Green UI + Alerts + Plant Catalog + Advanced OLED — обновлённый адаптивный веб-интерфейс, безопасная обработка веб-запросов, Wi-Fi STA и надёжное управление временем NodeMCU ESP8266
  Hardware: BH1750, optional AHT20 + BMP280, DS3231, SSD1306 128x32 I2C, 2 relay channels.
  Libraries: ESP8266 core, BH1750, RTClib, Adafruit GFX, Adafruit SSD1306, Adafruit AHTX0, Adafruit BMP280 (and Adafruit Unified Sensor dependency).

  Safety: relay outputs are forced OFF during boot and on sensor/RTC failure.
  Plant-light dose is estimated from window BH1750 light plus configured phytolamp contribution per relay channel; this is an approximation, not PPFD/DLI.
*/
#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>
#include <Updater.h>
#include "setup_page.h"
#include <Wire.h>
#include <BH1750.h>
#include "aht_safe.h"
#include "heap_monitor.h"
#include <Adafruit_BMP280.h>
#include <RTClib.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <EEPROM.h>
#include <new>
#include <time.h>
#include <stddef.h>
#include <stdarg.h>

// The web page is in a separate header: Arduino's .ino preprocessor must not parse JavaScript.
#include "web_page.h"
#if __has_include("web_gzip.h")
#include "web_gzip.h"
#define LUNNY_GZIP_AVAILABLE 1
#endif

struct Plant;
struct ChannelConfig;
struct Config;
struct UserPrefs;
struct SpillSettings;
struct EveningSettings;
struct ProjectProfile;

#define RELAY1_PIN 14       // Реле 1: D5 / GPIO14
#define RELAY2_PIN 12       // Реле 2: D6 / GPIO12
#define SDA_PIN 4            // D2 / GPIO4
#define SCL_PIN 5            // D1 / GPIO5
#define RELAY_ACTIVE_LOW 1  // LOW LEVEL TRIGGER: LOW=ВКЛ, HIGH=ВЫКЛ
#define MAX_PLANTS 30
#define EEPROM_BYTES 4096
#define CFG_MAGIC 0x504C5632UL
#define CFG_VERSION 2
#define SAVE_INTERVAL_MS 120000UL
#define SENSOR_INTERVAL_MS 1000UL
#define AUTOMATION_INTERVAL_MS 2000UL
#define WIFI_RETRY_MS 15000UL
#define INTERNET_CHECK_MS 300000UL

// Optional local-network HTTP Basic authentication. Set a unique password to enable.
// Disabled when WEB_AUTH_PASSWORD is empty. Do not expose port 80 to the Internet.
const char WEB_AUTH_USER[] = "garden";
const char WEB_AUTH_PASSWORD[] = "";

// Copy wifi_config.example.h to wifi_config.h and enter your local credentials.
// The local configuration is ignored by Git; the example is safe to publish.
#if __has_include("wifi_config.h")
#include "wifi_config.h"
#else
#include "wifi_config.example.h"
#endif

// Копия параметров сохраняется в EEPROM для совместимости структуры, но при каждом старте берётся из скетча.
#if RELAY_ACTIVE_LOW
const uint8_t RELAY_ON = LOW, RELAY_OFF = HIGH;
#else
const uint8_t RELAY_ON = HIGH, RELAY_OFF = LOW;
#endif

ESP8266WebServer server(80);
BH1750 lightMeter;
Adafruit_BMP280 bmp280;
uint8_t bmpAddress=0;
RTC_DS3231 rtc;
Adafruit_SSD1306 *oledDevice=nullptr;
#define oled (*oledDevice)
uint8_t oledHeight=32;
bool oledReinitPending=false;

struct Plant {
  uint16_t id;
  uint8_t active;
  uint8_t channel;          // 1 or 2
  char name[64];
  uint32_t goalLuxHours;
  uint32_t doseLuxHours;
  float factor;
};
struct ChannelConfig {
  uint8_t mode;             // Legacy EEPROM field; runtime relay overrides are volatile.
  uint8_t startHour, startMinute, endHour, endMinute;
};
struct Config {
  uint32_t magic;
  uint16_t version;
  char wifiSsid[33];
  char wifiPass[65];
  char apSsid[33];
  char apPass[65];
  char timezone[48];        // POSIX TZ string; default Central European incl DST
  uint8_t plantCount;
  uint16_t nextPlantId;
  Plant plants[MAX_PLANTS];
  ChannelConfig channels[2];
  uint32_t doseDate;        // YYYYMMDD in configured local time
  uint32_t crc;
};
Config cfg;
// Clock policy is stored in its own EEPROM record so it survives configuration resets.
struct ClockSettings { uint32_t magic; uint8_t mode; uint8_t reserved[3]; uint32_t lastSyncEpoch; };
const uint32_t CLOCK_SETTINGS_MAGIC=0x434C4B31UL; // CLK1
ClockSettings clockCfg={CLOCK_SETTINGS_MAGIC,0,{0x72,0,0},0}; // auto/manual/NTP/RTC
bool clockSettingsValid=false;
// Approximate light at plant canopy: ambient window lux is scaled, lamp lux is added only while that channel is ON.
struct LightEstimateSettings { uint32_t magic; uint16_t ambientPercent; uint16_t lampLux[2]; };
const uint32_t LIGHT_ESTIMATE_MAGIC=0x4C455331UL;
LightEstimateSettings lightEstimate={LIGHT_ESTIMATE_MAGIC,25,{8000,8000}};

bool sensorOK=false, rtcOK=false, rtcTimeValid=false, oledOK=false, luxValid=false;
uint8_t oledI2CAddress=0;
uint32_t oledTransferErrors=0;
// OLED settings are stored in a separate EEPROM slot to preserve v9 plant/Wi-Fi configuration.
struct OledSettings { uint32_t magic; uint8_t showCountdown; uint8_t brightness; uint8_t splash; uint8_t reserved; }; // OLED hardware: bits 0..1 = 32/64/off, bits 2..3 = auto/3C/3D
const uint32_t OLED_SETTINGS_MAGIC=0x4F4C4431UL;
OledSettings oledCfg={OLED_SETTINGS_MAGIC,1,180,1,0};
// EEPROM extension appended after all old records; existing config remains compatible.
struct OledAdvancedSettings {
  uint32_t magic;
  uint8_t pageMode;       // 0=overview 1=light 2=climate 3=rotate
  uint8_t rotateSeconds;  // 4..30
  uint8_t sleepMinutes;   // 0=always on, 1..120=idle sleep
  uint8_t nightEnabled;   // 0/1
  uint8_t nightBrightness;// OLED contrast during night hours
  uint8_t nightStart;     // hours 0..23
  uint8_t nightEnd;       // hours 0..23
};
const uint32_t OLED_ADV_MAGIC=0x4F414431UL;
OledAdvancedSettings oledAdv={OLED_ADV_MAGIC,0,7,0,0,24,22,7};
bool oledAdvancedDirty=false;
uint8_t oledEffectiveContrast=0;
struct PanelSettings { uint32_t magic; uint16_t hiddenMask; uint16_t reserved; };
const uint32_t PANEL_SETTINGS_MAGIC=0x504E4C31UL;
PanelSettings panelCfg={PANEL_SETTINGS_MAGIC,0,0};
bool panelSettingsValid=false;
struct WeeklySettings { uint32_t magic; uint8_t days[2]; uint8_t reserved; };
const uint32_t WEEKLY_SETTINGS_MAGIC=0x574B5331UL;
WeeklySettings weekCfg={WEEKLY_SETTINGS_MAGIC,{0x7F,0x7F},0};
// Independent smart-lighting settings live after the existing EEPROM records.
struct SmartSettings { uint32_t magic; uint16_t luxOn[2]; uint16_t luxOff[2]; uint16_t maxMinutes[2]; uint32_t dailySeconds[2]; uint32_t doseDate; };
const uint32_t SMART_SETTINGS_MAGIC=0x534D5431UL;
SmartSettings smartCfg={SMART_SETTINGS_MAGIC,{2500,2500},{3500,3500},{360,360},{0,0},0};
bool luxDemand[2]={false,false};
// Master lamp pause stored separately; does not alter existing plant/Wi-Fi settings.
struct LightPauseSettings { uint32_t magic; uint32_t pauseDate; }; // 0=active, 0xFFFFFFFF=manual resume required
const uint32_t LIGHT_PAUSE_MAGIC=0x4C505331UL;
LightPauseSettings lightPause={LIGHT_PAUSE_MAGIC,0};
bool allLightsPaused=false;
unsigned long relayAccountingAt=0, smartPersistAt=0;
const uint32_t SMART_PERSIST_INTERVAL_MS=900000UL;
bool panelSettingsDirty=false;
unsigned long panelSettingsChangedAt=0;
bool oledAwake=true;
// All OLED/I2C work is deferred to loop() context. Never call Adafruit display/yield
// from an HTTP/lwIP callback: ESP8266 __yield() panics when invoked from SYS context.
volatile bool oledWakePending=false;
volatile bool oledBrightnessPending=false;
volatile bool oledRedrawPending=false;
volatile bool oledSettingsDirty=false;
unsigned long oledLastActivity=0, oledSplashUntil=0, oledPageAt=0;
uint8_t oledPage=0,oledManualPage=0;
bool oledManualView=false;
uint32_t oledManualAt=0;
const uint32_t OLED_VIEW_MS=60000UL;
bool ahtOK=false, bmpOK=false, climateValid=false, ahtDataValid=false, bmpDataValid=false;
float airTempC=NAN, airHumidity=NAN, pressureHpa=NAN;
unsigned long climateAt=0;
bool relayState[2]={false,false};
bool relayManual[2]={false,false};
bool relayManualState[2]={false,false};
uint32_t relayManualUntil[2]={0,0}; // RTC Unix time; 0 means no scheduled boundary (24h schedule).
uint16_t relayAccountingRemainderMs[2]={0,0}; // Preserve sub-second runtime between loop iterations.
float luxNow=0;
bool ntpSynced=false, staConnected=false, apActive=false;
bool internetAvailable=false;
// Temporary bench mode: no AP password and no setup login. Disable before deployment.
const bool BENCH_OPEN_ACCESS=true;
bool setupFinished=false,freshConfig=false,finishRequested=false;
bool networkRequested=false,networkTesting=false,offlineRequested=false,scanRequested=false;
bool otaBusy=false,otaSuccess=false;
uint32_t otaExpected=0,otaWritten=0;
String otaMessage="Нет обновления",setupMessage="Первый запуск",candidateSsid,candidatePass;
const char* networkResult="idle";
unsigned long networkStarted=0,apStarted=0,scanStarted=0;
bool finishWithoutClock=false;
String pendingSetupTimezone;
const uint32_t SETUP_MAGIC=0x53555031UL;
struct SetupRecord {uint32_t magic;uint8_t finished;uint8_t reserved[3];};
struct UserPrefs {
  uint32_t magic;uint16_t luxPercent;int16_t temp10,humidity10,pressure10;
  char lampNames[2][48];uint32_t crc;
};
const uint32_t USER_PREFS_MAGIC=0x4C535031UL;
UserPrefs userPrefs={USER_PREFS_MAGIC,100,0,0,0,{"",""},0};
bool prefsSavePending=false,factoryResetPending=false;
struct SpillSettings {uint32_t magic;uint32_t lux[2];uint8_t calibrated;uint8_t reserved[3];uint32_t crc;};
const uint32_t SPILL_MAGIC=0x4C535032UL;
SpillSettings spillCfg={SPILL_MAGIC,{0,0},0,{0,0,0},0};
bool spillSavePending=false;
struct EveningSettings {uint32_t magic,date;uint16_t earliest,latest,threshold;uint8_t confirmMinutes,latched;uint32_t crc;};
const uint32_t EVENING_MAGIC=0x4C534533UL;
EveningSettings evening={EVENING_MAGIC,0,900,1080,300,15,0,0};
bool eveningSavePending=false,duskTiming=false;
uint32_t duskAt=0;
// Presentation is independent of hardware. Only channels/plants affect automation.
struct ProjectProfile {
  uint32_t magic;uint16_t hidden;uint8_t channels,plants,icon,channelIcons[2],wide,order[4];
  char title[48],subtitle[72],version[20],plantsLabel[24],scheduleLabel[24],eventsLabel[24];
  uint32_t crc;
};
const uint32_t PROJECT_MAGIC=0x4C505239UL;
const ProjectProfile defaultProject={PROJECT_MAGIC,0,3,1,0,{1,1},0,{0,1,2,3},"","","","","","",0};
ProjectProfile project=defaultProject;
bool projectSavePending=false;
bool channelEnabled(uint8_t ch){return ch<2&&(project.channels&(1U<<ch));}


float rawLight=0,windowLight=0;
bool windowLightValid=false;
uint32_t lightSwitchAt=0,lightSampleSeq=0;
uint8_t lightTestStage=0,lightTestMask=0,lightTestCount=0; // 1..7 measuring, 8 result, 9 aborted
uint32_t lightTestAt=0,lightTestBeat=0,lightTestPhaseAt=0,lightTestSeq=0;
float lightTestValues[7]={0},lightTestSum=0,lightTestMin=0,lightTestMax=0;
uint32_t lightTestSpill[2]={0,0};
uint8_t lightTestError=0;
bool lightTestActive(){return lightTestStage>=1&&lightTestStage<=7;}


int8_t lastWifiDisconnect=-1;
int32_t wifiRssi=0;
uint8_t wifiChannel=0;
unsigned long internetCheckAt=0, wifiConnectedAt=0, lastWifiChangeAt=0;
uint8_t wifiRetryCount=0;
String wifiLastError="";
unsigned long sensorAt=0, lastSensorGoodAt=0, automationAt=0, oledAt=0, saveAt=0, doseAt=0, lastDosePersistAt=0, wifiRetryAt=0, ntpAttemptAt=0, ntpSuccessAt=0;
uint32_t sensorReadErrors=0;
uint32_t minFreeHeap=0xFFFFFFFFUL,heapSampleAt=0,heapSampleFree=0,heapSampleBlock=0;
uint8_t heapSampleFrag=0;
LunnyHeapMonitor heapMonitor;
void sampleHeap(uint32_t now){heapSampleAt=now;heapSampleFree=ESP.getFreeHeap();heapSampleBlock=ESP.getMaxFreeBlockSize();heapSampleFrag=ESP.getHeapFragmentation();if(heapSampleFree<minFreeHeap)minFreeHeap=heapSampleFree;heapMonitor.sample(now,heapSampleFree,heapSampleBlock);}
uint32_t loopMaxMs=0,loopStarted=0,wifiReconnects=0,eepromCommits=0,uptimeSeconds=0,uptimeAt=0;
bool wifiEverConnected=false;
uint32_t manualTimerAt[2]={0,0},manualTimerMs[2]={0,0};
uint32_t sensorRetryAt=0;uint8_t sensorRetryIndex=0,seenSensors=0,oledFailures=0;
uint32_t oledPageHashes[8]={0};bool oledFrameValid=false;
uint32_t lastRelayChange[2]={0,0};
struct EventRecord {uint32_t up,epoch;uint8_t code;};
struct HistorySample {uint32_t up;uint16_t lux10,pressure;int16_t temp10;uint8_t humidity,mask;};
HistorySample history[48];uint8_t historyHead=0,historyCount=0;uint32_t lastHistoryAt=0;
EventRecord events[24];uint8_t eventHead=0,eventCount=0,lastEventMask=0;bool eventMaskReady=false;

float doseRemainder[MAX_PLANTS]={0};

// Web requests only read this cache. RTC/I2C access is kept in loop() context.
DateTime cachedRtcNow(2000,1,1,0,0,0);
unsigned long rtcCacheAt=0;
bool cachedRtcValid=false;
bool clockValid=false,softClockValid=false,ntpStarted=false;
uint8_t clockSource=0; // 0 unavailable, 1 RTC, 2 NTP, 3 software
uint32_t softClockEpoch=0,softClockAt=0;
bool clockModePending=false;

// Fixed-size JSON cache avoids repeated large String allocations on each HTTP poll.
static char statusJsonCache[4096];
static size_t statusJsonLength=0;
unsigned long statusCacheAt=0;
bool statusCacheDirty=false;
const uint32_t STATUS_CACHE_INTERVAL_MS=2000UL;

// Long operations are scheduled and completed from loop(), not HTTP handlers.
bool pendingClockSet=false;
DateTime pendingClockValue(2000,1,1,0,0,0);
bool pendingReboot=false;
unsigned long pendingRebootAt=0;
bool automationPending=false;
bool handlingHttp=false;
bool configSavePending=false,smartSavePending=false,weeklySavePending=false;
bool lightPauseSavePending=false,clockSavePending=false,lightEstimateSavePending=false;

uint32_t dateKey(const DateTime& d){return (uint32_t)d.year()*10000UL+(uint32_t)d.month()*100UL+d.day();}
uint32_t crc32bytes(const uint8_t* p,size_t n){uint32_t c=0xFFFFFFFFUL;for(size_t i=0;i<n;i++){c^=p[i];for(uint8_t b=0;b<8;b++)c=(c>>1)^((c&1)?0xEDB88320UL:0);}return ~c;}
uint32_t calcConfigCrc(){return crc32bytes((const uint8_t*)&cfg,offsetof(Config,crc));}
bool eepromRetryPending=false;
uint32_t eepromRetryAt=0;
bool commitSettings(){bool ok=EEPROM.commit();if(ok){eepromCommits++;eepromRetryPending=false;}return ok;}
void persist(){cfg.magic=CFG_MAGIC;cfg.version=CFG_VERSION;cfg.crc=calcConfigCrc();if(handlingHttp){configSavePending=true;saveAt=millis();return;}EEPROM.put(0,cfg);commitSettings();saveAt=millis();}
void defaults(){
  memset(&cfg,0,sizeof(cfg));cfg.magic=CFG_MAGIC;cfg.version=CFG_VERSION;
  strncpy(cfg.timezone,"CET-1CEST,M3.5.0/2,M10.5.0/3",sizeof(cfg.timezone)-1);
  cfg.nextPlantId=1;cfg.plantCount=5;
  const char* names[]={"Монстера","Фикус","Спатифиллум","Сансевиерия","Орхидея"};
  const uint32_t goals[]={90000,105000,60000,45000,90000};
  for(uint8_t i=0;i<5;i++){Plant &p=cfg.plants[i];p.id=cfg.nextPlantId++;p.active=1;p.channel=(i<3)?1:2;strncpy(p.name,names[i],sizeof(p.name)-1);p.goalLuxHours=goals[i];p.factor=1.0f;}
  for(uint8_t c=0;c<2;c++){cfg.channels[c].mode=2;cfg.channels[c].startHour=7;cfg.channels[c].endHour=22;}
}
void loadConfig(){
  EEPROM.begin(EEPROM_BYTES);EEPROM.get(0,cfg);
  bool valid=cfg.magic==CFG_MAGIC&&cfg.version==CFG_VERSION&&cfg.plantCount<=MAX_PLANTS&&cfg.crc==calcConfigCrc();
  freshConfig=!valid;
  if(!valid){defaults();cfg.plantCount=0;cfg.nextPlantId=1;memset(cfg.plants,0,sizeof(cfg.plants));persist();}
  cfg.wifiSsid[32]=0;cfg.wifiPass[64]=0;cfg.apSsid[32]=0;cfg.apPass[63]=0;
  // Import optional compile-time credentials only on a fresh install.
  if(freshConfig&&HOME_WIFI_SSID[0]){
    strncpy(cfg.wifiSsid,HOME_WIFI_SSID,sizeof(cfg.wifiSsid)-1);
    strncpy(cfg.wifiPass,HOME_WIFI_PASSWORD,sizeof(cfg.wifiPass)-1);persist();
  }
  if(cfg.timezone[0]==0)strncpy(cfg.timezone,"CET-1CEST,M3.5.0/2,M10.5.0/3",sizeof(cfg.timezone)-1);
  if(strcmp(cfg.timezone,"EET-2EEST,M3.5.0/3,M10.5.0/4")==0){strncpy(cfg.timezone,"CET-1CEST,M3.5.0/2,M10.5.0/3",sizeof(cfg.timezone)-1);persist();}
  bool badChannelMode=false;for(uint8_t ch=0;ch<2;ch++)if(cfg.channels[ch].mode>2){cfg.channels[ch].mode=2;badChannelMode=true;}if(badChannelMode)persist();

}
String escJson(const char* s){String o;while(*s){char c=*s++;if(c=='"'||c=='\\'){o+='\\';o+=c;}else if((uint8_t)c>=32)o+=c;}return o;}
String ipString(IPAddress ip){return ip.toString();}
void accountRelays(){uint32_t now=millis();if(!relayAccountingAt){relayAccountingAt=now;return;}uint32_t elapsed=now-relayAccountingAt;relayAccountingAt=now;for(uint8_t ch=0;ch<2;ch++)if(relayState[ch]){uint64_t total=(uint64_t)relayAccountingRemainderMs[ch]+elapsed;relayAccountingRemainderMs[ch]=total%1000;uint32_t next=smartCfg.dailySeconds[ch]+(uint32_t)(total/1000);smartCfg.dailySeconds[ch]=next>86400UL?86400UL:next;}}
bool relayCapReached(uint8_t ch){return smartCfg.maxMinutes[ch]>0&&smartCfg.dailySeconds[ch]>=(uint32_t)smartCfg.maxMinutes[ch]*60UL;}
void setRelay(uint8_t ch,bool on){if(ch>1)return;if(!setupFinished||otaBusy||allLightsPaused||!channelEnabled(ch))on=false;if(relayState[ch]==on)return;accountRelays();if(on&&relayCapReached(ch))return;relayState[ch]=on;lastRelayChange[ch]=millis();lightSwitchAt=millis();digitalWrite(ch==0?RELAY1_PIN:RELAY2_PIN,on?RELAY_ON:RELAY_OFF);oledRedrawPending=true;statusCacheDirty=true;}
void allOff(){setRelay(0,false);setRelay(1,false);}
bool weeklyScheduleActive(const ChannelConfig& c,const DateTime& now,uint8_t ch){
  if(ch>1)return false;
  uint16_t minute=(uint16_t)now.hour()*60U+now.minute();
  uint16_t start=(uint16_t)c.startHour*60U+c.startMinute;
  uint16_t end=(uint16_t)c.endHour*60U+c.endMinute;
  uint8_t weekday=(uint8_t)now.dayOfTheWeek();
  if(start==end)return (weekCfg.days[ch]&(1U<<weekday))!=0;
  if(start<end)return (weekCfg.days[ch]&(1U<<weekday))!=0&&minute>=start&&minute<end;
  if(minute>=start)return (weekCfg.days[ch]&(1U<<weekday))!=0;
  if(minute<end){uint8_t previous=(uint8_t)((weekday+6U)%7U);return (weekCfg.days[ch]&(1U<<previous))!=0;}
  return false;
}
// True only while today's active interval is the tail of yesterday's overnight schedule.
bool inheritedOvernightActive(const ChannelConfig& c,const DateTime& now,uint8_t ch){
  if(ch>1)return false;
  uint16_t start=(uint16_t)c.startHour*60U+c.startMinute;
  uint16_t end=(uint16_t)c.endHour*60U+c.endMinute;
  uint16_t minute=(uint16_t)now.hour()*60U+now.minute();
  if(start<=end||minute>=end)return false;
  uint8_t previous=(uint8_t)((now.dayOfTheWeek()+6U)%7U);
  return (weekCfg.days[ch]&(1U<<previous))!=0;
}
bool safeToResumeAfterPause(const DateTime& now){
  if(!clockValid||now.year()<2024||now.year()>2099)return false;
  if(lightPause.pauseDate==0||lightPause.pauseDate==0xFFFFFFFFUL||dateKey(now)<=lightPause.pauseDate)return false;
  for(uint8_t ch=0;ch<2;ch++)if(inheritedOvernightActive(cfg.channels[ch],now,ch))return false;
  return true;
}
DateTime currentTime(){return cachedRtcNow;}
String timeText(){
  if(!clockValid)return "SET TIME";
  DateTime d=cachedRtcNow;char b[12];snprintf(b,sizeof(b),"%02u:%02u:%02u",d.hour(),d.minute(),d.second());return String(b);
}
float estimatedAmbientLux(){
  return (sensorOK&&luxValid&&windowLightValid)?windowLight*(float)lightEstimate.ambientPercent/100.0f:0.0f;
}
// Once evening begins, ambient measurements are never used by evening-mode channels
// until the next trusted local date. The time limit is independent of the sensor.
bool eveningModeUsed(){return project.plants&&((channelEnabled(0)&&cfg.channels[0].mode==2)||(channelEnabled(1)&&cfg.channels[1].mode==2));}
bool eveningLatched(){return clockValid&&evening.date==dateKey(cachedRtcNow)&&evening.latched;}
void eveningTick(){
  if(!clockValid||!setupFinished||!eveningModeUsed()||lightTestActive()){duskTiming=false;return;}
  uint32_t day=dateKey(cachedRtcNow);
  if(day<evening.date){duskTiming=false;return;}
  if(day>evening.date){evening.date=day;evening.latched=0;duskTiming=false;eveningSavePending=true;}
  if(evening.latched)return;
  uint16_t minute=cachedRtcNow.hour()*60U+cachedRtcNow.minute();
  if(minute<evening.earliest){duskTiming=false;return;}
  bool start=minute>=evening.latest;
  // Before the hard cutoff, only unlit-window measurements can trigger dusk.
  // A room light may delay detection; it cannot delay beyond the cutoff.
  if(!start){
    bool dark=sensorOK&&luxValid&&windowLightValid&&!relayState[0]&&!relayState[1]&&(millis()-lastSensorGoodAt<=3000UL)&&windowLight<=evening.threshold;
    if(!dark){duskTiming=false;return;}
    if(!duskTiming){duskTiming=true;duskAt=millis();}
    start=(uint32_t)(millis()-duskAt)>=(uint32_t)evening.confirmMinutes*60000UL;
  }
  if(start){evening.latched=1;duskTiming=false;eveningSavePending=true;configSavePending=true;smartSavePending=true;statusCacheDirty=true;}
}
bool eveningNeeds(uint8_t ch){
  for(uint8_t i=0;i<cfg.plantCount;i++){const Plant& p=cfg.plants[i];if(p.active&&p.channel==ch+1&&p.doseLuxHours<p.goalLuxHours)return true;}
  return false;
}
float eveningPlantAmbient(uint8_t ch){
  if(!clockValid||evening.date!=dateKey(cachedRtcNow)||evening.latched||relayState[0]||relayState[1]||!sensorOK||!luxValid||!windowLightValid||millis()-lastSensorGoodAt>3000UL)return 0;
  // Count daylight only within the configured daytime observation window.
  if(!weeklyScheduleActive(cfg.channels[ch],cachedRtcNow,ch))return 0;
  uint16_t minute=cachedRtcNow.hour()*60U+cachedRtcNow.minute();
  if(minute>=evening.latest)return 0;
  return estimatedAmbientLux();
}
float estimatedPlantLux(uint8_t channel){
  if(channel<1||channel>2)return 0.0f;
  float ambient=cfg.channels[channel-1].mode==2?eveningPlantAmbient(channel-1):estimatedAmbientLux();
  float lamp=relayState[channel-1]?(float)lightEstimate.lampLux[channel-1]:0.0f;
  return ambient+lamp;
}
void updateDose(){
  if(!clockValid||lightTestActive()){doseAt=millis();return;}
  eveningTick();
  DateTime now=cachedRtcNow;uint32_t dk=dateKey(now);
  if(dk<cfg.doseDate){doseAt=millis();return;}
  if(cfg.doseDate==0||dk>cfg.doseDate){
    cfg.doseDate=dk;
    for(uint8_t i=0;i<cfg.plantCount;i++){cfg.plants[i].doseLuxHours=0;doseRemainder[i]=0.0f;}
    configSavePending=true;doseAt=millis();return;
  }
  unsigned long ms=millis();
  if(!doseAt){doseAt=ms;return;}
  unsigned long dt=ms-doseAt;if(dt<500UL)return;doseAt=ms;
  if(dt>5000UL)dt=5000UL;
  if(!project.plants)return;
  const float h=(float)dt/3600000.0f;
  for(uint8_t i=0;i<cfg.plantCount;i++){
    Plant &p=cfg.plants[i];
    if(!p.active||p.channel<1||p.channel>2||!channelEnabled(p.channel-1))continue;
    float plantLux=estimatedPlantLux(p.channel);
    double add=(double)plantLux*(double)p.factor*(double)h+(double)doseRemainder[i];
    if(add>0){
      uint32_t whole=(uint32_t)add;
      doseRemainder[i]=(float)(add-(double)whole);
      uint64_t v=(uint64_t)p.doseLuxHours+whole;
      p.doseLuxHours=(v>2000000000ULL)?2000000000UL:(uint32_t)v;
    }
  }

}
uint32_t nextScheduleBoundary(const ChannelConfig& c,const DateTime& now){
  uint16_t minute=(uint16_t)now.hour()*60U+now.minute();
  uint16_t start=(uint16_t)c.startHour*60U+c.startMinute;
  uint16_t end=(uint16_t)c.endHour*60U+c.endMinute;
  if(start==end){
    // For a 24-hour schedule, release manual control at the next local midnight.
    uint32_t secondsToMidnight=(uint32_t)(23U-now.hour())*3600UL+(uint32_t)(59U-now.minute())*60UL+(60U-now.second());
    return now.unixtime()+secondsToMidnight;
  }
  uint16_t ds=(uint16_t)((start+1440U-minute)%1440U);
  uint16_t de=(uint16_t)((end+1440U-minute)%1440U);
  if(ds==0)ds=1440; if(de==0)de=1440;
  uint16_t delta=ds<de?ds:de;
  return now.unixtime()+(uint32_t)delta*60UL-now.second();
}
// ===== FORWARD DECLARATIONS (исправление порядка объявлений) =====
void saveLightPause();
void saveSmartSettings();
void saveWeeklySettings();
void saveOledSettings();
void loadOledAdvancedSettings();
void savePanelSettings();
void saveClockSettings();
void persist();
// =================================================================
void clearManualOverride(uint8_t ch){if(ch>1)return;relayManual[ch]=false;relayManualState[ch]=false;relayManualUntil[ch]=0;manualTimerMs[ch]=0;}
void setManualOverride(uint8_t ch,bool on){
  if(ch>1)return;
  relayManual[ch]=true;
  relayManualState[ch]=on;
  // With valid RTC, expire at the next schedule boundary. Without RTC, stay manual until AUTO.
  relayManualUntil[ch]=(clockValid)?nextScheduleBoundary(cfg.channels[ch],cachedRtcNow):0;
}
void automation(){
  accountRelays();
  if(lightTestActive()){if(allLightsPaused||otaBusy)allOff();return;}
  for(uint8_t ch=0;ch<2;ch++)if(manualTimerMs[ch]&&(uint32_t)(millis()-manualTimerAt[ch])>=manualTimerMs[ch]){clearManualOverride(ch);setRelay(ch,false);}
  if(!setupFinished||otaBusy){allOff();return;}
  // Master OFF has priority over every channel mode.
  if(allLightsPaused){
    DateTime pauseCheck=cachedRtcNow;
    if(safeToResumeAfterPause(pauseCheck)){
      lightPause.pauseDate=0;allLightsPaused=false;saveLightPause();
    }else{allOff();relayAccountingAt=millis();return;}
  }
  // Manual channel commands work independently of RTC and BH1750.
  // Without valid RTC, channels not explicitly set to manual remain safely OFF.
  if(!clockValid){
    for(uint8_t ch=0;ch<2;ch++){
      if(relayManual[ch]) setRelay(ch,relayManualState[ch]&&!relayCapReached(ch));
      else setRelay(ch,false);
    }
    luxDemand[0]=luxDemand[1]=false;
    relayAccountingAt=millis();
    return;
  }
  eveningTick();
  DateTime n=cachedRtcNow;uint32_t nowEpoch=n.unixtime();uint32_t today=dateKey(n);
  if(smartCfg.doseDate==0){smartCfg.doseDate=today;smartSavePending=true;}
  else if(today>smartCfg.doseDate){smartCfg.doseDate=today;smartCfg.dailySeconds[0]=smartCfg.dailySeconds[1]=0;relayAccountingRemainderMs[0]=relayAccountingRemainderMs[1]=0;luxDemand[0]=luxDemand[1]=false;smartSavePending=true;}
  for(uint8_t ch=0;ch<2;ch++){
    ChannelConfig &cc=cfg.channels[ch];
    if(!channelEnabled(ch)){clearManualOverride(ch);setRelay(ch,false);continue;}
    if(relayManual[ch]&&relayManualUntil[ch]&&nowEpoch>=relayManualUntil[ch])clearManualOverride(ch);
    uint16_t cap=smartCfg.maxMinutes[ch];
    bool limitReached=cap>0&&smartCfg.dailySeconds[ch]>=((uint32_t)cap*60UL);
    if(relayManual[ch]){
      // Manual control is allowed without BH1750; RTC still bounds the override.
      setRelay(ch,relayManualState[ch]&&!limitReached);
      continue;
    }
    bool inSchedule=weeklyScheduleActive(cc,n,ch);
    if(!inSchedule){luxDemand[ch]=false;setRelay(ch,false);continue;}
    if(cfg.channels[ch].mode==1){
      // Schedule-only mode still obeys the daily safety cap and mandatory dark period.
      setRelay(ch,!limitReached);
      continue;
    }
    if(!project.plants){luxDemand[ch]=false;setRelay(ch,false);continue;}
    if(cc.mode==2){
      // A same-day schedule is mandatory for this mode, even after clock correction.
      uint16_t start=cc.startHour*60U+cc.startMinute,end=cc.endHour*60U+cc.endMinute;
      bool run=start<end&&eveningLatched()&&today>=cfg.doseDate&&!limitReached&&lightEstimate.lampLux[ch]>0&&eveningNeeds(ch);
      setRelay(ch,run);continue;
    }
    if(!sensorOK||!luxValid||!windowLightValid){luxDemand[ch]=false;setRelay(ch,false);continue;}
    bool need=false;for(uint8_t i=0;i<cfg.plantCount;i++){Plant &p=cfg.plants[i];if(p.active&&p.channel==ch+1&&p.doseLuxHours<p.goalLuxHours){need=true;break;}}
    if(!need){luxDemand[ch]=false;setRelay(ch,false);continue;}
    float ambientAtPlants=estimatedAmbientLux();
    if(ambientAtPlants<=smartCfg.luxOn[ch])luxDemand[ch]=true;
    else if(ambientAtPlants>=smartCfg.luxOff[ch])luxDemand[ch]=false;
    // Debounce only automatic ON; OFF is always immediate.
    if(luxDemand[ch]&&!limitReached&&!relayState[ch]&&lastRelayChange[ch]&&(uint32_t)(millis()-lastRelayChange[ch])<30000UL)continue;
    setRelay(ch,luxDemand[ch]&&!limitReached);
  }

}
bool stationReady(){return WiFi.status()==WL_CONNECTED && WiFi.localIP()[0]!=0;}
bool apSubnetConflict(IPAddress candidate){return candidate[0]==192&&candidate[1]==168&&candidate[2]==4;}
String wifiStatus(){if(stationReady())return internetAvailable?"HOME+NET":"HOME";return apActive?"AP":"OFFLINE";}
String currentIp(){return stationReady()?ipString(WiFi.localIP()):(apActive?ipString(WiFi.softAPIP()):String("0.0.0.0"));}
void startAP(){
  if(apActive)return;
  WiFi.mode(WIFI_AP_STA);
  apActive=BENCH_OPEN_ACCESS?WiFi.softAP(cfg.apSsid):WiFi.softAP(cfg.apSsid,cfg.apPass);
  if(apActive){apStarted=millis();oledWakePending=true;oledAwake=true;oledLastActivity=millis();oledRedrawPending=true;Serial.printf("Setup AP: %s / http://192.168.4.1/setup\n",cfg.apSsid);if(BENCH_OPEN_ACCESS)Serial.println(F("BENCH MODE: OPEN AP / no password"));else Serial.printf("Setup key: %s\n",cfg.apPass);}
}
void refreshAPAddressIfNeeded(){}
void stopAP(){if(apActive){WiFi.softAPdisconnect(true);WiFi.mode(WIFI_STA);apActive=false;oledRedrawPending=true;}}
void connectWiFi(){
  WiFi.persistent(false);WiFi.setAutoReconnect(false);WiFi.mode(WIFI_AP_STA);
  WiFi.setSleepMode(WIFI_NONE_SLEEP);
  bool changed=false;
  if(strcmp(cfg.apSsid,"LUNNY-SAD")!=0){strcpy(cfg.apSsid,"LUNNY-SAD");changed=true;}
  if(strlen(cfg.apPass)!=12){snprintf(cfg.apPass,sizeof(cfg.apPass),"%08lX%04lX",(unsigned long)ESP.random(),(unsigned long)(ESP.random()&0xffff));changed=true;}
  if(changed)persist();
  startAP();
  if(cfg.wifiSsid[0]){WiFi.begin(cfg.wifiSsid,cfg.wifiPass);setupMessage="Подключение к сохранённой сети";}
  else setupMessage="Собственная точка доступа";
  wifiRetryAt=millis();
}
void checkInternet();
void networkTick(){
  unsigned long now=millis();
  if(otaBusy)return;
  if(scanRequested){scanRequested=false;WiFi.scanDelete();scanStarted=now;WiFi.scanNetworks(true,true);}
  if(scanStarted&&now-scanStarted>90000UL&&WiFi.scanComplete()!=-1){WiFi.scanDelete();scanStarted=0;}
  if(offlineRequested&&WiFi.scanComplete()!=-1){
    offlineRequested=false;WiFi.scanDelete();scanStarted=0;WiFi.disconnect(false);cfg.wifiSsid[0]=0;cfg.wifiPass[0]=0;persist();startAP();
    setupMessage="Автономный режим";networkResult="offline";internetAvailable=false;wifiRetryAt=now;
    if(!setupFinished){finishWithoutClock=true;finishRequested=true;}
  }
  if(networkRequested){
    networkRequested=false;networkTesting=true;networkStarted=now;startAP();WiFi.disconnect(false);
    WiFi.begin(candidateSsid.c_str(),candidatePass.c_str());setupMessage="Проверка новой сети";
  }
  if(networkTesting){
    if(stationReady()&&WiFi.SSID()==candidateSsid){
      if(apSubnetConflict(WiFi.localIP())){WiFi.disconnect(false);networkStarted=now-25000UL;setupMessage="Конфликт подсетей 192.168.4.x";}
      else {candidateSsid.toCharArray(cfg.wifiSsid,sizeof(cfg.wifiSsid));candidatePass.toCharArray(cfg.wifiPass,sizeof(cfg.wifiPass));persist();networkTesting=false;candidatePass="";candidateSsid="";setupMessage="Новая сеть сохранена";networkResult="connected";apStarted=now;if(!setupFinished){finishWithoutClock=true;finishRequested=true;}}
    }
    if(networkTesting&&now-networkStarted>=25000UL){
      networkTesting=false;candidatePass="";candidateSsid="";WiFi.disconnect(false);if(cfg.wifiSsid[0])WiFi.begin(cfg.wifiSsid,cfg.wifiPass);wifiRetryAt=now;setupMessage="Не удалось подключиться; прежняя сеть сохранена";networkResult="failed";
    }
  }
  if(stationReady()){
    if(!staConnected){if(wifiEverConnected)wifiReconnects++;wifiEverConnected=true;staConnected=true;wifiConnectedAt=now;lastWifiChangeAt=now;wifiRetryCount=0;wifiLastError="";internetAvailable=false;internetCheckAt=0;Serial.print(F("LAN IP: "));Serial.println(WiFi.localIP());oledSplashUntil=0;oledRedrawPending=true;statusCacheDirty=true;}
    if(setupFinished&&!networkTesting&&apActive&&now-apStarted>=60000UL&&WiFi.softAPgetStationNum()==0)stopAP();
    // Never block commissioning or an active setup AP session with external DNS/TCP.
    if(setupFinished&&!networkTesting&&!finishRequested&&!scanRequested&&WiFi.scanComplete()!=-1&&now-wifiConnectedAt>=20000UL&&(!apActive||WiFi.softAPgetStationNum()==0))checkInternet();
  }else{
    if(staConnected){staConnected=false;internetAvailable=false;lastWifiDisconnect=(int8_t)WiFi.status();lastWifiChangeAt=now;wifiLastError="Домашний Wi-Fi недоступен";oledRedrawPending=true;statusCacheDirty=true;}
    startAP();
    if(!networkTesting&&cfg.wifiSsid[0]&&WiFi.scanComplete()!=-1&&now-wifiRetryAt>=WIFI_RETRY_MS){wifiRetryAt=now;WiFi.begin(cfg.wifiSsid,cfg.wifiPass);if(wifiRetryCount<10)wifiRetryCount++;}
  }
}
void configureTime(){setenv("TZ",cfg.timezone,1);tzset();}
void checkNtp(){
  bool want=clockCfg.mode==2||(clockCfg.mode==0&&!rtcTimeValid);
  if(want&&stationReady()&&!ntpStarted){
    configTime(0,0,"pool.ntp.org","time.cloudflare.com","time.google.com");
    configureTime();ntpStarted=true;
  }
  // ESP8266 SNTP maintains UTC even after Wi-Fi disconnects. Never wait for network here.
  if(!want)ntpSynced=false;
}
void seedSoftwareClock(const DateTime& d){
  softClockEpoch=d.unixtime();softClockAt=millis();softClockValid=d.isValid()&&d.year()>=2024&&d.year()<=2099;
}
void tickSoftwareClock(){
  if(!softClockValid)return;uint32_t now=millis(),elapsed=(uint32_t)(now-softClockAt)/1000UL;
  if(elapsed){softClockEpoch+=elapsed;softClockAt+=elapsed*1000UL;}
}

void checkInternet(){
  // No blocking DNS or TCP test in the control loop. Internet availability remains unconfirmed;
  // the browser itself checks the update site, and SNTP uses the ESP8266 background client.
  internetAvailable=false;
}
String wifiDisconnectName(){
  if(WiFi.status()==WL_CONNECTED)return "CONNECTED";
  // Keep the reason from the last failed association even after disconnect().
  wl_status_t st=(lastWifiDisconnect>=0 && WiFi.status()==WL_DISCONNECTED)
    ? (wl_status_t)lastWifiDisconnect : WiFi.status();
  switch(st){
    case WL_NO_SSID_AVAIL:return "SSID_NOT_FOUND";
    case WL_CONNECT_FAILED:return "CONNECT_FAILED";
    case WL_CONNECTION_LOST:return "CONNECTION_LOST";
    case WL_DISCONNECTED:return "DISCONNECTED";
    case WL_IDLE_STATUS:return "IDLE";
    default:return "UNKNOWN";
  }
}
void loadOledSettings(){
  EEPROM.get(sizeof(Config),oledCfg);
  if(oledCfg.magic!=OLED_SETTINGS_MAGIC||oledCfg.showCountdown>1||oledCfg.brightness<1||oledCfg.splash>1){oledCfg={OLED_SETTINGS_MAGIC,1,180,1,0};}
  if((oledCfg.reserved&3)>2||((oledCfg.reserved>>2)&3)>2||(oledCfg.reserved&0x80))oledCfg.reserved=0;
}
// Old EEPROM records used zero in reserved; keep the original layout.
uint8_t oledSizeChoice(){return oledCfg.reserved&3;}
uint8_t oledAddressChoice(){return (oledCfg.reserved>>2)&3;}
bool oledShowIP(){return !(oledCfg.reserved&16);}
bool oledFlipped(){return (oledCfg.reserved&32)!=0;}
bool oledSkipMissing(){return !(oledCfg.reserved&64);}
bool oledPageAvailable(uint8_t page){return !oledSkipMissing()||page==0||(page==1?sensorOK:(ahtOK||bmpOK));}
uint8_t oledVisiblePage(){if(oledManualView&&(uint32_t)(millis()-oledManualAt)<OLED_VIEW_MS)return oledManualPage;uint8_t page=oledAdv.pageMode==3?oledPage:oledAdv.pageMode;return oledAdv.pageMode==3&&!oledPageAvailable(page)?0:page;}
void initOLED(){
  if(oledOK&&oledDevice)oled.ssd1306_command(SSD1306_DISPLAYOFF);
  oledFrameValid=false;oledFailures=0;oledOK=false;delete oledDevice;oledDevice=nullptr;oledI2CAddress=0;oledSplashUntil=0;
  oledHeight=oledSizeChoice()==1?64:32;
  if(oledSizeChoice()==2)return;
  const uint8_t pref=oledAddressChoice();
  if(pref!=2){Wire.beginTransmission(0x3C);if(Wire.endTransmission()==0)oledI2CAddress=0x3C;}
  if(!oledI2CAddress&&pref!=1){Wire.beginTransmission(0x3D);if(Wire.endTransmission()==0)oledI2CAddress=0x3D;}
  if(!oledI2CAddress)return;
  oledDevice=new(std::nothrow) Adafruit_SSD1306(128,oledHeight,&Wire,-1);
  if(!oledDevice)return;
  oledOK=oled.begin(SSD1306_SWITCHCAPVCC,oledI2CAddress,false,false);
  if(!oledOK){delete oledDevice;oledDevice=nullptr;return;}
  oled.setRotation(oledFlipped()?2:0);
  oledAwake=true;oledLastActivity=millis();oledPageAt=millis();oledPage=0;oledManualView=false;
  oledBrightnessPending=true;oledRedrawPending=true;
}
void saveOledSettings(){oledCfg.magic=OLED_SETTINGS_MAGIC;EEPROM.put(sizeof(Config),oledCfg);commitSettings();}
size_t panelSettingsOffset(){return sizeof(Config)+sizeof(OledSettings);}
size_t weeklySettingsOffset(){return panelSettingsOffset()+sizeof(PanelSettings);}
size_t smartSettingsOffset(){return weeklySettingsOffset()+sizeof(WeeklySettings);}
void loadSmartSettings(){
  EEPROM.get(smartSettingsOffset(),smartCfg);bool dirty=false;
  if(smartCfg.magic!=SMART_SETTINGS_MAGIC){smartCfg={SMART_SETTINGS_MAGIC,{2500,2500},{3500,3500},{360,360},{0,0},0};dirty=true;}
  for(uint8_t i=0;i<2;i++){
    if(smartCfg.luxOn[i]<50||smartCfg.luxOn[i]>30000){smartCfg.luxOn[i]=2500;dirty=true;}
    if(smartCfg.luxOff[i]<=smartCfg.luxOn[i]||smartCfg.luxOff[i]>40000){smartCfg.luxOff[i]=3500;dirty=true;}
    if(smartCfg.maxMinutes[i]>1440){smartCfg.maxMinutes[i]=480;dirty=true;}
    if(smartCfg.dailySeconds[i]>86400UL){smartCfg.dailySeconds[i]=0;dirty=true;}

  }
  if(dirty){smartCfg.magic=SMART_SETTINGS_MAGIC;EEPROM.put(smartSettingsOffset(),smartCfg);commitSettings();}
}
void saveSmartSettings(){smartCfg.magic=SMART_SETTINGS_MAGIC;if(handlingHttp){smartSavePending=true;smartPersistAt=millis();return;}EEPROM.put(smartSettingsOffset(),smartCfg);commitSettings();smartPersistAt=millis();}
size_t lightPauseOffset(){return smartSettingsOffset()+sizeof(SmartSettings);}
void loadLightPause(){
  EEPROM.get(lightPauseOffset(),lightPause);
  if(lightPause.magic!=LIGHT_PAUSE_MAGIC){lightPause={LIGHT_PAUSE_MAGIC,0};EEPROM.put(lightPauseOffset(),lightPause);commitSettings();}
  // Do not auto-resume during boot. automation() applies the strict next-day rule
  // after RTC/NTP validity is established and after checking overnight carry-over.
  allLightsPaused=lightPause.pauseDate!=0;
}
void saveLightPause(){lightPause.magic=LIGHT_PAUSE_MAGIC;if(handlingHttp){lightPauseSavePending=true;return;}EEPROM.put(lightPauseOffset(),lightPause);commitSettings();}
size_t clockSettingsOffset(){return lightPauseOffset()+sizeof(LightPauseSettings);}
void loadClockSettings(){
  ClockSettings tmp;
  EEPROM.get(clockSettingsOffset(),tmp);
  bool needWrite=false;
  if(tmp.magic!=CLOCK_SETTINGS_MAGIC||tmp.mode>3||tmp.reserved[0]!=0x72){
    clockCfg={CLOCK_SETTINGS_MAGIC,0,{0x72,0,0},0};needWrite=true;
  } else clockCfg=tmp;
  ntpSynced=false;
  clockSettingsValid=true;
  if(needWrite){EEPROM.put(clockSettingsOffset(),clockCfg);commitSettings();}
}
void saveClockSettings(){clockCfg.magic=CLOCK_SETTINGS_MAGIC;if(handlingHttp){clockSavePending=true;return;}EEPROM.put(clockSettingsOffset(),clockCfg);commitSettings();}
size_t lightEstimateOffset(){return clockSettingsOffset()+sizeof(ClockSettings);}
size_t oledAdvancedOffset(){return lightEstimateOffset()+sizeof(LightEstimateSettings);}
size_t setupOffset(){return oledAdvancedOffset()+sizeof(OledAdvancedSettings);}
void loadSetupRecord(){
  SetupRecord r;EEPROM.get(setupOffset(),r);
  setupFinished=!freshConfig&&((r.magic==SETUP_MAGIC&&r.finished<=1)?r.finished==1:true);
  if(freshConfig||r.magic!=SETUP_MAGIC||r.finished>1){r={SETUP_MAGIC,(uint8_t)setupFinished,{0,0,0}};EEPROM.put(setupOffset(),r);commitSettings();}
}
void saveSetupRecord(){SetupRecord r={SETUP_MAGIC,(uint8_t)setupFinished,{0,0,0}};EEPROM.put(setupOffset(),r);commitSettings();}
size_t userPrefsOffset(){return setupOffset()+sizeof(SetupRecord);}
size_t spillOffset(){return userPrefsOffset()+sizeof(UserPrefs);}
bool validSpill(const SpillSettings& v){return v.magic==SPILL_MAGIC&&v.calibrated<=3&&v.lux[0]<=99999UL&&v.lux[1]<=99999UL&&v.crc==crc32bytes((const uint8_t*)&v,offsetof(SpillSettings,crc));}
void loadSpill(){SpillSettings v;EEPROM.get(spillOffset(),v);if(validSpill(v))spillCfg=v;}
size_t eveningOffset(){return spillOffset()+sizeof(SpillSettings);}
bool validEvening(const EveningSettings& v){return v.magic==EVENING_MAGIC&&v.earliest<v.latest&&v.latest<1440&&v.threshold>=20&&v.threshold<=5000&&v.confirmMinutes>=1&&v.confirmMinutes<=60&&v.latched<=1&&v.crc==crc32bytes((const uint8_t*)&v,offsetof(EveningSettings,crc));}
void loadEvening(){
  EveningSettings v;EEPROM.get(eveningOffset(),v);
  if(validEvening(v)){evening=v;return;}
  eveningSavePending=true;
  // Migrate daytime adaptive schedules that actually include the default evening cutoff.
  // Preserve custom overnight/short daytime schedules and explicit schedule-only modes.
  for(uint8_t ch=0;ch<2;ch++){ChannelConfig& c=cfg.channels[ch];uint16_t a=c.startHour*60U+c.startMinute,b=c.endHour*60U+c.endMinute;
    if(c.mode==0&&a<=evening.latest&&b>evening.latest){c.mode=2;configSavePending=true;}}
}
size_t projectOffset(){return eveningOffset()+sizeof(EveningSettings);}
struct HaSettings{uint32_t magic;uint8_t enabled;char key[33];uint32_t crc;};
HaSettings haSettings={};bool haSavePending=false,haSeen=false;uint32_t haLastSeen=0;
const uint32_t HA_MAGIC=0x48413131UL;
size_t haOffset(){return projectOffset()+sizeof(ProjectProfile);}
bool validHaKey(const char* key){if(key[32]!=0)return false;for(uint8_t i=0;i<32;i++)if(!((key[i]>='0'&&key[i]<='9')||(key[i]>='a'&&key[i]<='f')))return false;return true;}
void loadHa(){HaSettings x;EEPROM.get(haOffset(),x);if(!freshConfig&&x.magic==HA_MAGIC&&x.enabled<=1&&validHaKey(x.key)&&x.crc==crc32bytes((const uint8_t*)&x,offsetof(HaSettings,crc)))haSettings=x;}

bool projectTextValid(const char* v,size_t n){const char* end=(const char*)memchr(v,0,n);if(!end)return false;for(const char* p=v;p<end;p++)if((uint8_t)*p<32)return false;return true;}
bool validProject(const ProjectProfile& p){
  if(p.magic!=PROJECT_MAGIC||p.hidden>255||p.channels>3||p.plants>1||p.icon>11||p.channelIcons[0]>11||p.channelIcons[1]>11||p.wide>15||p.crc!=crc32bytes((const uint8_t*)&p,offsetof(ProjectProfile,crc)))return false;
  uint8_t mask=0;for(uint8_t i=0;i<4;i++){if(p.order[i]>3)return false;mask|=1U<<p.order[i];}
  return mask==15&&projectTextValid(p.title,sizeof(p.title))&&projectTextValid(p.subtitle,sizeof(p.subtitle))&&projectTextValid(p.version,sizeof(p.version))&&projectTextValid(p.plantsLabel,sizeof(p.plantsLabel))&&projectTextValid(p.scheduleLabel,sizeof(p.scheduleLabel))&&projectTextValid(p.eventsLabel,sizeof(p.eventsLabel));
}
void loadProject(){ProjectProfile v;EEPROM.get(projectOffset(),v);if(validProject(v))project=v;else{project=defaultProject;if(v.magic==PROJECT_MAGIC){project.channels=0;project.plants=0;allLightsPaused=true;lightPause.pauseDate=0xFFFFFFFFUL;saveLightPause();}project.crc=crc32bytes((const uint8_t*)&project,offsetof(ProjectProfile,crc));projectSavePending=true;}}
bool validUserPrefs(const UserPrefs& p){return p.magic==USER_PREFS_MAGIC&&p.crc==crc32bytes((const uint8_t*)&p,offsetof(UserPrefs,crc))&&p.luxPercent>=25&&p.luxPercent<=200&&p.temp10>=-100&&p.temp10<=100&&p.humidity10>=-200&&p.humidity10<=200&&p.pressure10>=-500&&p.pressure10<=500&&memchr(p.lampNames[0],0,48)&&memchr(p.lampNames[1],0,48);}
void loadUserPrefs(){UserPrefs p;EEPROM.get(userPrefsOffset(),p);if(validUserPrefs(p))userPrefs=p;else{userPrefs.crc=crc32bytes((const uint8_t*)&userPrefs,offsetof(UserPrefs,crc));prefsSavePending=true;}}


static_assert(sizeof(Config)+sizeof(OledSettings)+sizeof(PanelSettings)+sizeof(WeeklySettings)+sizeof(SmartSettings)+sizeof(LightPauseSettings)+sizeof(ClockSettings)+sizeof(LightEstimateSettings)+sizeof(OledAdvancedSettings)+sizeof(SetupRecord)+sizeof(UserPrefs)+sizeof(SpillSettings)+sizeof(EveningSettings)+sizeof(ProjectProfile)+sizeof(HaSettings)<=EEPROM_BYTES,"EEPROM settings overflow");
void loadOledAdvancedSettings(){
  EEPROM.get(oledAdvancedOffset(),oledAdv);
  if(oledAdv.magic!=OLED_ADV_MAGIC||oledAdv.pageMode>3||oledAdv.rotateSeconds<4||oledAdv.rotateSeconds>30||oledAdv.sleepMinutes>120||oledAdv.nightEnabled>1||oledAdv.nightBrightness<1||oledAdv.nightStart>23||oledAdv.nightEnd>23){
    oledAdv={OLED_ADV_MAGIC,0,7,0,0,24,22,7};
  }
}
bool oledNightActive(){
  if(!oledAdv.nightEnabled||!clockValid)return false;
  uint8_t hour=cachedRtcNow.hour(),start=oledAdv.nightStart,end=oledAdv.nightEnd;
  if(start==end)return false;
  return start<end?(hour>=start&&hour<end):(hour>=start||hour<end);
}
uint8_t oledDesiredContrast(){return oledNightActive()?oledAdv.nightBrightness:oledCfg.brightness;}
void loadLightEstimateSettings(){
  EEPROM.get(lightEstimateOffset(),lightEstimate);
  if(lightEstimate.magic!=LIGHT_ESTIMATE_MAGIC||lightEstimate.ambientPercent>100||lightEstimate.lampLux[0]>30000||lightEstimate.lampLux[1]>30000){
    lightEstimate={LIGHT_ESTIMATE_MAGIC,25,{8000,8000}};
    EEPROM.put(lightEstimateOffset(),lightEstimate);commitSettings();
  }
}
void saveLightEstimateSettings(){lightEstimate.magic=LIGHT_ESTIMATE_MAGIC;if(handlingHttp){lightEstimateSavePending=true;return;}EEPROM.put(lightEstimateOffset(),lightEstimate);commitSettings();}
void loadWeeklySettings(){EEPROM.get(weeklySettingsOffset(),weekCfg);if(weekCfg.magic!=WEEKLY_SETTINGS_MAGIC){weekCfg={WEEKLY_SETTINGS_MAGIC,{0x7F,0x7F},0};EEPROM.put(weeklySettingsOffset(),weekCfg);commitSettings();}weekCfg.days[0]&=0x7F;weekCfg.days[1]&=0x7F;}
void saveWeeklySettings(){weekCfg.magic=WEEKLY_SETTINGS_MAGIC;if(handlingHttp){weeklySavePending=true;return;}EEPROM.put(weeklySettingsOffset(),weekCfg);commitSettings();}
void loadPanelSettings(){EEPROM.get(panelSettingsOffset(),panelCfg);panelSettingsValid=panelCfg.magic==PANEL_SETTINGS_MAGIC;if(!panelSettingsValid)panelCfg={PANEL_SETTINGS_MAGIC,0,0};panelCfg.hiddenMask&=0x0FFF;}
void schedulePanelSettingsSave(uint16_t mask){panelCfg.magic=PANEL_SETTINGS_MAGIC;panelCfg.hiddenMask=mask&0x0FFF;panelSettingsDirty=true;panelSettingsChangedAt=millis();}
void savePanelSettings(){EEPROM.put(panelSettingsOffset(),panelCfg);commitSettings();panelSettingsDirty=false;panelSettingsValid=true;}
// Adafruit_SSD1306::display() calls yield() before and after I2C transfer on ESP8266.
// yield() is illegal from SYS/lwIP callback context and causes Panic __yield.
// This bounded I2C writer sends the 128x32 buffer in small packets without yield().
bool oledTransferFailed(){
  oledTransferErrors++;oledFrameValid=false;if(++oledFailures>=3){oledOK=false;statusCacheDirty=true;}return false;
}
bool flushOledNoYield(){
  if(!oledOK||oledI2CAddress==0)return false;const uint8_t* buffer=oled.getBuffer();if(!buffer)return false;
  const uint8_t pages=oledHeight/8;
  for(uint8_t page=0;page<pages;page++){
    const uint8_t* bytes=buffer+(uint16_t)page*128;
    const uint32_t hash=crc32bytes(bytes,128);
    if(oledFrameValid&&hash==oledPageHashes[page])continue;
    Wire.beginTransmission(oledI2CAddress);
    Wire.write((uint8_t)0x00);Wire.write((uint8_t)0x21);Wire.write((uint8_t)0);Wire.write((uint8_t)127);
    Wire.write((uint8_t)0x22);Wire.write(page);Wire.write(page);
    if(Wire.endTransmission()!=0)return oledTransferFailed();
    for(uint8_t offset=0;offset<128;offset+=16){
      Wire.beginTransmission(oledI2CAddress);Wire.write((uint8_t)0x40);
      for(uint8_t i=0;i<16;i++)Wire.write(bytes[offset+i]);
      if(Wire.endTransmission()!=0)return oledTransferFailed();
    }
    oledPageHashes[page]=hash;
  }
  oledFrameValid=true;oledFailures=0;return true;
}

void wakeOLED(){
  if(!oledOK)return;
  oledAwake=true;
  oledLastActivity=millis();
  oledPageAt=millis();
  // Do not touch I2C here: this function can be reached from a web request handler.
  oledWakePending=true;
  oledRedrawPending=true;
}
#include "oled_ru.h"
void renderOledSplash(){
  oled.clearDisplay();
  oled.drawRoundRect(1,1,126,oledHeight-2,4,SSD1306_WHITE);
  const char* title=project.title[0]?project.title:"ЛУННЫЙ САД";
  uint8_t chars=0;for(const char* p=title;*p;p++)if(((uint8_t)*p&0xC0)!=0x80)chars++;
  uint8_t scale=chars<=10?2:1;
  int16_t x=scale==2&&!project.title[0]?4:max(4,(128-(int16_t)min((uint8_t)(scale==2?10:20),chars)*6*scale)/2);
  oledRu(x,(oledHeight-7*scale)/2,scale,title,124);
  flushOledNoYield();
}
void drawOledSplash(){
  if(!oledOK)return;oledSplashUntil=millis()+1800UL;renderOledSplash();
}
// Seconds until the next schedule boundary for an active channel.
// Manual overrides use their own expiry timestamp.
uint32_t oledSecondsUntilOff(const DateTime& now){
  uint32_t best=0;
  for(uint8_t ch=0;ch<2;ch++){
    if(!relayState[ch])continue;
    if(manualTimerMs[ch]){uint32_t elapsed=millis()-manualTimerAt[ch];uint32_t left=elapsed<manualTimerMs[ch]?(manualTimerMs[ch]-elapsed+999UL)/1000UL:0;if(left&&(!best||left<best))best=left;continue;}
    if(!clockValid)continue;
    uint32_t boundary=0;
    if(relayManual[ch]){
      boundary=relayManualUntil[ch];
    }else{
      boundary=nextScheduleBoundary(cfg.channels[ch],now);
    }
    if(!boundary)continue;
    uint32_t left=boundary>now.unixtime()?boundary-now.unixtime():0;
    if(!best||left<best)best=left;
  }
  return best;
}

void oledCountdownLine(uint8_t y){
  if(!oledCfg.showCountdown)return;
  if(!relayState[0]&&!relayState[1]){oledRu(0,y,1,project.plants?"ЛАМПЫ ВЫКЛ":"КАНАЛЫ ВЫКЛ");return;}
  uint32_t left=oledSecondsUntilOff(cachedRtcNow);char b[32];
  if(!clockValid&&!left){oledRu(0,y,1,"НЕТ ВРЕМЕНИ");return;}
  if(left){snprintf(b,sizeof(b),"ТАЙМЕР %02lu:%02lu",(unsigned long)min(99UL,left/3600UL),(unsigned long)((left%3600UL)/60UL));oledRu(0,y,1,b);}
  else oledRu(0,y,1,project.plants?"ЛАМПЫ ВКЛ":"КАНАЛЫ ВКЛ");
}
bool oledSetupScreen(){return apActive&&!stationReady()&&!setupFinished;}
bool oledSplashActive(){return oledSplashUntil&&(int32_t)(millis()-oledSplashUntil)<0;}
void updateOLED(){
  if(!oledOK||!oledAwake)return;
  if(oledSplashActive()){renderOledSplash();return;}
  oledSplashUntil=0;oled.clearDisplay();
  char b[48];bool big=oledHeight==64;
  if(oledSetupScreen()){
    oledRu(0,0,1,"ПОДКЛЮЧЕНИЕ WI-FI");oledRu(0,8,1,cfg.apSsid);
    oledRu(0,16,1,"192.168.4.1");
    oledRu(0,24,1,BENCH_OPEN_ACCESS?"БЕЗ ПАРОЛЯ":"ВВЕДИТЕ КЛЮЧ");
    if(big){oled.drawFastHLine(0,35,128,SSD1306_WHITE);oledRu(0,43,1,"ОТКРОЙТЕ БРАУЗЕР");}
    flushOledNoYield();return;
  }
  uint8_t page=oledVisiblePage();
  if(page==0){
    uint8_t y=big?14:0;
    if(big){oledRu(0,0,1,project.title[0]?project.title:"ЛУННЫЙ САД",95);oledRu(98,0,1,stationReady()?"WI-FI":"ЛОК");oled.drawFastHLine(0,10,128,SSD1306_WHITE);}
    if(clockValid)snprintf(b,sizeof(b),"%02u%c%02u",cachedRtcNow.hour(),cachedRtcNow.second()%2?' ':':',cachedRtcNow.minute());else strcpy(b,"--:--");
    oledRu(4,y,2,b,64);
    if(channelEnabled(0))oledRu(80,y,1,relayState[0]?"1 ВКЛ":"1 ВЫКЛ");
    if(channelEnabled(1))oledRu(80,y+8,1,relayState[1]?"2 ВКЛ":"2 ВЫКЛ");
    if(big){
      if(ahtDataValid||!oledSkipMissing()){if(ahtDataValid)snprintf(b,sizeof(b),"%.1f° %.0f%%",(double)airTempC,(double)airHumidity);else strcpy(b,"КЛИМАТ --");oledRu(0,33,1,b,76);}
      if(luxValid||!oledSkipMissing()){if(luxValid)snprintf(b,sizeof(b),"%lu ЛК",(unsigned long)(luxNow+0.5f));else strcpy(b,"СВЕТ --");oledRu(78,33,1,b);}
      if(oledShowIP()){snprintf(b,sizeof(b),"IP: %s",currentIp().c_str());oledRu(0,44,1,b);}if(project.channels)oledCountdownLine(55);
    }else{if(oledShowIP()){snprintf(b,sizeof(b),"IP: %s",currentIp().c_str());oledRu(0,17,1,b);}if(project.channels)oledCountdownLine(25);}
  }else if(page==1){
    oledRu(0,0,1,"ОСВЕЩЁННОСТЬ");if(big)oled.drawFastHLine(0,10,128,SSD1306_WHITE);
    if(sensorOK&&luxValid)snprintf(b,sizeof(b),"%lu",(unsigned long)(luxNow+0.5f));else strcpy(b,"НЕТ ДАННЫХ");
    oledRu(0,big?15:9,big&&luxValid?2:1,b,100);
    if(sensorOK&&luxValid)oledRu(big?104:80,big?22:9,1,"ЛК");
    if(channelEnabled(0)){snprintf(b,sizeof(b),"1 %lu/%u МИН",(unsigned long)(smartCfg.dailySeconds[0]/60UL),(unsigned)smartCfg.maxMinutes[0]);oledRu(0,big?36:17,1,b);}
    if(channelEnabled(1)){snprintf(b,sizeof(b),"2 %lu/%u МИН",(unsigned long)(smartCfg.dailySeconds[1]/60UL),(unsigned)smartCfg.maxMinutes[1]);oledRu(0,big?47:25,1,b);}
  }else{
    if(big){oledRu(0,0,1,"МИКРОКЛИМАТ");oled.drawFastHLine(0,10,128,SSD1306_WHITE);}
    if(ahtDataValid||!oledSkipMissing()){
      oledRu(0,big?13:0,1,"ТЕМПЕРАТУРА",73);oledRu(78,big?13:0,1,"ВЛАЖН.");
      if(ahtDataValid)snprintf(b,sizeof(b),"%.1f°",(double)airTempC);else strcpy(b,"--");
      oledRu(0,big?23:9,2,b,74);
      if(ahtDataValid)snprintf(b,sizeof(b),"%.0f%%",(double)airHumidity);else strcpy(b,"--");
      oledRu(78,big?23:9,2,b);
    }
    if(big){
      if(ahtDataValid||!oledSkipMissing())oled.drawFastHLine(0,39,128,SSD1306_WHITE);
      if(bmpDataValid||!oledSkipMissing()){
        oledRu(0,ahtDataValid||!oledSkipMissing()?42:17,1,"ДАВЛЕНИЕ");
        if(bmpDataValid)snprintf(b,sizeof(b),"%.0f",(double)pressureHpa);else strcpy(b,"--");
        uint8_t yy=ahtDataValid||!oledSkipMissing()?50:28;oledRu(0,yy,2,b,72);oledRu(77,yy+7,1,"ГПА");
      }else if(!ahtDataValid)oledRu(0,23,1,"НЕТ ДАННЫХ");
    }else{
      if(!ahtDataValid&&oledSkipMissing()&&bmpDataValid){oledRu(0,0,1,"ДАВЛЕНИЕ");snprintf(b,sizeof(b),"%.0f",(double)pressureHpa);oledRu(0,10,2,b,72);oledRu(77,17,1,"ГПА");}
      else if(bmpDataValid||!oledSkipMissing()){if(bmpDataValid)snprintf(b,sizeof(b),"%.0f ГПА",(double)pressureHpa);else strcpy(b,"ДАВЛЕНИЕ --");oledRu(0,25,1,b);}
      else if(!ahtDataValid)oledRu(0,9,1,"НЕТ ДАННЫХ");
    }
  }
  flushOledNoYield();
}
String modeName(uint8_t m){return m==0?"AUTO":(m==1?"ON":"OFF");}
const char* channelReason(uint8_t ch){
  if(ch>1)return "Неизвестный канал";
  if(!channelEnabled(ch))return "Канал отключён администратором";
  if(!setupFinished)return "Завершите первичную настройку";
  if(otaBusy)return "Обновление прошивки";
  if(lightTestActive())return "Измерение засветки датчика";
  if(allLightsPaused)return "Выключено вручную до следующего дня";
  if(!clockValid&&!relayManual[ch])return "Установите время контроллера";
  if(relayManual[ch]){
    uint16_t cap=smartCfg.maxMinutes[ch];
    if(relayManualState[ch]&&cap>0&&smartCfg.dailySeconds[ch]>=((uint32_t)cap*60UL))return "Достигнут суточный лимит";
    return relayManualState[ch]?"Ручное включение":"Ручное отключение";
  }
  DateTime n=cachedRtcNow;
  if(!weeklyScheduleActive(cfg.channels[ch],n,ch))return "Вне расписания или день выключен";
  if(cfg.channels[ch].mode==1){
    return relayState[ch]?"Работа по расписанию":"Ожидание расписания";
  }
  if(!project.plants)return "Модуль растений отключён — выберите расписание";
  if(cfg.channels[ch].mode==2){
    if(relayCapReached(ch))return "Достигнут суточный лимит";
    if(!eveningLatched())return "Дневной цикл: ожидание сумерек";
    bool any=false;for(uint8_t i=0;i<cfg.plantCount;i++)if(cfg.plants[i].active&&cfg.plants[i].channel==ch+1){any=true;break;}if(!any)return "Добавьте растение для этого канала";
    if(!eveningNeeds(ch))return "Норма растений набрана";
    if(!lightEstimate.lampLux[ch])return "Укажите вклад фитолампы у листьев";
    return relayState[ch]?"Вечерний досвет: датчик не влияет":"Вечерний досвет ожидает включения";
  }
  if(!sensorOK||!luxValid||!windowLightValid)return "Ожидание достоверного света у окна";
  bool need=false;for(uint8_t i=0;i<cfg.plantCount;i++){Plant &p=cfg.plants[i];if(p.active&&p.channel==ch+1&&p.doseLuxHours<p.goalLuxHours){need=true;break;}}
  if(!need)return "Суточная норма растений набрана";
  uint16_t cap=smartCfg.maxMinutes[ch];if(cap>0&&smartCfg.dailySeconds[ch]>=((uint32_t)cap*60UL))return "Достигнут суточный лимит";
  if(estimatedAmbientLux()>=smartCfg.luxOff[ch])return "Достаточно естественного света (оценка для растений)";
  if(!luxDemand[ch])return "Ожидание снижения освещённости";
  return relayState[ch]?"Досвет включён":"Досвет ожидает включения";
}
String lastNtpText(){if(clockCfg.lastSyncEpoch<1700000000UL)return "никогда";DateTime d(clockCfg.lastSyncEpoch);char b[24];snprintf(b,sizeof(b),"%04u-%02u-%02u %02u:%02u",d.year(),d.month(),d.day(),d.hour(),d.minute());return String(b);}
void statusAppend(const char* fmt, ...){
  if(statusJsonLength>=sizeof(statusJsonCache)-1)return;
  va_list args;va_start(args,fmt);
  int n=vsnprintf(statusJsonCache+statusJsonLength,sizeof(statusJsonCache)-statusJsonLength,fmt,args);
  va_end(args);
  if(n<0)return;
  size_t room=sizeof(statusJsonCache)-statusJsonLength;
  statusJsonLength+=(size_t)n<room?(size_t)n:room-1;
}
void statusAppendJsonString(const char* value){
  statusAppend("\"");
  if(value){
    const unsigned char* p=(const unsigned char*)value;
    while(*p&&statusJsonLength<sizeof(statusJsonCache)-8){
      unsigned char c=*p++;
      if(c=='\"'||c=='\\'){statusAppend("\\%c",(char)c);}
      else if(c<0x20){statusAppend("\\u%04x",(unsigned)c);}
      else{statusAppend("%c",(char)c);}
    }
  }
  statusAppend("\"");
}
void statusCacheRebuild(){
  statusJsonLength=0;
  statusAppend("{");
  char ip[20]="0.0.0.0";
  if(stationReady()){
    IPAddress a=WiFi.localIP();
    snprintf(ip,sizeof(ip),"%u.%u.%u.%u",(unsigned)a[0],(unsigned)a[1],(unsigned)a[2],(unsigned)a[3]);
  }
  char clockBuf[12]="SET TIME";
  if(clockValid){
    snprintf(clockBuf,sizeof(clockBuf),"%02u:%02u:%02u",(unsigned)cachedRtcNow.hour(),(unsigned)cachedRtcNow.minute(),(unsigned)cachedRtcNow.second());
  }
  char start[2][6],finish[2][6];
  for(uint8_t ch=0;ch<2;ch++){
    snprintf(start[ch],sizeof(start[ch]),"%02u:%02u",(unsigned)cfg.channels[ch].startHour,(unsigned)cfg.channels[ch].startMinute);
    snprintf(finish[ch],sizeof(finish[ch]),"%02u:%02u",(unsigned)cfg.channels[ch].endHour,(unsigned)cfg.channels[ch].endMinute);
  }
  statusAppend("\"ip\":");statusAppendJsonString(currentIp().c_str());
  statusAppend(",\"wifi\":");statusAppendJsonString(wifiStatus().c_str());
  statusAppend(",\"ssid\":");statusAppendJsonString(cfg.wifiSsid);
  statusAppend(",\"tz\":");statusAppendJsonString(cfg.timezone);
  statusAppend(",\"time\":");statusAppendJsonString(clockBuf);
  statusAppend(",\"rtc\":%s,\"sensor\":%s,\"oled\":%s",(clockValid)?"true":"false",(sensorOK&&luxValid)?"true":"false",oledOK?"true":"false");
  statusAppend(",\"clockMode\":%u,\"clockSource\":%u,\"rtcFound\":%s,\"rtcValid\":%s",(unsigned)clockCfg.mode,(unsigned)clockSource,rtcOK?"true":"false",rtcTimeValid?"true":"false");
  statusAppend(",\"weekday\":%u",(unsigned)((clockValid)?cachedRtcNow.dayOfTheWeek():0));
  statusAppend(",\"lux\":%.1f,\"ahtOK\":%s,\"bmpOK\":%s,\"climateValid\":%s,\"ahtDataValid\":%s,\"bmpDataValid\":%s",luxValid?luxNow:0.0f,ahtOK?"true":"false",bmpOK?"true":"false",climateValid?"true":"false",ahtDataValid?"true":"false",bmpDataValid?"true":"false");
  statusAppend(",\"airTemp\":%.1f,\"airHumidity\":%.1f,\"pressure\":%.1f",isfinite(airTempC)?airTempC:0.0f,isfinite(airHumidity)?airHumidity:0.0f,isfinite(pressureHpa)?pressureHpa:0.0f);
  statusAppend(",\"allLightsPaused\":%s,\"r1\":%s,\"r2\":%s,\"days1\":%u,\"days2\":%u",allLightsPaused?"true":"false",relayState[0]?"true":"false",relayState[1]?"true":"false",(unsigned)weekCfg.days[0],(unsigned)weekCfg.days[1]);
  for(uint8_t ch=0;ch<2;ch++){
    statusAppend(",\"start%u\":",(unsigned)(ch+1));statusAppendJsonString(start[ch]);
    statusAppend(",\"end%u\":",(unsigned)(ch+1));statusAppendJsonString(finish[ch]);
    statusAppend(",\"autoMode%u\":%u,\"modeSmart%u\":%s,\"mode%u\":",(unsigned)(ch+1),(unsigned)cfg.channels[ch].mode,(unsigned)(ch+1),cfg.channels[ch].mode!=1?"true":"false",(unsigned)(ch+1));
    const char* mode=relayManual[ch]?(relayManualState[ch]?"MANUAL ON":"MANUAL OFF"):(cfg.channels[ch].mode==2?"EVENING":cfg.channels[ch].mode==0?"SMART":"SCHEDULE");
    statusAppendJsonString(mode);
    statusAppend(",\"manual%u\":%s,\"manualOn%u\":%s,\"manualUntil%u\":%lu",(unsigned)(ch+1),relayManual[ch]?"true":"false",(unsigned)(ch+1),relayManualState[ch]?"true":"false",(unsigned)(ch+1),(unsigned long)relayManualUntil[ch]);
    statusAppend(",\"luxOn%u\":%u,\"luxOff%u\":%u,\"maxMin%u\":%u,\"usedMin%u\":%lu",(unsigned)(ch+1),(unsigned)smartCfg.luxOn[ch],(unsigned)(ch+1),(unsigned)smartCfg.luxOff[ch],(unsigned)(ch+1),(unsigned)smartCfg.maxMinutes[ch],(unsigned)(ch+1),(unsigned long)(smartCfg.dailySeconds[ch]/60UL));
    statusAppend(",\"timer%u\":%lu",(unsigned)(ch+1),(unsigned long)(manualTimerMs[ch]?(manualTimerMs[ch]>millis()-manualTimerAt[ch]?(manualTimerMs[ch]-(millis()-manualTimerAt[ch])+999UL)/1000UL:0):0));
    statusAppend(",\"reason%u\":",(unsigned)(ch+1));statusAppendJsonString(channelReason(ch));
  }
  statusAppend(",\"oledCountdown\":%u,\"oledBrightness\":%u,\"oledSplash\":%u,\"oledAwake\":%s",(unsigned)oledCfg.showCountdown,(unsigned)oledCfg.brightness,(unsigned)oledCfg.splash,oledAwake?"true":"false");
  statusAppend(",\"oledPageMode\":%u,\"oledCurrentPage\":%u,\"oledRotateSeconds\":%u,\"oledSleepMinutes\":%u,\"oledNightEnabled\":%u,\"oledNightBrightness\":%u,\"oledNightStart\":%u,\"oledNightEnd\":%u",(unsigned)oledAdv.pageMode,(unsigned)oledVisiblePage(),(unsigned)oledAdv.rotateSeconds,(unsigned)oledAdv.sleepMinutes,(unsigned)oledAdv.nightEnabled,(unsigned)oledAdv.nightBrightness,(unsigned)oledAdv.nightStart,(unsigned)oledAdv.nightEnd);
  statusAppend(",\"oledTimerSec\":%lu",(unsigned long)oledSecondsUntilOff(cachedRtcNow));
  statusAppend(",\"oledSize\":%u,\"oledAddress\":%u,\"oledShowIP\":%u,\"oledFlip\":%u,\"oledSkipMissing\":%u",(unsigned)oledSizeChoice(),(unsigned)oledAddressChoice(),(unsigned)oledShowIP(),(unsigned)oledFlipped(),(unsigned)oledSkipMissing());
  statusAppend(",\"oledI2cErrors\":%lu,\"oledNightActive\":%s",(unsigned long)oledTransferErrors,oledNightActive()?"true":"false");
  statusAppend(",\"eveningEarliest\":%u,\"eveningLatest\":%u,\"eveningThreshold\":%u,\"eveningConfirm\":%u,\"eveningLatched\":%s",(unsigned)evening.earliest,(unsigned)evening.latest,(unsigned)evening.threshold,(unsigned)evening.confirmMinutes,eveningLatched()?"true":"false");
  statusAppend(",\"profileRev\":%lu",(unsigned long)project.crc);
  statusAppend(",\"windowLux\":%.1f,\"ambientLux\":%.1f,\"spill1\":%lu,\"spill2\":%lu,\"spillCalibrated\":%u,\"lightTest\":%u,\"windowValid\":%s",windowLight,estimatedAmbientLux(),(unsigned long)spillCfg.lux[0],(unsigned long)spillCfg.lux[1],(unsigned)spillCfg.calibrated,(unsigned)lightTestStage,windowLightValid&&luxValid?"true":"false");
  statusAppend(",\"ambientPercent\":%u,\"lampLux1\":%u,\"lampLux2\":%u,\"plantLux1\":%.1f,\"plantLux2\":%.1f",(unsigned)lightEstimate.ambientPercent,(unsigned)lightEstimate.lampLux[0],(unsigned)lightEstimate.lampLux[1],estimatedPlantLux(1),estimatedPlantLux(2));
  statusAppend(",\"lampName1\":");statusAppendJsonString(userPrefs.lampNames[0]);statusAppend(",\"lampName2\":");statusAppendJsonString(userPrefs.lampNames[1]);
  statusAppend(",\"calLux\":%u,\"calTemp\":%.1f,\"calHumidity\":%.1f,\"calPressure\":%.1f",(unsigned)userPrefs.luxPercent,userPrefs.temp10/10.0,userPrefs.humidity10/10.0,userPrefs.pressure10/10.0);
  statusAppend(",\"resetReason\":");statusAppendJsonString(ESP.getResetReason().c_str());
  statusAppend(",\"loopMax\":%lu,\"uptime\":%lu,\"wifiReconnects\":%lu,\"eepromCommits\":%lu,\"heapBlock\":%u,\"heapFrag\":%u,\"rssi\":%d,\"seenSensors\":%u,\"panelMask\":%u",(unsigned long)loopMaxMs,(unsigned long)uptimeSeconds,(unsigned long)wifiReconnects,(unsigned long)eepromCommits,(unsigned)heapSampleBlock,(unsigned)heapSampleFrag,stationReady()?WiFi.RSSI():0,(unsigned)seenSensors,(unsigned)panelCfg.hiddenMask);
  statusAppend(",\"freeHeap\":%u,\"heapLevel\":%u,\"minFreeHeap\":%lu,\"sensorAge\":%lu,\"sensorErrors\":%lu,\"count\":%u",(unsigned)heapSampleFree,(unsigned)heapMonitor.level,(unsigned long)minFreeHeap,(unsigned long)(lastSensorGoodAt?(millis()-lastSensorGoodAt)/1000UL:999999UL),(unsigned long)sensorReadErrors,(unsigned)cfg.plantCount);
  statusAppend("}");
  if(statusJsonLength>=sizeof(statusJsonCache)-1)statusJsonLength=0;
  statusCacheAt=millis();
}
size_t formatPlantJson(uint8_t i,char* out,size_t cap){
  Plant &p=cfg.plants[i];
  uint32_t rawPct=p.goalLuxHours?(uint32_t)((uint64_t)p.doseLuxHours*100/p.goalLuxHours):0;
  int n=snprintf(out,cap,"%s{\"id\":%u,\"active\":%s,\"channel\":%u,\"goal\":%lu,\"dose\":%lu,\"factor\":%.2f,\"percent\":%u,\"name\":\"",i?",":"",(unsigned)p.id,p.active?"true":"false",(unsigned)p.channel,(unsigned long)p.goalLuxHours,(unsigned long)p.doseLuxHours,(double)p.factor,(unsigned)(rawPct>100?100:rawPct));
  if(n<0||(size_t)n>=cap-4)return 0;size_t pos=n;
  for(size_t j=0;j<sizeof(p.name)&&p.name[j];j++){
    uint8_t c=p.name[j];if(pos+8>=cap)return 0;
    if(c=='"'||c=='\\'){out[pos++]='\\';out[pos++]=c;}
    else if(c<32){snprintf(out+pos,cap-pos,"\\u%04x",(unsigned)c);pos+=6;}
    else out[pos++]=c;
  }
  out[pos++]='"';out[pos++]='}';out[pos]=0;return pos;
}
void statusApi(){
  if(!statusJsonLength){server.send(503,"application/json; charset=utf-8","{\"error\":\"status not ready\"}");return;}
  if(server.arg("summary")=="1"){server.setContentLength(statusJsonLength);server.send(200,"application/json; charset=utf-8","");server.client().write((const uint8_t*)statusJsonCache,statusJsonLength);return;}
  // Keep the existing /api/status contract; stream each plant from a small bounded scratch buffer.
  char row[576];const char prefix[]=",\"plants\":[";
  size_t len=statusJsonLength-1+sizeof(prefix)-1+2;
  for(uint8_t i=0;i<cfg.plantCount;i++){size_t n=formatPlantJson(i,row,sizeof(row));if(!n){server.send(503,"application/json","{\"error\":\"plant data overflow\"}");return;}len+=n;}
  server.setContentLength(len);server.send(200,"application/json; charset=utf-8","");
  auto client=server.client();
  if(client.write((const uint8_t*)statusJsonCache,statusJsonLength-1)!=statusJsonLength-1)return;
  if(client.write((const uint8_t*)prefix,sizeof(prefix)-1)!=sizeof(prefix)-1)return;
  for(uint8_t i=0;i<cfg.plantCount;i++){size_t n=formatPlantJson(i,row,sizeof(row));if(client.write((const uint8_t*)row,n)!=n)return;}
  client.write((const uint8_t*)"]}",2);
}

void errorApi(int code,const String&m){server.send(code,"text/plain; charset=utf-8",m);}
bool parseTime(const String&s,uint8_t&h,uint8_t&m){
  if(s.length()!=5||s.charAt(2)!=':')return false;
  if(s.charAt(0)<'0'||s.charAt(0)>'9'||s.charAt(1)<'0'||s.charAt(1)>'9'||
     s.charAt(3)<'0'||s.charAt(3)>'9'||s.charAt(4)<'0'||s.charAt(4)>'9')return false;
  h=(uint8_t)((s.charAt(0)-'0')*10+(s.charAt(1)-'0'));
  m=(uint8_t)((s.charAt(3)-'0')*10+(s.charAt(4)-'0'));
  return h<24&&m<60;
}
void flushPendingWebSettings(){
  // Avoid EEPROM flash writes while the firmware updater owns flash.
  if(otaBusy)return;
  bool dirty=false;
  if(configSavePending){cfg.magic=CFG_MAGIC;cfg.version=CFG_VERSION;cfg.crc=calcConfigCrc();EEPROM.put(0,cfg);configSavePending=false;dirty=true;}
  if(smartSavePending){smartCfg.magic=SMART_SETTINGS_MAGIC;EEPROM.put(smartSettingsOffset(),smartCfg);smartSavePending=false;dirty=true;}
  if(weeklySavePending){weekCfg.magic=WEEKLY_SETTINGS_MAGIC;EEPROM.put(weeklySettingsOffset(),weekCfg);weeklySavePending=false;dirty=true;}
  if(lightPauseSavePending){lightPause.magic=LIGHT_PAUSE_MAGIC;EEPROM.put(lightPauseOffset(),lightPause);lightPauseSavePending=false;dirty=true;}
  if(clockSavePending){clockCfg.magic=CLOCK_SETTINGS_MAGIC;EEPROM.put(clockSettingsOffset(),clockCfg);clockSavePending=false;dirty=true;}
  if(lightEstimateSavePending){lightEstimate.magic=LIGHT_ESTIMATE_MAGIC;EEPROM.put(lightEstimateOffset(),lightEstimate);lightEstimateSavePending=false;dirty=true;}
  if(projectSavePending){EEPROM.put(projectOffset(),project);projectSavePending=false;dirty=true;}
  if(haSavePending){haSettings.magic=HA_MAGIC;haSettings.crc=crc32bytes((const uint8_t*)&haSettings,offsetof(HaSettings,crc));EEPROM.put(haOffset(),haSettings);haSavePending=false;dirty=true;}
  if(eveningSavePending){evening.crc=crc32bytes((const uint8_t*)&evening,offsetof(EveningSettings,crc));EEPROM.put(eveningOffset(),evening);eveningSavePending=false;dirty=true;}
  if(spillSavePending){spillCfg.crc=crc32bytes((const uint8_t*)&spillCfg,offsetof(SpillSettings,crc));EEPROM.put(spillOffset(),spillCfg);spillSavePending=false;dirty=true;}
  if(prefsSavePending){userPrefs.magic=USER_PREFS_MAGIC;userPrefs.crc=crc32bytes((const uint8_t*)&userPrefs,offsetof(UserPrefs,crc));EEPROM.put(userPrefsOffset(),userPrefs);prefsSavePending=false;dirty=true;}
  if(oledSettingsDirty){oledCfg.magic=OLED_SETTINGS_MAGIC;EEPROM.put(sizeof(Config),oledCfg);oledSettingsDirty=false;dirty=true;}
  if(oledAdvancedDirty){oledAdv.magic=OLED_ADV_MAGIC;EEPROM.put(oledAdvancedOffset(),oledAdv);oledAdvancedDirty=false;dirty=true;}
  // ESP8266 EEPROM keeps its RAM buffer dirty when commit fails. Retry at a bounded rate.
  if(dirty||(eepromRetryPending&&(uint32_t)(millis()-eepromRetryAt)>=5000UL)){
    if(!commitSettings()){eepromRetryPending=true;eepromRetryAt=millis();Serial.println(F("EEPROM commit failed; retry scheduled"));}
  }
}

extern const char WEB[] PROGMEM;
void refreshRtcCache(){
  const uint32_t now=millis();
  tickSoftwareClock();
  if(rtcCacheAt&&now-rtcCacheAt<1000UL)return;
  rtcCacheAt=now;
  const bool wasValid=clockValid;const uint8_t wasSource=clockSource,wasSecond=cachedRtcNow.second();
  clockValid=false;clockSource=0;
  if(rtcOK){
    Wire.beginTransmission(0x68);
    if(Wire.endTransmission()==0&&!rtc.lostPower()){
      DateTime d=rtc.now();rtcTimeValid=d.isValid()&&d.year()>=2024&&d.year()<=2099;
      if(rtcTimeValid&&(clockCfg.mode==0||clockCfg.mode==3)){cachedRtcNow=d;clockValid=true;clockSource=1;}
    }else rtcTimeValid=false;
  }
  if(!clockValid&&(clockCfg.mode==0||clockCfg.mode==2)&&ntpStarted){
    time_t epoch=time(nullptr);struct tm t;
    if(epoch>=1704067200L&&localtime_r(&epoch,&t)&&t.tm_year>=124&&t.tm_year<=199){
      DateTime d(t.tm_year+1900,t.tm_mon+1,t.tm_mday,t.tm_hour,t.tm_min,t.tm_sec);
      if(d.isValid()){cachedRtcNow=d;clockValid=true;clockSource=2;ntpSynced=true;}
    }
  }
  if(clockValid)seedSoftwareClock(cachedRtcNow);
  else if(clockCfg.mode!=3&&softClockValid){
    DateTime d(softClockEpoch);if(d.isValid()&&d.year()>=2024&&d.year()<=2099){cachedRtcNow=d;clockValid=true;clockSource=3;}
  }
  cachedRtcValid=clockValid;
  if(clockValid&&wasSecond!=cachedRtcNow.second()&&oledVisiblePage()==0)oledRedrawPending=true;
  if(wasValid!=clockValid||wasSource!=clockSource){statusCacheDirty=true;automationPending=true;oledRedrawPending=true;}
}

bool authorizeWeb(){
  if(!setupFinished){errorApi(423,"Завершите настройку на /setup");return false;}
  if(!project.plants&&server.method()==HTTP_POST&&(server.uri().startsWith("/api/plant/")||server.uri()=="/api/light-estimate")){errorApi(423,"Модуль растений отключён");return false;}
  if(lightTestActive()&&server.method()==HTTP_POST&&server.uri()!="/api/light-test"&&!(server.uri()=="/api/lights"&&server.arg("state")=="OFF")){errorApi(409,"Сначала завершите или отмените проверку света");return false;}
  if(WEB_AUTH_PASSWORD[0] && !server.authenticate(WEB_AUTH_USER,WEB_AUTH_PASSWORD)){
    server.requestAuthentication();return false;
  }
  return true;
}
void sendHtmlPage(uint8_t page){
  server.sendHeader("Cache-Control","no-store");
#ifdef LUNNY_GZIP_AVAILABLE
  server.sendHeader("Vary","Accept-Encoding");
  String accept=server.header("Accept-Encoding");
  if(accept.indexOf("gzip")>=0&&accept.indexOf("gzip;q=0")<0){
    server.sendHeader("Content-Encoding","gzip");
    if(page==0)server.send_P(200,PSTR("text/html; charset=utf-8"),(PGM_P)GZIP_MAIN,sizeof(GZIP_MAIN));
    else if(page==1)server.send_P(200,PSTR("text/html; charset=utf-8"),(PGM_P)GZIP_SETUP,sizeof(GZIP_SETUP));
    else server.send_P(200,PSTR("text/html; charset=utf-8"),(PGM_P)GZIP_UPDATE,sizeof(GZIP_UPDATE));
    return;
  }
#endif
  server.send_P(200,"text/html; charset=utf-8",page==0?WEB:page==1?SETUP_WEB:UPDATE_WEB);
}
#include "setup_routes.h"
// Applying a functional change never energizes equipment: explicit Resume is required.
void applyProject(ProjectProfile next){
  next.crc=crc32bytes((const uint8_t*)&next,offsetof(ProjectProfile,crc));
  if(project.channels!=next.channels||project.plants!=next.plants){
    accountRelays();allOff();clearManualOverride(0);clearManualOverride(1);
    allLightsPaused=true;lightPause.pauseDate=0xFFFFFFFFUL;saveLightPause();
    luxDemand[0]=luxDemand[1]=false;duskTiming=false;doseAt=millis();lightTestStage=0;
  }
  project=next;projectSavePending=true;statusCacheDirty=true;automationPending=true;oledRedrawPending=true;
}
bool projectNumber(const char* key,long max,uint8_t& out){String s=server.arg(key);long n=s.toInt();if(s!=String(n)||n<0||n>max)return false;out=(uint8_t)n;return true;}
bool projectString(const char* key,char* out,size_t n){if(!server.hasArg(key))return false;String v=server.arg(key);v.trim();if(v.length()>=n)return false;memset(out,0,n);v.toCharArray(out,n);return projectTextValid(out,n);}
void projectApi(){
  if(!authorizeWeb())return;
  if(server.method()==HTTP_POST){
    if(otaBusy||pendingReboot||networkTesting||networkRequested){errorApi(409,"Контроллер занят");return;}
    ProjectProfile next=defaultProject;uint8_t hidden;
    char names[2][48]={};
    if(!projectNumber("hidden",255,hidden)||!projectNumber("channels",3,next.channels)||!projectNumber("plants",1,next.plants)||!projectNumber("icon",11,next.icon)||!projectNumber("icon1",11,next.channelIcons[0])||!projectNumber("icon2",11,next.channelIcons[1])||!projectNumber("wide",15,next.wide)||
      !projectString("title",next.title,sizeof(next.title))||!projectString("subtitle",next.subtitle,sizeof(next.subtitle))||!projectString("version",next.version,sizeof(next.version))||!projectString("plantsLabel",next.plantsLabel,sizeof(next.plantsLabel))||!projectString("scheduleLabel",next.scheduleLabel,sizeof(next.scheduleLabel))||!projectString("eventsLabel",next.eventsLabel,sizeof(next.eventsLabel))||!projectString("name1",names[0],48)||!projectString("name2",names[1],48)){errorApi(400,"Проверьте параметры и длину названий");return;}
    next.hidden=hidden;String order=server.arg("order");if(order.length()!=4){errorApi(400,"Неверный порядок карточек");return;}
    for(uint8_t i=0;i<4;i++){if(order[i]<'0'||order[i]>'3'){errorApi(400,"Неверный порядок карточек");return;}next.order[i]=order[i]-'0';}
    next.crc=crc32bytes((const uint8_t*)&next,offsetof(ProjectProfile,crc));
    if(!validProject(next)){errorApi(400,"Неверный профиль");return;}
    if((next.channels!=project.channels||next.plants!=project.plants)&&server.arg("confirm")!="1"){errorApi(409,"Подтвердите остановку оборудования");return;}
    applyProject(next);memcpy(userPrefs.lampNames,names,sizeof(names));prefsSavePending=true;
  }
  String j;j.reserve(850);
  j="{\"title\":\""+escJson(project.title)+"\",\"subtitle\":\""+escJson(project.subtitle)+"\",\"version\":\""+escJson(project.version)+"\",\"plantsLabel\":\""+escJson(project.plantsLabel)+"\",\"scheduleLabel\":\""+escJson(project.scheduleLabel)+"\",\"eventsLabel\":\""+escJson(project.eventsLabel)+"\",\"name1\":\""+escJson(userPrefs.lampNames[0])+"\",\"name2\":\""+escJson(userPrefs.lampNames[1])+"\"";
  j+=",\"hidden\":"+String(project.hidden)+",\"channels\":"+String(project.channels)+",\"plants\":"+String(project.plants)+",\"icon\":"+String(project.icon)+",\"icon1\":"+String(project.channelIcons[0])+",\"icon2\":"+String(project.channelIcons[1])+",\"wide\":"+String(project.wide)+",\"order\":\"";
  for(uint8_t i=0;i<4;i++)j+=(char)('0'+project.order[i]);j+="\"}";
  server.sendHeader("Cache-Control","no-store");server.send(200,"application/json; charset=utf-8",j);
}

void oledViewApi(){
  if(!authorizeWeb())return;
  if(server.method()==HTTP_POST){
    if(!oledOK||oledSizeChoice()==2){errorApi(409,"OLED не подключён");return;}
    String v=server.arg("page");if(v!="0"&&v!="1"&&v!="2"&&v!="3"&&v!="4"){errorApi(400,"Неизвестная страница OLED");return;}
    uint8_t page=v.toInt();oledSplashUntil=0;oledManualView=page<3;
    if(page<3){oledManualPage=page;oledManualAt=millis();}
    if(page==4)oledSplashUntil=millis()+3500UL;
    wakeOLED();statusCacheDirty=true;
  }
  uint32_t elapsed=millis()-oledManualAt;
  uint32_t left=oledManualView&&elapsed<OLED_VIEW_MS?(OLED_VIEW_MS-elapsed+999)/1000:0;
  char json[256];snprintf(json,sizeof(json),"{\"ip\":\"%s\",\"sta\":%s,\"page\":%u,\"hold\":%lu,\"awake\":%s,\"splash\":%s,\"setup\":%s,\"second\":%u,\"time\":\"%02u:%02u:%02u\",\"valid\":%s}",currentIp().c_str(),stationReady()?"true":"false",(unsigned)oledVisiblePage(),(unsigned long)left,oledAwake?"true":"false",oledSplashActive()?"true":"false",oledSetupScreen()?"true":"false",(unsigned)cachedRtcNow.second(),(unsigned)cachedRtcNow.hour(),(unsigned)cachedRtcNow.minute(),(unsigned)cachedRtcNow.second(),clockValid?"true":"false");
  server.sendHeader("Cache-Control","no-store");server.send(200,"application/json; charset=utf-8",json);
}

#include "backup_settings.h"
// Nonblocking, controller-owned calibration. The browser only starts, observes and cancels.
void stopLightTest(uint8_t result,uint8_t error){
  accountRelays();allOff();lightTestStage=result;lightTestError=error;
  windowLightValid=false;lightSwitchAt=millis();doseAt=millis();statusCacheDirty=true;automationPending=true;
}
uint8_t testPhaseMask(){
  if(lightTestStage==2)return lightTestMask&1;
  if(lightTestStage==4)return lightTestMask&2;
  if(lightTestStage==6)return lightTestMask;
  return 0;
}
void beginLightPhase(uint32_t now){
  const uint8_t mask=testPhaseMask();
  for(uint8_t i=0;i<2;i++)setRelay(i,(mask&(1U<<i))!=0);
  lightTestPhaseAt=now;lightTestSeq=lightSampleSeq;lightTestCount=0;lightTestSum=0;lightTestMin=100000;lightTestMax=0;statusCacheDirty=true;
}
void lightTestTick(uint32_t now){
  if(!lightTestActive())return;
  accountRelays();
  if(otaBusy||allLightsPaused||pendingReboot||networkTesting||networkRequested||offlineRequested||!sensorOK||!luxValid||now-lightTestBeat>12000UL||now-lightTestAt>75000UL){stopLightTest(9,1);return;}
  if(!lightTestPhaseAt){beginLightPhase(now);return;}
  uint8_t mask=testPhaseMask();
  for(uint8_t i=0;i<2;i++)if(relayState[i]!=bool(mask&(1U<<i))||((mask&(1U<<i))&&relayCapReached(i))){stopLightTest(9,2);return;}
  if(now-lightTestPhaseAt>9000UL){stopLightTest(9,1);return;}
  if(now-lightTestPhaseAt<1800UL||lightTestSeq==lightSampleSeq)return;
  lightTestSeq=lightSampleSeq;
  if(rawLight>=54000.0f){stopLightTest(9,3);return;} // conservative BH1750 near-range limit
  lightTestSum+=rawLight;lightTestMin=fminf(lightTestMin,rawLight);lightTestMax=fmaxf(lightTestMax,rawLight);
  if(++lightTestCount<3)return;
  float avg=lightTestSum/3.0f;
  if(lightTestMax-lightTestMin>fmaxf(40.0f,avg*.08f)){stopLightTest(9,4);return;}
  lightTestValues[lightTestStage-1]=avg;
  if(lightTestStage<7){lightTestStage++;beginLightPhase(now);return;}
  const float base=(lightTestValues[0]+lightTestValues[2]+lightTestValues[4]+lightTestValues[6])*.25f;
  for(uint8_t i=0;i<7;i+=2)if(fabsf(lightTestValues[i]-base)>fmaxf(50.0f,base*.08f)){stopLightTest(9,4);return;}
  float a=lightTestValues[1]-(lightTestValues[0]+lightTestValues[2])*.5f;
  float b=lightTestValues[3]-(lightTestValues[2]+lightTestValues[4])*.5f;
  float both=lightTestValues[5]-(lightTestValues[4]+lightTestValues[6])*.5f;
  a=(lightTestMask&1)?fmaxf(0,a):0;b=(lightTestMask&2)?fmaxf(0,b):0;
  if(fabsf(both-a-b)>fmaxf(80.0f,(a+b)*.12f)){stopLightTest(9,4);return;}
  lightTestSpill[0]=lroundf(a);lightTestSpill[1]=lroundf(b);stopLightTest(8,0);
}
void lightTestApi(){
  if(!authorizeWeb())return;
  if(server.method()==HTTP_POST){
    String cmd=server.arg("action");
    if(cmd=="cancel"){if(lightTestActive())stopLightTest(9,5);else lightTestStage=0;}
    else if(cmd=="start"){
      if(lightTestActive()||otaBusy||pendingReboot||networkTesting||networkRequested||offlineRequested||allLightsPaused||!sensorOK||!luxValid){errorApi(409,"Нужен исправный датчик, выключенная общая пауза и свободный контроллер");return;}
      String v=server.arg("mask");if(v!="1"&&v!="2"&&v!="3"){errorApi(400,"Выберите лампы");return;}
      accountRelays();uint8_t mask=v.toInt();if(!project.plants||(mask&project.channels)!=mask){errorApi(423,"Модуль растений или выбранный канал отключён");return;}
      for(uint8_t i=0;i<2;i++)if((mask&(1U<<i))&&smartCfg.maxMinutes[i]&&smartCfg.dailySeconds[i]+25UL>smartCfg.maxMinutes[i]*60UL){errorApi(409,"Недостаточно времени до суточного лимита");return;}
      memset(lightTestValues,0,sizeof(lightTestValues));lightTestSpill[0]=lightTestSpill[1]=0;lightTestMask=mask;lightTestStage=1;lightTestError=0;lightTestAt=lightTestBeat=millis();lightTestPhaseAt=0;windowLightValid=false;statusCacheDirty=true;
    }else if(cmd=="apply"){
      if(lightTestStage!=8||otaBusy||pendingReboot){errorApi(409,"Нет завершённого измерения или контроллер занят");return;}
      String av=server.arg("ambientPercent"),l1=server.arg("lampLux1"),l2=server.arg("lampLux2");long ambient=av.toInt(),lamp1=l1.toInt(),lamp2=l2.toInt();if(av!=String(ambient)||l1!=String(lamp1)||l2!=String(lamp2)||ambient<0||ambient>100||lamp1<0||lamp1>30000||lamp2<0||lamp2>30000){errorApi(400,"Проверьте параметры света у растений");return;}
      lightEstimate.ambientPercent=ambient;lightEstimate.lampLux[0]=lamp1;lightEstimate.lampLux[1]=lamp2;saveLightEstimateSettings();
      for(uint8_t i=0;i<2;i++)if(lightTestMask&(1U<<i))spillCfg.lux[i]=lightTestSpill[i];
      spillCfg.calibrated|=lightTestMask;spillSavePending=true;lightTestStage=0;windowLightValid=false;luxDemand[0]=luxDemand[1]=false;statusCacheDirty=true;
    }else{errorApi(400,"Неизвестная команда");return;}
  }else if(lightTestActive())lightTestBeat=millis();
  char json[240];snprintf(json,sizeof(json),"{\"stage\":%u,\"error\":%u,\"mask\":%u,\"sample\":%.0f,\"base\":%.0f,\"spill1\":%lu,\"spill2\":%lu}",(unsigned)lightTestStage,(unsigned)lightTestError,(unsigned)lightTestMask,rawLight,lightTestValues[0],(unsigned long)lightTestSpill[0],(unsigned long)lightTestSpill[1]);
  server.send(200,"application/json; charset=utf-8",json);
}
void recordEvent(uint8_t code){
  events[eventHead]={uptimeSeconds,clockValid?cachedRtcNow.unixtime():0,code};
  eventHead=(eventHead+1)%24;if(eventCount<24)eventCount++;
}
void eventTick(){
  uint8_t mask=(sensorOK&&luxValid?1:0)|(ahtOK&&ahtDataValid?2:0)|(bmpOK&&bmpDataValid?4:0)|(rtcOK?8:0)|(oledOK?16:0)|(stationReady()?32:0)|(clockValid?64:0)|(allLightsPaused?128:0);
  if(!eventMaskReady){eventMaskReady=true;lastEventMask=mask;recordEvent(16);return;}
  uint8_t changed=mask^lastEventMask;lastEventMask=mask;
  for(uint8_t i=0;i<8;i++)if(changed&(1<<i))recordEvent(i*2+((mask&(1<<i))?1:0));
}
// Serialize the small journal/history arrays twice: exact Content-Length,
// then bounded batches. No large temporary heap String is needed.
template<typename Row>
void streamRows(uint8_t count,Row format){
  char row[80];size_t len=2;
  for(uint8_t i=0;i<count;i++){int n=format(i,row,sizeof(row));if(n<0||n>=(int)sizeof(row)){errorApi(503,"JSON overflow");return;}len+=(size_t)n;}
  server.setContentLength(len);server.send(200,"application/json; charset=utf-8","");
  auto client=server.client();char batch[384];size_t used=1;batch[0]='[';
  for(uint8_t i=0;i<count;i++){
    int n=format(i,row,sizeof(row));
    if(used+(size_t)n>=sizeof(batch)){if(client.write((const uint8_t*)batch,used)!=used)return;used=0;}
    memcpy(batch+used,row,(size_t)n);used+=(size_t)n;
  }
  batch[used++]=']';client.write((const uint8_t*)batch,used);
}
void eventsApi(){
  if(!authorizeWeb())return;
  streamRows(eventCount,[](uint8_t i,char* row,size_t cap){
    const EventRecord& e=events[(eventHead+23-i)%24];
    return snprintf(row,cap,"%s[%u,%lu,%lu]",i?",":"",(unsigned)e.code,(unsigned long)e.up,(unsigned long)e.epoch);
  });
}
void historyTick(){
  if(!setupFinished||otaBusy)return;
  if(historyCount&&uptimeSeconds-lastHistoryAt<1800UL)return;
  lastHistoryAt=uptimeSeconds;
  HistorySample& h=history[historyHead];h.up=uptimeSeconds;h.mask=0;h.lux10=0;h.temp10=0;h.humidity=0;h.pressure=0;
  if(sensorOK&&luxValid){h.mask|=1;h.lux10=(uint16_t)(luxNow/10.0f+0.5f);}
  if(ahtOK&&ahtDataValid){h.mask|=6;h.temp10=(int16_t)lroundf(airTempC*10);h.humidity=(uint8_t)lroundf(airHumidity);}
  if(bmpOK&&bmpDataValid){h.mask|=8;h.pressure=(uint16_t)lroundf(pressureHpa);}
  historyHead=(historyHead+1)%48;if(historyCount<48)historyCount++;
}
void historyApi(){
  if(!authorizeWeb())return;
  streamRows(historyCount,[](uint8_t i,char* row,size_t cap){
    const HistorySample& h=history[(historyHead+48-historyCount+i)%48];
    return snprintf(row,cap,"%s[%lu,%u,%d,%u,%u,%u]",i?",":"",(unsigned long)h.up,(unsigned)h.lux10,(int)h.temp10,(unsigned)h.humidity,(unsigned)h.pressure,(unsigned)h.mask);
  });
}
void relayCommand(){statusCacheDirty=true;if(otaBusy||pendingReboot||factoryResetPending||networkTesting||networkRequested||offlineRequested){errorApi(409,"Контроллер занят");return;}String channelArg=server.arg("ch");if(channelArg!="1"&&channelArg!="2"){errorApi(400,"Канал должен быть 1 или 2");return;}int ch=channelArg.toInt();String action=server.arg("state");if(!channelEnabled(ch-1)&&action!="OFF"){errorApi(423,"Канал отключён администратором");return;}if(allLightsPaused&&action=="ON"){errorApi(423,"Сначала снимите общую блокировку ламп на главном экране.");return;}if(action=="AUTO"){clearManualOverride(ch-1);automationPending=true;server.send(200,"text/plain","Автоматический режим включён.");return;}if(action!="ON"&&action!="OFF"){errorApi(400,"Неизвестное состояние реле.");return;}accountRelays();if(action=="ON"&&relayCapReached(ch-1)){errorApi(409,"Суточный лимит достигнут");return;}long duration=0;if(server.hasArg("minutes")){String v=server.arg("minutes");duration=v.toInt();if(String(duration)!=v||duration<0||duration>120){errorApi(400,"Таймер 0–120 минут");return;}}setManualOverride(ch-1,action=="ON");manualTimerMs[ch-1]=0;if(action=="ON"&&duration){manualTimerAt[ch-1]=millis();manualTimerMs[ch-1]=(uint32_t)duration*60000UL;relayManualUntil[ch-1]=0;}setRelay(ch-1,action=="ON");server.send(200,"text/plain",String("Ручное управление: реле ")+ch+" "+(action=="ON"?"ВКЛ":"ВЫКЛ")+(duration?"; по таймеру.":clockValid?"; до ближайшего события расписания.":"; без времени — до команды Авто."));}
bool haAccess(){
  if(!setupFinished||!stationReady()||!haSettings.enabled){errorApi(503,"Home Assistant disabled or network unavailable");return false;}
  if(!validHaKey(haSettings.key)||server.header("X-Lunny-HA")!=haSettings.key){errorApi(403,"Invalid integration key");return false;}
  return true;
}
void haConfig(){
  if(!authorizeWeb())return;
  if(server.method()==HTTP_POST){
    if(server.header("X-Lunny-UI")!="1"){errorApi(403,"UI header required");return;}
    if(otaBusy||pendingReboot||factoryResetPending){errorApi(409,"Контроллер занят");return;}
    String enabled=server.arg("enabled"),key=server.arg("key");
    if(enabled!="0"&&enabled!="1"){errorApi(400,"Неверное состояние");return;}
    if(key.length()){if(key.length()!=32||!validHaKey(key.c_str())){errorApi(400,"Неверный ключ");return;}key.toCharArray(haSettings.key,sizeof(haSettings.key));}
    if(enabled=="1"&&!validHaKey(haSettings.key)){errorApi(400,"Создайте ключ подключения");return;}
    haSettings.enabled=enabled=="1";haSeen=false;haSavePending=true;statusCacheDirty=true;
  }
  char out[180];
  snprintf(out,sizeof(out),"{\"enabled\":%s,\"key\":\"%s\",\"ready\":%s,\"seen\":%s,\"age\":%lu}",haSettings.enabled?"true":"false",validHaKey(haSettings.key)?haSettings.key:"",stationReady()?"true":"false",haSeen?"true":"false",(unsigned long)(haSeen?(millis()-haLastSeen)/1000UL:0));
  server.sendHeader("Cache-Control","no-store");server.send(200,"application/json",out);
}
void haStatus(){
  if(!haAccess())return;
  if(otaBusy||pendingReboot||factoryResetPending){errorApi(503,"Controller busy");return;}
  if(server.arg("test")!="1"){haSeen=true;haLastSeen=millis();}
  char out[640];
  int n=snprintf(out,sizeof(out),"{\"id\":\"%06lx\",\"api\":1,\"lux\":%.1f,\"luxValid\":%s,\"windowLux\":%.1f,\"windowValid\":%s,\"temperature\":%.1f,\"humidity\":%.1f,\"ahtValid\":%s,\"pressure\":%.1f,\"bmpValid\":%s,\"r1\":%s,\"r2\":%s,\"enabled1\":%s,\"enabled2\":%s,\"manual1\":%s,\"manual2\":%s,\"paused\":%s,\"used1\":%lu,\"used2\":%lu,\"rssi\":%d,\"heap\":%u,\"uptime\":%lu}",
    (unsigned long)ESP.getChipId(),luxValid?luxNow:0.0f,sensorOK&&luxValid?"true":"false",windowLightValid&&luxValid?windowLight:0.0f,windowLightValid&&luxValid?"true":"false",ahtDataValid?airTempC:0.0f,ahtDataValid?airHumidity:0.0f,ahtOK&&ahtDataValid?"true":"false",bmpDataValid?pressureHpa:0.0f,bmpOK&&bmpDataValid?"true":"false",relayState[0]?"true":"false",relayState[1]?"true":"false",channelEnabled(0)?"true":"false",channelEnabled(1)?"true":"false",relayManual[0]?"true":"false",relayManual[1]?"true":"false",allLightsPaused?"true":"false",(unsigned long)(smartCfg.dailySeconds[0]/60UL),(unsigned long)(smartCfg.dailySeconds[1]/60UL),WiFi.RSSI(),(unsigned)ESP.getFreeHeap(),(unsigned long)uptimeSeconds);
  if(n<0||n>=(int)sizeof(out)){errorApi(503,"Status overflow");return;}
  server.sendHeader("Cache-Control","no-store");server.send(200,"application/json",out);
}
void haRelay(){if(!haAccess())return;if(lightTestActive()){errorApi(409,"Light test active");return;}if(server.hasArg("id")){char id[9];snprintf(id,sizeof(id),"%06lx",(unsigned long)ESP.getChipId());if(server.arg("id")!=id){errorApi(409,"Controller identity mismatch");return;}}relayCommand();}
void setupApi(){
 setupRoutes();
 server.on("/api/ha/config",HTTP_GET,haConfig);server.on("/api/ha/config",HTTP_POST,haConfig);
 server.on("/api/ha/status",HTTP_GET,haStatus);server.on("/api/ha/relay",HTTP_POST,haRelay);
 server.on("/api/project",HTTP_GET,projectApi);server.on("/api/project",HTTP_POST,projectApi);
 server.on("/api/light-test",HTTP_GET,lightTestApi);server.on("/api/light-test",HTTP_POST,lightTestApi);
 server.on("/api/history",HTTP_GET,historyApi);
 server.on("/api/preferences",HTTP_POST,[]{
   if(!authorizeWeb())return;
   const char* keys[]={"name1","name2","lux","temp","humidity","pressure"};
   for(uint8_t i=0;i<6;i++)if(!server.hasArg(keys[i])){errorApi(400,"Заполните все поля");return;}
   String n1=server.arg("name1"),n2=server.arg("name2");n1.trim();n2.trim();
   if(n1.length()>=48||n2.length()>=48){errorApi(400,"Слишком длинное название (до 47 байт)");return;}
   float values[4];for(uint8_t i=0;i<4;i++){String v=server.arg(keys[i+2]);char* end;values[i]=strtof(v.c_str(),&end);if(end==v.c_str()||*end||!isfinite(values[i])){errorApi(400,"Некорректная калибровка");return;}}
   if(values[0]<25||values[0]>200||floorf(values[0])!=values[0]||fabsf(values[1])>10||fabsf(values[2])>20||fabsf(values[3])>50){errorApi(400,"Проверьте пределы поправок");return;}
   memset(userPrefs.lampNames,0,sizeof(userPrefs.lampNames));n1.toCharArray(userPrefs.lampNames[0],48);n2.toCharArray(userPrefs.lampNames[1],48);
   userPrefs.luxPercent=(uint16_t)values[0];userPrefs.temp10=lroundf(values[1]*10);userPrefs.humidity10=lroundf(values[2]*10);userPrefs.pressure10=lroundf(values[3]*10);
   prefsSavePending=true;luxValid=false;ahtDataValid=false;bmpDataValid=false;luxDemand[0]=luxDemand[1]=false;automationPending=true;statusCacheDirty=true;
   server.send(200,"text/plain; charset=utf-8","Параметры приняты. Измерения обновятся.");
 });
 server.on("/api/factory-reset",HTTP_POST,[]{
   if(!authorizeWeb())return;
   if(server.arg("confirm")!="RESET"||otaBusy||networkTesting||networkRequested||pendingReboot){errorApi(400,"Сброс не подтверждён или контроллер занят");return;}
   allOff();clearManualOverride(0);clearManualOverride(1);factoryResetPending=true;
   server.send(200,"text/plain; charset=utf-8","Сброс запланирован. После перезапуска подключитесь к LUNNY-SAD.");
 });

 server.on("/api/events",HTTP_GET,eventsApi);
 server.on("/api/backup",HTTP_GET,backupExport);server.on("/api/backup",HTTP_POST,backupImport);
 server.on("/",HTTP_GET,[]{if(!setupFinished){server.sendHeader("Cache-Control","no-store");sendHtmlPage(1);return;}if(!authorizeWeb())return;sendHtmlPage(0);});
 server.on("/api/status",HTTP_GET,[]{if(!authorizeWeb())return;statusApi();});
 server.on("/api/lights",HTTP_POST,[]{statusCacheDirty=true;if(!authorizeWeb())return;String action=server.arg("state");if(action=="OFF"){
   allLightsPaused=true;lightPause.pauseDate=(clockValid)?dateKey(cachedRtcNow):0xFFFFFFFFUL;
   clearManualOverride(0);clearManualOverride(1);luxDemand[0]=luxDemand[1]=false;allOff();relayAccountingAt=millis();saveLightPause();
   server.send(200,"text/plain; charset=utf-8","Обе фитолампы выключены. Автоматика остановлена до следующего дня.");return;
  }if(action=="RESUME"){
   allLightsPaused=false;lightPause.pauseDate=0;saveLightPause();clearManualOverride(0);clearManualOverride(1);luxDemand[0]=luxDemand[1]=false;automationPending=true;
   server.send(200,"text/plain; charset=utf-8",String((!clockValid||!sensorOK||!luxValid)?"Блокировка снята. Реле останутся выключенными до восстановления времени и датчика света.":"Блокировка снята. Управление возвращено расписанию."));return;
  }errorApi(400,"Неизвестная команда управления лампами.");});
 server.on("/api/week",HTTP_GET,[]{if(!authorizeWeb())return;server.send(200,"application/json",String("{\"days1\":")+String(weekCfg.days[0])+",\"days2\":"+String(weekCfg.days[1])+"}");});
 server.on("/api/smart",HTTP_GET,[]{if(!authorizeWeb())return;String j="{\"on1\":"+String(smartCfg.luxOn[0])+",\"on2\":"+String(smartCfg.luxOn[1])+",\"off1\":"+String(smartCfg.luxOff[0])+",\"off2\":"+String(smartCfg.luxOff[1])+",\"max1\":"+String(smartCfg.maxMinutes[0])+",\"max2\":"+String(smartCfg.maxMinutes[1])+",\"used1\":"+String(smartCfg.dailySeconds[0]/60UL)+",\"used2\":"+String(smartCfg.dailySeconds[1]/60UL)+"}";server.send(200,"application/json",j);});
 server.on("/api/smart",HTTP_POST,[]{statusCacheDirty=true;if(!authorizeWeb())return;int ch=server.arg("ch").toInt();long on=server.arg("luxOn").toInt(),off=server.arg("luxOff").toInt(),cap=server.arg("maxMinutes").toInt();int mode=server.arg("mode").toInt();if(ch<1||ch>2||on<50||on>30000||off<=on||off>40000||cap<0||cap>1440||(mode<0||mode>2)){errorApi(400,"Проверьте пороги освещённости и суточный лимит");return;}uint8_t i=ch-1;if(!project.plants&&mode!=1){errorApi(423,"Модуль растений отключён — выберите расписание");return;}if(mode==2&&(cfg.channels[i].startHour*60U+cfg.channels[i].startMinute>evening.latest||cfg.channels[i].endHour*60U+cfg.channels[i].endMinute<=evening.latest)){errorApi(400,"Интервал должен включать крайнее время досвета");return;}smartCfg.luxOn[i]=(uint16_t)on;smartCfg.luxOff[i]=(uint16_t)off;smartCfg.maxMinutes[i]=(uint16_t)cap;cfg.channels[i].mode=(uint8_t)mode;luxDemand[i]=false;saveSmartSettings();persist();automationPending=true;server.send(200,"text/plain; charset=utf-8","Режим и параметры канала сохранены.");});
 server.on("/api/week",HTTP_POST,[]{statusCacheDirty=true;if(!authorizeWeb())return;int ch=server.arg("ch").toInt();long days=server.arg("days").toInt();if(ch<1||ch>2||days<0||days>127){errorApi(400,"Проверьте дни недели");return;}weekCfg.days[ch-1]=(uint8_t)days;saveWeeklySettings();clearManualOverride(ch-1);automationPending=true;server.send(200,"text/plain; charset=utf-8","Дни работы сохранены.");});
  server.on("/api/panels",HTTP_GET,[]{if(!authorizeWeb())return;server.send(200,"application/json",String("{\"mask\":")+String(panelCfg.hiddenMask)+",\"valid\":"+(panelSettingsValid?"true":"false")+"}");});
 server.on("/api/panels",HTTP_POST,[]{statusCacheDirty=true;if(!authorizeWeb())return;long m=server.arg("mask").toInt();if(m<0||m>4095){errorApi(400,"Неверные настройки панелей");return;}schedulePanelSettingsSave((uint16_t)m);server.send(200,"text/plain; charset=utf-8","Настройки панелей приняты.");});
 server.on("/api/oled",HTTP_POST,[]{statusCacheDirty=true;
   if(!authorizeWeb())return;
   int show=server.arg("countdown").toInt(),b=server.arg("brightness").toInt(),sp=server.arg("splash").toInt();
   if(!server.hasArg("countdown")||!server.hasArg("brightness")||!server.hasArg("splash")||(show!=0&&show!=1)||b<1||b>255||(sp!=0&&sp!=1)){
     errorApi(400,"Проверьте параметры OLED");return;
   }
   OledAdvancedSettings next=oledAdv;
   bool advanced=server.hasArg("pageMode");
   if(advanced){
     const char* required[]={"pageMode","rotateSeconds","sleepMinutes","nightEnabled","nightBrightness","nightStart","nightEnd"};
     for(uint8_t i=0;i<7;i++)if(!server.hasArg(required[i])){errorApi(400,"Не хватает расширенных параметров OLED");return;}
     long page=server.arg("pageMode").toInt(),rotate=server.arg("rotateSeconds").toInt(),sleep=server.arg("sleepMinutes").toInt();
     long night=server.arg("nightEnabled").toInt(),dim=server.arg("nightBrightness").toInt(),start=server.arg("nightStart").toInt(),end=server.arg("nightEnd").toInt();
     if(page<0||page>3||rotate<4||rotate>30||sleep<0||sleep>120||night<0||night>1||dim<1||dim>255||start<0||start>23||end<0||end>23){errorApi(400,"Неверные расширенные настройки OLED");return;}
     next.pageMode=(uint8_t)page;next.rotateSeconds=(uint8_t)rotate;next.sleepMinutes=(uint8_t)sleep;
     next.nightEnabled=(uint8_t)night;next.nightBrightness=(uint8_t)dim;next.nightStart=(uint8_t)start;next.nightEnd=(uint8_t)end;
   }
   int size=oledSizeChoice(),address=oledAddressChoice();
   if(server.hasArg("size")){String v=server.arg("size");if(v!="0"&&v!="1"&&v!="2"){errorApi(400,"Неверный тип OLED");return;}size=v.toInt();}
   if(server.hasArg("address")){String v=server.arg("address");if(v!="0"&&v!="1"&&v!="2"){errorApi(400,"Неверный адрес OLED");return;}address=v.toInt();}
   uint8_t flags=oledCfg.reserved&0x70;
   const char* keys[]={"showIP","flip","skipMissing"};const uint8_t bits[]={16,32,64};
   for(uint8_t i=0;i<3;i++)if(server.hasArg(keys[i])){String v=server.arg(keys[i]);if(v!="0"&&v!="1"){errorApi(400,"Неверный параметр OLED");return;}bool set=(v=="1");if(i!=1)set=!set;if(set)flags|=bits[i];else flags&=~bits[i];}
   uint8_t hw=(uint8_t)(size|(address<<2)|flags);if(hw!=oledCfg.reserved){if((hw^oledCfg.reserved)&0x2F)oledReinitPending=true;oledCfg.reserved=hw;oledRedrawPending=true;}
   oledCfg.showCountdown=(uint8_t)show;oledCfg.brightness=(uint8_t)b;oledCfg.splash=(uint8_t)sp;
   oledSettingsDirty=true;
   if(advanced){oledAdv=next;oledAdvancedDirty=true;oledPage=0;oledPageAt=millis();oledManualView=false;oledSplashUntil=0;}
   if(oledOK){oledBrightnessPending=true;wakeOLED();}
   server.send(200,"text/plain; charset=utf-8","Настройки OLED приняты и будут сохранены.");
 });
 server.on("/api/light-estimate",HTTP_POST,[]{if(!authorizeWeb())return;
  const char* keys[]={"ambientPercent","lampLux1","lampLux2","spill1","spill2"};long v[5];
  for(uint8_t i=0;i<5;i++){String x=server.arg(keys[i]);v[i]=x.toInt();long max=i==0?100:i<3?30000:99999;if(x!=String(v[i])||v[i]<0||v[i]>max){errorApi(400,"Проверьте значения модели света");return;}}
  lightEstimate.ambientPercent=v[0];lightEstimate.lampLux[0]=v[1];lightEstimate.lampLux[1]=v[2];
  for(uint8_t i=0;i<2;i++)if(spillCfg.lux[i]!=(uint32_t)v[3+i]){spillCfg.lux[i]=v[3+i];spillCfg.calibrated&=~(1U<<i);spillSavePending=true;}
  windowLightValid=false;luxDemand[0]=luxDemand[1]=false;saveLightEstimateSettings();statusCacheDirty=true;server.send(200,"text/plain; charset=utf-8","Модель света сохранена");
 });
 server.on("/api/oled/view",HTTP_GET,oledViewApi);server.on("/api/oled/view",HTTP_POST,oledViewApi);
 server.on("/api/oled/wake",HTTP_POST,[]{statusCacheDirty=true;
   if(!authorizeWeb())return;
   if(oledOK)wakeOLED();
   server.send(200,"text/plain; charset=utf-8","Команда включения экрана принята.");
 });
 server.on("/api/plant/add",HTTP_POST,[]{statusCacheDirty=true;if(!authorizeWeb())return;
  if(cfg.plantCount>=MAX_PLANTS){errorApi(507,"Достигнут лимит растений");return;}
  String name=server.arg("name");name.trim();
  long goal=server.arg("goal").toInt();
  float factor=server.arg("factor").toFloat();
  int channel=server.arg("channel").toInt();
  if(!name.length()||name.length()>=sizeof(cfg.plants[0].name)||
     goal<1000||goal>2000000||!isfinite(factor)||factor<0.2f||factor>5.0f||
     (channel!=1&&channel!=2)){
    errorApi(400,"Проверьте название, норму (1000..2000000), коэффициент (0.2..5) и номер лампы (1 или 2)");return;
  }
  doseRemainder[cfg.plantCount]=0;Plant&p=cfg.plants[cfg.plantCount++];memset(&p,0,sizeof(p));
  p.id=cfg.nextPlantId++;p.active=1;p.channel=channel;
  p.goalLuxHours=(uint32_t)goal;p.factor=factor;
  name.toCharArray(p.name,sizeof(p.name));persist();server.send(200,"text/plain","OK");
});
 server.on("/api/plant/edit",HTTP_POST,[]{statusCacheDirty=true;if(!authorizeWeb())return;int id=server.arg("id").toInt();for(uint8_t i=0;i<cfg.plantCount;i++){Plant&p=cfg.plants[i];if(p.id!=id)continue;String n=server.arg("name");n.trim();long g=server.arg("goal").toInt();float f=server.arg("factor").toFloat();int ch=server.arg("channel").toInt();int a=server.arg("active").toInt();if(!n.length()||n.length()>=sizeof(p.name)||g<1000||g>2000000||!isfinite(f)||f<0.2f||f>5||ch<1||ch>2||(a!=0&&a!=1)){errorApi(400,"Проверьте параметры растения");return;}n.toCharArray(p.name,sizeof(p.name));p.goalLuxHours=g;p.factor=f;p.channel=ch;p.active=a;persist();server.send(200,"text/plain","OK");return;}errorApi(404,"Растение не найдено");});
 server.on("/api/plant/delete",HTTP_POST,[]{statusCacheDirty=true;if(!authorizeWeb())return;int id=server.arg("id").toInt();for(uint8_t i=0;i<cfg.plantCount;i++)if(cfg.plants[i].id==id){for(uint8_t k=i;k+1<cfg.plantCount;k++){cfg.plants[k]=cfg.plants[k+1];doseRemainder[k]=doseRemainder[k+1];}cfg.plantCount--;doseRemainder[cfg.plantCount]=0;persist();server.send(200,"text/plain","OK");return;}errorApi(404,"Растение не найдено");});
 // Single validated schedule command: all fields are applied together and committed once.
 server.on("/api/evening",HTTP_POST,[]{if(!authorizeWeb())return;
   const char* keys[]={"earliest","latest","threshold","confirm"};long v[4];
   for(uint8_t i=0;i<4;i++){String x=server.arg(keys[i]);v[i]=x.toInt();if(x!=String(v[i])){errorApi(400,"Введите параметры сумерек");return;}}
   if(v[0]<0||v[0]>=v[1]||v[1]>=1440||v[2]<20||v[2]>5000||v[3]<1||v[3]>60){errorApi(400,"Проверьте время, порог и выдержку");return;}
   for(uint8_t ch=0;ch<2;ch++)if(cfg.channels[ch].mode==2){const ChannelConfig& c=cfg.channels[ch];if(c.startHour*60U+c.startMinute>v[1]||c.endHour*60U+c.endMinute<=v[1]){errorApi(400,"Крайнее время должно входить в расписание вечерних ламп");return;}}
   evening.earliest=v[0];evening.latest=v[1];evening.threshold=v[2];evening.confirmMinutes=v[3];duskTiming=false;eveningSavePending=true;statusCacheDirty=true;automationPending=true;
   server.send(200,"text/plain; charset=utf-8","Настройки сумерек сохранены. Уже начатый вечерний цикл не сбрасывается.");
 });
 server.on("/api/schedule",HTTP_POST,[]{statusCacheDirty=true;
   if(!authorizeWeb())return;
   const char* required[]={"ch","start","end","days","luxOn","luxOff","maxMinutes","mode"};
   for(uint8_t k=0;k<8;k++)if(!server.hasArg(required[k])||server.arg(required[k]).length()==0){errorApi(400,"Заполните все поля расписания");return;}
   int ch=server.arg("ch").toInt();long days=server.arg("days").toInt();
   long on=server.arg("luxOn").toInt(),off=server.arg("luxOff").toInt(),cap=server.arg("maxMinutes").toInt(),mode=server.arg("mode").toInt();
   uint8_t sh,sm,eh,em;
   if(ch<1||ch>2||days<0||days>127||String(days)!=server.arg("days")||!parseTime(server.arg("start"),sh,sm)||!parseTime(server.arg("end"),eh,em)||on<50||on>30000||off<=on||off>40000||cap<0||cap>1440||(mode<0||mode>2)){
     errorApi(400,"Проверьте время, дни, режим, пороги и лимит");return;
   }
   if(!project.plants&&mode!=1){errorApi(423,"Модуль растений отключён — выберите расписание");return;}
   if(mode==2&&((uint16_t)sh*60U+sm>evening.latest||(uint16_t)eh*60U+em<=evening.latest)){errorApi(400,"Для вечернего режима интервал должен включать крайнее время досвета");return;}
   uint8_t i=(uint8_t)(ch-1);
   cfg.channels[i].startHour=sh;cfg.channels[i].startMinute=sm;cfg.channels[i].endHour=eh;cfg.channels[i].endMinute=em;cfg.channels[i].mode=(uint8_t)mode;
   weekCfg.days[i]=(uint8_t)days;
   smartCfg.luxOn[i]=(uint16_t)on;smartCfg.luxOff[i]=(uint16_t)off;smartCfg.maxMinutes[i]=(uint16_t)cap;
   clearManualOverride(i);luxDemand[i]=false;
   saveWeeklySettings();saveSmartSettings();persist();automationPending=true;
   server.send(200,"text/plain; charset=utf-8","Расписание и параметры досвета приняты вместе.");
 });
 server.on("/api/channel",HTTP_POST,[]{statusCacheDirty=true;if(!authorizeWeb())return;int ch=server.arg("ch").toInt();long days=server.arg("days").toInt();if(ch<1||ch>2||days<0||days>127||String(days)!=server.arg("days")){errorApi(400,"Проверьте канал и дни недели");return;}ChannelConfig&c=cfg.channels[ch-1];uint8_t sh,sm,eh,em;if(!parseTime(server.arg("start"),sh,sm)||!parseTime(server.arg("end"),eh,em)){errorApi(400,"Неверное расписание");return;}if(c.mode==2&&((uint16_t)sh*60U+sm>evening.latest||(uint16_t)eh*60U+em<=evening.latest)){errorApi(400,"Интервал должен включать крайнее время досвета");return;}c.startHour=sh;c.startMinute=sm;c.endHour=eh;c.endMinute=em;weekCfg.days[ch-1]=(uint8_t)days;saveWeeklySettings();clearManualOverride(ch-1);persist();automationPending=true;server.send(200,"text/plain; charset=utf-8","Время и дни расписания сохранены.");});
 server.on("/api/relay",HTTP_POST,[]{if(authorizeWeb())relayCommand();});
 server.on("/api/clockmode",HTTP_POST,[]{statusCacheDirty=true;if(!authorizeWeb())return;String v=server.arg("mode");if(v!="0"&&v!="1"&&v!="2"&&v!="3"){errorApi(400,"Выберите источник времени");return;}clockCfg.mode=v.toInt();saveClockSettings();clockModePending=true;server.send(200,"text/plain; charset=utf-8","Источник времени сохранён.");});
 server.on("/api/timezone",HTTP_POST,[]{statusCacheDirty=true;
  if(!authorizeWeb())return;
  String tz=server.arg("tz");
  if(tz.length()<3||tz.length()>=sizeof(cfg.timezone)){errorApi(400,"Неверный часовой пояс");return;}
  memset(cfg.timezone,0,sizeof(cfg.timezone));
  tz.toCharArray(cfg.timezone,sizeof(cfg.timezone));
  persist();
  configureTime();
  ntpSynced=false;
  server.send(200,"text/plain; charset=utf-8","Часовой пояс сохранён. Часовой пояс применяется к сетевому времени. DS3231 и ручные часы не переводятся автоматически.");
 });
 server.on("/api/clock",HTTP_POST,[]{statusCacheDirty=true;
  if(!authorizeWeb())return;
  if(clockCfg.mode==3&&!rtcOK){errorApi(409,"DS3231 не установлен. Выберите автоматический источник или внутренние часы.");return;}
  // Only an explicitly entered local date/time is accepted.
  String local=server.arg("local");
  if(!local.length()){errorApi(400,"Введите дату и время вручную");return;}
  int yy=0,mo=0,dd=0,hh=0,mm=0,ss=0;
  int n=sscanf(local.c_str(),"%d-%d-%dT%d:%d:%d",&yy,&mo,&dd,&hh,&mm,&ss);
  if(n<5||yy<2024||yy>2099||mo<1||mo>12||dd<1||dd>31||hh<0||hh>23||mm<0||mm>59||ss<0||ss>59){errorApi(400,"Неверная дата или время");return;}
  DateTime entered(yy,mo,dd,hh,mm,ss);if(!entered.isValid()){errorApi(400,"Некорректная дата");return;}
  if(clockCfg.mode==2||(clockCfg.mode==0&&!rtcTimeValid&&ntpSynced)){clockCfg.mode=1;saveClockSettings();clockModePending=true;}
  pendingClockValue=entered;
  pendingClockSet=true;
  server.send(200,"text/plain; charset=utf-8","Команда установки времени принята. Часы будут обновлены контроллером.");
 });
 server.on("/api/reboot",HTTP_POST,[]{statusCacheDirty=true;if(!authorizeWeb())return;if(pendingReboot){errorApi(409,"Перезагрузка уже запланирована");return;}pendingReboot=true;pendingRebootAt=millis()+300UL;server.send(200,"text/plain; charset=utf-8","Перезагрузка запланирована.");});
 server.onNotFound([]{if(!authorizeWeb())return;errorApi(404,"Не найдено");});server.begin();
}


bool probeI2C(uint8_t address){Wire.beginTransmission(address);return Wire.endTransmission()==0;}
bool beginBmpSafe(){
  bmpAddress=0;
  if(probeI2C(0x76)&&bmp280.begin(0x76)){bmpAddress=0x76;return true;}
  if(probeI2C(0x77)&&bmp280.begin(0x77)){bmpAddress=0x77;return true;}
  return false;
}
void setup(){
  Serial.begin(115200);
  digitalWrite(RELAY1_PIN,RELAY_OFF);digitalWrite(RELAY2_PIN,RELAY_OFF);pinMode(RELAY1_PIN,OUTPUT);pinMode(RELAY2_PIN,OUTPUT);allOff();
  loadConfig();
  Wire.begin(SDA_PIN,SCL_PIN);
  Wire.setClock(100000);
  loadOledSettings();
  initOLED();
  loadPanelSettings();
  loadWeeklySettings();
  loadSmartSettings();
  if(oledOK){oled.ssd1306_command(SSD1306_SETCONTRAST);oled.ssd1306_command(oledCfg.brightness);oledLastActivity=millis();}
  // Probe I2C addresses before slower driver initialization on a bare board.
  Wire.beginTransmission(0x23);sensorOK=Wire.endTransmission()==0 && lightMeter.begin(BH1750::CONTINUOUS_HIGH_RES_MODE);
  ahtOK=probeI2C(0x38)&&lunnyAhtBegin(Wire);
  bmpOK=beginBmpSafe();
  climateValid=false;climateAt=0;
  Wire.beginTransmission(0x68);rtcOK=Wire.endTransmission()==0 && rtc.begin();
  if(rtcOK){
    DateTime bootRtc=rtc.now();
    bool rtcLostPower=rtc.lostPower();
    rtcTimeValid=(bootRtc.isValid()&&bootRtc.year()>=2024&&bootRtc.year()<=2099&&!rtcLostPower);
    cachedRtcNow=bootRtc;cachedRtcValid=rtcTimeValid;rtcCacheAt=0;
    if(rtcLostPower)ntpSynced=false;
  }
  seenSensors=(sensorOK?1:0)|(ahtOK?2:0)|(bmpOK?4:0)|(rtcOK?8:0)|(oledOK?16:0);
  loadLightPause();
  loadClockSettings();
  loadLightEstimateSettings();
  loadOledAdvancedSettings();oledPage=0;oledPageAt=millis();
  loadSetupRecord();loadUserPrefs();loadSpill();loadEvening();loadProject();loadHa();if(oledOK&&oledCfg.splash)drawOledSplash();configureTime();connectWiFi();
  setupApi();
  refreshRtcCache();
  sampleHeap(millis());
  statusCacheRebuild();
  Serial.printf("Boot ready: %lu ms, free heap: %u bytes\n",millis(),ESP.getFreeHeap());
  // First normal OLED frame is drawn by loop() after setup has returned.
  oledRedrawPending=true;
  Serial.println();Serial.println(F("Lunny Sad v19.0.6 beta / MOBILE SETUP / LOCAL OTA ready"));Serial.print(F("Wi-Fi SSID: "));Serial.println(cfg.wifiSsid);Serial.print(F("OLED I2C: 0x"));Serial.println(oledI2CAddress,HEX);Serial.print(F("DS3231: "));Serial.println(rtcOK?(rtcTimeValid?"DETECTED / TIME VALID":"DETECTED / TIME NOT SET"):"NOT FOUND AT 0x68");Serial.print(F("BH1750: "));Serial.println(sensorOK?"DETECTED":"NOT CONNECTED (optional)");Serial.print(F("IP: "));Serial.println(currentIp());Serial.println(F("OLED transfer: no-yield I2C writer enabled"));
}
void recoverSensors(uint32_t now){
  if(otaBusy||now-sensorRetryAt<5000UL)return;
  sensorRetryAt=now;
  switch(sensorRetryIndex++%5){
    case 0: if(sensorOK&&!probeI2C(0x23)){sensorOK=false;luxValid=false;}if(!sensorOK&&probeI2C(0x23)){sensorOK=lightMeter.begin(BH1750::CONTINUOUS_HIGH_RES_MODE);luxValid=false;}if(sensorOK)seenSensors|=1;break;
    case 1: if(ahtOK&&!probeI2C(0x38)){ahtOK=false;ahtDataValid=false;}if(!ahtOK&&probeI2C(0x38))ahtOK=lunnyAhtBegin(Wire);if(ahtOK)seenSensors|=2;break;
    case 2: if(bmpOK&&(!bmpAddress||!probeI2C(bmpAddress))){bmpOK=false;bmpDataValid=false;}if(!bmpOK)bmpOK=beginBmpSafe();if(bmpOK)seenSensors|=4;break;
    case 3: if(rtcOK&&!probeI2C(0x68)){rtcOK=false;rtcTimeValid=false;rtcCacheAt=0;}if(!rtcOK&&probeI2C(0x68)){rtcOK=rtc.begin();rtcCacheAt=0;}if(rtcOK)seenSensors|=8;break;
    case 4: if(!oledOK&&oledSizeChoice()!=2)initOLED();if(oledOK)seenSensors|=16;break;
  }
}
void loop(){
  uint32_t loopNow=millis();if(loopStarted){uint32_t gap=loopNow-loopStarted;if(gap>loopMaxMs)loopMaxMs=gap;}loopStarted=loopNow;
  uint32_t seconds=(loopNow-uptimeAt)/1000UL;if(seconds){uptimeSeconds+=seconds;uptimeAt+=seconds*1000UL;}
  refreshRtcCache();
  handlingHttp=true;
  server.handleClient();
  handlingHttp=false;
  if(factoryResetPending){allOff();for(size_t i=0;i<EEPROM_BYTES;i++)EEPROM.write(i,0xFF);if(commitSettings()){ESP.restart();return;}factoryResetPending=false;allLightsPaused=true;lightPause.pauseDate=0xFFFFFFFFUL;saveLightPause();}
  flushPendingWebSettings();
  unsigned long now=millis();
  if((uint32_t)(now-heapSampleAt)>=1000UL)sampleHeap(now);
  if(clockModePending){clockModePending=false;if(clockValid)seedSoftwareClock(cachedRtcNow);rtcCacheAt=0;checkNtp();refreshRtcCache();}
  if(pendingClockSet){
    pendingClockSet=false;
    if(rtcOK){Wire.beginTransmission(0x68);if(Wire.endTransmission()==0){rtc.adjust(pendingClockValue);rtcTimeValid=true;}}seedSoftwareClock(pendingClockValue);rtcCacheAt=0;refreshRtcCache();statusCacheDirty=true;automationPending=true;
  }
  if(finishRequested&&!pendingClockSet){
    finishRequested=false;
    if(finishWithoutClock||clockValid){
      if(pendingSetupTimezone.length()){pendingSetupTimezone.toCharArray(cfg.timezone,sizeof(cfg.timezone));configureTime();persist();}
      setupFinished=true;saveSetupRecord();setupMessage="Настройка завершена";automationPending=true;
    }
    finishWithoutClock=false;pendingSetupTimezone="";
  }
  if(automationPending){automationPending=false;automation();}
  if(pendingReboot&&(long)(now-pendingRebootAt)>=0){ESP.restart();}
  if(now-statusCacheAt>=STATUS_CACHE_INTERVAL_MS)statusCacheRebuild();
  if(panelSettingsDirty && now-panelSettingsChangedAt>=2000UL)savePanelSettings();
  // Apply queued OLED commands only in the Arduino loop task (CONT context).
  if(oledReinitPending){oledReinitPending=false;initOLED();statusCacheDirty=true;}
  if(oledWakePending){
    oledWakePending=false;
    if(oledOK){oled.ssd1306_command(SSD1306_DISPLAYON);oledFrameValid=false;oledRedrawPending=true;}
  }
  // The contrast is adjusted only when settings or a scheduled night interval changes.
  if(oledOK){
    uint8_t desired=oledDesiredContrast();
    if(oledBrightnessPending||desired!=oledEffectiveContrast){
      oledBrightnessPending=false;oled.ssd1306_command(SSD1306_SETCONTRAST);oled.ssd1306_command(desired);oledEffectiveContrast=desired;
    }
    if(oledAwake&&!(apActive&&!setupFinished)&&oledAdv.sleepMinutes>0&&now-oledLastActivity>=(uint32_t)oledAdv.sleepMinutes*60000UL){
      oled.ssd1306_command(SSD1306_DISPLAYOFF);oledAwake=false;statusCacheDirty=true;
    }
    if(oledManualView&&(uint32_t)(now-oledManualAt)>=OLED_VIEW_MS){oledManualView=false;oledPageAt=now;oledRedrawPending=true;statusCacheDirty=true;}
    if(oledAwake&&!oledManualView&&oledAdv.pageMode==3&&now-oledPageAt>=(uint32_t)oledAdv.rotateSeconds*1000UL){
      do{oledPage=(oledPage+1)%3;}while(!oledPageAvailable(oledPage));oledPageAt=now;oledRedrawPending=true;statusCacheDirty=true;
    }
  }
  if(oledRedrawPending){oledRedrawPending=false;oledAt=now;updateOLED();}
  if(now-sensorAt>=SENSOR_INTERVAL_MS){
    sensorAt=now;
    if(sensorOK&&!probeI2C(0x23)){sensorOK=false;luxValid=false;sensorReadErrors++;}
    if(sensorOK){
      float v=lightMeter.readLightLevel();
      if(isfinite(v)&&v>=0&&v<100000){rawLight=v;luxNow=constrain(v*userPrefs.luxPercent/100.0f,0.0f,99999.0f);luxValid=true;lastSensorGoodAt=now;
        if((uint32_t)(now-lightSwitchAt)>=500UL){lightSampleSeq++;if(!lightTestActive()){float corrected=rawLight-(relayState[0]?spillCfg.lux[0]:0)-(relayState[1]?spillCfg.lux[1]:0);windowLight=constrain(corrected*userPrefs.luxPercent/100.0f,0.0f,99999.0f);windowLightValid=rawLight<54000.0f;}}}
      else {luxValid=false;sensorReadErrors++;}
    }else {luxValid=false;}
    if((ahtOK||bmpOK) && (!climateAt || now-climateAt>=2000UL)){
      climateAt=now;
      if(ahtOK){
        ahtDataValid=false;float t,h;
        if(!lunnyAhtRead(Wire,t,h))ahtOK=false;
        else if(isfinite(t)&&t>-40&&t<85&&isfinite(h)&&h>=0&&h<=100){airTempC=constrain(t+userPrefs.temp10/10.0f,-40.0f,85.0f);airHumidity=constrain(h+userPrefs.humidity10/10.0f,0.0f,100.0f);ahtDataValid=true;}
      }
      if(bmpOK&&(!bmpAddress||!probeI2C(bmpAddress))){bmpOK=false;bmpDataValid=false;}if(bmpOK){bmpDataValid=false;float t=bmp280.readTemperature();float pressure=bmp280.readPressure()/100.0f;
        if(isfinite(t)&&t>-40&&t<85&&isfinite(pressure)&&pressure>=300&&pressure<=1100){pressureHpa=constrain(pressure+userPrefs.pressure10/10.0f,300.0f,1100.0f);bmpDataValid=true;}}
    }
  }
  // A frozen/unresponsive sensor must not leave its last value trusted forever.
  if(lastSensorGoodAt && now-lastSensorGoodAt>5000UL)luxValid=false;
  if(!luxValid)windowLightValid=false;
  lightTestTick(now);
  updateDose();if(now-automationAt>=AUTOMATION_INTERVAL_MS){automationAt=now;automation();}
  if(!lastDosePersistAt)lastDosePersistAt=now;if(now-lastDosePersistAt>=900000UL){lastDosePersistAt=now;configSavePending=true;smartSavePending=true;}
  recoverSensors(now);
  climateValid=(ahtOK||bmpOK)&&(!ahtOK||ahtDataValid)&&(!bmpOK||bmpDataValid);
  // Update the selected OLED page while awake; sleep and rotation are handled above.
  // A 2-second refresh is sufficient for minute-resolution time/IP/countdown.
  if(now-oledAt>=(oledVisiblePage()==0?1000UL:2000UL)){oledAt=now;updateOLED();}
  networkTick();checkNtp();eventTick();historyTick();
  if(statusCacheDirty){statusCacheDirty=false;statusCacheRebuild();}
  yield();
}
