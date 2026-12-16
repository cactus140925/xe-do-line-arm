#pragma once
// v6.19: SAN CO HANG RAO cach line vong ngoai ~20 cm (chi dung khi chay LO TRINH = sa ban co dinh, "Uu tien tai giao lo" = 4).
//  1. QUAT O MEP SAN: giao lo / goc ma chay thang la ra hang rao (goc san, giao lo chu T giua canh di vao tu truc giua)
//     -> Navigator DUNG HAN, LUI cho toi khi thanh do line cham lai vach mep (toi da BACK_MS; vach toi / bong ngoai mep
//        da di qua thi lui qua no, dung o vach that), roi QUAT VONG CUNG: banh trong dung, banh ngoai chay toi khi bat line moi.
//     Truoc day: tham do + vong cung + quay ngay khi xe con dang chay -> dau xe vuot vach mep xa roi moi quay, dap hang rao.
//     Hinh hoc: thanh do line dung tren vach mep, quay quanh banh trong -> thanh do quet qua line moi o ~70-85 do (xe 2 banh
//     cach nhau ~28 cm, thanh do truoc truc ~16 cm). Quay tai cho (quanh giua truc) tu cho nay thi thanh do KHONG toi duoc line moi.
//  2. TAT CAM BIEN HONG PHIA HANG RAO khi xe dang chay tren canh vong ngoai: hang rao khong bi nhan la rac.
//     Ben trong san van nhan rac binh thuong. Khong chac vi tri -> KHONG tat ben nao (an toan: co the dung nham, khong bo sot rac).
// v6.19b (xe to, chi con 2-3 cm toi hang rao):
//  3. LUI THEM + VONG CUNG RONG: cham vach mep -> lui them EXTRA_MS doc line cu, vong cung banh trong VAN CHAY (INNER_PWM):
//     tam quay xa vao trong san, xe cat goc, duoi xe va dau xe vang ra it hon; thanh do cat line moi 2 lan, bat o lan 2
//     (gan thang hang); vuot ra ngoai thi tu khep vong. EXTRA_MS = 0 va INNER_PWM = 0: quat nhu 6.19.
//  4. BAM LECH VAO TRONG SHIFT_MM tren canh vong ngoai (biet vi tri, line manh): them khe ho voi hang rao ca luc chay thang.
// Vi tri xe: giong TrashMemo nhung KHONG dung thoi gian / toc do: moi lan Navigator vao PROBE = 1 nut luoi 150 cm, huong doi theo re.
// Toa do: goc = giao lo dau tien (giua canh duoi), y huong vao san. San: x -1500..1500, y 0..3000.
// Mat vi tri khi: nut ra ngoai san, thay "het line" o noi ban do bao line con tiep (hoac nguoc lai, tru 2 nut giua tren / duoi
// co doan line thoi ra ngoai: dinh hinh thoi, vach xuat phat). Lo trinh di vong nguoc chieu kim dong ho: goc khong duoc nhan
// (xe tu tim line va re) van giu dung phia hang rao (ben phai) cho toi nut ke tiep, o do se phat hien sai va bo.
#include <stdint.h>
#include "Navigation.h"

namespace FenceCfg {
constexpr bool EDGE_TURN=false;        // MAC DINH quat o mep san (web: bat/tat, luu Flash). v6.21e: TAT = re / quat y het v6.17 (thuat toan do line v6.17)
constexpr uint16_t BACK_MS=1500;       // MAC DINH lui TOI DA (thuong dung som hon: cham vach mep). Web 0..3000 ms; 0 = khong lui
constexpr int BACK_PWM=50;             // MAC DINH PWM lui (web 35..80)
constexpr uint16_t ARC_MS=4000;        // MAC DINH vong cung sau khi lui, toi da; het ma chua bat line -> quay tai cho. Web 0..6000 (v6.19b: 2000 -> 4000, vong rong cham hon)
constexpr uint16_t EXTRA_MS=1100;       // v6.19b: MAC DINH lui them sau khi cham vach mep (ms). Web 0..3000; 0 = nhu 6.19
constexpr uint8_t SHIFT_MM=0;          // v6.19b: MAC DINH bam line lech vao trong san (mm) tren canh vong ngoai khi biet vi tri. Web 0..15. v6.21e: 0 = bam giua line nhu v6.17
constexpr uint8_t INNER_PWM=44;        // v6.19b: MAC DINH PWM banh trong khi vong cung (banh ngoai = PWM quat). Web 0..80; 0 = banh trong dung (6.19)
constexpr bool MUTE_OUTER=true;        // MAC DINH tat cam bien hong phia hang rao tren canh vong ngoai (web)
constexpr bool IF_UNKNOWN=true;        // mat vi tri: van quat kieu mep san o moi cho "het line phia truoc" (san nay: chi co o mep san)
constexpr bool NO_EDGE_SCAN=true;      // khong "quet giao lo" (v6.17a, chay thang khong bam line) doc canh vong ngoai: sat hang rao, de troi vao
constexpr int32_t GRID_MM=1500,X_MIN=-1500,X_MAX=1500,Y_MIN=0,Y_MAX=3000;
}

namespace Fence {
using namespace FenceCfg;
bool edgeOn=EDGE_TURN,muteOn=MUTE_OUTER;uint16_t backMs=BACK_MS,arcMs=ARC_MS,extraMs=EXTRA_MS;int backPwm=BACK_PWM,innerPwm=INNER_PWM,shiftMm=SHIFT_MM;   // gia tri dang dung (web)
bool started=false,ok=false,inSeg=false;uint8_t h=1,prev=0;int32_t nx=0,ny=0;
uint32_t lost=0,nodes=0,mutedSamples[2]={0,0};
inline void dirOf(uint8_t hh,int32_t& dx,int32_t& dy){dx=hh==0?1:hh==2?-1:0;dy=hh==1?1:hh==3?-1:0;}
inline bool inside(int32_t x,int32_t y){return x>=X_MIN&&x<=X_MAX&&y>=Y_MIN&&y<=Y_MAX;}
void reset(){started=ok=inSeg=false;h=1;prev=0;nx=ny=0;nodes=0;}
inline bool known(){return started&&ok;}
// Dang o nut (vua PROBE): chay thang 1 o luoi co ra ngoai san khong
inline bool aheadOutside(){int32_t dx,dy;dirOf(h,dx,dy);return !inside(nx+dx*GRID_MM,ny+dy*GRID_MM);}
// Navigator co nen quat kieu mep san o giao lo dang tham do (dat vao nav.fenceAhead truoc moi lan update)
inline bool fenceAhead(bool route){return route&&edgeOn&&(known()?aheadOutside():IF_UNKNOWN);}
// Ben cam bien hong (0 trai, 1 phai) dang nhin ra hang rao; -1 = khong tren canh vong ngoai / khong chac
int8_t outerSide(){
  if(!known())return -1;
  int32_t ox=0,oy=0;
  if(h&1){if(nx==X_MIN)ox=-1;else if(nx==X_MAX)ox=1;else return -1;}   // line doc x = nx
  else{if(ny==Y_MIN)oy=-1;else if(ny==Y_MAX)oy=1;else return -1;}      // line ngang y = ny
  int32_t dx,dy;dirOf(h,dx,dy);
  return (-dy*ox+dx*oy)>0?0:1;   // phap tuyen trai cua huong chay = (-dy, dx)
}
// v6.19b: vi tri line mong muon cho PID (Navigator::biasPos): hang rao ben phai -> xe lech trai -> line nam lech PHAI (+)
inline int bias(bool route){if(!route||!shiftMm)return 0;int8_t o=outerSide();if(o<0)return 0;int b=(int)lroundf(shiftMm*1000.0f/LineGeometry::PITCH_MM);return o==1?b:-b;}
// PiLink hoi: co bo qua so do cam bien hong ben s khong (dang chay lo trinh, tat phia hang rao)
inline bool muted(int s,bool route){return route&&muteOn&&s>=0&&s<2&&s==outerSide();}
inline void countMuted(int s){if(mutedSamples[s]<0xFFFFFFFFUL)++mutedSamples[s];}
// Chep cai dat web vao Navigator (goi sau applyPid / nap Flash / luu)
inline void apply(Drive::Navigator& n){n.cfg.edgeOn=edgeOn;n.cfg.edgeBackMs=backMs;n.cfg.edgeBackRPM=backPwm;n.cfg.edgeArcMs=arcMs;n.cfg.edgeExtraMs=extraMs;n.cfg.edgeInnerRPM=innerPwm;}
// Goi SAU moi nav.update. opts = nav.lastOpts (bit 1 = trai, 2 = thang, 4 = phai) cua giao lo vua quyet dinh.
void observe(uint8_t st,uint32_t t,uint8_t opts){
  if(st==prev)return;
  if(st==Drive::PROBE){
    if(!started){started=true;ok=true;nx=ny=0;++nodes;}
    else if(ok&&inSeg){int32_t dx,dy;dirOf(h,dx,dy);nx+=dx*GRID_MM;ny+=dy*GRID_MM;++nodes;if(!inside(nx,ny)){ok=false;++lost;}}
    inSeg=false;
  }else if(prev==Drive::PROBE&&(st==Drive::FOLLOW||st==Drive::TURN_LEFT||st==Drive::TURN_RIGHT)){
    // Ban do: line con tiep phia truoc ma xe thay HET line -> sai vi tri (bo lo / thua 1 giao lo)
    bool out=aheadOutside();
    if(ok&&started&&(((opts&2)==0)!=out)&&!(out&&nx==0)){ok=false;++lost;}   // nx==0: doan thoi ra ngoai o giua tren / duoi
  }
  if(st==Drive::FOLLOW&&(prev==Drive::PROBE||prev==Drive::TURN_LEFT||prev==Drive::TURN_RIGHT)){   // bat dau doan moi
    if(prev==Drive::TURN_LEFT)h=(h+1)&3;else if(prev==Drive::TURN_RIGHT)h=(h+3)&3;
    if(started)inSeg=true;
  }
  prev=st;
}
}
