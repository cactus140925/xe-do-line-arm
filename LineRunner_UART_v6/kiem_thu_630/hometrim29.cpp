// v6.29 (STUB, khong phai xe that): bu lech motor khi lui ve dich, chang cuoi co / khong dung rac.
#include "Arduino.h"
uint32_t g_ms=0;int g_pin[64];int g_mode[64];uint16_t g_adc[64];int g_tone=0;int g_pullup=-1;int g_pwm[64];TaskFn g_taskFn=nullptr;int g_taskCore=-1,g_taskPrio=-1;
#include "RoutePlan.h"
#include "HomeReverse.h"
#include <cmath>
int fails=0;
#define CHECK(c,msg) do{if(!(c)){printf("FAIL: %s\n",msg);++fails;}else printf("ok  : %s\n",msg);}while(0)
uint32_t navT=0;   // dong ho Navigator (dung yen khi xe dung)
void turn(){Home::noteNav(2,navT);Home::noteNav(0,navT);}
void drive(int ms,int lr,bool calm=true){for(int i=0;i<ms/10;i++){Home::noteDrive(0,60+lr,60,0x18,0,navT,calm);navT+=10;}}
void stopRac(){for(int i=0;i<80;i++)Home::noteDrive(0,0,0,0x18,0,navT,false);}   // dung kiem rac (dong ho dung yen)
// Luot mau: motor phai yeu -> can l-r = -5 khi chay deu. 4 canh + chang cuoi.
void lap(){Home::resetRun(navT);drive(1000,+25);for(int k=0;k<4;k++){drive(3000,-5);turn();drive(1000,+15);}}
int main(){
  // A. chang cuoi KHONG dung: y het 6.26 (chi do tren chang cuoi)
  navT=1000;lap();drive(3000,-5);
  CHECK(Home::trimSrc==1&&fabsf(Home::fwdTrim-(-5))<0.01f,"khong dung rac: dung muc bu chang cuoi (-5), nhu 6.26");
  // B. chang cuoi CO dung rac, chay lai thi PID sua huong manh 0,8 s (l-r = +30) -> 6.26 bi keo lech
  navT=1000;lap();drive(1200,-5);stopRac();drive(800,+30);drive(1500,-5);
  float legOnly=Home::legTrim;
  CHECK(Home::trimSrc==2&&fabsf(Home::fwdTrim-(-5))<0.01f,"co dung rac: dung muc bu ca luot = -5 (bo 1 s sau khi chay lai)");
  printf("      (6.26 se dung muc bu chang cuoi = %+.2f, sai dau so voi -5)\n",legOnly);
  CHECK(legOnly>0,"doi chung: muc bu chang cuoi bi keo sai dau (vi sao 6.26 lui lech)");
  // C. chi cham qua vat (khong dung) tren chang cuoi cung tinh la bi xao tron
  navT=1000;lap();drive(1500,-5);for(int i=0;i<60;i++)Home::noteDrive(0,40,48,0x18,0,navT+=10,false);drive(2000,-5);
  CHECK(Home::trimSrc==2&&fabsf(Home::fwdTrim-(-5))<0.01f,"cham qua vat tren chang cuoi: dung muc bu ca luot");
  // D. chua du mau ca luot (vua bam RUN da toi chang cuoi) -> giu cach 6.26
  navT=1000;Home::resetRun(navT);drive(1000,+25);drive(800,-5);turn();drive(1500,-5);stopRac();drive(1500,-5);
  CHECK(Home::runN<200&&Home::trimSrc==1,"it mau ca luot (< 2 s): van dung muc bu chang cuoi nhu 6.26");
  // E. luot moi xoa mau luot truoc
  navT=1000;lap();Home::resetRun(navT);CHECK(Home::runN==0&&Home::fwdTrim==0,"bam RUN: xoa mau luot truoc");
  printf("%s\n",fails?"CO LOI":"TAT CA OK");return fails?1:0;
}
