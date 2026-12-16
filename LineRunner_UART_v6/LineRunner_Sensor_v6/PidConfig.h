#pragma once
#include <stdint.h>
#include <math.h>
namespace Settings {
// v6.25: THANG PWM = 0..255 (255 = 100 % dien ap pin). Truoc 6.25 bo motor chan o 100 (= 39 %).
constexpr float PWM_TOP=255,KP_MAX=100;
struct Pid {float kp=26,ki=0.15f,kd=2.8f,base=88,maximum=255;uint32_t leftAtT=1;float probe=60,turn=70;uint32_t junctionPolicy=4,arcMs=400,finishMs=450;}; // v6.24: bo PID nay = VONG 2 (+ cac o dung chung: Ki, max, giao lo, re, vong cung, chay them)
// v6.24: VONG 1 (tu dong) dung nen / Kp / Kd RIENG (nhanh hon), con lai lay tu Pid. Web: "Toc do VONG 1", USB: @id SPEED <nen> <Kp> <Kd>.
struct Speed1 {float base=120,kp=44,kd=3.0f;};   // v6.25: 95 -> 120 (47 % dien ap; thang 37 %)
// Cach chinh (v6.23): lech line ~ Kp x sai so; xe nhanh hon k lan -> Kp ~ x toc do (phan PWM tren nguong keo 32); Kd ~ giu + bu tre motor.
// Bang da thu tren mo phong (CHUA thu xe that), Kp ~ x (nen - 32), Kd giu ~3: nen 70: Kp 18 Kd 2.0 | 88: 26 / 2.8 (VONG 2) | 95: 29 / 3.0 | 110: 38 / 3.0
//   | 120: 44 / 3.0 (VONG 1) | 130: 46 / 3.0 | 140: 48 / 3.0 | 160: 52 / 3.0 (mo phong: sot rac tang, lech line nhieu hon)
// Ban ghi Flash cu dung DUNG mac dinh cu -> tu doi sang mac dinh moi; da tu chinh tren web -> giu nguyen + web canh bao.
constexpr float OLD_BASE=70,OLD_KP=18,OLD_KD=2.0f;      // mac dinh 6.9d..6.22
constexpr float OLD23_BASE=85,OLD23_KP=24,OLD23_KD=2.6f; // mac dinh 6.23
constexpr float OLD24_R1_BASE=95,OLD24_R1_KP=29,OLD24_R1_KD=3.0f;   // mac dinh vong 1 cua 6.24
constexpr float KD_MAX=5;   // v6.24: 3 -> 5 (con cho tang Kd khi chay nhanh)
// v6.9b: hai o cuoi (truoc la diamondMode/advanceMs da bo) nay la:
//   arcMs    = vong cung dau luot quat o GOC VUONG 1 loi (banh trong dung, banh ngoai chay) roi moi quay tai cho, 0..2000 ms;
//              giao lo tu 2 loi tro len quat y nhu v6.9 (vong cung 100 ms)
//   finishMs = chay them sau khi toi goc/giao lo dich (lenh F) roi dung, 0..3000 ms (0 = dung ngay)
// Cung kich thuoc nen Flash cu van doc duoc; schema 8/9 (o cu = 0) nap gia tri mac dinh.
struct Stored {uint32_t magic=0x4C525036,schema=13;Pid pid;uint16_t crc=0,reserved=0;};   // v6.23: schema 11 (cung kich thuoc); 8..10 doc duoc + doi toc do
struct PidV7 {float kp,ki,kd,base,maximum;uint32_t leftAtT;float probe,turn;};
struct StoredV7 {uint32_t magic,schema;PidV7 pid;uint16_t crc,reserved;};
struct PidV6 {float kp,ki,kd,base,maximum;uint32_t leftAtT;};
struct StoredV6 {uint32_t magic,schema;PidV6 pid;uint16_t crc,reserved;};
static_assert(sizeof(Stored)==56&&sizeof(StoredV7)==44&&sizeof(StoredV6)==36,"PID NVS layouts");
// v6.23: ban ghi tu firmware cu: dung bo mac dinh cu -> nang len mac dinh moi (giu ki, max, probe, turn, lo trinh, arc, finish). Tra ve true neu da doi.
// v6.24: schema < 11 va = mac dinh 6.22 (70/18/2), hoac schema < 12 va = mac dinh 6.23 (85/24/2.6) -> mac dinh 6.24.
inline bool isSet(const Pid& p,float b,float kp,float kd){return p.base==b&&fabsf(p.kp-kp)<=1e-3f&&fabsf(p.kd-kd)<=1e-3f;}
inline bool speedUp(Pid& p,uint32_t schema){
  if(!((schema<11&&isSet(p,OLD_BASE,OLD_KP,OLD_KD))||(schema<12&&isSet(p,OLD23_BASE,OLD23_KP,OLD23_KD))))return false;
  Pid d;p.base=fminf(d.base,p.maximum);p.kp=d.kp;p.kd=d.kd;return true;
}
// v6.25: ban ghi cu (schema < 13) co PWM toi da = 100 (tran cu cua bo motor) -> nang len 255 de nen VONG 1 khong bi kep.
inline bool liftTop(Pid& p,uint32_t schema){if(schema<13&&p.maximum==100){p.maximum=PWM_TOP;return true;}return false;}
inline bool valid1(const Speed1& s){return isfinite(s.base)&&s.base>=20&&s.base<=PWM_TOP&&s.base==floorf(s.base)&&isfinite(s.kp)&&s.kp>=0&&s.kp<=KP_MAX&&isfinite(s.kd)&&s.kd>=0&&s.kd<=KD_MAX;}
inline bool valid(const Pid& p){
  return isfinite(p.kp)&&p.kp>=0&&p.kp<=KP_MAX&&isfinite(p.ki)&&p.ki>=0&&p.ki<=10&&isfinite(p.kd)&&p.kd>=0&&p.kd<=KD_MAX&&
    isfinite(p.base)&&p.base>=20&&p.base<=p.maximum&&p.base==floorf(p.base)&&isfinite(p.maximum)&&p.maximum<=PWM_TOP&&p.maximum==floorf(p.maximum)&&p.leftAtT<=1&&
    isfinite(p.probe)&&p.probe>=20&&p.probe<=p.maximum&&p.probe==floorf(p.probe)&&isfinite(p.turn)&&p.turn>=20&&p.turn<=p.maximum&&p.turn==floorf(p.turn)&&
    p.junctionPolicy<=4&&p.arcMs<=2000&&p.finishMs<=3000;
}
}
