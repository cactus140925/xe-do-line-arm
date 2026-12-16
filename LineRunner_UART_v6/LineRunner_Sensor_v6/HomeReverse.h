#pragma once
// v6.13: LUI BAM LINE VE DICH. Lo trinh ket thuc bang 'E': xe dung o giao lo (giua-canh-trai), roi lui nguoc lai
// doan vua di, qua goc tren-trai, ra khoi line thi dung = hoan thanh.
// Thanh cam bien o dau xe, khi lui no o DUOI theo chieu chay (nhu lui xe keo moc): dieu khien kieu tien (P) se lac to dan.
// Cach on dinh: "danh duoi ve phia line" (line lech phai -> xe quay trai) + thanh phan D (toc do lech) du lon.
// Chenh lech PWM: diff = KP*lech + KD*toc_do_lech  (lech: don vi mat cam bien, + = line ben phai; toc do: mat/giay).
// Trai = -(PWM + diff), phai = -(PWM - diff). Gioi han de 2 banh luon cung chieu lui.
namespace HomeCfg {
constexpr bool ENABLED=true;            // false = dung o 'E' nhu ve dich thuong
constexpr int PWM=50;                   // MAC DINH PWM lui (chinh tren web)
constexpr float KP=0.6f,KD=2.5f;        // MAC DINH (chinh tren web). Xe lac qua lai khi lui -> tang KD; troi dan khoi line -> tang KP
constexpr float KI=0.0f;                // tich phan (PWM / mat.giay), bat sau 1 s lui. 0 = tat
constexpr float TRIM_DEAD=32;           // quy doi bu lech tien -> lui: (PWMlui-TRIM_DEAD)/(PWMtien-TRIM_DEAD)
constexpr bool USE_TRIM=true;           // bu lech toc 2 motor = muc bu do duoc khi TIEN tren canh trai (hang so, khong tich phan)
constexpr uint32_t WIDE_RECENT_MS=1500; // "ra khoi line" chi hop le neu vua qua vach ngang cua goc trong 1.5 s
constexpr int MAX_DIFF=14;              // chenh lech toi da
constexpr int MIN_PWM=36;               // banh cham nhat van > nguong keo (MOVE ~32)
constexpr uint32_t SETTLE_MS=350;       // dung han truoc khi lui (bo motor doi chieu)
constexpr uint32_t EXIT_WHITE_MS=60;    // het den lien tuc bao lau = thanh cam bien da qua het line
constexpr uint32_t EXIT_MORE_MS=500;    // MAC DINH lui them sau khi ra khoi line (chinh tren web)
constexpr uint32_t LOST_MS=400;         // mat line som (chua toi dich) lau hon -> dung an toan
constexpr float MIN_FRAC=0.6f;          // chi nhan "het line" khi da lui >= 60% thoi gian du kien
constexpr float LATE_FRAC=0.8f;         // da lui >= 80% thoi gian du kien ma het line = coi nhu da qua goc
constexpr uint32_t MAX_MS=25000;        // an toan
constexpr float MOVE_PWM=32;
}
namespace Home {
using namespace HomeCfg;
enum Phase : uint8_t { OFF=0, SETTLE=1, BACK=2, OUT=3, DONE=4, LOST=5 };
Phase phase=OFF;
int pwm=PWM,exitMoreMs=(int)EXIT_MORE_MS;float kp=KP,kd=KD;   // gia tri dang dung (web)
uint32_t at=0,startAt=0,whiteAt=0,expectMs=0,turnNav=0,fwdNav=0;bool white=false;
float eHist[8]={};uint8_t eN=0,eI=0;float e=0,de=0,integ=0,fwdTrim=0;bool useTrim=USE_TRIM;float trimSum=0;uint16_t trimN=0;uint32_t trimFrom=0;
// v6.29: bu lech DU PHONG = trung binh ca luot, chi lay luc chay deu (bo 1 s sau moi cu re va 1 s sau moi lan dung rac / cham qua vat).
float runSum=0;uint32_t runN=0;uint32_t runFrom=0;bool calmPrev=true,legHit=false;uint8_t trimSrc=0;float legTrim=0;float ki=KI,trimDead=TRIM_DEAD;int diff=0;int cruise=70;uint32_t wideAt=0;bool wideSeen=false;
inline bool active(){return phase!=OFF&&phase!=DONE&&phase!=LOST;}
inline bool finished(){return phase==DONE||phase==LOST;}
// Goi moi mau khi xe dang chay lo trinh: ghi lai luc vua xong 1 cu re (goc tren-trai) theo dong ho Navigator.
inline void noteNav(uint8_t state,uint32_t navT){static uint8_t last=0;if((last==2||last==3)&&state==0){turnNav=navT;trimSum=0;trimN=0;trimFrom=navT+1000;legHit=false;}last=state;}   // re xong: do bu lech lai tu dau (bo 1 s dau)
// Moi mau khi bam line thang luc TIEN: do muc bu lech 2 motor (trai - phai) de dung khi lui.
// calm = dang chay binh thuong (khong trong chuoi dung nhat rac). Chi lay mau doan thang sau cu re cuoi, line gan giua.
// v6.29: chang cuoi co DUNG RAC / CHAM QUA VAT (legHit) -> xe dung roi tang toc lai, PID dang sua huong, 2 motor khoi dong lech nhau:
// mau l-r ngay sau khi chay lai rat lon -> muc bu lech chang cuoi SAI -> lui lech / dap hang rao (khong rac thi lui chuan).
// Khi do dung muc bu trung binh ca luot (cung PWM nen, cung 2 motor) thay cho chang cuoi. Chang cuoi KHONG dung: y het 6.26.
inline void noteDrive(uint8_t state,int l,int r,uint8_t mask,int16_t pos,uint32_t navT,bool calm){
  uint8_t n=0;for(uint8_t m=mask;m;m>>=1)n+=m&1;
  if(!calm)legHit=true;                                   // dung rac / cham qua vat tren chang nay
  else if(!calmPrev&&(int32_t)(navT+1000-runFrom)>0)runFrom=navT+1000;   // vua chay lai: bo 1 s (tinh theo dong ho Navigator)
  calmPrev=calm;
  bool ok=calm&&state==0&&n>=1&&n<=3&&pos>-800&&pos<800;
  if(ok&&(int32_t)(navT-trimFrom)>=0&&trimN<60000){trimSum+=(float)(l-r);++trimN;}
  if(ok&&(int32_t)(navT-trimFrom)>=0&&(int32_t)(navT-runFrom)>=0&&runN<2000000UL){runSum+=(float)(l-r);++runN;}
  legTrim=trimN>=100?trimSum/trimN:0;   // can >= 1 s mau (nhu 6.26)
#ifdef HOME_FORCE_RUNTRIM
  legHit=true;   // chi de thu trong mo phong
#endif
  if(legHit&&runN>=200){fwdTrim=runSum/runN;trimSrc=2;}   // chang cuoi bi dung: dung ca luot (>= 2 s mau sach)
  else{fwdTrim=legTrim;trimSrc=trimN>=100?1:0;}
}
// Bam RUN: xoa mau ca luot, bo 1 s dau (xe tang toc tu dung yen).
inline void resetRun(uint32_t navT){runSum=0;runN=0;runFrom=navT+1000;calmPrev=true;legHit=false;trimSum=0;trimN=0;trimFrom=navT+1000;fwdTrim=0;legTrim=0;trimSrc=0;}
inline bool wanted(uint8_t policy,uint8_t planIndex){return ENABLED&&policy==4&&planIndex>0&&ROUTE_PLAN[planIndex-1]=='E';}
void start(uint32_t now,uint32_t navT,int cruisePwm){
  cruise=cruisePwm>(int)MOVE_PWM+5?cruisePwm:(int)MOVE_PWM+5;
  fwdNav=navT>turnNav?navT-turnNav:0;
  float r=((float)pwm-MOVE_PWM)/((float)cruise-MOVE_PWM);if(r<0.1f)r=0.1f;
  expectMs=(uint32_t)(fwdNav/r);
  float rt=((float)pwm-trimDead)/((float)cruise-trimDead);if(rt<0.1f)rt=0.1f;if(rt>1)rt=1;
  phase=SETTLE;at=startAt=now;eN=0;eI=0;e=0;de=0;diff=0;white=false;wideSeen=false;
  integ=useTrim?fwdTrim*rt:0;if(integ>4)integ=4;if(integ<-4)integ=-4;   // bu lech do luc tien (hang so, toi da 4 PWM)
}
void stop(){phase=OFF;}
// Lenh motor khi dang lui. Tra ve true = da thay lenh Navigator.
inline bool drive(int& l,int& r){
  if(!active())return false;
  if(phase==SETTLE){l=r=0;return true;}
  int d=(phase==BACK)?diff:0;
  int a=pwm+d,b=pwm-d;if(a<MIN_PWM)a=MIN_PWM;if(b<MIN_PWM)b=MIN_PWM;
  l=-a;r=-b;return true;
}
// Moi mau line (10 ms). found/position/mask nhu LineProcessor.
void update(uint32_t now,bool found,int16_t position,uint8_t mask){
  if(!active())return;
  if(phase==SETTLE){if(now-at>=SETTLE_MS){phase=BACK;at=now;}return;}
  if(phase==OUT){if(now-at>=(uint32_t)exitMoreMs)phase=DONE;return;}
  if(now-startAt>=MAX_MS){phase=DONE;return;}
  uint8_t n=0;for(uint8_t m=mask;m;m>>=1)n+=m&1;
  bool black=found&&mask;
  if(!black){
    if(!white){white=true;whiteAt=now;}
    uint32_t w=now-whiteAt;
    bool atCorner=wideSeen&&now-wideAt<=WIDE_RECENT_MS&&(now-at)>=(uint32_t)(MIN_FRAC*expectMs);   // vua qua vach ngang cua goc
    bool farEnough=(now-at)>=(uint32_t)(LATE_FRAC*expectMs);                                        // hoac da lui gan het quang du kien
    if(w>=EXIT_WHITE_MS&&(atCorner||farEnough)){phase=OUT;at=now;return;}   // ra khoi line o dich
    if(w>=LOST_MS){phase=LOST;return;}                                                          // mat line giua duong
    return;   // giu lenh cu
  }
  white=false;
  if(n>=4){wideSeen=true;wideAt=now;}
  if(n>=3){eN=0;return;}   // vach ngang (giao lo / goc): vi tri bi keo lech -> giu lenh cu, lam lai dao ham
  float pe=position/1000.0f;
  eHist[eI]=pe;eI=(eI+1)&7;if(eN<8)++eN;
  e=pe;
  if(eN>=8){float old=eHist[eI];float d=(pe-old)/0.07f;de+=(d-de)*0.35f;}else if(eN==1)de=0;
  if(ki>0&&now-at>=1000){integ+=ki*e*0.01f;if(integ>6)integ=6;if(integ<-6)integ=-6;}
  float u=kp*e+kd*de+integ;
  int di=(int)lroundf(u);if(di>MAX_DIFF)di=MAX_DIFF;if(di<-MAX_DIFF)di=-MAX_DIFF;
  diff=di;
}
}
