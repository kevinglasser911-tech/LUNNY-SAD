#pragma once
#include <stddef.h>
#include <stdint.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#ifdef ARDUINO_ARCH_ESP8266
#include <pgmspace.h>
#endif

// One reusable bounded response buffer. No String growth, malloc or large
// temporary JSON document. The sink is synchronous; never used from interrupts.
template<size_t Capacity>
class LunnyJsonWriter {
 public:
  using Sink = bool (*)(const char*, size_t);
  static_assert(Capacity >= 64, "response batch too small");
  void begin(Sink output) { sink=output; used=0; good=(output!=nullptr); }
  bool ok() const { return good; }
  bool finish() { return flush(); }
  bool raw(const char* data, size_t count) {
    if(!good) return false;
    while(count){
      size_t room=Capacity-used;
      if(!room){if(!flush())return false;room=Capacity;}
      size_t n=count<room?count:room;
      memcpy(buffer+used,data,n);used+=n;data+=n;count-=n;
    }
    return true;
  }
  bool format(const char* fmt, ...) {
    if(!good)return false;
    // Format directly into unused space. On overflow, send the already
    // completed prefix and retry with a fresh va_list in the empty batch.
    if(used==Capacity&&!flush())return false;
    va_list args;
    va_start(args,fmt);
    int n=formatV(buffer+used,Capacity-used,fmt,args);
    va_end(args);
    if(n<0){good=false;return false;}
    if((size_t)n>=Capacity-used){
      if((size_t)n>=Capacity){good=false;return false;}
      if(!flush())return false;
      va_start(args,fmt);
      n=formatV(buffer,Capacity,fmt,args);
      va_end(args);
      if(n<0||(size_t)n>=Capacity){good=false;return false;}
    }
    used+=(size_t)n;return true;
  }
  bool jsonString(const char* value,bool flash=false){
    if(!raw("\"",1))return false;
    if(value)for(size_t i=0;;i++){
      unsigned char c;
#ifdef ARDUINO_ARCH_ESP8266
      c=flash?pgm_read_byte(value+i):(unsigned char)value[i];
#else
      (void)flash;c=(unsigned char)value[i];
#endif
      if(!c)break;
      if(c=='"'||c=='\\'){char esc[2]={'\\',(char)c};if(!raw(esc,2))return false;}
      else if(c<32){
        const char esc[6]={'\\','u','0','0',hex(c>>4),hex(c&15)};
        if(!raw(esc,6))return false;
      }else{char ch=(char)c;if(!raw(&ch,1))return false;}
    }
    return raw("\"",1);
  }
 private:
  char buffer[Capacity];
  size_t used=0;
  Sink sink=nullptr;
  bool good=false;
  static char hex(unsigned n){return (char)(n<10?'0'+n:'a'+n-10);}
  static int formatV(char* dst,size_t n,const char* fmt,va_list args){
#ifdef ARDUINO_ARCH_ESP8266
    return vsnprintf_P(dst,n,fmt,args);
#else
    return vsnprintf(dst,n,fmt,args);
#endif
  }
  bool flush(){
    if(!good)return false;
    if(used&&!sink(buffer,used)){good=false;return false;}
    used=0;return true;
  }
};
