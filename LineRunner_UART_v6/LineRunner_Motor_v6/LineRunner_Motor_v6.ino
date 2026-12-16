#include "HandsetRadio.h"
#include "MotorConfig.h"
#include "TofSides.h"   // v6.11: 2 VL53L0X hong (I2C SDA39/SCL40, XSHUT 12/38 tu v6.11c)
HardwareSerial SensorUART(1);
Robot::Radio<Robot::MOTOR> radio;
Robot::Parser parser;
Robot::Frame drive={},control={};
Robot::Command lastButton={};Robot::Reply lastReply={};
uint32_t bootId=0,controlId=0,statusId=0,lastDrive=0,relayAt=0,relaySent=0,lastStep=0,buttonCount=0;
bool wantRun=false,haveDrive=false,haveButton=false,relayActive=false,replyPending=false,pwmOK=true;
uint8_t fault=0; // 0=OK,1=PWM,2=UART/du lieu cu,3=RADIO
int actual[4]={},direction[4]={};float ramp[4]={};uint32_t reverseAt[4]={};
bool reversing[4]={},attached[4][2]={};
bool rapidSeen=false;uint32_t rapidAt=0;
// v6.10: CANH TAY noi o bo sensor. Tay cam gui goi canh tay (8 byte) toi MAC bo motor nay,
// bo motor chuyen nut qua UART (khung Robot::ARM) va tra ACK canh tay (trang thai do bo sensor bao ve).
struct __attribute__((packed)) ArmPacket{uint16_t magic;uint8_t version,button,pressed,reserved;uint16_t buttons;};
struct __attribute__((packed)) ArmAck{uint16_t magic;uint8_t version,flags;uint16_t buttons;uint8_t motion,speedMode;};
static_assert(sizeof(ArmPacket)==8&&sizeof(ArmAck)==8,"Arm packet");
Robot::Frame armState={};uint32_t armId=0,armRxAt=0,armStateAt=0,armAckAt=0;bool armSeen=false,haveArmState=false;
void forwardArm(const ArmPacket& p){
  if(p.magic!=0x5243||p.version!=1||(p.buttons&~uint16_t(0x0FFF)))return;
  Robot::Frame f=Robot::frame(Robot::ARM,bootId,++armId);f.left=(int16_t)p.buttons;Robot::seal(f);
  SensorUART.write((const uint8_t*)&f,sizeof(f));armSeen=true;armRxAt=millis();
}
void armAckTick(){
  uint32_t now=millis();
  if(!armSeen||now-armRxAt>300||!haveArmState||now-armStateAt>300||now-armAckAt<100)return;
  armAckAt=now;
  ArmAck a={0x4143,1,armState.flags,(uint16_t)armState.left,armState.state,armState.result};
  radio.sendRaw(&a,sizeof(a));
}

bool criticalFault(){return !pwmOK||fault==1||fault==3;}
bool fresh(){
  uint32_t elapsed=millis()-lastDrive;
  // Include the ADC age already present at transmission, not just time since RX.
  return haveDrive&&drive.age<150&&elapsed<UART_TIMEOUT_MS&&(uint32_t)drive.age+elapsed<UART_TIMEOUT_MS;
}
bool attachPWM(uint8_t pin,uint8_t channel){
#if ESP_ARDUINO_VERSION_MAJOR >= 3
  return ledcAttachChannel(pin,1000,8,channel);
#else
  if(ledcSetup(channel,1000,8)<=0)return false;
  ledcAttachPin(pin,channel);return true;
#endif
}
bool writePWM(uint8_t i,uint8_t side,uint8_t value){
  if(!attached[i][side])return false;
#if ESP_ARDUINO_VERSION_MAJOR >= 3
  return ledcWrite(side?LPWM[i]:RPWM[i],value);
#else
  ledcWrite(i*2+side,value);return true;
#endif
}
void pwmFailure(){
  for(uint8_t i=0;i<4;i++)for(uint8_t side=0;side<2;side++){
    uint8_t pin=side?LPWM[i]:RPWM[i];
    if(attached[i][side]){
#if ESP_ARDUINO_VERSION_MAJOR >= 3
      ledcDetach(pin);
#else
      ledcDetachPin(pin);
#endif
    }
    attached[i][side]=false;pinMode(pin,OUTPUT);digitalWrite(pin,LOW);actual[i]=0;ramp[i]=0;
  }
  pwmOK=false;wantRun=false;fault=1;
}
void off(){
  rapidSeen=false;
  bool ok=true;
  for(uint8_t i=0;i<4;i++){
    if(attached[i][0]&&!writePWM(i,0,0))ok=false;
    if(attached[i][1]&&!writePWM(i,1,0))ok=false;
    actual[i]=direction[i]=0;ramp[i]=0;reversing[i]=false;
  }
  if(!ok)pwmFailure();
}
void rawMotor(uint8_t i,int value){
  if(!pwmOK||value==actual[i])return;
  if(!writePWM(i,0,0)||!writePWM(i,1,0)){pwmFailure();return;}
  if((value>0&&!writePWM(i,0,value))||(value<0&&!writePWM(i,1,-value))){pwmFailure();return;}
  actual[i]=value;
}
void sendControl(uint8_t action,bool acknowledge){
  control=Robot::frame(Robot::CONTROL,bootId,++controlId);control.left=action;Robot::seal(control);
  relayActive=true;replyPending=acknowledge;relayAt=relaySent=millis();
  SensorUART.write((const uint8_t*)&control,sizeof(control));
}
void reply(uint8_t result){
  if(!haveButton)return;
  lastReply={};lastReply.h=Robot::header(3,bootId,lastButton.h.id);lastReply.requestBoot=lastButton.h.boot;lastReply.requestId=lastButton.h.id;
  lastReply.action=lastButton.action;lastReply.result=result;lastReply.mode=wantRun;lastReply.fault=fault;radio.send(lastReply);
}
void handleButton(const Robot::Command& c){
  if(c.action<1||c.action>3)return;
  if(haveButton&&c.h.boot==lastButton.h.boot){
    if(c.h.id==lastButton.h.id){radio.send(lastReply);return;}
    if(!Robot::newer(c.h.id,lastButton.h.id))return;
  }
  lastButton=c;haveButton=true;replyPending=false;++buttonCount;
  // v6.12: xe dang DUNG CHO NHAT RAC -> RUN = DI TIEP (lo trinh giu nguyen), khong phai STOP.
  if(c.action==Robot::RUN_COMMAND&&wantRun&&haveDrive&&fresh()&&(drive.flags&Robot::PICK_WAIT)){sendControl(Robot::RESUME,true);reply(Robot::PENDING);return;}
  // RUN button toggles only once. Retries of this packet return the cached ACK.
  if(c.action==Robot::STOP||(c.action==Robot::RUN_COMMAND&&wantRun)){
    wantRun=false;off();sendControl(Robot::STOP,false);reply(Robot::ACCEPTED);return;
  }
  if(c.action==Robot::CALIBRATE){wantRun=false;off();sendControl(Robot::CALIBRATE,true);reply(Robot::PENDING);return;}
  if(criticalFault()){reply(Robot::MOTOR_FAULT);return;}
  if((relayActive&&control.left==Robot::CALIBRATE)||(haveDrive&&drive.calibration==Robot::CAL_RUNNING)){reply(Robot::BUSY);return;}
  if(!fresh()){reply(Robot::NO_SENSOR);return;}
  if(drive.calibration!=Robot::CAL_OK){reply(Robot::NEED_CAL);return;}
  wantRun=true;fault=0;sendControl(Robot::RUN_COMMAND,true);reply(Robot::PENDING);
}
void readRadio(){
  Robot::Envelope e;
  while(radio.pop(e)){
    if(e.size==sizeof(Robot::Command)){Robot::Command c;memcpy(&c,e.bytes,sizeof(c));if(Robot::validPacket(c,1))handleButton(c);}
    else if(e.size==sizeof(ArmPacket)){ArmPacket p;memcpy(&p,e.bytes,sizeof(p));forwardArm(p);}
  }
}
void readSensor(){
  Robot::Frame f;uint16_t budget=256;
  while(SensorUART.available()&&budget--)if(parser.feed((uint8_t)SensorUART.read(),f)){
    if(f.type==Robot::ARM_STATE){armState=f;haveArmState=true;armStateAt=millis();if(f.commandBoot==0x52454443UL){Oled::count=(uint16_t)f.commandId;Oled::linkOk=true;}continue;}   // v6.10; v6.17b: so rac do cho OLED
    if(f.type!=Robot::DRIVE)continue;
    if(f.left<-MAX_PWM||f.left>MAX_PWM||f.right<-MAX_PWM||f.right>MAX_PWM||f.calibration>3||f.state>7||(f.flags&0xF0))continue;   // v6.12: bit3 = PICK_WAIT. v6.13: nhan ca trang thai VE DICH (7) -> chay het finishMs roi lui
    if(haveDrive&&f.boot==drive.boot&&!Robot::newer(f.id,drive.id))continue;
    if(haveDrive&&f.boot!=drive.boot){wantRun=false;off();if(replyPending)reply(Robot::CANCELLED);sendControl(Robot::STOP,false);}
    drive=f;haveDrive=true;lastDrive=millis();
    if(relayActive&&f.commandBoot==bootId&&f.commandId==control.id){
      relayActive=false;
      if(control.left==Robot::RUN_COMMAND&&f.result!=Robot::ACCEPTED){wantRun=false;off();}
      if(replyPending){replyPending=false;reply(f.result);}
    }
    if(wantRun&&!relayActive&&!(f.flags&Robot::RUN)){wantRun=false;off();}
  }
}
void relayTick(){
  if(!relayActive)return;
  if(millis()-relayAt>3000){
    bool owed=replyPending;uint8_t timedAction=(uint8_t)control.left;relayActive=replyPending=false;wantRun=false;off();if(!criticalFault())fault=2;
    if(owed)reply(Robot::TIMED_OUT);
    if(timedAction!=Robot::STOP)sendControl(Robot::STOP,false); // One bounded STOP transaction, no RUN retry left behind.
    return;
  }
  if(millis()-relaySent>=120){relaySent=millis();SensorUART.write((const uint8_t*)&control,sizeof(control));}
}
void sendState(){
  static uint32_t at=0;if(millis()-at<100)return;at=millis();
  Robot::Frame f=Robot::frame(Robot::MOTOR_STATE,bootId,++statusId);
  f.flags=(pwmOK?Robot::PWM_OK:0)|(wantRun?Robot::ALLOW_RUN:0);f.state=fault;
  f.left=(actual[0]+actual[1])/2;f.right=(actual[2]+actual[3])/2;f.age=buttonCount&0xFFFF;
  f.calibration=haveButton?lastButton.action:0;f.result=haveButton?lastReply.result:0;
  f.commandBoot=haveButton?lastButton.h.boot:0;f.commandId=haveButton?lastButton.h.id:0;
  Robot::seal(f);SensorUART.write((const uint8_t*)&f,sizeof(f));
}
void controlTick(){
  uint32_t now=millis();float dt=fminf(0.05f,(now-lastStep)/1000.0f);lastStep=now;
  if(!wantRun||!pwmOK){return;}
  if(!fresh()){
    wantRun=false;off();if(!criticalFault())fault=2;sendControl(Robot::STOP,false);return;
  }
  if(!(drive.flags&Robot::RUN)){off();return;}
  // Faster ramp during junction/edge correction and the first 200ms back to FOLLOW.
  // Straight cruise keeps its original ramp; the 80ms reverse dead time is retained.
  bool maneuver=(drive.state>=1&&drive.state<=4)||abs(drive.left-drive.right)>=45;
  if(maneuver){rapidSeen=true;rapidAt=now;}
  bool rapid=rapidSeen&&now-rapidAt<200;
  for(uint8_t i=0;i<4;i++){
    int requested=i<2?drive.left:drive.right;
    int sign=requested<0?-1:requested>0?1:0;
    float desired=fminf(MAX_PWM,fabsf((float)requested)*WHEEL_SCALE[i]);
    if(!sign){ramp[i]=fmaxf(0,ramp[i]-(rapid?TURN_DECEL_PWM:DECEL_PWM)*dt);rawMotor(i,(int)lroundf(ramp[i])*direction[i]*MOTOR_SIGN[i]);continue;}
    if(sign!=direction[i]){reversing[i]=direction[i]!=0;direction[i]=sign;reverseAt[i]=now;ramp[i]=0;rawMotor(i,0);}
    if(reversing[i]){if(now-reverseAt[i]<REVERSE_MS)continue;reversing[i]=false;}
    float change=desired-ramp[i],limit=(change>0?(rapid?TURN_ACCEL_PWM:ACCEL_PWM):(rapid?TURN_DECEL_PWM:DECEL_PWM))*dt;
    ramp[i]+=fmaxf(-limit,fminf(limit,change));rawMotor(i,(int)lroundf(ramp[i])*sign*MOTOR_SIGN[i]);
  }
}
void setup(){
  for(uint8_t i=0;i<4;i++){
    pinMode(RPWM[i],OUTPUT);pinMode(LPWM[i],OUTPUT);digitalWrite(RPWM[i],LOW);digitalWrite(LPWM[i],LOW);
    attached[i][0]=attachPWM(RPWM[i],i*2);attached[i][1]=attachPWM(LPWM[i],i*2+1);pwmOK=pwmOK&&attached[i][0]&&attached[i][1];
    pinMode(ENC_A[i],INPUT_PULLUP);pinMode(ENC_B[i],INPUT_PULLUP);
  }
  if(!pwmOK)pwmFailure();else off();
  SensorUART.begin(115200,SERIAL_8N1,UART_RX,UART_TX);bootId=Robot::nonce();
  Tof::begin();
  if(!radio.begin())fault=3;
  sendControl(Robot::STOP,false); // Motor reboot always starts stopped.
}
// v6.21b-OLED: TRANG THAI XE -> tay cam (OLED) 5 lan/s, 10 byte. Tay cam cu bo qua (khac kich thuoc goi).
struct __attribute__((packed)) HandsetStatus{uint16_t magic;uint8_t version,cal,flags,navState,red,fault,action,result;};
static_assert(sizeof(HandsetStatus)==10,"Handset status");
void handsetStatusTick(){
  static uint32_t at=0;uint32_t now=millis();if(now-at<200)return;at=now;
  bool link=haveDrive&&now-lastDrive<500;uint16_t red=Oled::count;
  HandsetStatus s={0x5354,1,link?drive.calibration:(uint8_t)0xFF,
    (uint8_t)((link?1:0)|(link&&(drive.flags&Robot::RUN)?2:0)|(link&&(drive.flags&Robot::PICK_WAIT)?4:0)|(wantRun?8:0)),
    link?drive.state:(uint8_t)0xFF,(uint8_t)(red>255?255:red),fault,haveButton?lastButton.action:(uint8_t)0,haveButton?lastReply.result:(uint8_t)0};
  radio.sendRaw(&s,sizeof(s));
}
void loop(){
  readSensor();readRadio();relayTick();armAckTick();handsetStatusTick();Tof::tick(SensorUART,bootId);if(millis()-lastStep>=5)controlTick();sendState();delay(1);
}
