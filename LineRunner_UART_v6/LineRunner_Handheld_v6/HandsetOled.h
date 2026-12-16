#pragma once
// v6.21b-OLED: MAN HINH OLED 0.96" (SSD1306 128x64, I2C) TREN TAY CAM - bao lenh CALIBRATE / RUN / STOP da duoc xe nhan chua.
// Noi day: OLED SDA / SCL -> GPIO1 / GPIO2 (tu do ca 2 chieu: thu SDA1-SCL2 truoc, khong thay thi SDA2-SCL1), VCC 3,3 V, GND.
// KHONG can thu vien (tu ve chu 5x7). Moi vong loop() chi gui toi da 1 trang (128 byte, ~3 ms) -> khong lam cham nut STOP.
// Hien gi:
//   - Dong tren: "XE: CO SONG" / "XE: MAT SONG" (nhan duoc goi tu bo motor trong 1 s gan nhat) + so rac do (neu bo motor da nap ban moi).
//   - Vua bam nut: ten lenh (HIEU CHUAN / RUN / STOP) + ket qua: DANG GUI -> DA NHAN -> XE CHAY / XE DUNG / DANG QUET ... hoac loi.
//     Loi hien CHU TRANG TREN NEN SANG de de thay.
//   - Bo motor ban v6.21b-OLED con gui TRANG THAI XE 5 lan/s: hieu chuan DAT / HONG, xe CHAY / DUNG / CHO NHAT RAC.
//     Bo motor cu: van hien ket qua lenh, chi khong biet hieu chuan dat hay hong (hien "XONG?" sau 8 s).
#include <Arduino.h>
#include <Wire.h>

// Goi trang thai bo motor -> tay cam (10 byte, 5 lan/s). Bo motor cu khong gui; tay cam cu bo qua (khac kich thuoc).
struct __attribute__((packed)) LrStatus {
  uint16_t magic;      // 0x5354
  uint8_t  version;    // 1
  uint8_t  cal;        // 0 chua, 1 dang hieu chuan, 2 DAT, 3 HONG, 0xFF = bo motor mat lien lac bo do line
  uint8_t  flags;      // bit0 bo do line con lien lac, bit1 xe dang chay, bit2 dang cho nhat rac, bit3 bo motor cho phep chay
  uint8_t  navState;   // trang thai dieu huong (0 bam line ...), 0xFF = khong biet
  uint8_t  red;        // so rac do da bao (lan chay nay)
  uint8_t  fault;      // 0 OK, 1 PWM, 2 UART / du lieu cu, 3 RADIO
  uint8_t  action;     // lenh tay cam gan nhat bo motor nhan (1 CAL, 2 RUN, 3 STOP)
  uint8_t  result;     // ket qua lenh do
};
static_assert(sizeof(LrStatus) == 10, "Sai kich thuoc LrStatus");
constexpr uint16_t LR_STATUS_MAGIC = 0x5354;

namespace Ui {
// ===== CAU HINH =====
constexpr uint8_t PIN_A = 1, PIN_B = 2;   // 2 chan OLED. Tu thu ca 2 chieu SDA/SCL
constexpr bool SH1106 = false;            // man 0.96" la SSD1306. Man 1.3" (thuong SH1106) -> true
constexpr bool FLIP = false;              // chu bi lon nguoc (lap man nguoc) -> true
constexpr uint32_t I2C_HZ = 400000;
constexpr uint32_t SHOW_MS = 4000;        // ket qua lenh hien bao lau roi ve man hinh trang thai (khi co trang thai bo motor)
constexpr uint32_t LINK_MS = 1000;        // khong nhan goi nao tu bo motor qua 1 s = MAT SONG
constexpr uint32_t STATUS_MS = 700;       // trang thai bo motor cu hon 0,7 s = bo qua
constexpr uint32_t CAL_MS = 8000;         // thoi gian hieu chuan cua bo do line

const uint8_t FONT[95][5] = {
  {0x00,0x00,0x00,0x00,0x00},  //  
  {0x00,0x00,0x5F,0x00,0x00},  // !
  {0x00,0x07,0x00,0x07,0x00},  // "
  {0x14,0x7F,0x14,0x7F,0x14},  // #
  {0x24,0x2A,0x7F,0x2A,0x12},  // $
  {0x23,0x13,0x08,0x64,0x62},  // %
  {0x36,0x49,0x55,0x22,0x50},  // &
  {0x00,0x05,0x03,0x00,0x00},  // quote
  {0x00,0x1C,0x22,0x41,0x00},  // (
  {0x00,0x41,0x22,0x1C,0x00},  // )
  {0x14,0x08,0x3E,0x08,0x14},  // *
  {0x08,0x08,0x3E,0x08,0x08},  // +
  {0x00,0x50,0x30,0x00,0x00},  // ,
  {0x08,0x08,0x08,0x08,0x08},  // -
  {0x00,0x60,0x60,0x00,0x00},  // .
  {0x20,0x10,0x08,0x04,0x02},  // /
  {0x3E,0x51,0x49,0x45,0x3E},  // 0
  {0x00,0x42,0x7F,0x40,0x00},  // 1
  {0x42,0x61,0x51,0x49,0x46},  // 2
  {0x21,0x41,0x45,0x4B,0x31},  // 3
  {0x18,0x14,0x12,0x7F,0x10},  // 4
  {0x27,0x45,0x45,0x45,0x39},  // 5
  {0x3C,0x4A,0x49,0x49,0x30},  // 6
  {0x01,0x71,0x09,0x05,0x03},  // 7
  {0x36,0x49,0x49,0x49,0x36},  // 8
  {0x06,0x49,0x49,0x29,0x1E},  // 9
  {0x00,0x36,0x36,0x00,0x00},  // :
  {0x00,0x56,0x36,0x00,0x00},  // ;
  {0x08,0x14,0x22,0x41,0x00},  // <
  {0x14,0x14,0x14,0x14,0x14},  // =
  {0x00,0x41,0x22,0x14,0x08},  // >
  {0x02,0x01,0x51,0x09,0x06},  // ?
  {0x32,0x49,0x79,0x41,0x3E},  // @
  {0x7E,0x11,0x11,0x11,0x7E},  // A
  {0x7F,0x49,0x49,0x49,0x36},  // B
  {0x3E,0x41,0x41,0x41,0x22},  // C
  {0x7F,0x41,0x41,0x22,0x1C},  // D
  {0x7F,0x49,0x49,0x49,0x41},  // E
  {0x7F,0x09,0x09,0x09,0x01},  // F
  {0x3E,0x41,0x49,0x49,0x7A},  // G
  {0x7F,0x08,0x08,0x08,0x7F},  // H
  {0x00,0x41,0x7F,0x41,0x00},  // I
  {0x20,0x40,0x41,0x3F,0x01},  // J
  {0x7F,0x08,0x14,0x22,0x41},  // K
  {0x7F,0x40,0x40,0x40,0x40},  // L
  {0x7F,0x02,0x0C,0x02,0x7F},  // M
  {0x7F,0x04,0x08,0x10,0x7F},  // N
  {0x3E,0x41,0x41,0x41,0x3E},  // O
  {0x7F,0x09,0x09,0x09,0x06},  // P
  {0x3E,0x41,0x51,0x21,0x5E},  // Q
  {0x7F,0x09,0x19,0x29,0x46},  // R
  {0x46,0x49,0x49,0x49,0x31},  // S
  {0x01,0x01,0x7F,0x01,0x01},  // T
  {0x3F,0x40,0x40,0x40,0x3F},  // U
  {0x1F,0x20,0x40,0x20,0x1F},  // V
  {0x3F,0x40,0x38,0x40,0x3F},  // W
  {0x63,0x14,0x08,0x14,0x63},  // X
  {0x07,0x08,0x70,0x08,0x07},  // Y
  {0x61,0x51,0x49,0x45,0x43},  // Z
  {0x00,0x7F,0x41,0x41,0x00},  // [
  {0x02,0x04,0x08,0x10,0x20},  // backslash
  {0x00,0x41,0x41,0x7F,0x00},  // ]
  {0x04,0x02,0x01,0x02,0x04},  // ^
  {0x40,0x40,0x40,0x40,0x40},  // _
  {0x00,0x01,0x02,0x04,0x00},  // `
  {0x20,0x54,0x54,0x54,0x78},  // a
  {0x7F,0x48,0x44,0x44,0x38},  // b
  {0x38,0x44,0x44,0x44,0x20},  // c
  {0x38,0x44,0x44,0x48,0x7F},  // d
  {0x38,0x54,0x54,0x54,0x18},  // e
  {0x08,0x7E,0x09,0x01,0x02},  // f
  {0x0C,0x52,0x52,0x52,0x3E},  // g
  {0x7F,0x08,0x04,0x04,0x78},  // h
  {0x00,0x44,0x7D,0x40,0x00},  // i
  {0x20,0x40,0x44,0x3D,0x00},  // j
  {0x7F,0x10,0x28,0x44,0x00},  // k
  {0x00,0x41,0x7F,0x40,0x00},  // l
  {0x7C,0x04,0x18,0x04,0x78},  // m
  {0x7C,0x08,0x04,0x04,0x78},  // n
  {0x38,0x44,0x44,0x44,0x38},  // o
  {0x7C,0x14,0x14,0x14,0x08},  // p
  {0x08,0x14,0x14,0x18,0x7C},  // q
  {0x7C,0x08,0x04,0x04,0x08},  // r
  {0x48,0x54,0x54,0x54,0x20},  // s
  {0x04,0x3F,0x44,0x40,0x20},  // t
  {0x3C,0x40,0x40,0x20,0x7C},  // u
  {0x1C,0x20,0x40,0x20,0x1C},  // v
  {0x3C,0x40,0x30,0x40,0x3C},  // w
  {0x44,0x28,0x10,0x28,0x44},  // x
  {0x0C,0x50,0x50,0x50,0x3C},  // y
  {0x44,0x64,0x54,0x4C,0x44},  // z
  {0x00,0x08,0x36,0x41,0x00},  // {
  {0x00,0x00,0x7F,0x00,0x00},  // |
  {0x00,0x41,0x36,0x08,0x00},  // }
  {0x10,0x08,0x08,0x10,0x08},  // ~
};

// ===== DRIVER (khong thu vien) =====
uint8_t fb[8][128], shown[8][128];
bool ok = false, found = false, dirtyAll = true;
uint8_t addr = 0, sda = PIN_A, scl = PIN_B;
uint32_t retryAt = 0;
int8_t nextPage = 0;

bool cmds(const uint8_t* c, uint8_t n) {
  Wire.beginTransmission(addr); Wire.write((uint8_t)0x00);
  for (uint8_t i = 0; i < n; i++) Wire.write(c[i]);
  return Wire.endTransmission() == 0;
}
bool initPanel() {
  const uint8_t seg = FLIP ? 0xA0 : 0xA1, com = FLIP ? 0xC0 : 0xC8;
  const uint8_t ssd[] = {0xAE, 0xD5, 0x80, 0xA8, 0x3F, 0xD3, 0x00, 0x40, 0x8D, 0x14, 0x20, 0x02, seg, com, 0xDA, 0x12, 0x81, 0xCF, 0xD9, 0xF1, 0xDB, 0x40, 0xA4, 0xA6, 0xAF};
  const uint8_t sh[]  = {0xAE, 0xD5, 0x80, 0xA8, 0x3F, 0xD3, 0x00, 0x40, 0xAD, 0x8B, seg, com, 0xDA, 0x12, 0x81, 0xCF, 0xD9, 0x22, 0xDB, 0x35, 0xA4, 0xA6, 0xAF};
  ok = SH1106 ? cmds(sh, sizeof(sh)) : cmds(ssd, sizeof(ssd));
  dirtyAll = true; nextPage = 0;
  return ok;
}
bool probe() {
  for (uint8_t a : {(uint8_t)0x3C, (uint8_t)0x3D}) {
    Wire.beginTransmission(a);
    if (Wire.endTransmission() == 0) { addr = a; return true; }
  }
  return false;
}
// Gui 1 trang (8 dong diem) neu khac voi man hinh dang hien
bool pushPage(uint8_t p) {
  const uint8_t off = SH1106 ? 2 : 0;
  uint8_t c[3] = {(uint8_t)(0xB0 + p), (uint8_t)(off & 0x0F), (uint8_t)(0x10 | (off >> 4))};
  if (!cmds(c, 3)) return false;
  for (int x0 = 0; x0 < 128; x0 += 16) {
    Wire.beginTransmission(addr); Wire.write((uint8_t)0x40);
    Wire.write(&fb[p][x0], 16);
    if (Wire.endTransmission() != 0) return false;
  }
  memcpy(shown[p], fb[p], 128);
  return true;
}

// ===== VE =====
void clear() { memset(fb, 0, sizeof(fb)); }
void px(int x, int y, bool on) {
  if (x < 0 || x >= 128 || y < 0 || y >= 64) return;
  if (on) fb[y >> 3][x] |= (1 << (y & 7)); else fb[y >> 3][x] &= ~(1 << (y & 7));
}
void fill(int x, int y, int w, int h, bool on) { for (int j = y; j < y + h; j++) for (int i = x; i < x + w; i++) px(i, j, on); }
void chr(int x, int y, char c, int s, bool on) {
  if (c < 32 || c > 126) c = '?';
  const uint8_t* g = FONT[c - 32];
  for (int col = 0; col < 5; col++) for (int row = 0; row < 7; row++)
    if ((g[col] >> row) & 1) fill(x + col * s, y + row * s, s, s, on);
}
int textW(const char* t, int s) { int n = strlen(t); return n ? n * 6 * s - s : 0; }
void text(int x, int y, const char* t, int s, bool on = true) { for (; *t; ++t, x += 6 * s) chr(x, y, *t, s, on); }
void center(int y, const char* t, int s, bool inv = false) {
  int w = textW(t, s), x = (128 - w) / 2;
  if (inv) { fill(0, y - 2, 128, 7 * s + 4, true); text(x, y, t, s, false); }
  else text(x, y, t, s, true);
}

// ===== TRANG THAI HIEN THI =====
enum Phase : uint8_t { NONE = 0, SENDING = 1, GOT = 2, DONE = 3 };
uint8_t action = 0, result = 0, mode = 0, fault = 0; Phase phase = NONE;
uint32_t sentAt = 0, doneAt = 0, calAt = 0;
bool calStarted = false;
LrStatus st = {}; bool stValid = false;
uint32_t linkAt = 0; bool everLink = false;
uint32_t composeAt = 0;

// --- su kien (goi tu .ino) ---
void onSend(uint8_t a) { action = a; phase = SENDING; result = 0; sentAt = millis(); calStarted = false; composeAt = sentAt; }   // ve lai NGAY
void onReply(uint8_t a, uint8_t r, uint8_t m, uint8_t f) {
  if (a != action) return;
  uint32_t now = millis();
  result = r; mode = m; fault = f; composeAt = now;   // ve lai NGAY
  if (r == 1) { if (phase == SENDING) phase = GOT; return; }   // PENDING: bo motor da nhan, dang chuyen cho bo do line
  phase = DONE; doneAt = now;
  if (a == 1 && r == 2) { calStarted = true; calAt = now; }   // CALIBRATE duoc nhan: bat dau dem 8 s
}

const char* actName(uint8_t a) { return a == 1 ? "HIEU CHUAN" : a == 2 ? "RUN" : a == 3 ? "STOP" : "?"; }

// Man hinh ket qua lenh vua bam. Tra ve false neu da het thoi gian hien (ve man hinh trang thai).
bool drawCommand(uint32_t now, bool haveSt) {
  if (phase == NONE) return false;
  // Co trang thai bo motor: ket qua (khong phai dang quet) hien SHOW_MS roi ve man hinh trang thai
  bool calRunning = action == 1 && result == 2 && (haveSt ? (st.cal == 1 || now - calAt < 600) : now - calAt < CAL_MS + 500);
  if (calRunning) doneAt = now;   // het quet moi bat dau dem SHOW_MS (de kip thay DAT / HONG)
  if (haveSt && phase == DONE && !calRunning && now - doneAt >= SHOW_MS) return false;

  char d[24] = "";
  const char* big = ""; bool inv = false;
  center(14, actName(action), 2);
  if (phase == SENDING) {
    static const char* dots[] = {"DANG GUI", "DANG GUI.", "DANG GUI..", "DANG GUI.."};
    big = dots[((now - sentAt) / 250) % 4];
    if (now - sentAt > 600) strcpy(d, "Chua thay xe tra loi");
  } else if (phase == GOT) {
    big = "DA NHAN"; strcpy(d, "Bo motor da nhan lenh");
  } else {
    switch (result) {
      case 2:   // ACCEPTED
        if (action == 1) {
          if (calRunning) {
            big = "DANG QUET";
            uint32_t el = now - calAt; int left = el >= CAL_MS ? 0 : (int)((CAL_MS - el + 999) / 1000);
            snprintf(d, sizeof(d), "Quet den+trang  %ds", left);
          } else if (haveSt && st.cal == 2) { big = "DAT"; strcpy(d, "Bam RUN de chay"); }
          else if (haveSt && st.cal == 3) { big = "HONG"; inv = true; strcpy(d, "Quet lai du 8 mat"); }
          else if (haveSt) { big = "CHUA XONG"; inv = true; strcpy(d, "Kiem tra tren web"); }
          else { big = "XONG?"; strcpy(d, "Bam RUN de kiem tra"); }
        } else if (action == 2) {
          if (mode) { big = "XE CHAY"; strcpy(d, "Da nhan RUN"); }
          else { big = "XE DUNG"; strcpy(d, "RUN lan 2 = dung"); }
        } else { big = "XE DUNG"; strcpy(d, "Da dung"); }
        break;
      case 3: big = "CHUA CAL"; inv = true; strcpy(d, "Bam BTN8 hieu chuan"); break;
      case 4: big = "DANG CAL"; inv = true; strcpy(d, "Cho hieu chuan xong"); break;
      case 5: big = "LOI LINE"; inv = true; strcpy(d, "Bo do line ko gui"); break;
      case 6: big = "LOI MOTOR"; inv = true; snprintf(d, sizeof(d), "Ma loi bo motor %u", fault); break;
      case 7: big = "KO TRA LOI"; inv = true; strcpy(d, "Kiem tra bo motor"); break;
      case 8: big = "BI HUY"; inv = true; strcpy(d, "Bo do line reset?"); break;
      default: big = "?"; snprintf(d, sizeof(d), "Ket qua %u", result); break;
    }
  }
  center(35, big, 2, inv);
  center(55, d, 1);
  return true;
}

// Man hinh trang thai xe (chi khi bo motor gui trang thai)
void drawStatus() {
  const char* a; const char* b; const char* d = ""; bool invB = false;
  if (!(st.flags & 1) || st.cal == 0xFF) { a = "LOI BO DO"; b = "LINE"; invB = true; d = "Motor mat bo do line"; }
  else {
    a = (st.flags & 4) ? "CHO RAC" : (st.flags & 2) ? "XE CHAY" : "XE DUNG";
    switch (st.cal) {
      case 0: b = "CHUA CAL"; invB = true; d = "BTN8 de hieu chuan"; break;
      case 1: b = "DANG CAL"; d = "Quet den+trang 8 mat"; break;
      case 2: b = "CAL OK"; d = (st.flags & 4) ? "RUN = di tiep" : (st.flags & 2) ? "BTN9 = dung" : "BTN9 de chay"; break;
      default: b = "CAL HONG"; invB = true; d = "BTN8 hieu chuan lai"; break;
    }
    if (st.fault == 1) d = "Loi PWM bo motor";
    else if (st.fault == 2 && !(st.flags & 2)) d = "Vua mat du lieu line";
  }
  center(14, a, 2);
  center(35, b, 2, invB);
  center(55, d, 1);
}

void compose(uint32_t now) {
  clear();
  bool link = everLink && now - linkAt < LINK_MS;
  bool haveSt = stValid && link;
  text(0, 0, link ? "XE: CO SONG" : "XE: MAT SONG", 1);
  if (haveSt) { char r[14]; snprintf(r, sizeof(r), "RAC DO:%u", st.red); text(128 - textW(r, 1), 0, r, 1); }
  fill(0, 10, 128, 1, true);
  if (everLink && !link && phase != SENDING) {   // da tung co song, nay mat: khong hien ket qua lenh cu
    center(14, "MAT SONG", 2); center(35, "XE?", 2, true); center(55, "Kiem tra bo motor", 1); return;
  }
  if (drawCommand(now, haveSt)) return;
  if (haveSt) { drawStatus(); return; }
  center(14, "SAN SANG", 2);
  center(38, "BTN8 HIEU CHUAN", 1);
  center(50, "BTN9 RUN / DUNG", 1);
}

// ===== KHOI DONG / VONG LAP =====
void begin() {
  const uint8_t pairs[2][2] = {{PIN_A, PIN_B}, {PIN_B, PIN_A}};
  for (auto& pr : pairs) {
    Wire.begin(pr[0], pr[1], I2C_HZ); Wire.setTimeOut(10);
    if (probe()) { sda = pr[0]; scl = pr[1]; found = true; break; }
    Wire.end();
  }
  if (!found) { Serial.printf("[OLED] Khong thay man hinh tren GPIO%u/GPIO%u (0x3C/0x3D) - tay cam van chay binh thuong\n", PIN_A, PIN_B); return; }
  Serial.printf("[OLED] Thay man hinh 0x%02X: SDA=GPIO%u SCL=GPIO%u\n", addr, sda, scl);
  if (!initPanel()) { retryAt = millis() + 2000; return; }
  clear(); center(14, "TAY CAM", 2); center(38, "v6.21b-OLED", 1);
  for (uint8_t p = 0; p < 8; p++) if (!pushPage(p)) { ok = false; retryAt = millis() + 2000; return; }
  composeAt = millis() + 700;   // giu man hinh chao 0,7 s
  dirtyAll = false;
}
void link(uint32_t at) { linkAt = at; everLink = true; }
void status(const LrStatus& s, uint32_t at, uint32_t now) { st = s; stValid = now - at < STATUS_MS; }
void tick(uint32_t now) {
  if (!found) return;
  if (!ok) {   // mat man hinh (long day): thu lai moi 2 s tren dung 2 chan da tim thay
    if ((int32_t)(now - retryAt) < 0) return;
    retryAt = now + 2000;
    if (!probe() || !initPanel()) { ok = false; return; }
    memset(shown, 0xAA, sizeof(shown));   // ve lai toan bo
  }
  if ((int32_t)(now - composeAt) >= 0) { composeAt = now + 100; compose(now); }
  if (dirtyAll) { memset(shown, 0xAA, sizeof(shown)); dirtyAll = false; }
  for (uint8_t k = 0; k < 8; k++) {   // gui toi da 1 trang moi lan goi
    uint8_t p = (nextPage + k) & 7;
    if (memcmp(fb[p], shown[p], 128) != 0) {
      if (!pushPage(p)) { ok = false; retryAt = now + 2000; return; }
      nextPage = (p + 1) & 7; return;
    }
  }
}
}
