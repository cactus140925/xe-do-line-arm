#include <Arduino.h>
#include <WiFi.h>
#include <Preferences.h>
#include <esp_random.h>
#include <esp_log.h>
#include "RobotProtocol.h"
#include "LineProcessor.h"
#include "Navigation.h"
#include "PidConfig.h"
#if !defined(CONFIG_IDF_TARGET_ESP32S3)
#error "Chon ESP32S3 Dev Module"
#endif
// Physical left -> right, looking forward from behind this robot.
// The installed sensor bar is reversed: GPIO14 is on the physical right.
constexpr uint8_t LDR_PINS[8]={7,8,9,10,11,12,13,14};
HardwareSerial MotorUART(1),Console(0);
Robot::Parser parser;Robot::Frame motor={};
LineProcessor line;Drive::Navigator nav;Settings::Pid pid;Preferences prefs;
bool running=false,haveMotor=false,haveControl=false,prefsReady=false,pidSaved=false,pidOld=false;   // v6.23: pidOld = PID tu chinh tu ban cu (khong tu tang toc)
uint32_t bootId=0,driveId=0,lastSample=0,lastMotorRx=0,lastMotorState=0,stoppedAt=0;
uint32_t controlBoot=0,controlId=0;uint8_t controlResult=Robot::ACCEPTED,stopReason=0;
#include "TrashMemo.h" // v6.17: nho vi tri rac da kiem mau -> khong bao lap
#include "PiLink.h"   // v6.19: kem FenceRing.h (san co hang rao: quat o mep san, tat cam bien hong phia hang rao). v6.9e: Pi 5 bao rac qua UART2. v6.10: RX21/TX6, coi GPIO47, LED GPIO15. v6.11: cam bien hong, lui, dung 5 s. v6.12: khong camera, cam bien hong thay vat la dung, RUN di tiep
#include "ArmLink.h"  // v6.10: canh tay 3 truc + bom + van (GPIO16/17,39/40,41/42, EN18, bom1, van2)
#include "HomeReverse.h"   // v6.13: lo trinh ket thuc E -> lui bam line ve dich, ra khoi line
#include "EdgeGuard.h"     // v6.13a: goc vuong sat mep san - bo qua vach toi ngoai mep san (khong doi Navigator/PID)
#include "SegSkip.h"       // v6.30: bo han kiem rac o buoc lo trinh di lai duong cu (bat/tat tren web)

// v6.24: toc do theo vong. pid = bo PID luu (VONG 2 + o dung chung); VONG 1 thay nen / Kp / Kd bang sp1.
Settings::Speed1 sp1;bool sp1Saved=false,sp1Old=false;   // v6.25: sp1Old = toc do vong 1 tu chinh tu ban 6.24 (thang cu, khong tu tang)
void applyNav(const Settings::Pid& p);
void applyRound(){Settings::Pid e=pid;if(Pi::autoOn){e.base=fminf(sp1.base,e.maximum);e.kp=sp1.kp;e.kd=sp1.kd;}applyNav(e);}
void applyPid(const Settings::Pid& p){pid=p;applyRound();}
void applyNav(const Settings::Pid& p){
  nav.cfg.pid.kp=p.kp;nav.cfg.pid.ki=p.ki;nav.cfg.pid.kd=p.kd;
  // The line PID stays in PWM units; junction/edge turns have a separate power setting.
  nav.cfg.cruise=(int)p.base;nav.cfg.maximum=(int)p.maximum;nav.cfg.leftAtT=p.leftAtT;
  // v6.9b: giam toc khi lech line theo ty le PWM nen (truoc co dinh 40/32 PWM, gan nguong ket cua xe nang -> bo lech rat cham)
  nav.cfg.bendRPM=(int)lroundf(0.85f*p.base);nav.cfg.edgeRPM=(int)lroundf(0.70f*p.base);
  nav.cfg.turnArcMs=p.arcMs;nav.cfg.finishMs=p.finishMs;   // v6.9d: arcMs chi dung o goc vuong 1 loi
  nav.cfg.probeRPM=(int)p.probe;nav.cfg.turnRPM=(int)p.turn;nav.cfg.searchRPM=(int)p.turn;
  nav.cfg.junctionPolicy=(uint8_t)p.junctionPolicy;
  Memo::cruisePwm=p.base;   // v6.23: toc do mac dinh (truoc khi do duoc doan 1,5 m) theo PWM nen
  Fence::apply(nav);   // v6.19
  nav.reset(Pi::navAt(millis()));
}
void loadPid(){
  prefsReady=prefs.begin("lr6-pwm",false);pidSaved=false;pidOld=false;Settings::Stored b;
  if(prefsReady&&prefs.getBytesLength("pid")==sizeof(b)&&prefs.getBytes("pid",&b,sizeof(b))==sizeof(b)&&b.magic==0x4C525036&&
    b.crc==Robot::crc16((const uint8_t*)&b,offsetof(Settings::Stored,crc))&&(b.schema>=8&&b.schema<=13)&&Settings::valid(b.pid)){
    if(b.schema<10){Settings::Pid d;b.pid.arcMs=d.arcMs;b.pid.finishMs=d.finishMs;} // o cu luon = 0: dung mac dinh v6.9b
    if(b.schema<12&&!Settings::speedUp(b.pid,b.schema))pidOld=true;   // v6.23/24: mac dinh cu -> mac dinh moi; tu chinh -> giu, bao web
    Settings::liftTop(b.pid,b.schema);   // v6.25: PWM toi da 100 (tran cu) -> 255
    applyPid(b.pid);pidSaved=true;return;}
  Settings::StoredV7 old7;
  if(prefsReady&&prefs.getBytesLength("pid")==sizeof(old7)&&prefs.getBytes("pid",&old7,sizeof(old7))==sizeof(old7)&&old7.magic==0x4C525036&&old7.schema==7&&
    old7.crc==Robot::crc16((const uint8_t*)&old7,offsetof(Settings::StoredV7,crc))){
    Settings::Pid p;p.kp=old7.pid.kp;p.ki=old7.pid.ki;p.kd=old7.pid.kd;p.base=old7.pid.base;p.maximum=old7.pid.maximum;p.leftAtT=old7.pid.leftAtT;p.probe=old7.pid.probe;p.turn=old7.pid.turn;
    if(Settings::valid(p)){if(!Settings::speedUp(p,7))pidOld=true;Settings::liftTop(p,7);applyPid(p);pidSaved=true;return;}
  }
  Settings::StoredV6 old;
  if(prefsReady&&prefs.getBytesLength("pid")==sizeof(old)&&prefs.getBytes("pid",&old,sizeof(old))==sizeof(old)&&old.magic==0x4C525036&&old.schema==6&&
    old.crc==Robot::crc16((const uint8_t*)&old,offsetof(Settings::StoredV6,crc))){
    Settings::Pid p;p.kp=old.pid.kp;p.ki=old.pid.ki;p.kd=old.pid.kd;p.base=old.pid.base;p.maximum=old.pid.maximum;p.leftAtT=old.pid.leftAtT;
    p.probe=fminf(55,p.maximum);p.turn=fminf(75,p.maximum);
    if(Settings::valid(p)){if(!Settings::speedUp(p,6))pidOld=true;Settings::liftTop(p,6);applyPid(p);pidSaved=true;return;}
  }
  applyPid(Settings::Pid());
}
bool motorFresh(){return haveMotor&&millis()-lastMotorState<500;}
void stopLine(uint8_t reason){
  if(running)stoppedAt=millis();
  running=false;stopReason=reason;Home::stop();EdgeGuard::reset();Pi::suspended=false;Pi::skipSeg=false;nav.reset(Pi::navAt(millis()));Memo::reset();Fence::reset();
}
void sendDrive(){
  Robot::Frame f=Robot::frame(Robot::DRIVE,bootId,++driveId);
  int l=nav.left,r=nav.right;if(!Home::drive(l,r))Pi::drive(l,r);   // v6.9e: bao rac -> 0; v6.11: lui / tien lai cham; v6.13: lui ve dich
  f.left=running?l:0;f.right=running?r:0;
  uint32_t age=line.hasSample?millis()-line.sampleAt:65535;f.age=age>65535?65535:age;
  f.flags=(line.calibration==Robot::CAL_OK?Robot::CAL_VALID:0)|(running?Robot::RUN:0)|(line.found?Robot::FOUND:0)|(running&&Pi::waitingPick()?Robot::PICK_WAIT:0);
  f.state=nav.state;f.calibration=line.calibration;f.result=controlResult;f.commandBoot=controlBoot;f.commandId=controlId;Robot::seal(f);
  Pi::noteSent(millis(),f.state,f.left,f.right);
  if(MotorUART.availableForWrite()>=(int)sizeof(f))MotorUART.write((const uint8_t*)&f,sizeof(f));
}
void control(const Robot::Frame& f){
  if(f.left<1||f.left>4)return;   // v6.12: 4 = RESUME (di tiep sau khi nhat rac)
  if(haveControl&&f.boot==controlBoot&&!Robot::newer(f.id,controlId)){sendDrive();return;}
  haveControl=true;controlBoot=f.boot;controlId=f.id;lastMotorRx=millis();controlResult=Robot::ACCEPTED;
  if(f.left==Robot::STOP){stopLine(1);line.cancel();}
  else if(f.left==Robot::CALIBRATE){stopLine(2);stoppedAt=millis();line.calibrate(millis());}
  else if(f.left==Robot::RESUME){Pi::resume(millis());}   // v6.12: khong dang cho thi bo qua (van ACCEPTED)
  else if(line.calibration==Robot::CAL_RUNNING){controlResult=Robot::BUSY;}
  else if(line.calibration!=Robot::CAL_OK){controlResult=Robot::NEED_CAL;}
  else if(!line.hasSample||millis()-line.sampleAt>=150){stopLine(6);controlResult=Robot::NO_SENSOR;}
  else{
    uint32_t t=millis();Pi::onRun(t);Home::stop();EdgeGuard::reset();Pi::suspended=false;Pi::skipSeg=false;running=true;stopReason=0;nav.reset(Pi::navAt(t));Memo::reset();Fence::reset();Home::resetRun(Pi::navAt(t));   // v6.29
  }
  sendDrive();
}
void readMotor(){
  Robot::Frame f;uint16_t budget=256;
  while(MotorUART.available()&&budget--)if(parser.feed((uint8_t)MotorUART.read(),f)){
    if(f.type==Robot::CONTROL)control(f);
    else if(f.type==Robot::TOF){Pi::tof(f.left,f.right,f.flags,millis());Pi::tofRates(f.age,f.commandBoot,f.commandId);Pi::tofDiag=f.state;Pi::tofRetry[0]=f.result;Pi::tofRetry[1]=f.calibration;}   // v6.11: 2 cam bien hong (mm)
    else if(f.type==Robot::ARM){   // v6.10: nut canh tay tu tay cam, bo motor chuyen tiep (khong lien quan do line)
      if(!((uint16_t)f.left&~0x0FFF))Arm::post((uint16_t)f.left,millis());
    }
    else if(f.type==Robot::MOTOR_STATE){
      if(haveMotor&&f.boot==motor.boot&&!Robot::newer(f.id,motor.id))continue;
      if(haveMotor&&f.boot!=motor.boot)stopLine(3);
      motor=f;haveMotor=true;lastMotorRx=lastMotorState=millis();
      // Evaluate only a NEW motor status, never an old cached ALLOW=0 after RUN.
      if(running&&(!(f.flags&Robot::PWM_OK)||!(f.flags&Robot::ALLOW_RUN)))stopLine(3);
    }
  }
}
// v6.10: trang thai canh tay -> bo motor (bo motor tra ACK cho tay cam), 100 ms/lan
void sendArm(uint32_t now){
  static uint32_t at=0,id=0;if(now-at<100)return;at=now;
  Robot::Frame f=Robot::frame(Robot::ARM_STATE,bootId,++id);
  f.left=(int16_t)Arm::stButtons;f.flags=Arm::stFlags;f.state=Arm::stMotion;f.result=Arm::stSpeed;f.calibration=Arm::stOnline;
  f.commandBoot=0x52454443UL;f.commandId=Pi::runRed;   // v6.17b: so rac do (lan chay nay) -> OLED o bo motor
  Robot::seal(f);
  if(MotorUART.availableForWrite()>=(int)sizeof(f))MotorUART.write((const uint8_t*)&f,sizeof(f));
}
// v6.12c: cai dat nhat rac (khoang cach nhan, lui them) luu Flash khoa rieng "pick" (khong dung vao PID)
struct PickStored{uint32_t magic=0x4C525049;uint16_t seeMm=PiCfg::SEE_MM,revExtraMs=(uint16_t)PiCfg::REV_EXTRA_MS;uint16_t crc=0,pad=0;};
// v6.15: them che do dung (giua cum cho camera) + vi tri camera. Khoa Flash "pick2"; v6.16: camera rieng TRAI/PHAI, khoa "pick3".
struct PickStored2{uint32_t magic=0x4C525032;uint16_t seeMm=PiCfg::SEE_MM,revExtraMs=(uint16_t)PiCfg::REV_EXTRA_MS;uint8_t mode=PiCfg::PICK_MODE,pad0=0;int16_t camMm=PiCfg::CAM_MM;uint16_t crc=0,pad=0;};
struct PickStored3{uint32_t magic=0x4C525033;uint16_t seeMm=PiCfg::SEE_MM,revExtraMs=(uint16_t)PiCfg::REV_EXTRA_MS;uint8_t mode=PiCfg::PICK_MODE,pad0=0;int16_t camL=PiCfg::CAM_MM,camR=PiCfg::CAM_MM;uint16_t crc=0;};
bool pickValid(uint32_t see,uint32_t rev){return see>=PiCfg::SEE_MIN_MM&&see<=PiCfg::SEE_MAX_MM&&rev<=PiCfg::REV_EXTRA_MAX_MS;}
bool pickValid2(uint32_t mode,int32_t cam){return mode<=1&&cam>=PiCfg::CAM_MIN_MM&&cam<=PiCfg::CAM_MAX_MM;}
bool pickSaved=false;
void loadPick(){
  PickStored3 d;
  if(prefsReady&&prefs.getBytesLength("pick3")==sizeof(d)&&prefs.getBytes("pick3",&d,sizeof(d))==sizeof(d)&&d.magic==0x4C525033&&
     d.crc==Robot::crc16((const uint8_t*)&d,offsetof(PickStored3,crc))&&pickValid(d.seeMm,d.revExtraMs)&&pickValid2(d.mode,d.camL)&&pickValid2(d.mode,d.camR)){
    Pi::seeMm=d.seeMm;Pi::revExtraMs=d.revExtraMs;Pi::pickMode=d.mode;Pi::camMm=d.camL;Pi::camMmR=d.camR;pickSaved=true;return;}
  PickStored2 c;
  if(prefsReady&&prefs.getBytesLength("pick2")==sizeof(c)&&prefs.getBytes("pick2",&c,sizeof(c))==sizeof(c)&&c.magic==0x4C525032&&
     c.crc==Robot::crc16((const uint8_t*)&c,offsetof(PickStored2,crc))&&pickValid(c.seeMm,c.revExtraMs)&&pickValid2(c.mode,c.camMm)){
    Pi::seeMm=c.seeMm;Pi::revExtraMs=c.revExtraMs;Pi::pickMode=c.mode;Pi::camMm=Pi::camMmR=c.camMm;pickSaved=true;return;}
  PickStored b;
  if(prefsReady&&prefs.getBytesLength("pick")==sizeof(b)&&prefs.getBytes("pick",&b,sizeof(b))==sizeof(b)&&b.magic==0x4C525049&&
     b.crc==Robot::crc16((const uint8_t*)&b,offsetof(PickStored,crc))&&pickValid(b.seeMm,b.revExtraMs)){Pi::seeMm=b.seeMm;Pi::revExtraMs=b.revExtraMs;pickSaved=true;}
}
bool savePick(uint16_t see,uint16_t rev,uint8_t mode,int16_t camL,int16_t camR){
  PickStored3 b;b.seeMm=see;b.revExtraMs=rev;b.mode=mode;b.camL=camL;b.camR=camR;b.crc=Robot::crc16((const uint8_t*)&b,offsetof(PickStored3,crc));
  if(!prefsReady||prefs.putBytes("pick3",&b,sizeof(b))!=sizeof(b))return false;
  Pi::seeMm=see;Pi::revExtraMs=rev;Pi::pickMode=mode;Pi::camMm=camL;Pi::camMmR=camR;pickSaved=true;return true;
}
// v6.13: thong so lui ve dich, luu Flash khoa rieng "home"
struct HomeStored{uint32_t magic=0x4C52484D;uint16_t pwm=HomeCfg::PWM,outMs=(uint16_t)HomeCfg::EXIT_MORE_MS;float kp=HomeCfg::KP,kd=HomeCfg::KD;uint16_t crc=0,pad=0;};
bool homeValid(float pwm,float kp,float kd,float out){return pwm>=40&&pwm<=80&&pwm==floorf(pwm)&&kp>=0&&kp<=5&&kd>=0&&kd<=10&&out>=0&&out<=3000&&out==floorf(out);}
bool homeSaved=false;
void loadHome(){
  HomeStored b;
  if(prefsReady&&prefs.getBytesLength("home")==sizeof(b)&&prefs.getBytes("home",&b,sizeof(b))==sizeof(b)&&b.magic==0x4C52484D&&
     b.crc==Robot::crc16((const uint8_t*)&b,offsetof(HomeStored,crc))&&homeValid(b.pwm,b.kp,b.kd,b.outMs)){Home::pwm=b.pwm;Home::kp=b.kp;Home::kd=b.kd;Home::exitMoreMs=b.outMs;homeSaved=true;}
}
bool saveHome(int pwm,float kp,float kd,int out){
  HomeStored b;b.pwm=pwm;b.kp=kp;b.kd=kd;b.outMs=out;b.crc=Robot::crc16((const uint8_t*)&b,offsetof(HomeStored,crc));
  if(!prefsReady||prefs.putBytes("home",&b,sizeof(b))!=sizeof(b))return false;
  Home::pwm=pwm;Home::kp=kp;Home::kd=kd;Home::exitMoreMs=out;homeSaved=true;return true;
}
// v6.19: san co hang rao (quat o mep san + tat cam bien hong phia hang rao), luu Flash khoa rieng "fence"
// v6.19b: them lui them / PWM banh trong / bam lech -> khoa "fence2". Ban 6.19 (khoa "fence") van doc duoc: giu bat/tat, lui, PWM,
// tat cam bien; vong cung toi da >= 4000 ms (vong rong cham hon); 3 o moi = mac dinh.
// v6.21e: khoa moi "fence3" (ma 0x4C524646). Cai dat cu (khoa "fence2" 6.19b..6.21d / "fence" 6.19) van doc, NHUNG quat mep san
//   va bam lech bi dat ve TAT / 0 (thuat toan do line v6.17); giu tat cam bien phia hang rao, lui, PWM, vong cung... Bat lai tren web neu muon.
struct FenceStored{uint32_t magic=0x4C524646;uint8_t edge=FenceCfg::EDGE_TURN,mute=FenceCfg::MUTE_OUTER,pwm=FenceCfg::BACK_PWM,inner=FenceCfg::INNER_PWM;
  uint16_t backMs=FenceCfg::BACK_MS,arcMs=FenceCfg::ARC_MS,extraMs=FenceCfg::EXTRA_MS;uint8_t shift=FenceCfg::SHIFT_MM,pad=0;uint16_t crc=0,pad2=0;};
struct FenceStoredV1{uint32_t magic;uint8_t edge,mute,pwm,pad;uint16_t backMs,arcMs;uint16_t crc,pad2;};
bool fenceValid2(float edge,float back,float pwm,float arc,float mute,float extra,float inner,float shift){
  auto I=[](float v){return v==floorf(v);};
  return (edge==0||edge==1)&&(mute==0||mute==1)&&back>=0&&back<=3000&&I(back)&&pwm>=35&&pwm<=80&&I(pwm)&&arc>=0&&arc<=6000&&I(arc)&&
    extra>=0&&extra<=3000&&I(extra)&&inner>=0&&inner<=80&&I(inner)&&shift>=0&&shift<=15&&I(shift);}
bool fenceValid(float edge,float back,float pwm,float arc,float mute){
  return (edge==0||edge==1)&&(mute==0||mute==1)&&back>=0&&back<=3000&&back==floorf(back)&&pwm>=35&&pwm<=80&&pwm==floorf(pwm)&&arc>=0&&arc<=3000&&arc==floorf(arc);}
bool fenceSaved=false;
void loadFence(){
  FenceStored b;FenceStoredV1 o;
  if(prefsReady&&prefs.getBytesLength("fence3")==sizeof(b)&&prefs.getBytes("fence3",&b,sizeof(b))==sizeof(b)&&b.magic==0x4C524646&&
     b.crc==Robot::crc16((const uint8_t*)&b,offsetof(FenceStored,crc))&&fenceValid2(b.edge,b.backMs,b.pwm,b.arcMs,b.mute,b.extraMs,b.inner,b.shift)){
    Fence::edgeOn=b.edge;Fence::muteOn=b.mute;Fence::backMs=b.backMs;Fence::backPwm=b.pwm;Fence::arcMs=b.arcMs;Fence::extraMs=b.extraMs;Fence::innerPwm=b.inner;Fence::shiftMm=b.shift;fenceSaved=true;}
  else if(prefsReady&&prefs.getBytesLength("fence2")==sizeof(b)&&prefs.getBytes("fence2",&b,sizeof(b))==sizeof(b)&&b.magic==0x4C524644&&
     b.crc==Robot::crc16((const uint8_t*)&b,offsetof(FenceStored,crc))&&fenceValid2(b.edge,b.backMs,b.pwm,b.arcMs,b.mute,b.extraMs,b.inner,b.shift)){   // 6.19b..6.21d
    Fence::muteOn=b.mute;Fence::backMs=b.backMs;Fence::backPwm=b.pwm;Fence::arcMs=b.arcMs;Fence::extraMs=b.extraMs;Fence::innerPwm=b.inner;   // quat mep san / lech: mac dinh 6.21e (tat)
    Fence::edgeOn=FenceCfg::EDGE_TURN;Fence::shiftMm=FenceCfg::SHIFT_MM;
    fenceSaved=false;}
  else if(prefsReady&&prefs.getBytesLength("fence")==sizeof(o)&&prefs.getBytes("fence",&o,sizeof(o))==sizeof(o)&&o.magic==0x4C524643&&
     o.crc==Robot::crc16((const uint8_t*)&o,offsetof(FenceStoredV1,crc))&&fenceValid(o.edge,o.backMs,o.pwm,o.arcMs,o.mute)){   // cai dat 6.19
    Fence::muteOn=o.mute;Fence::backMs=o.backMs;Fence::backPwm=o.pwm;Fence::arcMs=o.arcMs<FenceCfg::ARC_MS?FenceCfg::ARC_MS:o.arcMs;Fence::edgeOn=FenceCfg::EDGE_TURN;Fence::shiftMm=FenceCfg::SHIFT_MM;fenceSaved=false;}   // v6.21e: quat mep san giu TAT
  Fence::apply(nav);
}
bool saveFence(bool edge,uint16_t back,uint8_t pwm,uint16_t arc,bool mute,uint16_t extra,uint8_t inner,uint8_t shift){
  FenceStored b;b.edge=edge;b.mute=mute;b.backMs=back;b.pwm=pwm;b.arcMs=arc;b.extraMs=extra;b.inner=inner;b.shift=shift;b.crc=Robot::crc16((const uint8_t*)&b,offsetof(FenceStored,crc));
  if(!prefsReady||prefs.putBytes("fence3",&b,sizeof(b))!=sizeof(b))return false;
  Fence::edgeOn=edge;Fence::muteOn=mute;Fence::backMs=back;Fence::backPwm=pwm;Fence::arcMs=arc;Fence::extraMs=extra;Fence::innerPwm=inner;Fence::shiftMm=shift;Fence::apply(nav);fenceSaved=true;return true;
}
// v6.20: cum nhieu vat -> dung o tung vat. v6.22: khoa MOI "multi2" (kich thuoc that + chay cham); khoa "multi" cu (6.20..6.21f) bo qua
struct MultiStored{uint32_t magic=0x4C524D32;
  uint8_t on=PiCfg::MULTI_POINT,slow=PiCfg::SLOW_PCT;uint16_t wMin=PiCfg::W_MIN_MM,gap=PiCfg::GAP_MIN_MM,wMax=PiCfg::W_MAX_MM;uint16_t crc=0;};
bool multiValid(float on,float wmin,float gap,float wmax,float slow){
  return (on==0||on==1)&&wmin>=15&&wmin<=150&&wmin==floorf(wmin)&&gap>=20&&gap<=200&&gap==floorf(gap)&&wmax>=wmin&&wmax<=250&&wmax==floorf(wmax)&&
         (slow==0||(slow>=25&&slow<=100))&&slow==floorf(slow);}
bool multiSaved=false;
void loadMulti(){
  MultiStored b;
  if(prefsReady&&prefs.getBytesLength("multi2")==sizeof(b)&&prefs.getBytes("multi2",&b,sizeof(b))==sizeof(b)&&b.magic==0x4C524D32&&
     b.crc==Robot::crc16((const uint8_t*)&b,offsetof(MultiStored,crc))&&multiValid(b.on,b.wMin,b.gap,b.wMax,b.slow)){
    Pi::multiOn=b.on;Pi::wMinMm=b.wMin;Pi::gapMm=b.gap;Pi::wMaxMm=b.wMax;Pi::slowPct=b.slow;multiSaved=true;}
}
bool saveMulti(bool on,uint16_t wmin,uint16_t gap,uint16_t wmax,uint8_t slow){
  MultiStored b;b.on=on;b.wMin=wmin;b.gap=gap;b.wMax=wmax;b.slow=slow;b.crc=Robot::crc16((const uint8_t*)&b,offsetof(MultiStored,crc));
  if(!prefsReady||prefs.putBytes("multi2",&b,sizeof(b))!=sizeof(b))return false;
  Pi::multiOn=on;Pi::wMinMm=wmin;Pi::gapMm=gap;Pi::wMaxMm=wmax;Pi::slowPct=slow;multiSaved=true;return true;
}
// v6.21f: vong 1 tu dong (tu chay tiep sau khi kiem mau) - luu Flash khoa rieng "auto"
struct AutoStored{uint32_t magic=0x4C524155;uint8_t on=PiCfg::AUTO_RUN,pad[3]={0,0,0};uint16_t crc=0;};
bool autoSaved=false;
void loadAuto(){
  if(PiCfg::ROUND){Pi::autoOn=PiCfg::ROUND==1;autoSaved=false;applyRound();return;}   // v6.23: ban vong co dinh - bo qua o Flash "auto"
  AutoStored b;
  if(prefsReady&&prefs.getBytesLength("auto")==sizeof(b)&&prefs.getBytes("auto",&b,sizeof(b))==sizeof(b)&&b.magic==0x4C524155&&
     b.crc==Robot::crc16((const uint8_t*)&b,offsetof(AutoStored,crc))&&b.on<=1){Pi::autoOn=b.on;autoSaved=true;}
}
// v6.30: bo kiem rac o doan da chay (khoa Flash "skip")
struct SkipStored{uint32_t magic=0x4C52534B;uint8_t on=0,pad[3]={0,0,0};uint16_t crc=0;};
void loadSkip(){SkipStored b;if(prefsReady&&prefs.getBytesLength("skip")==sizeof(b)&&prefs.getBytes("skip",&b,sizeof(b))==sizeof(b)&&b.magic==0x4C52534B&&
  b.crc==Robot::crc16((const uint8_t*)&b,offsetof(SkipStored,crc))&&b.on<=1){SegSkip::on=b.on;SegSkip::saved=true;}}
bool saveSkip(bool on){SkipStored b;b.on=on;b.crc=Robot::crc16((const uint8_t*)&b,offsetof(SkipStored,crc));
  if(!prefsReady||prefs.putBytes("skip",&b,sizeof(b))!=sizeof(b))return false;SegSkip::on=on;SegSkip::saved=true;return true;}
bool saveAuto(bool on){
  if(PiCfg::ROUND)return false;
  AutoStored b;b.on=on;b.crc=Robot::crc16((const uint8_t*)&b,offsetof(AutoStored,crc));
  if(!prefsReady||prefs.putBytes("auto",&b,sizeof(b))!=sizeof(b))return false;
  Pi::autoOn=on;autoSaved=true;applyRound();return true;   // v6.24: doi vong -> doi toc do
}
// v6.24: toc do VONG 1 (nen, Kp, Kd), khoa Flash "spd1"
struct Speed1Stored{uint32_t magic=0x4C523154;Settings::Speed1 s;uint16_t crc=0,reserved=0;};   // v6.25: 'LR1T' (6.24: 'LR1S')
void loadSpeed1(){
  Speed1Stored b;sp1=Settings::Speed1();sp1Saved=false;sp1Old=false;
  if(prefsReady&&prefs.getBytesLength("spd1")==sizeof(b)&&prefs.getBytes("spd1",&b,sizeof(b))==sizeof(b)&&(b.magic==0x4C523154||b.magic==0x4C523153)&&
     b.crc==Robot::crc16((const uint8_t*)&b,offsetof(Speed1Stored,crc))&&Settings::valid1(b.s)){
    // v6.25: ban ghi 6.24 dung mac dinh cu (95 / 29 / 3) -> dung mac dinh moi; 6.24 tu chinh -> giu, web nhac (thang PWM da doi)
    if(b.magic==0x4C523153&&b.s.base==Settings::OLD24_R1_BASE&&fabsf(b.s.kp-Settings::OLD24_R1_KP)<1e-3f&&fabsf(b.s.kd-Settings::OLD24_R1_KD)<1e-3f)return;
    sp1=b.s;sp1Saved=true;sp1Old=b.magic==0x4C523153;}
}
bool saveSpeed1(const Settings::Speed1& v){
  Speed1Stored b;b.s=v;b.crc=Robot::crc16((const uint8_t*)&b,offsetof(Speed1Stored,crc));
  if(!prefsReady||prefs.putBytes("spd1",&b,sizeof(b))!=sizeof(b))return false;
  sp1=v;sp1Saved=true;sp1Old=false;applyRound();return true;
}
#include "UsbConsole.h"
void setup(){
  esp_log_level_set("*",ESP_LOG_NONE);WiFi.mode(WIFI_OFF); // ADC2 remains free of Wi-Fi.
  MotorUART.setTxBufferSize(512);MotorUART.begin(115200,SERIAL_8N1,4,5);
  Console.setTxBufferSize(2048);Console.begin(115200,SERIAL_8N1,44,43);
  analogReadResolution(12);for(uint8_t pin:LDR_PINS){pinMode(pin,INPUT);analogSetPinAttenuation(pin,ADC_11db);}
  Pi::begin();
  Arm::begin();   // v6.10: task canh tay o loi 0
  bootId=esp_random();if(!bootId)bootId=1;loadPid();loadSpeed1();loadPick();loadHome();loadFence();loadMulti();loadAuto();applyRound();SegSkip::compute();loadSkip();stoppedAt=millis();   // v6.24: toc do theo vong
}
void loop(){
  readMotor();readConsole();Pi::readPi(millis());uint32_t now=millis();Pi::tick(now);
  if(running&&now-lastMotorRx>=500)stopLine(4);
  sendArm(now);
  if(now-lastSample>=10){
    lastSample=now;uint16_t values[8];
    for(uint8_t i=0;i<8;i++){(void)analogRead(LDR_PINS[i]);uint32_t sum=0;for(uint8_t k=0;k<4;k++)sum+=analogRead(LDR_PINS[i]);values[i]=sum/4;}
    now=millis();line.process(values,now);Pi::lineOk=line.found;Pi::lineMask=line.mask;Pi::tick(now);   // v6.17a: quet giao lo dung khi het line; ve dung mep vach
    // v6.9e: khi dung bao rac, Navigator chi chay theo quang duong mo phong hoac khi mau doi that (dung yen = khong cap nhat)
    if(running&&Home::active()){   // v6.13: dang lui ve dich (Navigator dung, khong xet rac)
      Home::update(now,line.found,line.position,line.mask);
      if(Home::finished())stopLine(Home::phase==Home::DONE?7:8);   // 7 = ve dich, 8 = mat line khi lui (dung an toan)
    }
    else if(running&&Pi::navDue(line.den)&&Pi::preNav(line.mask,now)){   // v6.17a: preNav - dang phanh ma gap vach -> dong bang truoc khi Navigator thay
      Drive::Sample s;s.found=line.found;s.position=line.position;s.mask=line.mask;s.sequence=(uint16_t)line.sequence;s.tagged=true;s.darkness=line.den;
      uint32_t t=Pi::navAt(now);EdgeGuard::filter(s,line.den,line.mask,nav);
      nav.fenceAhead=Fence::fenceAhead(nav.cfg.junctionPolicy==4);nav.rawMask=line.mask;nav.biasPos=Fence::bias(nav.cfg.junctionPolicy==4);   // v6.19b: bam lech vao trong tren canh vong ngoai   // v6.19: giao lo dang tham do co hang rao phia truoc khong
      nav.update(t,s);EdgeGuard::observe(nav,line.mask,s,t);Memo::observe((uint8_t)nav.state,t);Fence::observe((uint8_t)nav.state,t,nav.lastOpts);Pi::navDone(t,nav.calmForPause(),line.den);
      {bool sk=SegSkip::active(running,nav.cfg.junctionPolicy,nav.planIndex);if(sk!=Pi::skipSeg){if(!sk)Pi::disarm();Pi::skipSeg=sk;}}   // v6.30: ra khoi buoc lap: thay trong lai moi xet
      Home::noteNav((uint8_t)nav.state,t);Home::noteDrive((uint8_t)nav.state,nav.left,nav.right,line.mask,(int16_t)(line.position-nav.biasUsed),t,Pi::phase==Pi::IDLE&&!Pi::slowSt);   // v6.22: dang cham qua vat: khong hoc lech motor. v6.19b: tru do lech khi hoc lech motor
      if(nav.state==Drive::FAILED){
        if(nav.finished&&Home::wanted(nav.cfg.junctionPolicy,nav.planIndex)){Pi::suspended=true;Home::start(now,t,nav.cfg.cruise);}   // 'E': lui ve dich
        else stopLine(nav.finished?7:5); // 7 = ve dich theo lo trinh
      }
    }
    sendDrive();
  }
  delay(1);
}
