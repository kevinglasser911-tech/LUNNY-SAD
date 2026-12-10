#pragma once
#include <stdint.h>

// AHT10/AHT20 protocol. Bounded waits avoid hanging the control loop when
// the sensor remains busy or the I2C bus stops acknowledging.
template<class Bus> static bool lunnyAhtCommand(Bus& bus,const uint8_t* bytes,uint8_t count){
  bus.beginTransmission((uint8_t)0x38);
  for(uint8_t i=0;i<count;i++)bus.write(bytes[i]);
  return bus.endTransmission()==0;
}
template<class Bus> static bool lunnyAhtBytes(Bus& bus,uint8_t* data,uint8_t count){
  if(bus.requestFrom((uint8_t)0x38,count)!=count)return false;
  for(uint8_t i=0;i<count;i++){int v=bus.read();if(v<0)return false;data[i]=(uint8_t)v;}
  return true;
}
template<class Bus> static bool lunnyAhtReady(Bus& bus,uint8_t& status){
  const uint32_t started=millis();
  do{
    if(!lunnyAhtBytes(bus,&status,1))return false;
    if(!(status&0x80))return true;
    delay(10);
  }while((uint32_t)(millis()-started)<200UL);
  return false;
}
template<class Bus> static bool lunnyAhtBegin(Bus& bus){
  delay(20);
  const uint8_t reset[]={0xBA}, calibrate[]={0xE1,0x08,0x00};
  if(!lunnyAhtCommand(bus,reset,1))return false;
  delay(20);
  uint8_t status=0;
  if(!lunnyAhtReady(bus,status))return false;
  if(status&0x08)return true;
  // Some AHT20 revisions NACK the legacy calibration command but become ready.
  lunnyAhtCommand(bus,calibrate,3);
  delay(10);
  return lunnyAhtReady(bus,status)&&(status&0x08);
}
template<class Bus> static bool lunnyAhtRead(Bus& bus,float& temperature,float& humidity){
  const uint8_t trigger[]={0xAC,0x33,0x00};
  if(!lunnyAhtCommand(bus,trigger,3))return false;
  delay(80);
  uint8_t status=0,data[6];
  if(!lunnyAhtReady(bus,status)||!(status&0x08)||!lunnyAhtBytes(bus,data,6)||(data[0]&0x80)||!(data[0]&0x08))return false;
  const uint32_t h=((uint32_t)data[1]<<12)|((uint32_t)data[2]<<4)|(data[3]>>4);
  const uint32_t t=((uint32_t)(data[3]&15)<<16)|((uint32_t)data[4]<<8)|data[5];
  humidity=h*(100.0f/1048576.0f);
  temperature=t*(200.0f/1048576.0f)-50.0f;
  return true;
}
