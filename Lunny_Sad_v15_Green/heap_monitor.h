#pragma once
#include <stdint.h>

// Sample only in loop context, away from response construction. Critical low
// memory is reported immediately; modest dips must persist for 30 seconds.
struct LunnyHeapMonitor {
  uint8_t level=0; // 0 normal, 1 sustained low, 2 critical
  bool lowTiming=false, healthyTiming=false;
  uint32_t lowAt=0, healthyAt=0;
  void sample(uint32_t now,uint32_t free,uint32_t block){
    const bool critical=free<6000U||block<2048U;
    const bool low=free<12000U||block<4096U;
    const bool healthy=free>=14000U&&block>=5120U;
    if(critical){level=2;healthyTiming=false;lowTiming=false;return;}
    if(low){
      healthyTiming=false;
      if(!lowTiming){lowTiming=true;lowAt=now;}
      if(level==0&&uint32_t(now-lowAt)>=30000U)level=1;
      if(level==2&&uint32_t(now-lowAt)>=30000U)level=1;
    }else{
      lowTiming=false;
      if(healthy){
        if(!healthyTiming){healthyTiming=true;healthyAt=now;}
        if(uint32_t(now-healthyAt)>=15000U)level=0;
      }else healthyTiming=false;
    }
  }
};
