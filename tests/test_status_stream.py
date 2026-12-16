"""Exercise the actual firmware status serialization using native C++ stubs."""
import json
import pathlib
import subprocess
import tempfile

root = pathlib.Path(__file__).resolve().parents[1]
src = (root / "Lunny_Sad_v15_Green/Lunny_Sad_v15_Green.ino").read_text()
start = src.index("bool writeJsonBatch(")
end = src.index("void errorApi(", start)
fragment = src[start:end]
stub = r'''
#include <cassert>
#include <cmath>
#include <iostream>
#include <string>
#include <cstdio>
#include <cstdint>
#include <cstring>
#include "json_stream.h"
#define PSTR(x) x
#define snprintf_P snprintf
#define CONTENT_LENGTH_UNKNOWN ((size_t)-1)
using std::isfinite;
using String=std::string;
using __FlashStringHelper=char;
struct Client { bool connected(){return true;} void stop(){std::abort();} };
struct Server {
 bool summary=false;
 bool legacy=false;
 bool started=false;
 std::string response;
 std::string arg(const char*){return summary?"1":"";}
 Client client(){return {};}
 void sendContent(const char* p,size_t n){assert(started&&n<=768);response.append(p,n);}
 bool chunkedResponseModeStart_P(int code,const char*){assert(code==200);if(legacy)return false;started=true;return true;}
 void keepAlive(bool keep){assert(!keep);}
 void setContentLength(size_t n){assert(n==CONTENT_LENGTH_UNKNOWN);}
 void send(int code,const char*,const char*){assert(code==200);started=true;}
} server;
LunnyJsonWriter<768> jsonWriter;
struct DateTime {int hour(){return 18;}int minute(){return 30;}int second(){return 12;}int dayOfTheWeek(){return 5;}} cachedRtcNow;
struct Channel {uint8_t startHour=7,startMinute=0,endHour=22,endMinute=0,mode=2;};
struct Plant {uint16_t id;uint8_t active,channel;char name[64];uint32_t goalLuxHours,doseLuxHours;float factor;};
struct Config {char wifiSsid[33]="WiFi \"test\"";char timezone[48]="CET-1CEST";Channel channels[2];uint8_t plantCount=0;Plant plants[30];} cfg;
struct {uint8_t mode=0;} clockCfg;
struct {uint8_t days[2]={127,127};} weekCfg;
struct {unsigned luxOn[2]={2500,2500},luxOff[2]={3500,3500},maxMinutes[2]={360,360};uint32_t dailySeconds[2]={300,120};} smartCfg;
struct {uint32_t pauseDate=0;} lightPause;
struct {uint8_t showCountdown=1,brightness=180,splash=1;} oledCfg;
struct {uint8_t pageMode=0,rotateSeconds=7,sleepMinutes=0,nightEnabled=0,nightBrightness=24,nightStart=22,nightEnd=7;} oledAdv;
struct {uint16_t earliest=900,latest=1080,threshold=300;uint8_t confirmMinutes=15;} evening;
struct {uint32_t crc=123;} project;
uint8_t webTheme=4;
struct {uint32_t lux[2]={0,0};uint8_t calibrated=0;} spillCfg;
struct {uint16_t ambientPercent=25,lampLux[2]={8000,8000};} lightEstimate;
struct {char lampNames[2][48]={"Лампа \"1\"","Лампа 2"};uint16_t luxPercent=100;int16_t temp10=0,humidity10=0,pressure10=0;} userPrefs;
struct {uint16_t hiddenMask=0;} panelCfg;
struct {int level=0;} heapMonitor;
struct {int RSSI(){return -56;}} WiFi;
struct {String getResetReason(){return "Power on";}} ESP;
bool clockValid=true,sensorOK=true,luxValid=true,oledOK=true,rtcOK=true,rtcTimeValid=true,ahtOK=true,bmpOK=true,climateValid=true,ahtDataValid=true,bmpDataValid=true,allLightsPaused=false,oledAwake=true,windowLightValid=true;
uint8_t clockSource=1,lightTestStage=0,heapSampleFrag=5,seenSensors=31;
bool relayState[2]={true,false},relayManual[2]={false,false},relayManualState[2]={false,false};
uint32_t relayManualUntil[2]={0,0},manualTimerMs[2]={0,0},manualTimerAt[2]={0,0};
uint32_t oledTransferErrors=0,loopMaxMs=20,uptimeSeconds=1234,wifiReconnects=0,eepromCommits=0,heapSampleBlock=18000,heapSampleFree=21000,minFreeHeap=19000,lastSensorGoodAt=9999,sensorReadErrors=0;
float luxNow=123.5f,airTempC=23.5f,airHumidity=60.0f,pressureHpa=1005.5f,windowLight=100.0f;
String currentIp(){return "192.168.1.3";} String wifiStatus(){return "HOME+NET";}
bool stationReady(){return true;} uint32_t millis(){return 10000;}
const __FlashStringHelper* channelReason(uint8_t){return "Досвет \"включён\"";}
unsigned oledVisiblePage(){return 0;} unsigned oledSecondsUntilOff(DateTime){return 0;}
unsigned oledSizeChoice(){return 1;} unsigned oledAddressChoice(){return 0;} unsigned oledShowIP(){return 1;} unsigned oledFlipped(){return 0;} unsigned oledSkipMissing(){return 1;}
bool oledNightActive(){return false;} bool eveningLatched(){return true;}
float estimatedAmbientLux(){return 100.0f;} float estimatedPlantLux(int){return 5000.0f;}
'''
main = r'''
int main(){
 for(unsigned i=0;i<30;i++){
   Plant& p=cfg.plants[i];p.id=i+1;p.active=1;p.channel=i%2+1;
   memset(p.name,0,sizeof(p.name));strcpy(p.name,"Растение \"имя\" \\ тест");p.goalLuxHours=100000;p.doseLuxHours=20000;p.factor=1.5;
 }
 for(int mode=0;mode<3;mode++){
   cfg.plantCount=mode==0?0:30;server.summary=(mode==1);server.legacy=(mode==2);server.started=false;server.response.clear();
   statusApi();std::cout<<server.response<<"\n";
 }
}
'''
with tempfile.TemporaryDirectory() as tmp:
    path = pathlib.Path(tmp) / "status.cpp"
    path.write_text(stub + fragment + main)
    binary = pathlib.Path(tmp) / "status"
    subprocess.run(["g++", "-std=c++11", "-I", str(root / "Lunny_Sad_v15_Green"), str(path), "-o", str(binary)], check=True)
    lines = subprocess.check_output([str(binary)], text=True).splitlines()
empty, summary, full = [json.loads(line) for line in lines]
assert empty["plants"] == [] and empty["count"] == 0
assert "plants" not in summary and summary["count"] == 30
assert len(full["plants"]) == 30 and full["count"] == 30
assert {k:v for k,v in full.items() if k != "plants"} == summary
assert summary["theme"] == 4
assert summary["reason1"] == 'Досвет "включён"'
assert full["plants"][-1]["name"] == 'Растение "имя" \\ тест'
assert full["plants"][-1]["id"] == 30
assert full["lampName1"] == 'Лампа "1"'
assert summary["freeHeap"] == 21000 and summary["heapBlock"] == 18000
assert summary["r1"] is True and summary["r2"] is False
assert summary["airTemp"] == 23.5 and summary["pressure"] == 1005.5
print("Firmware status JSON: empty/full/summary, 30 plants, UTF-8/escaping, HTTP 1.0 and 1.1 passed")
