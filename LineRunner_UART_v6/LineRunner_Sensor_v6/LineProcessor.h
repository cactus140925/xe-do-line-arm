#pragma once
#include <stdint.h>
#include <string.h>
#include "RobotProtocol.h"

class LineProcessor {
  uint16_t minimum[8]={},maximum[8]={},filtered[8]={},white[8]={},black[8]={};
  bool seeded=false;
  void estimate(){
    position=0;mask=0;found=false;memset(den,0,sizeof(den));
    if(calibration!=Robot::CAL_OK)return;
    int32_t weighted=0;uint16_t sum=0,peak=0;
    for(uint8_t i=0;i<8;i++){
      int s=((int32_t)raw[i]-white[i])*1000/((int)black[i]-white[i]);
      den[i]=(uint16_t)(s<0?0:s>1000?1000:s);
      if(den[i]>peak)peak=den[i];
      if(den[i]>=500)mask|=1U<<i;
      int w=den[i]>150?den[i]-150:0;sum+=w;weighted+=w*((int)i*1000-3500);
    }
    found=peak>=500&&sum>=500;if(sum)position=weighted/sum;
  }
public:
  uint16_t raw[8]={},den[8]={},span[8]={},samples=0;
  uint32_t sequence=0,sampleAt=0,calStarted=0;
  int16_t position=0;uint8_t mask=0,validMask=0,calibration=Robot::CAL_NONE;
  bool hasSample=false,found=false;
  void calibrate(uint32_t now){
    calibration=Robot::CAL_RUNNING;calStarted=now;samples=0;validMask=0;seeded=false;
    for(uint8_t i=0;i<8;i++){minimum[i]=4095;maximum[i]=0;span[i]=den[i]=0;}
    mask=0;position=0;found=false;
  }
  void cancel(){if(calibration==Robot::CAL_RUNNING){calibration=Robot::CAL_NONE;mask=0;found=false;}}
  void process(const uint16_t values[8],uint32_t now){
    memcpy(raw,values,sizeof(raw));hasSample=true;sampleAt=now;++sequence;
    if(calibration==Robot::CAL_RUNNING){
      validMask=0;
      for(uint8_t i=0;i<8;i++){
        filtered[i]=seeded?(7UL*filtered[i]+raw[i]+4)/8:raw[i];
        if(filtered[i]<minimum[i])minimum[i]=filtered[i];
        if(filtered[i]>maximum[i])maximum[i]=filtered[i];
        span[i]=maximum[i]-minimum[i];if(span[i]>=150)validMask|=1U<<i;
      }
      seeded=true;if(samples<65535)++samples;
    }
    tick(now);estimate();
  }
  void tick(uint32_t now){
    if(calibration!=Robot::CAL_RUNNING||now-calStarted<8000)return;
    calibration=validMask==255&&samples>=100?Robot::CAL_OK:Robot::CAL_FAILED;
    if(calibration==Robot::CAL_OK)for(uint8_t i=0;i<8;i++){white[i]=minimum[i];black[i]=maximum[i];}
    estimate();
  }
};
