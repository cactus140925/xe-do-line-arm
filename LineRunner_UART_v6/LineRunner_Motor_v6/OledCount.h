#pragma once
// v6.17b: OLED 1.3" (SH1106 128x64, I2C 0x3C) - hien SO RAC DO to giua man hinh.
// Noi chung bus I2C voi 2 VL53L0X: SDA39 / SCL40, VCC 3.3 V, GND chung. KHONG can thu vien.
// So rac do do bo do line dem (Pi bao RED khi xe dung kiem), gui sang bo motor trong khung ARM_STATE 100 ms/lan.
// Bam RUN (chay moi) -> ve 0. Tu lenh thu "Thu camera" tren web khong tinh.
// Ghi man hinh CHI trong task cam bien khoang cach (cung luong voi VL53L0X -> khong tranh bus I2C), moi lan 1 hang 8 diem.
#include <Wire.h>
namespace Oled {
constexpr bool SH1106=true;     // man 1.3" thuong la SH1106. Man 0.96" / 1.3" chip SSD1306: dat false
constexpr uint8_t COL_OFFSET=SH1106?2:0;
constexpr uint8_t SCALE=8;      // chu so 5x7 phong to 8 lan: 40 x 56 diem
volatile uint16_t count=0;      // loop() dat; task cam bien ve
volatile bool linkOk=false;     // da nhan so tu bo do line
uint8_t addr=0;bool ok=false;
uint16_t shown=0xFFFF;bool shownLink=false;int8_t page=-1;   // dang ve trang nao (-1 = khong ve)
const uint8_t FONT[10][5]={{0x3E,0x41,0x41,0x41,0x3E},{0x00,0x42,0x7F,0x40,0x00},{0x42,0x61,0x51,0x49,0x46},{0x21,0x41,0x45,0x4B,0x31},
  {0x18,0x14,0x12,0x7F,0x10},{0x27,0x45,0x45,0x45,0x39},{0x3C,0x4A,0x49,0x49,0x30},{0x01,0x71,0x09,0x05,0x03},{0x36,0x49,0x49,0x49,0x36},{0x06,0x49,0x49,0x29,0x1E}};
bool cmd(const uint8_t* c,uint8_t n){Wire.beginTransmission(addr);Wire.write((uint8_t)0x00);for(uint8_t i=0;i<n;i++)Wire.write(c[i]);return Wire.endTransmission()==0;}
// Diem (x,y) co sang khong: so n (0..99) can giua; chua co lien lac voi bo do line -> dau "-"
bool pixel(int x,int y,uint16_t n,bool link){
  const int W=5*SCALE,H=7*SCALE,y0=(64-H)/2;
  if(y<y0||y>=y0+H)return false;
  if(!link){return y>=y0+H/2-SCALE/2&&y<y0+H/2+SCALE/2&&x>=64-W/2&&x<64+W/2;}
  uint8_t d[2];int nd=0;if(n>99)n=99;if(n>=10)d[nd++]=n/10;d[nd++]=n%10;
  const int gap=SCALE,w=nd*W+(nd-1)*gap,x0=(128-w)/2;
  if(x<x0||x>=x0+w)return false;
  int k=(x-x0)/(W+gap),gx=(x-x0)-k*(W+gap);if(gx>=W)return false;
  return (FONT[d[k]][gx/SCALE]>>((y-y0)/SCALE))&1;
}
bool drawPage(int p,uint16_t n,bool link){
  uint8_t c[3]={(uint8_t)(0xB0+p),(uint8_t)(COL_OFFSET&0x0F),(uint8_t)(0x10|(COL_OFFSET>>4))};
  if(!cmd(c,3))return false;
  for(int x0=0;x0<128;x0+=16){   // 16 byte / lan (bo dem Wire 128 byte)
    Wire.beginTransmission(addr);Wire.write((uint8_t)0x40);
    for(int x=x0;x<x0+16;x++){uint8_t b=0;for(int r=0;r<8;r++)if(pixel(x,p*8+r,n,link))b|=1<<r;Wire.write(b);}
    if(Wire.endTransmission()!=0)return false;
  }
  return true;
}
void begin(){   // goi sau Wire.begin (trong Tof::begin)
  for(uint8_t a:{(uint8_t)0x3C,(uint8_t)0x3D}){Wire.beginTransmission(a);if(Wire.endTransmission()==0){addr=a;break;}}
  if(!addr)return;   // khong co man hinh: bo qua
  const uint8_t initSH[]={0xAE,0xD5,0x80,0xA8,0x3F,0xD3,0x00,0x40,0xAD,0x8B,0xA1,0xC8,0xDA,0x12,0x81,0xCF,0xD9,0x22,0xDB,0x35,0xA4,0xA6,0xAF};
  const uint8_t initSSD[]={0xAE,0xD5,0x80,0xA8,0x3F,0xD3,0x00,0x40,0x8D,0x14,0x20,0x02,0xA1,0xC8,0xDA,0x12,0x81,0xCF,0xD9,0xF1,0xDB,0x40,0xA4,0xA6,0xAF};
  ok=SH1106?cmd(initSH,sizeof(initSH)):cmd(initSSD,sizeof(initSSD));
  shown=0xFFFF;page=-1;
}
// Goi trong task cam bien: so doi -> ve lai tung trang (moi lan goi 1 trang, ~3 ms bus I2C)
uint16_t drawN=0;bool drawLink=false;
void step(){
  if(!ok)return;
  if(page<0){uint16_t n=count;bool link=linkOk;if(n==shown&&link==shownLink)return;page=0;}
  if(page==0){drawN=count;drawLink=linkOk;}   // chot so cho ca 8 trang
  if(!drawPage(page,drawN,drawLink)){page=-1;shown=0xFFFF;return;}   // loi bus: lan sau ve lai tu dau
  if(++page>=8){page=-1;shown=drawN;shownLink=drawLink;}
}}
