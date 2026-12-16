#pragma once
// v6.10a (sua nguong ram + enableOutputs). v6.10: CANH TAY 3 TRUC + BOM HUT + VAN XA noi truc tiep vao BO DO LINE (sensor).
// Logic giong het canhtay_3truc_espnow_receiver (vi buoc 1/8, toc do, gia toc, dao chieu, soft-start bom,
// cho nha het nut moi bat EN, mat lien lac 300 ms -> dung xung).
// Khac duy nhat: lenh nut KHONG nhan bang ESP-NOW (bo sensor phai tat WiFi vi LDR GPIO11-14 la ADC2) ma di:
//   tay cam --ESP-NOW--> bo motor (MAC 48:27:E2:F1:AC:38) --UART 4/5, khung Robot::ARM--> bo sensor.
// Vong dieu khien stepper chay tren LOI 0 (task rieng): khong lam cham vong do line (loop() o loi 1).
#include <AccelStepper.h>
#include <math.h>

namespace ArmCfg {
// === SO DO CHAN (theo code canh tay) ===
constexpr int X_STEP=16, X_DIR=17;   // Vuon ra / Thu vao (BTN10 / BTN2)
constexpr int Y_STEP=39, Y_DIR=40;   // Nang len / Ha xuong (BTN7 / BTN1)
constexpr int Z_STEP=41, Z_DIR=42;   // Xoay de canh tay (BTN11 / BTN5)
constexpr int ENABLE_NPN_BASE=18;    // Qua tro 4.7k -> B transistor NPN -> EN shield
constexpr int PUMP_PIN=1;            // MOSFET bom hut khi (PWM soft-start)
constexpr int VALVE_PIN=2;           // MOSFET van xa khi
// Dao chieu truc (doi false <-> true neu truc nao quay nguoc voi nut UP/DOWN)
constexpr bool INVERT_X=false, INVERT_Y=false, INVERT_Z=true;
// Vi buoc (8 = da cam jumper M0 + M1)
constexpr int MICROSTEP_X=8, MICROSTEP_Y=8, MICROSTEP_Z=8;
constexpr float X_SLOW_SPEED=60.0f*MICROSTEP_X, X_FAST_SPEED=140.0f*MICROSTEP_X, X_ACCEL=320.0f*MICROSTEP_X;
constexpr float Y_SLOW_SPEED=60.0f*MICROSTEP_Y, Y_FAST_SPEED=140.0f*MICROSTEP_Y, Y_ACCEL=320.0f*MICROSTEP_Y;
constexpr float Z_SLOW_SPEED=55.0f*MICROSTEP_Z, Z_FAST_SPEED=120.0f*MICROSTEP_Z, Z_ACCEL=220.0f*MICROSTEP_Z;
constexpr uint32_t LINK_TIMEOUT_MS=300;
constexpr int TASK_CORE=0;           // loop() do line chay loi 1
}

namespace Arm {
using namespace ArmCfg;
constexpr uint16_t btn(unsigned n){return uint16_t(1U<<(n-1));}

// --- Lenh nut tu bo motor (loi 1 ghi, loi 0 doc) ---
portMUX_TYPE rxMux=portMUX_INITIALIZER_UNLOCKED;
uint16_t rxButtons=0;uint32_t rxAtMs=0,rxFrames=0;
// --- Trang thai cho ACK tay cam (loi 0 ghi, loi 1 doc). flags: bit0=EN, bit1=bom, bit2=van, bit3=dang chay ---
volatile uint8_t stFlags=0,stMotion=0,stSpeed=1,stOnline=0;volatile uint16_t stButtons=0;

AccelStepper motorX(AccelStepper::DRIVER,X_STEP,X_DIR);
AccelStepper motorY(AccelStepper::DRIVER,Y_STEP,Y_DIR);
AccelStepper motorZ(AccelStepper::DRIVER,Z_STEP,Z_DIR);
AccelStepper* motors[3]={&motorX,&motorY,&motorZ};
float actualSpeed[3]={0,0,0};
bool readyAfterBoot=false,enOn=true,pumpOn=false,valveOn=false;
uint8_t speedMode=1;                 // 1 = Cham, 2 = Nhanh
int pumpDuty=0;uint32_t lastPumpStepMs=0,lastRampUs=0,lastYieldMs=0;
uint16_t previousButtons=0;

// Goi tu loop() khi nhan khung Robot::ARM tu bo motor.
void post(uint16_t buttons,uint32_t nowMs){
  portENTER_CRITICAL(&rxMux);rxButtons=buttons;rxAtMs=nowMs;++rxFrames;portEXIT_CRITICAL(&rxMux);
}
void updatePumpSoftStart(uint32_t nowMs){
  if(!pumpOn){if(pumpDuty!=0){pumpDuty=0;analogWrite(PUMP_PIN,0);}return;}
  if(pumpDuty<255&&(uint32_t)(nowMs-lastPumpStepMs)>=10){
    lastPumpStepMs=nowMs;
    if(pumpDuty<80)pumpDuty=80;else pumpDuty+=15;
    if(pumpDuty>255)pumpDuty=255;
    analogWrite(PUMP_PIN,pumpDuty);
  }
}
void stopPulsesNow(){for(int i=0;i<3;++i){actualSpeed[i]=0;motors[i]->setSpeed(0);}}

// Mot vong dieu khien (giong loop() cua code canh tay). Tra ve so truc dang chay.
uint8_t step(){
  uint16_t buttons;uint32_t rxAt,rxCount;
  portENTER_CRITICAL(&rxMux);buttons=rxButtons;rxAt=rxAtMs;rxCount=rxFrames;portEXIT_CRITICAL(&rxMux);
  uint32_t nowMs=millis();
  bool online=rxCount>0&&(uint32_t)(nowMs-rxAt)<=LINK_TIMEOUT_MS;
  if(!online)buttons=0;
  uint16_t rising=uint16_t(buttons&~previousButtons);

  if(!online){
    stopPulsesNow();
  }else if(!readyAfterBoot){
    if(buttons==0){readyAfterBoot=true;digitalWrite(ENABLE_NPN_BASE,HIGH);}   // nha het nut moi bat EN
  }
  if(online&&readyAfterBoot){
    if(rising&btn(6))pumpOn=!pumpOn;                                          // BTN6: ON/OFF bom hut
    if(rising&btn(12)){valveOn=!valveOn;digitalWrite(VALVE_PIN,valveOn?HIGH:LOW);} // BTN12: ON/OFF van xa
    if(rising&btn(3))speedMode=1;                                             // BTN3: cham
    if(rising&btn(4))speedMode=2;                                             // BTN4: nhanh
  }
  updatePumpSoftStart(nowMs);

  float xSpeed=(speedMode==1)?X_SLOW_SPEED:X_FAST_SPEED;
  float ySpeed=(speedMode==1)?Y_SLOW_SPEED:Y_FAST_SPEED;
  float zSpeed=(speedMode==1)?Z_SLOW_SPEED:Z_FAST_SPEED;
  float targets[3]={0,0,0};
  if(online&&readyAfterBoot&&enOn){
    targets[0]=((buttons&btn(10))?xSpeed:0)-((buttons&btn(2))?xSpeed:0);
    targets[1]=((buttons&btn(7)) ?ySpeed:0)-((buttons&btn(1))?ySpeed:0);
    targets[2]=((buttons&btn(11))?zSpeed:0)-((buttons&btn(5))?zSpeed:0);
  }
  uint32_t nowUs=micros();
  float dt=float(uint32_t(nowUs-lastRampUs))*1e-6f;lastRampUs=nowUs;
  if(dt>0.02f)dt=0.02f;
  const float accels[3]={X_ACCEL,Y_ACCEL,Z_ACCEL};
  uint8_t moving=0;
  for(int i=0;i<3;++i){
    if(!online||!enOn){
      actualSpeed[i]=0;
    }else{
      float maxChange=accels[i]*dt,error=targets[i]-actualSpeed[i];
      if(error>maxChange)error=maxChange;
      if(error<-maxChange)error=-maxChange;
      actualSpeed[i]+=error;
    }
    // v6.10a: CHI ve 0 khi dang giam toc ve dich 0. Ban cu ep moi toc do <0.01 ve 0: khi 1 truc dang chay, task quay
    // vong rat nhanh (dt vai us) nen moi vong chi tang <0.01 -> truc thu 2 bi ep ve 0 mai, KHONG BAO GIO khoi dong.
    if(targets[i]==0&&fabsf(actualSpeed[i])<1.0f)actualSpeed[i]=0;
    motors[i]->setSpeed(actualSpeed[i]);
    if(enOn&&actualSpeed[i]!=0){motors[i]->runSpeed();moving|=uint8_t(1U<<i);}
  }
  stFlags=uint8_t((readyAfterBoot&&enOn?1:0)|(pumpOn?2:0)|(valveOn?4:0)|(moving?8:0));
  stMotion=moving;stSpeed=speedMode;stButtons=buttons;stOnline=online?1:0;
  previousButtons=buttons;
  return moving;
}
void task(void*){
  lastRampUs=micros();lastYieldMs=millis();
  for(;;){
    uint8_t moving=step();
    // Dung yen: ngu 1 tick. Dang chay: chay lien tuc cho xung deu, nhuong 1 tick moi 100 ms cho watchdog loi 0.
    if(!moving){vTaskDelay(1);lastYieldMs=millis();}
    else if((uint32_t)(millis()-lastYieldMs)>=100){vTaskDelay(1);lastYieldMs=millis();}
  }
}
void begin(){
  pinMode(PUMP_PIN,OUTPUT);analogWrite(PUMP_PIN,0);
  digitalWrite(VALVE_PIN,LOW);pinMode(VALVE_PIN,OUTPUT);
  digitalWrite(ENABLE_NPN_BASE,LOW);pinMode(ENABLE_NPN_BASE,OUTPUT);   // EN tat cho toi khi co lenh tay cam
  motorX.setPinsInverted(INVERT_X,false,false);
  motorY.setPinsInverted(INVERT_Y,false,false);
  motorZ.setPinsInverted(INVERT_Z,false,false);
  motorX.setMaxSpeed(X_FAST_SPEED);motorY.setMaxSpeed(Y_FAST_SPEED);motorZ.setMaxSpeed(Z_FAST_SPEED);
  // v6.10a: enableOutputs() = pinMode OUTPUT lai cho STEP/DIR trong setup (constructor toan cuc chay truoc khi core khoi dong xong)
  for(auto* m:motors){m->enableOutputs();m->setMinPulseWidth(10);m->setSpeed(0);}   // 10 us > 1.9 us chuan DRV8825
  xTaskCreatePinnedToCore(task,"arm",4096,nullptr,1,nullptr,TASK_CORE);
}
uint32_t frames(){portENTER_CRITICAL(&rxMux);uint32_t n=rxFrames;portEXIT_CRITICAL(&rxMux);return n;}
}
