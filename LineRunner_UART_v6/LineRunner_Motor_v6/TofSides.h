#pragma once
// v6.11: 2 cam bien khoang cach hong VL53L0X (module GY-530) noi vao BO MOTOR, chung 1 bus I2C.
// Thu vien: "VL53L0X" cua Pololu (Library Manager -> tim "VL53L0X Pololu").
// Hai con cung dia chi mac dinh 0x29 -> MOI CON 1 chan XSHUT rieng: luc khoi dong giu ca hai o reset,
// bat tung con, doi dia chi (trai 0x30, phai 0x31). Chan GPIO1 (ngat) cua module KHONG can noi.
// Doc trong task rieng (loi 0): I2C loi / rut day khong lam treo vong dieu khien motor.
// So do gui sang bo sensor bang khung Robot::TOF: left/right = mm (0xFFFF = khong co vat), flags bit0/bit1 = trai/phai hoat dong.
// v6.14 CHONG NHIEU NANG: doc ca khoi ket qua (trang thai, tin hieu, anh sang nen, mm). So do loi / qua gan (nang chieu
//   thuong cho 1..20 mm) -> gui 0xFFFE = "BO QUA mau nay" (khong tinh la co vat, cung khong tinh la trong).
//   flags bit2/bit3 = trai/phai CO SO DO MOI trong khung nay, bit4 = khung kieu v6.14 (bo sensor chi dem so do moi).
//   Chan doan: age = so mau bo (byte thap trai, byte cao phai, quay vong); commandBoot = tin hieu trai<<16|phai,
//   commandId = anh sang nen trai<<16|phai (don vi 1/128 MCPS, so do cuoi cung).
#include <Wire.h>
#include "OledCount.h"   // v6.17b: OLED dem rac do, chung bus I2C
#include <VL53L0X.h>

namespace TofCfg {
constexpr int SDA_PIN=39,SCL_PIN=40;      // I2C chung cho 2 con (VCC 3.3 V, GND chung)
constexpr int XSHUT_R=12,XSHUT_L=38;      // XSHUT con PHAI / con TRAI (theo xe that). GPIO38 co the noi LED RGB tren bo DevKit: LED co the sang le
constexpr uint8_t ADDR_L=0x30,ADDR_R=0x31;
constexpr uint32_t BUDGET_US=33000;       // v6.14: 33 ms / lan do (~30 Hz, truoc 20 ms): it nhieu hon ngoai nang. Nang gat: 50000
constexpr uint8_t RANGE_OK=11;            // trang thai thiet bi "do xong, hop le" (bit 6..3 thanh ghi 0x14)
constexpr int16_t MIN_MM=30;              // sau bu sai so: gan hon 30 mm = khong the (rac nam canh line) -> nhieu, bo
constexpr uint16_t MIN_SIGNAL=32;         // tin hieu toi thieu, don vi 1/128 MCPS (32 = 0.25 MCPS, bang nguong mac dinh cua cam bien)
constexpr uint8_t AMBIENT_RATIO=0;        // >0: bo neu anh sang nen > tin hieu x so nay (vd 12). 0 = tat (de khong bo sot vat toi mau)
constexpr uint16_t MAX_MM=1200;           // xa hon / khong co vat -> 0xFFFF
// v6.12: BU SAI SO TUNG CON (mm, cong vao so doc). Do: dat vat phang cach mat cam bien dung 60 mm, xem web "Cam bien hong",
// lay 60 - so hien thi, cong don vao day. Trai doc du ~5-6 cm -> -55. Phai chuan -> 0.
constexpr int16_t OFFSET_L_MM=-55,OFFSET_R_MM=0;
constexpr uint8_t FAIL_LIMIT=20;          // loi I2C lien tiep -> tat con do (bao "khong hoat dong")
constexpr uint32_t SEND_MIN_MS=15;        // gui bo sensor toi da ~66 lan/s
constexpr int TASK_CORE=0;
}

namespace Tof {
using namespace TofCfg;
VL53L0X dev[2];
volatile uint16_t mm[2]={0xFFFF,0xFFFF};
volatile bool ok[2]={false,false};
volatile uint32_t seq=0,errors[2]={0,0};
volatile uint32_t got[2]={0,0},noise[2]={0,0};volatile uint16_t sig[2]={0,0},amb[2]={0,0};   // v6.14: so do moi / so mau nhieu / tin hieu / nen
uint8_t fail[2]={0,0};   // loi I2C lien tiep (chi task doc/ghi)
// v6.12b CHAN DOAN luc khoi dong (gui bo sensor -> web):
//  bit0 = CA HAI XSHUT dang THAP ma van co thiet bi o 0x29 -> XSHUT cua 1 con KHONG co tac dung (nham chan / long / dao day)
//  bit3 = sau khoi dong thay 0x30 (con TRAI), bit4 = thay 0x31 (con PHAI), bit5 = van con thiet bi o 0x29 (con chua doi dia chi)
uint8_t bootDiag=0;uint32_t retries[2]={0,0};
bool probe(uint8_t a){Wire.beginTransmission(a);return Wire.endTransmission()==0;}

bool startOne(int i,int xshut,uint8_t addr){
  digitalWrite(xshut,HIGH);delay(10);              // con nay ra khoi reset, con kia van tat
  dev[i].setTimeout(30);
  if(!dev[i].init()){digitalWrite(xshut,LOW);return false;}   // loi: giu tat de khong trung dia chi
  dev[i].setAddress(addr);
  dev[i].setMeasurementTimingBudget(BUDGET_US);
  dev[i].startContinuous(0);
  return true;
}
void task(void*){
  uint32_t retryAt[2]={0,0};
  for(;;){
    bool fresh=false;
    // v6.12b: con nao loi -> 2 s thu khoi dong lai 1 lan (con kia dang o 0x30/0x31 nen khong trung dia chi)
    for(int i=0;i<2;i++)if(!ok[i]&&millis()-retryAt[i]>=2000){
      retryAt[i]=millis();int xs=i==0?XSHUT_L:XSHUT_R;
      digitalWrite(xs,LOW);delay(5);fail[i]=0;++retries[i];
      ok[i]=startOne(i,xs,i==0?ADDR_L:ADDR_R);
    }
    for(int i=0;i<2;i++){
      if(!ok[i])continue;
      uint8_t st=dev[i].readReg(VL53L0X::RESULT_INTERRUPT_STATUS);
      if(dev[i].last_status){++errors[i];if(++fail[i]>=FAIL_LIMIT){ok[i]=false;mm[i]=0xFFFF;}continue;}
      if((st&0x07)==0)continue;                     // chua do xong
      // v6.14: doc 1 lan ca khoi ket qua 12 byte (nhu thu vien ST): [0]=trang thai, [6..7]=tin hieu, [8..9]=nen, [10..11]=mm
      uint8_t b[12];dev[i].readMulti(VL53L0X::RESULT_RANGE_STATUS,b,12);
      if(dev[i].last_status){++errors[i];if(++fail[i]>=FAIL_LIMIT){ok[i]=false;mm[i]=0xFFFF;}continue;}
      dev[i].writeReg(VL53L0X::SYSTEM_INTERRUPT_CLEAR,0x01);
      fail[i]=0;
      uint8_t rs=(b[0]&0x78)>>3;uint16_t sg=((uint16_t)b[6]<<8)|b[7],am=((uint16_t)b[8]<<8)|b[9],r=((uint16_t)b[10]<<8)|b[11];
      sig[i]=sg;amb[i]=am;
      if(r==0||r>=8000){mm[i]=0xFFFF;}                // 8190/8191 = khong co vat trong tam
      else{
        int c=(int)r+(i==0?OFFSET_L_MM:OFFSET_R_MM);
        bool bad=rs!=RANGE_OK||sg<MIN_SIGNAL||c<MIN_MM||(AMBIENT_RATIO&&(uint32_t)am>(uint32_t)sg*AMBIENT_RATIO);
        if(bad){mm[i]=0xFFFE;noise[i]=noise[i]+1;}   // nhieu (nang): bo sensor bo qua mau nay
        else mm[i]=c>MAX_MM?0xFFFF:(uint16_t)c;
      }
      got[i]=got[i]+1;fresh=true;
    }
    if(fresh)seq=seq+1;
    Oled::step();   // v6.17b: cung luong voi VL53L0X -> khong tranh bus I2C
    vTaskDelay(2);
  }
}
void begin(){
  pinMode(XSHUT_L,OUTPUT);pinMode(XSHUT_R,OUTPUT);
  digitalWrite(XSHUT_L,LOW);digitalWrite(XSHUT_R,LOW);delay(10);
  Wire.begin(SDA_PIN,SCL_PIN,400000);Wire.setTimeOut(10);
  if(probe(0x29))bootDiag|=1;                      // ca hai dang bi tat ma van co con tra loi
  ok[0]=startOne(0,XSHUT_L,ADDR_L);
  ok[1]=startOne(1,XSHUT_R,ADDR_R);
  if(probe(ADDR_L))bootDiag|=8;
  if(probe(ADDR_R))bootDiag|=16;
  if(probe(0x29))bootDiag|=32;
  Oled::begin();   // v6.17b
  xTaskCreatePinnedToCore(task,"tof",4096,nullptr,1,nullptr,TASK_CORE);
}
// Goi trong loop(): co so do moi -> gui bo sensor. Khong co cam bien nao -> van bao 5 lan/s (flags=0).
void tick(HardwareSerial& uart,uint32_t boot){
  static uint32_t sent=0,at=0,id=0,sentGot[2]={0,0};uint32_t now=millis(),s=seq;
  bool any=ok[0]||ok[1];
  if(any?(s==sent||now-at<SEND_MIN_MS):(now-at<200))return;
  sent=s;at=now;
  Robot::Frame f=Robot::frame(Robot::TOF,boot,++id);
  uint32_t g0=got[0],g1=got[1];
  f.left=(int16_t)mm[0];f.right=(int16_t)mm[1];f.flags=(ok[0]?1:0)|(ok[1]?2:0)|(g0!=sentGot[0]?4:0)|(g1!=sentGot[1]?8:0)|0x10;
  sentGot[0]=g0;sentGot[1]=g1;
  f.age=(uint16_t)((noise[0]&0xFF)|((noise[1]&0xFF)<<8));f.commandBoot=((uint32_t)sig[0]<<16)|sig[1];f.commandId=((uint32_t)amb[0]<<16)|amb[1];
  f.state=bootDiag;f.result=(uint8_t)(retries[0]>255?255:retries[0]);f.calibration=(uint8_t)(retries[1]>255?255:retries[1]);Robot::seal(f);
  uart.write((const uint8_t*)&f,sizeof(f));
}
}
