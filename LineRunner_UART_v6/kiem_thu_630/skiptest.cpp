// v6.30 (STUB, khong phai xe that): bo kiem rac o buoc lo trinh di lai duong cu.
#include "Arduino.h"
uint32_t g_ms=1000;int g_pin[64];int g_mode[64];uint16_t g_adc[64];int g_tone=0;int g_pullup=-1;int g_pwm[64];TaskFn g_taskFn=nullptr;int g_taskCore=-1,g_taskPrio=-1;
#include "fw.cpp"
#include <string>
int fails=0;
#define CHECK(c,msg) do{if(!(c)){printf("FAIL: %s\n",msg);++fails;}else printf("ok  : %s\n",msg);}while(0)
void tick(uint32_t ms){for(uint32_t k=0;k<ms;k++){loop();++g_ms;}}
std::string console(const char* cmd){Console.out.clear();Console.in+=cmd;Console.in+="\n";tick(5);std::string o=Console.out;Console.out.clear();return o;}
int main(){
  setup();tick(50);
  // 1. tinh tu lo trinh
  int n=0;for(int i=0;i<=SegSkip::MAXS;i++)n+=SegSkip::rep[i];
  CHECK(SegSkip::rep[8]&&n==1&&strcmp(SegSkip::list,"8")==0,"RSLRLLRLSE: chi buoc 8 di lai duong cu");
  CHECK(!SegSkip::on,"mac dinh TAT (nhu 6.29)");
  // 2. HELLO + lenh SKIP
  std::string h=console("@1 HELLO");
  CHECK(h.find("\"skipRun\":0")!=std::string::npos&&h.find("\"skipSteps\":\"8\"")!=std::string::npos,"HELLO co skipRun / skipSteps");
  printf("      HELLO dai %zu byte (bo dem 1024)\n",h.size());
  CHECK(h.size()<1000,"HELLO < 1000 byte");
  std::string r=console("@2 SKIP 1");
  CHECK(r.find("\"ok\":1")!=std::string::npos&&SegSkip::on&&SegSkip::saved,"@SKIP 1: bat + luu Flash");
  CHECK(console("@3 SKIP 2").find("\"ok\":0")!=std::string::npos,"@SKIP 2: tu choi");
  // nap lai tu Flash
  SegSkip::on=false;SegSkip::saved=false;loadSkip();CHECK(SegSkip::on&&SegSkip::saved,"khoi dong lai: doc lai tu Flash");
  // 3. active() theo buoc
  CHECK(SegSkip::active(true,4,8)&&!SegSkip::active(true,4,7)&&!SegSkip::active(true,4,9),"chi bo kiem o buoc 8");
  CHECK(!SegSkip::active(true,2,8),"khong o che do lo trinh (policy != 4): khong bo");
  CHECK(!SegSkip::active(false,4,8),"xe dung: khong bo");
  SegSkip::on=false;CHECK(!SegSkip::active(true,4,8),"tat: khong bo buoc nao");
  // 4. lo trinh khac (thu tinh lai voi chuoi khac qua ham noi bo)
  printf("%s\n",fails?"CO LOI":"TAT CA OK");return fails?1:0;
}
