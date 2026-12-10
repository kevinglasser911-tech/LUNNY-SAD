#include <cassert>
#include <cmath>
#include <cstdint>
#include <deque>
#include <vector>
static uint32_t clockMs=0;
static uint32_t millis(){return clockMs;}
static void delay(uint32_t n){clockMs+=n;}
#include "../Lunny_Sad_v15_Green/aht_safe.h"
struct FakeBus{
  std::deque<std::vector<uint8_t>> replies;
  std::deque<uint8_t> rx;
  std::vector<std::vector<uint8_t>> commands;
  bool busy=false,failWrite=false;
  void beginTransmission(uint8_t a){assert(a==0x38);commands.emplace_back();}
  void write(uint8_t b){commands.back().push_back(b);}
  int endTransmission(){return failWrite?4:0;}
  int requestFrom(uint8_t a,uint8_t count){
    assert(a==0x38);rx.clear();
    if(busy&&count==1)rx.push_back(0x80);
    else if(!replies.empty()){for(uint8_t b:replies.front())rx.push_back(b);replies.pop_front();}
    return static_cast<int>(rx.size());
  }
  int read(){if(rx.empty())return -1;int b=rx.front();rx.pop_front();return b;}
};
int main(){
  {FakeBus b;b.replies={{0x08}};assert(lunnyAhtBegin(b));assert(b.commands.size()==1&&b.commands[0][0]==0xBA);}
  {FakeBus b;b.replies={{0x00},{0x80},{0x08}};assert(lunnyAhtBegin(b));assert(b.commands.size()==2&&b.commands[1][0]==0xE1);}
  {FakeBus b;b.busy=true;clockMs=0;assert(!lunnyAhtBegin(b));assert(clockMs<=240);}
  {FakeBus b;b.failWrite=true;float t=1,h=2;assert(!lunnyAhtRead(b,t,h));assert(t==1&&h==2);}
  {FakeBus b;float t=1,h=2;assert(!lunnyAhtRead(b,t,h));assert(t==1&&h==2);}
  {FakeBus b;b.busy=true;clockMs=0;float t=1,h=2;assert(!lunnyAhtRead(b,t,h));assert(clockMs<=280&&t==1&&h==2);}
  {FakeBus b;b.replies={{0x08},{0x08,0x80}};float t=1,h=2;assert(!lunnyAhtRead(b,t,h));assert(t==1&&h==2);}
  {FakeBus b;b.replies={{0x08},{0x88,0x80,0,6,0,0}};float t=1,h=2;assert(!lunnyAhtRead(b,t,h));}
  {FakeBus b;b.replies={{0x00}};float t=1,h=2;assert(!lunnyAhtRead(b,t,h));}
  {FakeBus b;b.replies={{0x80},{0x08},{0x08,0x80,0,6,0,0}};float t=0,h=0;assert(lunnyAhtRead(b,t,h));assert(std::abs(t-25.0f)<0.001f&&std::abs(h-50.0f)<0.001f);}
  {FakeBus b;b.busy=true;clockMs=UINT32_MAX-40;float t=0,h=0;assert(!lunnyAhtRead(b,t,h));}
}
