#pragma once
// v6.13a: "GOC SAT MEP SAN".
// Ngoai mep san thuong co mot vach toi (bong cua mep tham, bang dinh, vien in, khe san). Khi le san hep,
// xe re o GOC VUONG se cham vach do (thanh cam bien vot ra ngoai 5-9 cm) roi bam theo no.
// Cach lam: KHONG doi Navigator / PID. Chi LOC mau cam bien dua vao Navigator trong "vung goc":
//   - tu luc nhan GOC VUONG (2 mat giua da trang, chua re) cho toi khi da bam lai line moi on dinh (~0,3 s),
//   - mot vach MOI xuat hien chi o 3 mat phia NGOAI (phia nguoc chieu re / chieu quay) = vach ngoai san -> bo qua,
//   - trong luc tham do o goc (line da het), moi vach moi xuat hien phia truoc deu la vach ngoai.
// Line that luon di vao tu phia TRONG (phia dang quay ve), nen khong bi anh huong.
#include <stdint.h>
#include <stdlib.h>
#include "Navigation.h"

namespace EdgeCfg {
constexpr bool ENABLED=true;            // false = tat han (y nhu v6.13)
constexpr bool TEE_TOO=false;           // (thu nghiem) ap dung ca khi RE o giao lo T/+ — mo phong cho thay anh huong giao lo trong san, nen TAT
constexpr uint8_t OUTER_EYES=3;         // vach moi chi nam trong 3 mat phia ngoai -> vach ngoai san
constexpr uint8_t CALM_SAMPLES=30;      // line manh, gan giua lien tiep 30 mau (~0,3 s) -> het vung goc
constexpr uint32_t FOLLOW_MAX_MS=2500;  // da bam line lai ma chua on dinh: toi da 2,5 s thi het vung
constexpr uint32_t CORNER_RECENT_MS=300;// mat line <= 300 ms sau hinh "goc 1 ben" (goc khong duoc phan loai) -> cung la vung goc
}

namespace EdgeGuard {
enum Phase : uint8_t { OFF=0, PROBE=1, TURN=2, FOLLOW=3 };
Phase phase=OFF;
int8_t dir=0;                 // chieu re o goc: -1 trai, +1 phai
uint32_t since=0;
uint8_t calm=0,prevMask=0,foreignMask=0,prevState=0;
bool cornerSeen=false;uint32_t cornerAt=0;
uint32_t zones=0,rejects=0;   // chan doan (SNAP): so vung goc, so mau da bo vach ngoai
uint16_t den[8]={};
bool on=EdgeCfg::ENABLED;     // bat/tat luc chay (mac dinh theo EdgeCfg::ENABLED)
bool TEE_TOO=EdgeCfg::TEE_TOO;

inline uint8_t bits(uint8_t m){uint8_t n=0;while(m){n+=m&1;m>>=1;}return n;}
inline uint8_t grow(uint8_t m){return (uint8_t)(m|(m<<1)|(m>>1));}
inline uint8_t groupsOf(uint8_t m){uint8_t g=0;bool p=false;for(int i=0;i<8;i++){bool b=m&(1U<<i);if(b&&!p)++g;p=b;}return g;}
void reset(){phase=OFF;dir=0;calm=0;prevMask=foreignMask=0;prevState=0;cornerSeen=false;}
bool active(){return on&&phase!=OFF;}

// Tinh lai mask / vi tri / found giong het LineProcessor.
inline void estimate(const uint16_t d[8],uint8_t& mask,int& position,bool& found){
  int32_t weighted=0;uint16_t sum=0,peak=0;mask=0;
  for(uint8_t i=0;i<8;i++){if(d[i]>peak)peak=d[i];if(d[i]>=500)mask|=1U<<i;int w=d[i]>150?d[i]-150:0;sum+=w;weighted+=w*((int)i*1000-3500);}
  found=peak>=500&&sum>=500;position=sum?(int)(weighted/sum):0;
}

// Goi TRUOC nav.update. Tra ve true neu da sua mau (s.darkness tro toi EdgeGuard::den).
bool filter(Drive::Sample& s,const uint16_t raw[8],uint8_t rawMask,const Drive::Navigator& nav){
  if(!active()||nav.edgeStage||nav.edgeWide){prevMask=rawMask;foreignMask=0;return false;}   // v6.19b: vong cung rong sau khi lui them: line moi vao tu phia NGOAI cua thanh do (dung), khong loc   // v6.19: dang dung / lui truoc khi quat o mep san: Navigator can thay vach that
  // phia "ngoai": PROBE -> moi vach moi deu la ngoai; dang quay -> nguoc chieu quay; dang bam line -> nguoc chieu re
  int8_t p=dir;
  if(phase==TURN){if(nav.left<nav.right)p=-1;else if(nav.left>nav.right)p=1;}
  uint8_t outer=p<0?(uint8_t)(0xFF<<(8-EdgeCfg::OUTER_EYES)):(uint8_t)(0xFF>>(8-EdgeCfg::OUTER_EYES));
  uint8_t prevLegit=prevMask&~foreignMask,newForeign=0,legit=0;
  for(int i=0;i<8;i++){
    if(!(rawMask&(1U<<i)))continue;
    int lo=i;while(i<7&&(rawMask&(1U<<(i+1))))++i;
    uint8_t blob=(uint8_t)(((1U<<(i-lo+1))-1U)<<lo);
    bool wasLegit=grow(prevLegit)&blob,wasForeign=grow(foreignMask)&blob;
    bool foreign;
    if(wasLegit)foreign=false;                       // vach dang theo (ke ca khi nhap voi vach ngoai)
    else if(wasForeign)foreign=true;                 // vach ngoai van con
    else foreign=phase==PROBE||(p!=0&&!(blob&~outer));   // vach MOI: o goc dang tham do, hoac chi o phia ngoai
    if(foreign)newForeign|=blob;else legit|=blob;
  }
  prevMask=rawMask;foreignMask=newForeign;
  // Co line that: chi tinh vi tri tu line that (+1 mat vien mo) - vien mo duoi nguong cua vach ngoai
  // dang tien lai gan cung khong duoc keo lech vi tri. Chi co vach ngoai: xoa no (+ vien mo).
  uint8_t keep=legit?grow(legit):(uint8_t)~grow(newForeign);
  bool changed=false;
  for(int i=0;i<8;i++){den[i]=(keep&(1U<<i))?raw[i]:0;if(den[i]!=raw[i]&&raw[i]>150)changed=true;}
  if(!changed)return false;
  estimate(den,s.mask,s.position,s.found);s.darkness=den;if(newForeign)++rejects;
  return true;
}

// Goi SAU nav.update (rawMask: mask that cua mau vua dung, s: mau da dua vao Navigator).
void observe(const Drive::Navigator& nav,uint8_t rawMask,const Drive::Sample& s,uint32_t now){
  if(!on){phase=OFF;return;}
  uint8_t st=(uint8_t)nav.state;
  if(st==Drive::FOLLOW){   // hinh "goc 1 ben": dai den lien >=4 mat, cham 1 mep, chua mat giua
    bool one=groupsOf(rawMask)==1&&bits(rawMask)>=4&&(rawMask&0x18)&&((rawMask&0x01)!=0)!=((rawMask&0x80)!=0);
    if(one){cornerSeen=true;cornerAt=now;}
  }
  if(st!=prevState){
    if(st==Drive::PROBE){
      // goc 1 ben ma 2 mat giua da trang (line khong di thang tiep; vet line moi o mep phia re van duoc giu)
      // T / + (ca 8 mat den): vach ngang dang duoi thanh = line that; line di thang (neu co) noi lien voi no.
      // Vach MOI hien ra phia truoc trong luc tham do = vach ngoai san (giao lo T nam tren canh san).
      bool corner=nav.lastClass==3&&!(rawMask&0x18),tee=TEE_TOO&&(nav.lastClass==1||nav.lastClass==4);
      if(corner||tee){phase=PROBE;dir=0;since=now;calm=0;foreignMask=0;prevMask=rawMask;++zones;}
      else phase=OFF;
    }else if(st==Drive::TURN_LEFT||st==Drive::TURN_RIGHT){
      if(phase==PROBE){phase=TURN;dir=st==Drive::TURN_LEFT?-1:1;}else phase=OFF;
    }else if(st==Drive::SEARCH){
      if(phase==FOLLOW||phase==TURN)phase=TURN;
      else if(cornerSeen&&now-cornerAt<=EdgeCfg::CORNER_RECENT_MS){phase=TURN;dir=nav.left<nav.right?-1:1;since=now;foreignMask=0;++zones;}
      else phase=OFF;
    }else if(st==Drive::FOLLOW){
      if(phase==TURN){phase=FOLLOW;since=now;calm=0;}else if(phase==PROBE)phase=OFF;
    }else phase=OFF;      // FINISH / FAILED / ALIGN_PAUSE
    prevState=st;
  }
  if(phase==FOLLOW){
    uint8_t n=bits(s.mask);
    if(s.found&&n>=1&&n<=3&&groupsOf(s.mask)==1&&abs(s.position)<=800){if(++calm>=EdgeCfg::CALM_SAMPLES)phase=OFF;}else calm=0;
    if(now-since>=EdgeCfg::FOLLOW_MAX_MS)phase=OFF;
  }
}
}
