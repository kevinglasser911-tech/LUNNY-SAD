"""Render controller OLED pages into a host buffer for the browser parity test."""
from pathlib import Path
import subprocess
import sys
import tempfile

firmware = Path(sys.argv[1])
src = (firmware / 'Lunny_Sad_v15_Green.ino').read_text(encoding="utf-8")
cpp = r'''
#include <algorithm>
#include <cassert>
#include <string>
#include <cstdint>
#include <cstring>
#include <cstdio>
#include <cmath>
using namespace std;
#define PROGMEM
#define pgm_read_byte(ptr) (*(ptr))
#define SSD1306_WHITE 1
#define SSD1306_BLACK 0
int oledHeight;
struct Screen {
 char frame[128*64];
 void clearDisplay(){memset(frame,'0',sizeof frame);}
 void fillRect(int x,int y,int w,int h,int){
  assert(x>=0&&y>=0&&x+w<=128&&y+h<=oledHeight);
  for(int i=y;i<y+h;i++)memset(frame+128*i+x,'1',w);
 }
 void drawFastHLine(int x,int y,int w,int color){fillRect(x,y,w,1,color);}
 void drawChar(int,int,int,int,int,int){assert(false);}
} oled;
#include "oled_ru.h"
void flushOledNoYield(){fwrite(oled.frame,1,128*oledHeight,stdout);puts("");}
struct {bool plants=true;int channels=3;const char* title="";}project;
struct {bool showCountdown=true;}oledCfg;
struct {int hour(){return 12;}int minute(){return 40;}int second(){return 0;}}cachedRtcNow;
struct {const char* apSsid="LUNNY-SAD";}cfg;
struct {uint32_t dailySeconds[2]={12300,7500};unsigned maxMinutes[2]={480,420};}smartCfg;
bool relayState[]={true,false},clockValid=true,oledOK=true,oledAwake=true,apActive=false,setupFinished=true,BENCH_OPEN_ACCESS=true;
bool ahtDataValid,bmpDataValid,sensorOK,luxValid,skip;
float airTempC=23.5f,airHumidity=56,luxNow=3240,pressureHpa=1012;
int page;uint32_t oledSplashUntil=0;
uint32_t millis(){return 2500;}
bool channelEnabled(int){return true;}
bool stationReady(){return true;}
bool oledShowIP(){return true;}
int oledVisiblePage(){return page;}
void renderOledSplash(){assert(false);}
string currentIp(){return "192.0.2.18";}
bool oledSkipMissing(){return skip;}
uint32_t oledSecondsUntilOff(decltype(cachedRtcNow)){return 59;}
'''
cpp += src[src.index('void oledCountdownLine('):src.index('String modeName(')]
cpp += '''
int main(){
 for(int h:{32,64})for(page=0;page<3;page++)for(int mask=0;mask<16;mask++){
  oledHeight=h;ahtDataValid=mask&1;bmpDataValid=mask&2;luxValid=sensorOK=mask&4;skip=mask&8;updateOLED();
 }
}
'''

with tempfile.TemporaryDirectory() as tmp:
    path = Path(tmp) / 'frames.cpp'
    path.write_text(cpp, encoding='utf-8')
    exe = path.with_suffix('')
    subprocess.run(['g++', '-std=c++11', '-I', str(firmware), str(path), '-o', str(exe)], check=True)
    subprocess.run([str(exe)], check=True)
