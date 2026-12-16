#pragma once
// v6.30: BO HAN KIEM RAC O NHUNG DOAN DA CHAY QUA (bat/tat tren web, luu Flash "skip"; MAC DINH TAT = nhu 6.29).
// Tu lo trinh co dinh ROUTE_PLAN tinh SAN (luc khoi dong) duong di cua tung buoc tren sa ban 3x3 nut (o 1,5 m):
//   buoc i = doan tu giao lo thu i (vua dung chu thu i) toi giao lo co >= 2 loi ke tiep, ke ca goc vuong tu re o giua.
// Buoc nao MOI canh deu da di o buoc truoc -> "buoc lap". Khi bat: dang o buoc lap thi KHONG xet rac (khong cham qua vat,
// khong dung, khong quet giao lo) - nhu luc lui ve dich. Ra khoi buoc lap: cam bien phai thay trong lai roi moi xet.
// Dua vao DEM BUOC LO TRINH cua Navigator (la thu xe luon lam dung - van ve dich chuan), KHONG dua vao bo tinh toa do (co the mat).
// Lo trinh "RSLRLLRLSE": chi buoc 8 (canh phai tren + canh tren phai, qua goc tren-phai) la di lai duong cua buoc 2.
#include "RoutePlan.h"
namespace SegSkip {
constexpr uint8_t MAXS=24;
bool on=false,saved=false;
bool rep[MAXS+1]={};          // rep[p] = buoc lo trinh p (nav.planIndex == p) di lai toan duong cu
uint8_t nRep=0;
char list[48]="";             // "8" hoac "3,8" (HELLO / web)
// 9 nut: (cx,cy) cx,cy = 0..2 (x = -1,5 / 0 / 1,5 m; y = 0 / 1,5 / 3 m). Huong: 0 dong, 1 bac (len), 2 tay, 3 nam.
inline bool inGrid(int x,int y){return x>=0&&x<=2&&y>=0&&y<=2;}
inline void step(int h,int& dx,int& dy){dx=h==0?1:h==2?-1:0;dy=h==1?1:h==3?-1:0;}
inline uint8_t edgeId(int x1,int y1,int x2,int y2){int a=y1*3+x1,b=y2*3+x2;if(a>b){int t=a;a=b;b=t;}return (uint8_t)(a*9+b);}
void compute(){
  for(auto& r:rep)r=false;nRep=0;list[0]=0;
  bool seen[81]={};
  int x=1,y=0,h=1;   // giao lo dau tien = giua-day, dau xe huong len
  size_t len=strlen(ROUTE_PLAN);
  for(size_t i=0;i<len&&i<MAXS;i++){
    char c=ROUTE_PLAN[i];
    if(c=='E'||c=='F')break;   // dung / lui ve dich: khong chay tiep
    if(c=='L')h=(h+1)&3;else if(c=='R')h=(h+3)&3;
    bool allSeen=true;uint8_t mine[16];uint8_t nm=0;
    for(int guard=0;guard<12;guard++){
      int dx,dy;step(h,dx,dy);int nx=x+dx,ny=y+dy;
      if(!inGrid(nx,ny)){allSeen=false;break;}   // lo trinh khong khop sa ban: khong coi la buoc lap
      uint8_t e=edgeId(x,y,nx,ny);if(!seen[e])allSeen=false;if(nm<16)mine[nm++]=e;
      x=nx;y=ny;
      int opts=0,only=-1;for(int k=0;k<4;k++){if(k==((h+2)&3))continue;int ex,ey;step(k,ex,ey);if(inGrid(x+ex,y+ey)){++opts;only=k;}}
      if(opts>=2)break;          // giao lo co >= 2 loi: chu ke tiep
      if(opts==1){h=only;continue;}   // goc vuong: tu re
      allSeen=false;break;
    }
    for(uint8_t k=0;k<nm;k++)seen[mine[k]]=true;
    if(allSeen&&nm){rep[i+1]=true;++nRep;size_t L=strlen(list);snprintf(list+L,sizeof(list)-L,"%s%u",L?",":"",(unsigned)(i+1));}
  }
}
// true = dang o buoc lap va che do dang bat
inline bool active(bool running,uint8_t policy,uint8_t planIndex){return on&&running&&policy==4&&planIndex<=MAXS&&rep[planIndex];}
}
