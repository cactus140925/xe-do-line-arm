#pragma once
// v6.17: NHO VI TRI CAC VAT DA KIEM MAU (rac do / khong phai rac) -> KHONG bao lap, khong dung lai.
//
// Vi sao can: lo trinh RSLRLLRLSE di LAI 2 doan (canh phai phia tren, canh tren phia phai) va 1 vat dat gan giao lo
// co the duoc thay tu 2 line khac nhau. Khong nho thi cung 1 rac do bi coi 2 lan (luat: "khong bao lap").
//
// Cach uoc vi tri (khong can encoder):
//  - Moi lan Navigator nhan giao lo (vao PROBE) = xe da di them DUNG 1 o luoi GRID_MM (san 300x300 cm, truc giua
//    150 cm: moi giao lo / goc tren lo trinh cach nhau 150 cm). Huong doi theo re trai / phai.
//    -> toa do giao lo CHINH XAC, khong cong don sai so toc do.
//  - Trong 1 doan: vi tri doc theo line = thoi gian Navigator tu luc vao doan / toc do do duoc o chinh doan do
//    (doan dang di thi tam dung toc do cac doan truoc). Ngang: so do cam bien hong + khoang tam xe -> cam bien.
//  - Chi bo qua vat da kiem o LAN DI KHAC (2 cum gan nhau trong cung 1 lan di van dung du ca hai).
//  - 1 doan lau / nhanh bat thuong (> SEG_TOL, co the lo 1 giao lo) -> TAT nho cho het luot chay.
//    An toan: khi khong chac thi chi co the bao lap, KHONG bao gio bo qua 1 vat chua kiem.
#include <stdint.h>
#include <math.h>
#include "Navigation.h"

#ifndef LR_CRUISE_CM_S
#define LR_CRUISE_CM_S 40
#endif
#ifndef LR_CRUISE_REF_PWM
#define LR_CRUISE_REF_PWM 70   // v6.23: LR_CRUISE_CM_S la toc do o PWM nen nay; PWM nen khac -> doi theo ty le (PWM-32) (32 = nguong keo, MOVE_PWM PiLink)
#endif

namespace MemoCfg {
constexpr bool ENABLED=true;
constexpr int32_t GRID_MM=1500;          // khoang cach 2 giao lo lien tiep tren lo trinh (san 300 x 300, truc giua 150 cm)
#ifndef LR_MATCH_MM
#define LR_MATCH_MM 250
#endif
constexpr int32_t MATCH_MM=LR_MATCH_MM;   // 2 lan thay cach nhau <= 25 cm DOC theo line = cung 1 vat (sai so doc theo thoi gian)
constexpr int32_t LAT_MATCH_MM=80;       // v6.17a: cung huong line: lech NGANG <= 8 cm (ngang do bang cam bien, chinh xac).
                                         // Rac cach line 5 cm: 2 vat 2 ben line chi cach nhau ~17-25 cm -> khong duoc nhan nham
// v6.17a: san (toa do nho: goc = giao lo dau tien = giua canh duoi, truc y huong vao san). Dung de biet chay thang qua giao lo co ra ngoai san khong
constexpr int32_t FIELD_X_MIN=-1500,FIELD_X_MAX=1500,FIELD_Y_MIN=0,FIELD_Y_MAX=3000;
constexpr int32_t BAR_TO_TOF_MM=220;     // DO TREN XE: tu thanh do line (dau xe) lui ve cam bien hong, doc theo than xe
constexpr int32_t TOF_SIDE_MM=120;       // DO TREN XE: tu duong giua xe ra mat cam bien hong
constexpr int32_t OBJ_R_MM=20;           // ban kinh rac (ong 3-4 cm)
constexpr int32_t START_STRAIGHT_MM=60;  // thanh do line da qua tam giao lo bao xa luc bat dau doan moi (di thang)
constexpr int32_t START_TURN_MM=120;     // ... sau khi re
constexpr float SEG_TOL=0.35f;           // toc do 1 doan lech > 35% so voi cac doan truoc -> mat vi tri
constexpr uint8_t MAX_ITEMS=24;
constexpr int32_t JUNC_BAR_MM=10;         // v6.17a: luc Navigator nhan giao lo, thanh do line da qua tam giao lo ~1 cm
constexpr uint32_t RESTART_MS=150;       // dung chinh huong (ALIGN_PAUSE, neu bat): mat them ~0,15 s tang toc
}

namespace Memo {
using namespace MemoCfg;
enum Kind : uint8_t { RED=1, NOT_RED=2 };
struct Item{int32_t x,y;uint8_t kind,count;uint16_t visit,fz;bool fin;   // fz: 0 = vat tren doan line; khac 0 = vat tim thay luc dung o giao lo
            int32_t tRel;uint16_t dist;int8_t side;int32_t nx,ny;uint8_t h;int32_t startOff;};
Item items[MAX_ITEMS];uint8_t n=0;
bool on=ENABLED,ok=false,inSeg=false,started=false,rough=false;
uint8_t h=1,prev=0;                       // huong: 0=+x 1=+y 2=-x 3=-y (luc xuat phat = +y)
int32_t nx=0,ny=0,startOff=0;uint32_t segT=0,segPause=0,pauseAt=0,probeT=0;uint16_t visit=0;
float msPerMm=0;                          // thoi gian Navigator / mm, do tu cac doan da di (0 = chua co)
uint16_t fzNow=0;bool lastAtNode=false;   // fzNow: PiLink dat khi Navigator dang dong bang o giao lo
uint32_t skipped=0,lost=0,nodes=0;int32_t lastMatch=-1;   // lastMatch: khoang cach (mm) toi vat da nho gan nhat o lan tra cuu vua roi (-1 = khong co)
float cruisePwm=LR_CRUISE_REF_PWM;   // v6.23: PWM nen hien tai (applyPid dat) - chi dung khi CHUA do duoc toc do that (msPerMm=0)
inline float defaultMsPerMm(){float v=(float)LR_CRUISE_CM_S*(cruisePwm-32.0f)/((float)LR_CRUISE_REF_PWM-32.0f);if(!(v>=10.0f))v=10.0f;return 100.0f/v;}
inline void dirOf(uint8_t hh,int32_t& dx,int32_t& dy){dx=hh==0?1:hh==2?-1:0;dy=hh==1?1:hh==3?-1:0;}
void reset(){n=0;ok=false;inSeg=false;started=false;rough=false;h=1;prev=0;nx=ny=0;startOff=0;segT=0;segPause=0;pauseAt=0;probeT=0;visit=0;msPerMm=0;nodes=0;}
// Toa do vat: o (nodeX,nodeY) huong hh, thanh do line da di 'barMm' tu giao lo; vat o ben side (0 trai, 1 phai) cach cam bien distMm
inline void place(int32_t bx,int32_t by,uint8_t hh,float barMm,int8_t side,uint16_t distMm,int32_t& ox,int32_t& oy){
  int32_t dx,dy;dirOf(hh,dx,dy);
  float along=barMm-(float)BAR_TO_TOF_MM,lat=(float)(TOF_SIDE_MM+distMm+OBJ_R_MM)*(side==0?1.0f:-1.0f);   // trai = +90 do
  ox=bx+(int32_t)lroundf(dx*along-dy*lat);oy=by+(int32_t)lroundf(dy*along+dx*lat);
}
void finalize(Item& it,float mpm){
  place(it.nx,it.ny,it.h,(float)it.startOff+(float)it.tRel/mpm,it.side,it.dist,it.x,it.y);it.fin=true;
}
// Goi SAU moi nav.update (st = nav.state, t = dong ho Navigator).
void observe(uint8_t st,uint32_t t){
  if(!on||st==prev)return;
  if(prev==Drive::ALIGN_PAUSE)segPause+=(t-pauseAt)+RESTART_MS;   // xe dung yen: khong tinh vao quang duong
  if(st==Drive::ALIGN_PAUSE){pauseAt=t;prev=st;return;}
  if(st==Drive::PROBE){                    // nhan giao lo
    probeT=t;
    if(!started){started=true;ok=true;nx=ny=0;++nodes;}   // giao lo dau tien = goc toa do
    else if(ok&&inSeg){
      float segLen=(float)(GRID_MM-startOff),mpm=(float)((int32_t)(t-segT)-(int32_t)segPause)/segLen;
      if(!rough&&mpm>0){
        if(msPerMm>0&&fabsf(mpm/msPerMm-1.0f)>SEG_TOL){ok=false;++lost;}   // co the da lo / thua 1 giao lo
        else msPerMm=msPerMm>0?msPerMm*0.6f+mpm*0.4f:mpm;
      }
      for(uint8_t i=0;i<n;i++)if(!items[i].fin&&items[i].visit==visit){
        if(ok&&!rough&&mpm>0)finalize(items[i],mpm);else{items[i]=items[--n];--i;}   // doan khong chac: bo
      }
      if(ok){int32_t dx,dy;dirOf(h,dx,dy);nx+=dx*GRID_MM;ny+=dy*GRID_MM;++nodes;}
    }
    inSeg=false;
  }else if(st==Drive::FOLLOW&&(prev==Drive::PROBE||prev==Drive::TURN_LEFT||prev==Drive::TURN_RIGHT)){   // bat dau doan moi
    if(prev==Drive::TURN_LEFT)h=(h+1)&3;else if(prev==Drive::TURN_RIGHT)h=(h+3)&3;
    if(started){inSeg=true;segT=t;segPause=0;startOff=prev==Drive::PROBE?START_STRAIGHT_MM:START_TURN_MM;rough=false;++visit;}
  }else if(st==Drive::SEARCH)rough=true;   // mat line giua doan: thoi gian doan nay khong dung de do toc do
  prev=st;
}
inline bool ready(){return on&&ok&&inSeg;}
// Vi tri (uoc) cua cum vua qua: tc = dong ho Navigator luc tam cum ngang cam bien hong
bool locate(uint32_t tc,int8_t side,uint16_t distMm,int32_t& ox,int32_t& oy){
  float mpm=msPerMm>0?msPerMm:defaultMsPerMm();
  lastAtNode=false;
  if(on&&ok&&started&&!inSeg&&prev==Drive::PROBE){   // v6.17a: dang dung o giao lo (Navigator dong bang luc PROBE): tinh tu tam giao lo
    lastAtNode=true;place(nx,ny,h,(float)JUNC_BAR_MM+(float)(int32_t)(tc-probeT)/mpm,side,distMm,ox,oy);return true;}
  if(!ready())return false;
  place(nx,ny,h,(float)startOff+(float)((int32_t)(tc-segT)-(int32_t)segPause)/mpm,side,distMm,ox,oy);return true;
}
// Vat da kiem o lan di KHAC gan (x,y)? Tra ve kind (0 = chua).
// Cung huong line (song song): doc <= MATCH_MM, ngang <= LAT_MATCH_MM. Vuong goc (thay tu 2 line khac nhau): <= MATCH_MM ca 2 truc.
uint8_t known(int32_t x,int32_t y){
  float best=2.0f;int64_t near=-1;uint8_t k=0;
  for(uint8_t i=0;i<n;i++){const Item& it=items[i];if(!it.fin)continue;
    if(it.fz?(fzNow&&it.fz==fzNow):(inSeg&&it.visit==visit))continue;   // cung lan di / cung lan dung o giao lo: 2 cum gan nhau van dung du
    int64_t dx=it.x-x,dy=it.y-y,d=dx*dx+dy*dy;if(near<0||d<near)near=d;
    float ax=(float)(dx<0?-dx:dx),ay=(float)(dy<0?-dy:dy),along,lat;
    if((it.h&1)==(h&1)){along=(it.h&1)?ay:ax;lat=(it.h&1)?ax:ay;}else{along=ax;lat=ay;}   // h le = line doc (truc y)
    float sc=((it.h&1)==(h&1))?fmaxf(along/(float)MATCH_MM,lat/(float)LAT_MATCH_MM):fmaxf(along,lat)/(float)MATCH_MM;
    if(sc<=1.0f&&sc<best){best=sc;k=it.kind;}}
  lastMatch=near<0?-1:(int32_t)sqrtf((float)near);
  return k;
}
// Ghi vat vua kiem (goi khi co ket qua). Chot toa do khi het doan (luc do moi biet toc do that cua doan).
// vis = luot (visit) luc locate(); xe da qua giao lo trong luc phanh / kiem -> dung toa do uoc (ox,oy) luc locate.
void remember(uint32_t tc,int8_t side,uint16_t distMm,uint8_t kind,uint8_t count,uint16_t vis,int32_t ox,int32_t oy,bool atNode=false){
  if(!on||!ok||n>=MAX_ITEMS)return;
  Item& it=items[n];it.kind=kind;it.count=count;it.dist=distMm;it.side=side;it.nx=nx;it.ny=ny;it.h=h;it.startOff=startOff;
  it.fz=0;
  if(atNode){it.visit=vis;it.fin=true;it.tRel=0;it.x=ox;it.y=oy;it.fz=fzNow?fzNow:0xFFFF;}   // v6.17a: tim thay luc dung o giao lo
  else if(inSeg&&vis==visit){it.visit=visit;it.fin=false;it.tRel=(int32_t)(tc-segT)-(int32_t)segPause;it.x=it.y=0;}
  else{it.visit=vis;it.fin=true;it.tRel=0;it.x=ox;it.y=oy;}
  ++n;
}
inline uint16_t curVisit(){return visit;}
// v6.17a: dang o giao lo (vua PROBE), chay thang them mm nua co con trong san khong (khong biet vi tri -> true)
bool forwardInside(int32_t mm){
  if(!on||!ok||!started)return true;
  int32_t dx,dy;dirOf(h,dx,dy);int32_t x=nx+dx*mm,y=ny+dy*mm;
  return x>=FIELD_X_MIN&&x<=FIELD_X_MAX&&y>=FIELD_Y_MIN&&y<=FIELD_Y_MAX;
}
uint8_t count(uint8_t kind){uint8_t c=0;for(uint8_t i=0;i<n;i++)if(items[i].kind==kind)++c;return c;}
}
