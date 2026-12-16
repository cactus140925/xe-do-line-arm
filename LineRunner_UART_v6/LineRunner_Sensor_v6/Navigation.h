#ifndef LINE_RUNNER_NAVIGATION_H
#define LINE_RUNNER_NAVIGATION_H
#include <stdint.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include "LinePID.h"
#include "LineGeometry.h"
#include "RoutePlan.h"

namespace Drive {
inline int limit(int v, int a, int b) { return v < a ? a : (v > b ? b : v); }
struct Sample {
  bool found = false;
  int position = 0;
  uint8_t mask = 0;
  uint16_t sequence=0;
  bool tagged=false;
  const uint16_t* darkness=nullptr;
};
enum State : uint8_t { FOLLOW=0, PROBE=1, TURN_LEFT=2, TURN_RIGHT=3, SEARCH=4, FAILED=5, ALIGN_PAUSE=6, FINISH=7 };
struct Settings {
  int cruise = 55;       // PWM chung moi ben; motor chi bu ti le va ramp.
  int maximum = 80;      // Gioi han PWM dat (v6.25: thang 0..255 = 0..100 % dien ap; truoc chan 100).
  int bendRPM = 40;
  int edgeRPM = 32;
  int probeRPM = 55;
  int turnRPM = 75;
  int searchRPM = 75;
  LinePIDConfig pid;     // Kp/Ki/Kd + filter/integral limits in LinePID.h.
  uint32_t deviationPauseMs = 0; // Fast response: no intentional stop. Optional >0.
  int deviationEnter = 1000, deviationExit = 450;
  uint32_t deviationConfirmMs = 60, deviationRearmMs = 300;
  uint32_t branchConfirmMs = 10, branchRearmMs = 60;
  uint32_t probeMinMs = 70, probeMaxMs = 350;
  uint32_t reacquireMs = 20; // Three fresh 10ms samples, never a mandatory full rotation.
  uint32_t turnArcMs = 100,searchArcMs = 80;
  uint32_t straightMuteMs = 1200; // v6.9d, chi che do lo trinh: di thang qua giao lo -> khong xet giao lo trong chung nay (giao lo that cach 1,5 m)
  uint32_t zoneHoldMs = 1500;   // v6.9d, chi che do lo trinh: thay dinh hinh thoi / vach / cung -> chay bang PWM qua giao lo them chung nay (0 = tat)
  uint32_t crossArcMs = 100;    // v6.9d: quat o GIAO LO (>= 2 loi) dung vong cung nhu v6.9; turnArcMs (web) chi cho goc vuong 1 loi
  uint32_t turnMaxMs = 4500, searchMaxMs = 3000;
  uint8_t junctionPolicy=3; // 0 straight, 1 left, 2 right, 3 side first, 4 theo lo trinh RoutePlan.h.
  bool leftAtT = true;   // Quy tac giao lo chung khi khong theo lo trinh.
  // ---- v6.9: T/+ = CA 8 MAT BAO HOA cung luc; dinh hinh thoi khong bao gio bao hoa toan phan va co khe ----
  uint16_t satLevel = 900;      // mat >= muc nay = "den 100%"
  uint8_t satFrames = 2;        // so mau moi lien tiep bao hoa -> chot giao lo ngay giua vach
  uint16_t whiteLevel = 350;    // goc vuong / nhanh 1 ben: phia kia phai sang hon muc nay
  uint16_t gapDip = 100;        // khe: mat sang (<500) thap hon CA HAI mat den ke ben it nhat muc nay
  uint8_t gapBothFrames = 2;    // khe o CA HAI ben cung luc >= so mau nay -> dinh hinh thoi
  uint8_t gapOneFrames = 6;     // khe 1 ben keo dai >= so mau nay -> dinh hinh thoi
  uint8_t growFrames = 3;       // dai den rong >=5 mat ma HAI MEP con trang >= so mau nay = net cheo dang toa
                                // (vach T thang chay het hang mat nen luon cham mep, toi da 1 mau do nhieu)
  uint8_t straightFrames = 3;   // PROBE: 3 mau lien tiep moi ket luan con/het duong thang (chong khung)
  uint32_t guardMaxMs = 700;    // re khi con duong thang: giu toi da 700ms cho toi khi line cu troi xa
  int guardShift = 1500;        // line cu troi >= 1.5 mat ve phia nguoc chieu re = xe da thuc su quay
  uint32_t wideRecoverMs = 400; // dang quay >= 400ms: nhan lai ca vung den lien <=6 mat chua A3/A4
                                // (cho cung luon nhap vao line: line + cung cung dan dung huong)
  uint32_t finishMs = 450;      // lo trinh 'F': chay thang them roi dung
  // ---- v6.19: QUAT O MEP SAN (phia truoc la hang rao, line het): DUNG -> LUI toi vach mep -> VONG CUNG. false = nhu v6.18 ----
  // edgeOn / edgeBackMs / edgeBackRPM / edgeArcMs: gia tri that chep tu FenceRing.h (web, Flash) qua Fence::apply().
  bool edgeOn = false;          // Navigator chi lam khi edgeOn VA nguoi goi bao fenceAhead VA khong con line thang
  uint32_t edgeStopMs = 500;    // phanh dung han truoc khi lui (xe nang / nhanh con troi)
  uint32_t edgeCoastMs = 250;   // 250 ms dau lenh lui xe van con troi TOI (motor doi chieu 80 ms + tang toc): vach gap luc nay la vach phia truoc
  uint32_t edgeBackMs = 1500;   // lui TOI DA (ms). Thanh do line cham lai vach mep -> thoi lui ngay (khong lui qua vach)
  int edgeBackRPM = 50;         // PWM lui
  uint32_t edgeSettleMs = 300;  // dung han sau khi lui roi moi quay (xe con troi lui them 1-3 cm)
  uint32_t edgeArcMs = 4000;    // vong cung toi da roi moi quay tai cho; 0 = quay tai cho ngay (v6.19b: 2000 -> 4000)
  uint32_t edgeNoCatchMs = 350; // dau luot quat: chua nhan line (line cu con duoi thanh)
  // ---- v6.19b: QUAT VONG RONG BAT DAU SOM (xe to, hang rao 20 cm) ----
  // Quay quanh banh trong dung yen (6.19) lam DUOI XE phia ngoai vang ra ~r^2/(2(14+nua rong)) va dau xe quet toi truoc
  // -> xe rong ~34 cm chi con 0..2 cm toi hang rao. Nay: cham vach mep -> LUI THEM edgeExtraMs doc line cu, roi vong cung
  // banh trong VAN CHAY TOI (edgeInnerRPM): tam quay nam trong san xa hon (R ~25-40 cm thay vi 14), xe cat goc vao trong,
  // vao line moi gan nhu tiep tuyen. edgeExtraMs = 0 va edgeInnerRPM = 0: y nhu 6.19.
  uint32_t edgeExtraMs = 1100;  // lui them sau khi thanh do cham lai vach mep (ms, PWM lui edgeBackRPM). Web 0..3000
  int edgeInnerRPM = 44;        // PWM banh TRONG trong vong cung mep san (0 = dung yen nhu 6.19). Web 0..80, < PWM quat
  long wideInnerMin = 300;      // line lech ve phia trong >= 0,3 mat = thanh do da vuot qua line moi (lan cat 1)
  uint32_t afterTurnMuteMs = 1800; // sau khi RE o giao lo: 1,8 s khong xet giao lo moi (van bam line).
                                // Tren sa ban, dinh hinh thoi cach giao lo 26-31 cm, giao lo that ke tiep >= 123 cm.
                                // Xe vua re con lech huong, cat qua dinh hinh thoi trong giong vach T. 0 = tat.

};
class Navigator {
  uint32_t entered = 0, candidateAt = 0, narrowAt = 0;
  uint32_t centerAt = 0, lostAt = 0;
  bool candidate = false, narrowSeen = false, centerSeen = false, lost = false;
  bool canDetect = true, sawLeft = false, sawRight = false;
  bool haveSequence=false;
  uint16_t observedSequence=0;
  uint8_t centerFrames=0;
  bool launchGuard=false; // Bounded motor take-up only when choosing a side from a live straight line.
  uint8_t branchFrames=0,edgeFrames=0;
  bool edgeCandidate=false;uint32_t edgeAt=0;
  int remembered = 1; // -1 left, +1 right; tie is changed by leftAtT.
  float filteredError = 0;
  bool pauseUsed=false, deviationCandidate=false, rearmCandidate=false;
  uint32_t deviationAt=0, rearmAt=0;
  // ---- v6.9: phan loai "dot" vung den rong (tu luc roi line manh toi khi ve lai line manh) ----
  bool ep=false,epAllDark=false,epDiamond=false,epOneL=false,epOneR=false,epGrow=false,epBothSeen=false;uint8_t epGrowCount=0;
  uint8_t baseHist[3]={0x18,0x18,0x18},baseMask=0x18,epBase=0x18;  // line manh 2 mau truoc dot = moc
  uint8_t epSatRun=0,epOneRun=0,epGapRun[2]={0,0},epBothRun=0,epMaxSatEyes=0,epSatMax=0,epGapMax[2]={0,0};
  uint16_t eyeMax[8]={},epFarL=0,epFarR=0;
  uint8_t straightRun=0,noStraightRun=0;
  uint32_t finishAt=0,muteUntil=0;bool diamondHold=false;uint8_t holdThin=0;
  uint32_t arcNow=100,zoneUntil=0;bool thinNow=false;
  uint32_t turnAt=0,fenceAt=0,fenceCatchAt=0;bool edgeArc=false,wideInner=false;float wideTrim=0;bool wideFell=false;   // v6.19b: dang vong cung mep san (banh trong chay edgeInnerRPM)   // v6.19: turnAt = luc bat dau QUAY that (= entered, tru quat o mep san: sau khi lui xong)
  // v6.19: dem vach toi thanh do line di qua SAU khi het line (vach toi / bong ngoai mep san) luc tham do + phanh,
  // de khi lui biet vach nao la line that: lui qua lai dung so vach do roi moi dung o vach ke tiep.
  uint8_t fenceMarks=0,fenceBackOff=0;bool fenceDark=false,fenceInit=false,extraDone=false;
  void fenceTrack(bool dark){if(!fenceInit){fenceInit=true;fenceDark=dark;fenceMarks=0;return;}if(dark&&!fenceDark&&fenceMarks<255)++fenceMarks;fenceDark=dark;}
  uint32_t arcExtra() const {return arcNow>cfg.crossArcMs?arcNow-cfg.crossArcMs:0;}   // giao lo: 0 -> thoi han y nhu v6.9
  void logJ(uint8_t opts,char c){if(histLen+2>48){memmove(hist,hist+2,histLen-2);histLen-=2;}hist[histLen++]=(char)('0'+opts);hist[histLen++]=c;hist[histLen]=0;}
  // Lo trinh: lenh ke tiep la F -> dung o giao lo/goc ke tiep HOAC noi het line (ke ca khi goc khong duoc phan loai).
  bool atFinish() const {return cfg.junctionPolicy==4&&ROUTE_PLAN[planIndex]=='F';}
  void startFinish(uint32_t now){logJ(0,'F');++planIndex;endEpisode();begin(FINISH,now);finishAt=now;left=right=cfg.probeRPM;}
  // Vung den lien (dot + doan giu sau dinh hinh thoi): chuoi pha KHE / BAO HOA, de nhan nga tu co cung tiep tuyen.
  uint8_t rgPhase=0,rgFlips=0,rgSatRun=0,rgGapAge[2]={9,9},rgGapRun[2]={0,0},rgThin=0;uint16_t rgMax[8]={};
  void rgReset(){rgPhase=rgFlips=rgSatRun=0;rgGapAge[0]=rgGapAge[1]=9;rgGapRun[0]=rgGapRun[1]=0;for(int i=0;i<8;i++)rgMax[i]=0;}
  static uint16_t dk(const Sample& s,int i){return s.darkness?s.darkness[i]:((s.mask&(1U<<i))?1000:0);}
  // Khe 1 ben: co mat SANG (<500) nam giua dai den chua A3/A4 va mot mat DEN phia ngoai,
  // va mat sang do thap hon CA HAI mat den ke ben it nhat gapDip (khong phai nhieu quanh nguong).
  bool gapSide(const Sample& s,int lo,int hi,bool leftSide) const {
    if(lo<0)return false;
    if(leftSide){
      for(int g=lo-1;g>=1;g--){uint16_t dg=dk(s,g);if(dg>=500)continue;
        int o=g-1;while(o>=0&&dk(s,o)<500)--o; if(o<0)return false;
        uint16_t a=dk(s,o),b=dk(s,g+1),m=a<b?a:b;return m>=dg+cfg.gapDip;}
    }else{
      for(int g=hi+1;g<=6;g++){uint16_t dg=dk(s,g);if(dg>=500)continue;
        int o=g+1;while(o<=7&&dk(s,o)<500)++o; if(o>7)return false;
        uint16_t a=dk(s,o),b=dk(s,g-1),m=a<b?a:b;return m>=dg+cfg.gapDip;}
    }
    return false;
  }
  void endEpisode(){ep=false;}
  // 0 = chua ket luan, 1 = T/+ (ca 8 mat bao hoa), 3 = goc vuong / nhanh 1 ben, 2 = dinh hinh thoi (bo qua)
  uint8_t classify(const Sample& s){
    if(!ep){
      ep=true;epAllDark=epDiamond=epOneL=epOneR=epGrow=epBothSeen=false;epGrowCount=0;epBase=baseMask?baseMask:0x18;epSatRun=epOneRun=epBothRun=epMaxSatEyes=epSatMax=0;
      epGapRun[0]=epGapRun[1]=epGapMax[0]=epGapMax[1]=0;epFarL=epFarR=0;for(int i=0;i<8;i++)eyeMax[i]=0;
    }
    uint8_t n=count(s.mask),sat=0;
    for(int i=0;i<8;i++){uint16_t d=dk(s,i);if(d>eyeMax[i])eyeMax[i]=d;if(d>=cfg.satLevel)++sat;}
    if(sat>epMaxSatEyes)epMaxSatEyes=sat;
    if(n==8)epAllDark=true;
    int lo=-1,hi=-1;
    if(s.mask&0x18){lo=(s.mask&0x08)?3:4;hi=(s.mask&0x10)?4:3;
      while(lo>0&&(s.mask&(1U<<(lo-1))))--lo;
      while(hi<7&&(s.mask&(1U<<(hi+1))))++hi;
    }
    // (1) T / + : CA 8 mat bao hoa cung luc, lien tiep satFrames mau.
    if(sat==8){if(epSatRun<255)++epSatRun;}else epSatRun=0;
    if(epSatRun>epSatMax)epSatMax=epSatRun;
    // (1b) Loang doi xung: dai lien chua A3/A4 rong RA CA HAI PHIA so voi line manh truoc do,
    //      ma A0 VA A7 con trang (goc vuong chi rong ve 1 phia nen khong tinh).
    int baseLo=0,baseHi=7;while(baseLo<7&&!(epBase&(1U<<baseLo)))++baseLo;while(baseHi>0&&!(epBase&(1U<<baseHi)))--baseHi;
    if(lo>=1&&hi<=6&&lo<baseLo&&hi>baseHi&&hi-lo+1>=5&&groups(s.mask)==1&&epGrowCount<255)++epGrowCount;
    if(epGrowCount>=cfg.growFrames)epGrow=true;
    lastGrow=epGrowCount;
    // (2) Khe (dinh hinh thoi): 2 ben cung luc, hoac 1 ben keo dai.
    bool g[2]={gapSide(s,lo,hi,true),gapSide(s,lo,hi,false)};
    for(int k=0;k<2;k++){if(g[k]){if(epGapRun[k]<255)++epGapRun[k];}else epGapRun[k]=0;if(epGapRun[k]>epGapMax[k])epGapMax[k]=epGapRun[k];}
    if(g[0]&&g[1]){if(epBothRun<255)++epBothRun;if(!epBothSeen)epBothSeen=true;}else epBothRun=0;
    if(epBothRun>=cfg.gapBothFrames||epGapRun[0]>=cfg.gapOneFrames||epGapRun[1]>=cfg.gapOneFrames)epDiamond=true;
    // Xe nhanh / cam bien nhoe: dau hieu ngan nhung DONG THOI hai ben (vach T xien thi khe ben truoc luc vao,
    // ben sau luc ra - khong bao gio trung luc).
    if(epBothSeen&&epGapMax[0]>=2&&epGapMax[1]>=2)epDiamond=true;
    if(epGrowCount>=2&&(epGapMax[0]>=2||epGapMax[1]>=2))epDiamond=true;
    // (3) Goc vuong / nhanh 1 ben: dai lien tu A3/A4 toi 1 mep, phia kia trang.
    bool oneL=false,oneR=false;
    if(lo>=0&&groups(s.mask)==1&&hi-lo+1>=4){
      bool farWhite=true;
      // Bo qua mat sat dai den (no thay phan nhoe cua chinh line dang di), chi xet cac mat xa hon.
      if(lo==0&&hi<=5){for(int i=hi+2;i<8;i++)if(dk(s,i)>=cfg.whiteLevel)farWhite=false;oneL=farWhite;}
      else if(hi==7&&lo>=2){for(int i=0;i<lo-1;i++)if(dk(s,i)>=cfg.whiteLevel)farWhite=false;oneR=farWhite;}
    }
    if(oneL)epOneL=true;
    if(oneR)epOneR=true;
    for(int i=6;i<8;i++)if(dk(s,i)>epFarR)epFarR=dk(s,i);   // 2 mat ngoai cung phia phai
    for(int i=0;i<2;i++)if(dk(s,i)>epFarL)epFarL=dk(s,i);   // 2 mat ngoai cung phia trai
    bool oneSat=false;
    if(oneL||oneR){uint8_t c=0;for(int i=lo;i<=hi;i++)if(dk(s,i)>=cfg.satLevel)++c;
      oneSat=c+1>=hi-lo+1&&dk(s,oneL?0:7)>=cfg.satLevel;}
    if(oneSat){if(epOneRun<255)++epOneRun;}else epOneRun=0;
    if(epOneRun>epSatMax)epSatMax=epOneRun;
    lastSat=epSatMax;lastPre=epMaxSatEyes;lastOrderL=(int8_t)(epGapMax[0]>99?99:epGapMax[0]);lastOrderR=(int8_t)(epGapMax[1]>99?99:epGapMax[1]);
    if(epSatRun>=cfg.satFrames&&!epGrow)return 1;  // bao hoa 8/8 ma khong loang doi xung truoc do -> T/+
    // Goc vuong / nhanh 1 ben KHONG chot giua chung: phia kia phai trang SUOT ca dot
    // (net cheo hinh thoi ben kia co the toi cham hon) -> chot o fallbackKind() khi dai den da qua.
    if(epDiamond)return 2;
    return 0;
  }
  // Ket thuc dot ma chua chot (xe xien nen 8 mat khong bao hoa CUNG LUC):
  // da co luc ca 8 mat den, tung mat deu tung bao hoa, va KHONG co khe -> van la T/+.
  uint8_t fallbackKind() const {
    if(epDiamond||epGrow)return 0;
    bool every=true;for(int i=0;i<8;i++)if(eyeMax[i]+100<cfg.satLevel)every=false;
    if(epAllDark&&every)return 1;
    if(epOneL&&eyeMax[0]+100>=cfg.satLevel&&epFarR<500)return 3;
    if(epOneR&&eyeMax[7]+100>=cfg.satLevel&&epFarL<500)return 3;
    return 0;
  }
  // Nga tu co 4 cung tiep tuyen (san chinh thuc, hinh "ngoi sao"): cung toa ra truoc vach ngang giong dinh hinh
  // thoi, nhung trong CUNG mot vung den co thu tu KHE -> BAO HOA -> KHE (hoac BAO HOA -> KHE -> BAO HOA):
  // khe giua line va cung, vach ngang thang lam ca 8 mat bao hoa, roi khe lai mo ra (cung phia sau).
  // Dinh hinh thoi chi doi pha 1 lan: dinh toa = bao hoa -> khe, dinh chum = khe -> bao hoa -> thu hep dan.
  bool crossInArcs(const Sample& s){
    bool all=s.mask==0xFF;uint8_t sat=0;
    for(int i=0;i<8;i++){uint16_t d=dk(s,i);if(d>=cfg.satLevel)++sat;rgMax[i]=all?(d>rgMax[i]?d:rgMax[i]):0;}
    if(sat==8){if(rgSatRun<255)++rgSatRun;}else rgSatRun=0;
    bool S=rgSatRun>=cfg.satFrames;
    if(!S&&all){S=true;for(int i=0;i<8;i++)if(rgMax[i]+100<cfg.satLevel)S=false;} // xe xien: moi mat deu da bao hoa trong luc ca 8 den
    int lo=-1,hi=-1;
    if(s.mask&0x18){lo=(s.mask&0x08)?3:4;hi=(s.mask&0x10)?4:3;while(lo>0&&(s.mask&(1U<<(lo-1))))--lo;while(hi<7&&(s.mask&(1U<<(hi+1))))++hi;}
    for(int k=0;k<2;k++){if(gapSide(s,lo,hi,k==0)){rgGapAge[k]=0;if(rgGapRun[k]<255)++rgGapRun[k];}else{if(rgGapAge[k]<9)++rgGapAge[k];rgGapRun[k]=0;}}
    // khe: 2 ben (lech nhau <=3 mau khi xe xien) hoac 1 ben >=2 mau lien (xe lech tam: khe ben kia bi line lap)
    bool G=(rgGapAge[0]==0&&rgGapAge[1]<=3)||(rgGapAge[1]==0&&rgGapAge[0]<=3)||rgGapRun[0]>=2||rgGapRun[1]>=2;
    uint8_t ph=S?2:(G?1:0);
    if(ph&&ph!=rgPhase){if(rgPhase&&rgFlips<255)++rgFlips;rgPhase=ph;}
    return rgFlips>=2;
  }
  void commitJunction(uint32_t now,uint8_t kind){
    if(atFinish()){lastClass=kind;++junctions;startFinish(now);return;}   // goc/giao lo dich: dung ngay, khong tham do
    lastClass=kind;fenceInit=false;
    // Nhanh trai/phai = mat mep da tung den gan bao hoa trong dot (khong tinh vet LDR tre).
    sawLeft=eyeMax[0]+100>=cfg.satLevel;sawRight=eyeMax[7]+100>=cfg.satLevel;
    choice=0;++junctions;endEpisode();
    begin(PROBE,now);left=right=cfg.probeRPM;
  }
  // Quyet dinh tai giao lo: theo lo trinh (policy 4) hoac uu tien chung.
  void decide(uint32_t now,bool straight,const Sample& s){
    int dir=route(straight);bool stop=false,used=false;
    uint8_t opts=(sawLeft?1:0)|(straight?2:0)|(sawRight?4:0);
    // Goc vuong (1 loi) dung vong cung dai (web); giao lo co tu 2 loi quat y nhu v6.9.
    arcNow=((sawLeft?1:0)+(sawRight?1:0)+(straight?1:0))<=1?cfg.turnArcMs:(cfg.turnArcMs<cfg.crossArcMs?cfg.turnArcMs:cfg.crossArcMs);
    if(cfg.junctionPolicy==4){
      char c=ROUTE_PLAN[planIndex];
      uint8_t options=(sawLeft?1:0)+(sawRight?1:0)+(straight?1:0);
      if(c=='F'||(c=='E'&&options>=2)){stop=true;++planIndex;}   // v6.13: E = dung o giao lo >=2 loi, bo qua goc
      else if(c&&c!='E'&&options>=2){                  // goc vuong (1 lua chon) khong tieu thu lenh
        ++planIndex;used=true;
        if(c=='L'&&sawLeft)dir=-1;else if(c=='R'&&sawRight)dir=1;else if(c=='S'&&straight)dir=0;
      }
    }
    if(stop){logJ(opts,'F');begin(FINISH,now);finishAt=now;left=right=cfg.probeRPM;return;}
    {char c=(dir==0&&straight)?'S':((dir?dir:remembered)<0?'L':'R');if(cfg.junctionPolicy==4&&!used)c=(char)(c-'A'+'a');logJ(opts,c);}
    lastOpts=opts;
    if(dir==0&&straight){choice=0;done(now);if(cfg.junctionPolicy==4)muteUntil=now+cfg.straightMuteMs;followPID(now,s);return;}
    chooseTurn(now,dir?dir:remembered,straight,cfg.edgeOn&&fenceAhead&&!straight);   // v6.19: phia truoc la hang rao -> dung, lui roi moi quay
  }
  static uint8_t count(uint8_t m) { uint8_t n=0; while(m){ n+=m&1; m>>=1; } return n; }
  static uint8_t groups(uint8_t mask){uint8_t result=0;bool prev=false;for(int i=0;i<8;i++){bool b=mask&(1U<<i);if(b&&!prev)++result;prev=b;}return result;}
  // Multiple separate bands are ambiguous. Follow the narrow central band while
  // it exists; do not average diagonal satellites into the steering error.
  bool centralBand(const Sample& s,Sample& out) const {
    if(!s.found)return false;
    for(int i=0;i<8;i++){
      if(!(s.mask&(1U<<i)))continue;
      int first=i;while(i<7&&(s.mask&(1U<<(i+1))))++i;
      uint8_t segment=(uint8_t)(((1U<<(i-first+1))-1U)<<first);
      if(!(segment&0x18)||i-first+1>4||(segment&0xC3))continue;
      out=s;out.mask=segment;int32_t sum=0,weighted=0;
      for(int j=first;j<=i;j++){int w=s.darkness?(s.darkness[j]>150?s.darkness[j]-150:0):1;sum+=w;weighted+=w*(j*1000-3500);}
      out.position=sum?weighted/sum:(first+i)*500-3500;return true;
    }
    return false;
  }
  int route(bool straight) const {
    if(cfg.junctionPolicy==0&&straight)return 0;
    // policy 4 het lenh: dung "re nhanh ben neu co" ben duoi.
    if(cfg.junctionPolicy==1){if(sawLeft)return -1;if(straight)return 0;if(sawRight)return 1;}
    if(cfg.junctionPolicy==2){if(sawRight)return 1;if(straight)return 0;if(sawLeft)return -1;}
    if(sawLeft||sawRight)return sawLeft&&!sawRight?-1:(!sawLeft&&sawRight?1:(cfg.leftAtT?-1:1));
    return straight?0:remembered;
  }
  void followPID(uint32_t now, const Sample& s) {
    trackingPosition=s.position;trackingValid=s.found;
    // v6.19b: tren canh vong ngoai (biet vi tri) bam line LECH vao trong san biasPos (line nam lech ve phia hang rao cua thanh do)
    // Chi khi line manh (<= 3 mat, 1 dai): vung den rong (giao lo, goc) van bam tam vung den nhu cu de khong lech huong luc tham do.
    int bp=(biasPos&&count(s.mask)<=3&&groups(s.mask)==1)?biasPos:0;biasUsed=bp;   // biasUsed: HomeReverse hoc lech motor theo vi tri - bp
    float input=LineGeometry::normalizedPosition(s.position-bp),a=fabsf(input);
    int cruise=(cfg.zoneHoldMs&&cfg.junctionPolicy==4&&(int32_t)(now-zoneUntil)<0)?limit(cfg.probeRPM,0,cfg.cruise):cfg.cruise;
    int base=cruise;
    if(a>0.3f){float mix=fminf(1.0f,(a-0.3f)/1.2f);base=(int)lroundf(cruise+(cfg.bendRPM-cruise)*mix);}
    if(a>2.2f)base=cfg.edgeRPM;
    if(count(s.mask)>=5)base=cfg.probeRPM;
    base=limit(base,0,limit(cruise,0,cfg.maximum));
    if(!linePID.update(now,input,cfg.pid,(float)base,count(s.mask)<=4,s.sequence,s.tagged))return;
    filteredError=linePID.filtered;
    int correction=(int)lroundf(linePID.u);
    // Keep slow cruise: outer wheel does not accelerate above base.
    left=base;right=base;
    if(correction<0)left=limit(base+correction,0,base);
    else right=limit(base-correction,0,base);
  }
  void begin(State next,uint32_t now){turnAt=fenceCatchAt=now;edgeStage=0;edgeArc=false;edgeWide=false;wideInner=false;wideTrim=0;thinNow=false;ep=false;rgReset();straightRun=noStraightRun=0;state=next;entered=now;centerSeen=false;centerFrames=0;linePID.reset();candidate=false;branchFrames=0;edgeCandidate=false;edgeFrames=0;deviationCandidate=false;rearmCandidate=false;trackingValid=false;launchGuard=false;}
  void done(uint32_t now){bool turned=state==TURN_LEFT||state==TURN_RIGHT;begin(FOLLOW,now);canDetect=false;narrowSeen=false;if(turned)muteUntil=now+cfg.afterTurnMuteMs;}
  bool recovered(uint32_t now,bool valid,bool newObservation,bool tagged){
    if(!valid){centerSeen=false;centerFrames=0;return false;}
    if(!centerSeen){centerSeen=true;centerAt=now;centerFrames=0;}
    if(newObservation&&centerFrames<255)++centerFrames;
    return newObservation&&now-centerAt>=cfg.reacquireMs&&(!tagged||centerFrames>=3);
  }
  void pivot(int direction,int rpm){left=direction<0?-rpm:rpm;right=-left;}
  void steerTurn(uint32_t now,int direction,int rpm){
    uint32_t arcMs=state==SEARCH?cfg.searchArcMs:arcNow;
    rpm=limit(rpm,0,cfg.maximum); // Heavy-vehicle turns may use more PWM than straight cruise.
    int inner=(edgeArc&&state!=SEARCH)?limit(cfg.edgeInnerRPM,0,rpm):0;   // v6.19b
    if(now-turnAt<arcMs){left=direction<0?inner:rpm;right=direction<0?rpm:inner;}
    else pivot(direction,rpm);
  }
  void chooseTurn(uint32_t now,int direction,bool oldCenter=false,bool edge=false){
    remembered=direction;choice=(int8_t)direction;begin(direction<0?TURN_LEFT:TURN_RIGHT,now);launchGuard=oldCenter;
    if(edge){edgeStage=1;fenceAt=now;++edgeTurns;left=right=0;extraDone=false;return;}   // v6.19: dung -> lui -> roi moi quay (edgeStep)
    steerTurn(now,direction,cfg.turnRPM);
  }
  // v6.19: quat o mep san. 1 = phanh dung, 2 = lui (thoi khi het edgeBackMs HOAC thanh do line cham lai vach), 3 = dung han.
  // Tra ve true khi con dang dung / lui (chua quay, KHONG nhan line). Xong: bat dau quat (vong cung edgeArcMs roi quay tai cho).
  bool edgeStep(uint32_t now,uint8_t raw,bool fresh){
    bool dark=raw!=0;
    if(edgeStage==1){left=right=0;if(fresh)fenceTrack(dark);if(now-fenceAt<cfg.edgeStopMs)return true;   // xe con troi toi: van dem vach
      edgeStage=cfg.edgeBackMs?2:3;fenceAt=now;fenceBackOff=0;if(edgeStage==3)fenceAt-=cfg.edgeSettleMs;
      else if(fenceInit&&fenceDark&&!fenceMarks){edgeStage=cfg.edgeExtraMs?4:3;++edgeTouches;}}   // dung ngay tren vach mep: khong lui toi vach (v6.19b: van lui them)
    if(edgeStage==2){
      bool touch=false;
      if(fresh&&fenceInit&&now-fenceAt<cfg.edgeCoastMs){   // chua chac xe da doi chieu: vach moi = phia truoc, ra khoi vach = coi nhu da lui qua no
        if(dark&&!fenceDark&&fenceMarks<255)++fenceMarks;else if(!dark&&fenceDark)++fenceBackOff;fenceDark=dark;}
      else if(fresh&&fenceInit){if(!dark&&fenceDark)++fenceBackOff;else if(dark&&!fenceDark&&fenceBackOff>=fenceMarks)touch=true;fenceDark=dark;}   // lui qua het vach ngoai -> vach tiep theo la line
      if(!touch&&now-fenceAt<cfg.edgeBackMs){left=right=-limit(cfg.edgeBackRPM,0,cfg.maximum);return true;}
      if(touch)++edgeTouches;edgeStage=(touch&&cfg.edgeExtraMs)?4:3;fenceAt=now;   // v6.19b: cham vach -> lui them; khong cham (het gio) -> khong biet o dau, khong lui them
    }
    if(edgeStage==4){   // v6.19b: lui them doc line cu de bat dau vong cung som (tam quay xa vao trong san)
      if(now-fenceAt<cfg.edgeExtraMs){left=right=-limit(cfg.edgeBackRPM,0,cfg.maximum);return true;}
      edgeStage=3;fenceAt=now;extraDone=true;
    }
    left=right=0;
    if(now-fenceAt<cfg.edgeSettleMs)return true;
    edgeStage=0;turnAt=now;arcNow=cfg.edgeArcMs;centerSeen=false;centerFrames=0;edgeArc=true;
    // v6.19b: da lui them -> thanh do dang nam tren LINE CU (doan vua di), giua thanh: chi nhan line sau khi line cu da troi
    // ra ngoai >= 1,5 mat ve phia ngoai cua (nguoc chieu re) hoac mat han (launchGuard, khong het gio trong luc vong cung).
    if(extraDone){launchGuard=true;edgeWide=true;wideInner=false;wideFell=false;wideTrim=0;++wideTurns;}extraDone=false;
    // Line CU (doan vua di) co the con duoi giua thanh luc bat dau quat (lui hoi qua vach mep): khong nhan line trong
    // edgeNoCatchMs dau (xe da quay ~10 do, line cu troi >= 2 mat). Line moi chi toi duoc giua thanh sau ~60-85 do.
    fenceCatchAt=now+cfg.edgeNoCatchMs;
    return false;
  }

 public:
  Settings cfg;
  LinePID linePID;
  State state=FOLLOW;
  int left=0,right=0;
  uint32_t junctions=0, deviationPauses=0;
  uint32_t diamonds=0;          // v6.9: so lan bo qua dinh hinh thoi
  uint8_t lastClass=0,lastSat=0,lastPre=0;int8_t lastOrderL=0,lastOrderR=0; // dot gan nhat: loai, mau bao hoa, so mat bao hoa max, khe trai/phai
  uint8_t planIndex=0;bool finished=false;uint8_t lastGrow=0;
  char hist[49]={0};uint8_t histLen=0;   // v6.9d: moi giao lo/goc 2 ky tu: loi thay (bit L=1 S=2 R=4) + lenh (HOA = buoc lo trinh, X = rac)
  // v6.9e: an toan de dung bao rac: dang bam line manh (khong o giua vach / dinh hinh thoi / tham do / quat)
  bool calmForPause() const {return state==FOLLOW&&!ep&&!diamondHold&&thinNow;}
  void markTrash(bool stopped){logJ(0,stopped?'X':'x');}
  int8_t choice=0;int trackingPosition=0;bool trackingValid=false;
  // v6.19: quat o mep san. fenceAhead: nguoi goi dat TRUOC update (giao lo dang tham do: chay thang la ra hang rao)
  int biasPos=0,biasUsed=0;   // v6.19b: nguoi goi dat truoc update: vi tri line mong muon (don vi mat x1000; + = line lech phai). 0 = giua
  bool edgeWide=false;   // v6.19b: dang vong cung RONG sau khi lui them (EdgeGuard khong loc: line moi vao tu phia ngoai cua thanh do)
  bool fenceAhead=false;uint8_t edgeStage=0,lastOpts=0;uint32_t edgeTurns=0,edgeTouches=0;
  uint32_t wideTurns=0,wideFallbacks=0;   // v6.19b chan doan: so lan vong cung rong / so lan het gio vong cung phai quay tai cho
  int16_t rawMask=-1;   // v6.19: mask THAT cua mau (truoc EdgeGuard loc); -1 = dung s.mask
  void reset(uint32_t now){
    choice=0;trackingPosition=0;trackingValid=false;launchGuard=false;ep=false;planIndex=0;finished=false;straightRun=noStraightRun=0;histLen=0;hist[0]=0;arcNow=cfg.crossArcMs;muteUntil=now;diamondHold=false;holdThin=0;rgReset();
    state=FOLLOW;left=right=0;entered=now;turnAt=now;edgeStage=0;edgeArc=edgeWide=extraDone=false;lastOpts=0;haveSequence=false;centerFrames=0;candidate=false;narrowSeen=false;
    centerSeen=false;lost=false;canDetect=true;branchFrames=edgeFrames=0;edgeCandidate=false;
    sawLeft=sawRight=false;remembered=cfg.leftAtT?-1:1;linePID.reset();filteredError=0;pauseUsed=false;deviationCandidate=false;rearmCandidate=false;
  }
  void update(uint32_t now,const Sample& s){
    bool newObservation=!s.tagged||!haveSequence||s.sequence!=observedSequence;
    if(newObservation){haveSequence=true;observedSequence=s.sequence;}
    uint8_t n=count(s.mask);
    // v6.19b: tham do sau khi bam lech (canh vong ngoai): line thang di tiep nam lech dung bang do lech -> tinh tu vi tri lech
    bool center=s.found&&(s.mask&0x18)&&abs(s.position-(state==PROBE?biasUsed:0))<=1200&&n>=1&&n<=4;
    bool narrow=s.found&&n>=1&&n<=4&&groups(s.mask)==1;
    bool leftEdge=s.mask&0x03,rightEdge=s.mask&0xC0;
    if(state==FAILED){left=right=0;return;}
    Sample track;bool islands=groups(s.mask)>1&&centralBand(s,track);
    bool split=leftEdge&&rightEdge&&!(s.mask&0x18);
    bool branch=!islands&&(split||(n>=6)||(n>=4&&(s.mask&0x18)&&(leftEdge||rightEdge)));
    if(branch||!narrow)center=false; // A centered centroid with an edge branch is not a straight-line recovery.
    if(state==FOLLOW){
      if(narrow&&!branch&&n<=3){if(!narrowSeen){narrowAt=now;narrowSeen=true;} // chi line manh <=3 mat moi mo lai
        if(newObservation&&now-narrowAt>=cfg.branchRearmMs&&(int32_t)(now-muteUntil)>=0)canDetect=true;
      }else narrowSeen=false;
      if(s.found){
        lost=false;
        if(cfg.zoneHoldMs&&newObservation&&(branch||islands||groups(s.mask)>1||n>=5))zoneUntil=now+cfg.zoneHoldMs;
        const Sample& steering=islands?track:s;
        if(abs(steering.position)>500)remembered=steering.position<0?-1:1;
        followPID(now,steering);
        // v6.9: phan loai CA DOT vung den rong theo bao hoa + khe, khong ket luan tu 2 mau.
        bool wide=branch||islands||groups(s.mask)>1||n>=4;
        bool thin=narrow&&n<=3&&!branch&&!islands;thinNow=thin;
        if(thin&&!ep&&newObservation){baseHist[2]=baseHist[1];baseHist[1]=baseHist[0];baseHist[0]=s.mask;baseMask=baseHist[2];}
        if(thin&&ep){uint8_t k=canDetect?fallbackKind():0;if(k)commitJunction(now,k);else endEpisode();}
        if(diamondHold&&newObservation){if(thin){if(++holdThin>=2)diamondHold=false;}else holdThin=0;}
        // Vung ket thuc khi line manh keo dai >= 8 mau (cung tiep tuyen R~150 lam mat ngoai nhat thoang 1-3 mau giua cung va vach)
        if(newObservation){if(thin){if(rgThin<255)++rgThin;if(rgThin>=8)rgReset();}else rgThin=0;if(!canDetect)rgReset();}
        if(state==FOLLOW&&canDetect&&!thin&&newObservation&&crossInArcs(s)){   // nga tu co cung: + that
          eyeMax[0]=eyeMax[7]=cfg.satLevel;diamondHold=false;rgReset();commitJunction(now,4);
        }
        if(state==FOLLOW&&canDetect&&!diamondHold&&(wide||ep)&&!thin&&newObservation){
          uint8_t kind=classify(s);
          // Hinh thoi: chi bo qua dot nay, cho >=2 mau line manh roi xet tiep (KHONG khoa 60ms nhu re xong):
          // o cung luon tiep tuyen (san chinh thuc) vach ngang giao lo toi chi ~2 cm sau khi cung roi hang mat.
          if(kind==2){lastClass=2;++diamonds;diamondHold=true;holdThin=0;endEpisode();}
          else if(kind)commitJunction(now,kind);
        }
        candidate=false;branchFrames=0;
        // A narrow edge alone does not declare a junction: assist with a forward arc,
        // and release on the first new non-edge sample instead of latching a pivot.
        bool edgeOnly=!branch&&narrow&&!(s.mask&0x18)&&(leftEdge!=rightEdge)&&abs(s.position)>=2200;
        if(state==FOLLOW&&edgeOnly){
          if(!edgeCandidate&&newObservation){edgeCandidate=true;edgeAt=now;edgeFrames=0;}
          if(newObservation&&edgeFrames<255)++edgeFrames;
          if(edgeCandidate&&edgeFrames>=2&&now-edgeAt>=cfg.branchConfirmMs){
            int power=limit(cfg.turnRPM,0,cfg.maximum);left=s.position>0?power:0;right=s.position<0?power:0;
          }
        }else{edgeCandidate=false;edgeFrames=0;}
        // Dung ngan co hysteresis, khong delay(), khong lam mat radio/watchdog.
        if(narrow&&abs(s.position)<=cfg.deviationExit){
          if(!rearmCandidate){rearmCandidate=true;rearmAt=now;}
          if(now-rearmAt>=cfg.deviationRearmMs)pauseUsed=false;
        }else rearmCandidate=false;
        if(!branch&&narrow&&!pauseUsed&&cfg.deviationPauseMs&&fabsf(filteredError)*1000>=cfg.deviationEnter){
          if(!deviationCandidate){deviationCandidate=true;deviationAt=now;}
          if(now-deviationAt>=cfg.deviationConfirmMs){
            pauseUsed=true;++deviationPauses;deviationCandidate=false;begin(ALIGN_PAUSE,now);left=right=0;
          }
        }else deviationCandidate=false;
      }else{
        candidate=false;branchFrames=0;edgeCandidate=false;edgeFrames=0;deviationCandidate=false;rearmCandidate=false;thinNow=false;
        // T cut: vach ngang da qua roi het line -> giao lo, khong phai mat line.
        rgReset();
        // Doan cuoi (lenh ke tiep la F): het line = toi goc dich, ke ca khi goc khong duoc phan loai.
        if(atFinish()){if(!lost){lost=true;lostAt=now;}if(now-lostAt>=10){lastClass=3;++junctions;startFinish(now);}else left=right=cfg.probeRPM;return;}
        if(ep){uint8_t k=canDetect?fallbackKind():0;if(k){commitJunction(now,k);return;}endEpisode();}
        if(!lost){lost=true;lostAt=now;}
        left=right=cfg.probeRPM/2;
        if(now-lostAt>=20){begin(SEARCH,now);steerTurn(now,remembered,cfg.searchRPM);}
      }
    }else if(state==ALIGN_PAUSE){
      left=right=0;
      if(now-entered>=cfg.deviationPauseMs){
        if(s.found){begin(FOLLOW,now);followPID(now,s);}
        else{begin(SEARCH,now);steerTurn(now,remembered,cfg.searchRPM);}
      }
    }else if(state==PROBE){
      left=right=cfg.probeRPM;
      if(newObservation)fenceTrack((rawMask>=0?(uint8_t)rawMask:s.mask)!=0);   // v6.19
      sawLeft=sawLeft||leftEdge;sawRight=sawRight||rightEdge;
      // Restore short observation (70..350ms), with an explicit route preference.
      // Straight-first can resume immediately; a requested side turn gets only
      // the short probe, never a time-derived 160/210mm advance.
      // v6.9: can straightFrames mau MOI lien tiep moi ket luan con / het duong thang.
      // Mot mau chuyen tiep (vet LDR tre, line lech nhe) khong con lam xe quat roi quay lai ("khung").
      if(newObservation){
        bool onBand=n>=5||branch;
        if(onBand){straightRun=noStraightRun=0;}
        else if(center||islands){if(straightRun<255)++straightRun;noStraightRun=0;} // line giua con (ke ca khi cung/canh cheo ap vao 2 ben)
        else{if(noStraightRun<255)++noStraightRun;straightRun=0;}
      }
      bool ready=now-entered>=cfg.probeMinMs;
      if(straightRun>=cfg.straightFrames&&(ready||(cfg.junctionPolicy==0)))decide(now,true,s);
      else if(ready&&noStraightRun>=cfg.straightFrames)decide(now,false,s);
      else if(now-entered>=(lastClass==4?3*cfg.probeMaxMs:cfg.probeMaxMs))decide(now,center||islands,s);
    }else if(state==TURN_LEFT||state==TURN_RIGHT){
      int turnDir=state==TURN_LEFT?-1:1;
      if(edgeStage&&edgeStep(now,rawMask>=0?(uint8_t)rawMask:s.mask,newObservation)){if(now-entered>=cfg.turnMaxMs+cfg.edgeStopMs+cfg.edgeBackMs+cfg.edgeExtraMs+cfg.edgeSettleMs){state=FAILED;left=right=0;}return;}
      steerTurn(now,turnDir,cfg.turnRPM);
      if(edgeWide&&!wideFell&&now-turnAt>=arcNow){wideFell=true;++wideFallbacks;}   // v6.19b: het vong cung ma chua bat line -> quay tai cho
      // v6.9: re khi duong thang con duoi hang mat: chi tha khi line cu da troi >= guardShift ve phia
      // NGUOC chieu re (hoac mat line) - tuc la xe da thuc su quay; toi da guardMaxMs (khong khoa).
      if(launchGuard&&newObservation&&(!s.found||(long)s.position*(-turnDir)>=cfg.guardShift))launchGuard=false;
      if(launchGuard&&now-turnAt>=cfg.guardMaxMs+arcExtra())launchGuard=false;
      // v6.9: ngoai line hep o giua, nhan them: line giua giua cac cum roi, va (sau wideRecoverMs) vung den
      // lien <=6 mat chua A3/A4 - noi cung luon / canh nhap vao line, ca hai deu dan dung huong moi.
      // v6.19b: vong cung RONG (sau khi lui them). Thanh do cat line moi 2 lan: lan 1 thanh do VUOT RA ngoai line (line chay tu
      // dau ngoai sang phia TRONG cua thanh, xe con lech ~40 do) - KHONG bat; lan 2 thanh do quay ve (line tu phia trong ve giua,
      // xe gan thang hang) - bat. Line nam phia trong = xe dang vuot ra ngoai -> khep vong (giam banh trong, toi quay tai cho)
      // ti le voi do lech: tu sua khi "lui them" / PWM banh trong chua khop xe.
      bool wideCatch=false;
      if(edgeWide&&!launchGuard&&now-turnAt<arcNow){
        bool seen=s.found&&n>=1&&n<=5&&groups(s.mask)==1;
        if(seen&&newObservation){long side=(long)s.position*turnDir;   // > 0: line o phia TRONG cua thanh do
          if(side>=cfg.wideInnerMin)wideInner=true;
          wideTrim=side>0?(side>=2500?2.0f:2.0f*side/2500.0f):0.0f;}
        else if(!s.found&&newObservation&&wideInner)wideTrim=2.0f;   // line vua ra khoi dau trong: quay tai cho de keo ve
        int in=(int)lroundf(limit(cfg.edgeInnerRPM,0,limit(cfg.turnRPM,0,cfg.maximum))*(1.0f-wideTrim));
        if(turnDir<0)left=in;else right=in;
        wideCatch=center&&wideInner;
      }
      bool islandOK=islands&&abs(track.position)<=1200;
      bool wideOK=s.found&&(s.mask&0x18)&&n<=6&&groups(s.mask)==1&&abs(s.position)<=1500&&now-turnAt>=cfg.wideRecoverMs+arcExtra();
      bool normal=(center||islandOK||wideOK)&&!(edgeWide&&now-turnAt<arcNow);   // v6.19b: trong vong cung rong chi bat theo wideCatch
      if(recovered(now,(normal||wideCatch)&&!launchGuard&&(int32_t)(now-fenceCatchAt)>=0,newObservation,s.tagged)){done(now);followPID(now,islandOK&&!center?track:s);}
      if(state!=FOLLOW&&now-turnAt>=cfg.turnMaxMs){state=FAILED;left=right=0;}
    }else if(state==FINISH){
      left=right=cfg.probeRPM;
      if(now-finishAt>=cfg.finishMs){finished=true;state=FAILED;left=right=0;}
    }else if(state==SEARCH){
      if(atFinish()){lastClass=3;++junctions;startFinish(now);return;}
      steerTurn(now,remembered,cfg.searchRPM);
      // Da tim thay line hep on dinh, ke ca con lech ben: giao lai cho PD.
      if(recovered(now,s.found&&narrow,newObservation,s.tagged)){done(now);followPID(now,s);lost=false;}
      if(state!=FOLLOW&&now-entered>=cfg.searchMaxMs){state=FAILED;left=right=0;}
    }
  }
};
class Slew {
  float value=0;
  uint32_t last=0, reverseAt=0;
  bool reversing=false, initialized=false;
 public:
  void stop(uint32_t now){value=0;last=now;reversing=false;initialized=true;}
  int update(uint32_t now,int target,float rate){
    if(!initialized){last=now;initialized=true;}
    float dt=(now-last)/1000.0f;last=now;if(dt>0.05f)dt=0.05f;
    if(!target){value=0;reversing=false;return 0;}
    if(value*target<0){value=0;reversing=true;reverseAt=now;}
    if(reversing){if(now-reverseAt<80)return 0;reversing=false;}
    float step=rate*dt;
    if(value<target)value=fminf((float)target,value+step);
    else if(value>target)value=fmaxf((float)target,value-step);
    return (int)lroundf(value);
  }
};
}
#endif
