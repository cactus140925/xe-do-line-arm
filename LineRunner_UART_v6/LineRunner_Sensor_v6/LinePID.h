#pragma once
#include <stdint.h>
#include <math.h>
namespace Drive {
struct LinePIDConfig {
  float kp=14.0f,ki=0.80f,kd=0.14f;
  float errorTau=0.010f,derivativeTau=0.025f;
  float deadband=0.04f,integralLimit=3.0f,integralZone=1.0f;
};
// e=pos/1000: positive means line on the right. Mixer slows right wheels for +u.
// Seconds are used for I and D. Output and integralLimit are in PWM units.
class LinePID {
  bool ready=false;
  uint16_t previousSequence=0;
  uint32_t previousAt=0;
  float previousError=0,previousFiltered=0,derivative=0;
  static float bound(float v,float a,float b){return fminf(b,fmaxf(a,v));}
 public:
  float error=0,filtered=0,p=0,i=0,d=0,u=0,dtSeconds=0;
  uint32_t updates=0;
  void reset(){ready=false;error=filtered=p=i=d=u=derivative=previousError=previousFiltered=dtSeconds=0;}
  bool update(uint32_t now,float input,const LinePIDConfig& cfg,float outputLimit,bool integrate,uint16_t sequence=0,bool tagged=false){
    if(ready&&tagged&&sequence==previousSequence)return false; // cached frame: no repeated D/I
    if(!isfinite(input)||!isfinite(outputLimit)||outputLimit<0){reset();return false;}
    bool first=!ready;
    float dt=first?0.010f:(uint32_t)(now-previousAt)/1000.0f;
    if(!first&&dt<0.001f)return false;
    if(dt>0.10f){first=true;i=0;derivative=0;dt=0.010f;}
    dtSeconds=dt;
    if(first)filtered=input;
    else filtered+=dt/(fmaxf(0,cfg.errorTau)+dt)*(input-filtered);
    error=fabsf(filtered)<cfg.deadband?0:filtered;
    float slope=first?0:(filtered-previousFiltered)/dt;
    derivative+=dt/(fmaxf(0,cfg.derivativeTau)+dt)*(slope-derivative);
    p=cfg.kp*error;d=cfg.kd*derivative;
    if(!integrate)i=0; // intersection/wide mark: no lateral integral
    float candidate=i;
    if(!first&&integrate&&fabsf(error)<=cfg.integralZone)
      candidate=bound(i+0.5f*cfg.ki*(error+previousError)*dt,-cfg.integralLimit,cfg.integralLimit);
    float provisional=p+candidate+d;
    if(!((provisional>outputLimit&&error>0)||(provisional<-outputLimit&&error<0)))i=candidate;
    u=bound(p+i+d,-outputLimit,outputLimit);
    previousError=error;previousFiltered=filtered;previousAt=now;previousSequence=sequence;ready=true;++updates;
    return true;
  }
};
}
