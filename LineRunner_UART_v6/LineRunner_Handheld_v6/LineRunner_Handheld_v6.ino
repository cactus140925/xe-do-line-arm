/*
 * TAY CAM ESP32-S3 - 12 NUT (LineRunner v6.10), ESP-NOW KENH 1, CHI 1 PEER = BO MOTOR (MAC cu 48:27:E2:F1:AC:38).
 * v6.10: canh tay da noi vao BO DO LINE (sensor). Bo sensor tat WiFi (LDR GPIO11-14 la ADC2) nen goi canh tay
 *        gui toi BO MOTOR, bo motor chuyen qua UART 4/5 sang bo sensor va tra ACK canh tay. MAC tay cam giu D8:85:AC:CB:02:6C.
 *   1) CANH TAY 3 TRUC + GIAC HUT (qua bo motor -> bo sensor):
 *      - BTN1 / BTN7  : Y. DOWN / Y. UP
 *      - BTN2 / BTN10 : X. DOWN / X. UP
 *      - BTN5 / BTN11 : Z. DOWN / Z. UP
 *      - BTN6         : ON/OFF BOM HUT
 *      - BTN12        : ON/OFF VAN XA
 *      - BTN3 / BTN4  : Toc do CHAM / NHANH (canh tay)
 *   2) XE DO LINE - LineRunner v6 (MOTOR_MAC = 48:27:E2:F1:AC:38):
 *      - BTN8         : CALIBRATE (tuong duong CAL_PIN)
 *      - BTN9         : RUN lan 1 = CHAY, nhan lan 2 = DUNG (bo motor tu dao trang thai, nhu tay cam cu)
 *      - BTN8 + BTN9  : STOP      (nhan dong thoi 2 nut)
 *
 * v6.21b-OLED: OLED 0.96" (SSD1306 I2C) o GPIO1 / GPIO2 bao lenh CAL / RUN / STOP da duoc xe nhan chua (xem HandsetOled.h).
 *
 * Da gop san giao thuc CRC16 cua LineRunner_Handheld_v6, khong can file .h ngoai.
 */
#include <Arduino.h>
#include <esp_arduino_version.h>
#include <WiFi.h>
#include <esp_now.h>
#include <esp_wifi.h>
#include <esp_random.h>
#include <cstring>

#if !defined(CONFIG_IDF_TARGET_ESP32S3)
#error "Chon ESP32S3 Dev Module."
#endif

// Theo schematic goc: BTN1..BTN12. Nhan nut noi GPIO xuong GND.
// BTN8 = GPIO 10 (CALIBRATE), BTN9 = GPIO 14 (RUN)
const uint8_t BUTTON_PIN[12] = {4, 5, 6, 7, 15, 8, 11, 10, 14, 12, 13, 9};

// === DIA CHI MAC 3 BOARD ESP32-S3 (CUNG KENH WIFI 1) ===
// v6.10: KHONG con board canh tay rieng (98:C3:77:B4:28:64). Goi canh tay gui toi MOTOR_MAC.
const uint8_t MOTOR_MAC[6]   = {0x48, 0x27, 0xE2, 0xF1, 0xAC, 0x38}; // Xe do line (LineRunner v6)
const uint8_t HANDSET_MAC[6] = {0xD8, 0x85, 0xAC, 0xCB, 0x02, 0x6C}; // Tay cam 12 nut
const uint8_t WIFI_CHANNEL   = 1;

const uint32_t DEBOUNCE_MS  = 20;
const uint32_t HEARTBEAT_MS = 50;

// ============================================================================
// GIAO THUC 1: CANH TAY 3 TRUC (8 BYTE)
// ============================================================================
struct __attribute__((packed)) ControlPacket {
  uint16_t magic;
  uint8_t  version;
  uint8_t  button;
  uint8_t  pressed;
  uint8_t  reserved;
  uint16_t buttons;
};
static_assert(sizeof(ControlPacket) == 8, "Sai kich thuoc ControlPacket");

// flags: bit0=enOn, bit1=pumpOn, bit2=valveOn, bit3=moving
struct __attribute__((packed)) AckPacket {
  uint16_t magic;
  uint8_t  version;
  uint8_t  flags;
  uint16_t buttons;
  uint8_t  motion;
  uint8_t  speedMode;
};
static_assert(sizeof(AckPacket) == 8, "Sai kich thuoc AckPacket");

// ============================================================================
// GIAO THUC 2: XE DO LINE - LineRunner_Handheld_v6 (CHUAN BYTE-FOR-BYTE)
// ============================================================================
constexpr uint32_t LR_MAGIC       = 0x4C523630;
constexpr uint8_t  LR_VERSION     = 6;
constexpr uint8_t  LR_KIND_CMD    = 1;
constexpr uint8_t  LR_KIND_REPLY  = 3;

enum LrAction : uint8_t { LR_CALIBRATE = 1, LR_RUN_COMMAND = 2, LR_STOP = 3 };
enum LrResult : uint8_t {
  LR_PENDING = 1, LR_ACCEPTED = 2, LR_NEED_CAL = 3, LR_BUSY = 4,
  LR_NO_SENSOR = 5, LR_MOTOR_FAULT = 6, LR_TIMED_OUT = 7, LR_CANCELLED = 8
};

struct __attribute__((packed)) LrHeader {
  uint32_t magic, boot, id;
  uint8_t  version, kind;
};
struct __attribute__((packed)) LrCommand {
  LrHeader h;
  uint8_t  action, reserved;
  uint16_t crc;
};
struct __attribute__((packed)) LrReply {
  LrHeader h;
  uint32_t requestBoot, requestId;
  uint8_t  action, result, mode, fault;
  uint16_t crc;
};
static_assert(sizeof(LrCommand) == 18 && sizeof(LrReply) == 28, "Sai kich thuoc LineRunner");

inline uint16_t lrCrc16(const uint8_t* b, size_t n) {
  uint16_t c = 0xFFFF;
  while (n--) {
    c ^= (uint16_t)(*b++) << 8;
    for (uint8_t i = 0; i < 8; i++)
      c = (c & 0x8000) ? (uint16_t)((c << 1) ^ 0x1021) : (uint16_t)(c << 1);
  }
  return c;
}
template <class T> inline void lrSeal(T& p) {
  p.crc = lrCrc16(reinterpret_cast<const uint8_t*>(&p), sizeof(p) - 2);
}
template <class T> inline bool lrValid(const T& p, uint8_t kind) {
  return p.h.magic == LR_MAGIC && p.h.version == LR_VERSION && p.h.kind == kind &&
         p.crc == lrCrc16(reinterpret_cast<const uint8_t*>(&p), sizeof(p) - 2);
}
inline uint32_t lrNonce() { uint32_t n = esp_random(); return n ? n : 1; }

#include "HandsetOled.h"   // v6.21b-OLED

// ============================================================================
// BIEN TRANG THAI CHUNG
// ============================================================================
bool     rawDown[12]    = {};
bool     stableDown[12] = {};
uint32_t changedAt[12]  = {};
uint16_t buttonMask     = 0;
uint32_t lastSend       = 0;
uint32_t lastErrorPrint = 0;
bool     radioOK        = false;
uint32_t txAttempts     = 0;
uint32_t txQueued       = 0;

// ACK tu canh tay
portMUX_TYPE ackMux    = portMUX_INITIALIZER_UNLOCKED;
AckPacket    ackLatest = {};
uint32_t     ackTime   = 0;
uint32_t     ackCount  = 0;

// Hang doi Reply & trang thai 2 nut LineRunner (BTN8 = CAL, BTN9 = RUN)
portMUX_TYPE lrMux        = portMUX_INITIALIZER_UNLOCKED;
LrReply      lrQueue[8]   = {};
uint8_t      lrHead       = 0, lrTail = 0;
LrCommand    lrCmd        = {};
uint32_t     lrBootId     = 0, lrCmdId = 0, lrSentAt = 0, lrCmdAt = 0;
uint32_t     lrChangedAt  = 0, lrGestureAt = 0;
uint8_t      lrRawBtns    = 0, lrBtns = 0, lrLastResult = 0;
bool         lrStartup    = true, lrGestureSent = false, lrChordSent = false, lrPending = false;

// v6.21b-OLED: trang thai xe tu bo motor (goi LrStatus) + luc nhan goi gan nhat tu bo motor
portMUX_TYPE stMux       = portMUX_INITIALIZER_UNLOCKED;
LrStatus     stLatest    = {};
uint32_t     stTime      = 0, motorRxAt = 0;
bool         stHave      = false, motorRxSeen = false;
inline void noteMotorRx() { portENTER_CRITICAL(&stMux); motorRxAt = millis(); motorRxSeen = true; portEXIT_CRITICAL(&stMux); }

// ============================================================================
// CALLBACK NHAN ESP-NOW CHUNG CHO CA 2 PEER (CANH TAY + XE DO LINE)
// ============================================================================
void handleIncoming(const uint8_t* mac, const uint8_t* data, int len) {
  if (!mac || !data) return;

  // 1) Goi ACK canh tay (bo motor tra thay, trang thai lay tu bo sensor)
  if (memcmp(mac, MOTOR_MAC, 6) == 0 && len == (int)sizeof(AckPacket)) {
    AckPacket p;
    memcpy(&p, data, sizeof(p));
    if (p.magic != 0x4143 || p.version != 1) return;
    portENTER_CRITICAL(&ackMux);
    ackLatest = p;
    ackTime = millis();
    ++ackCount;
    portEXIT_CRITICAL(&ackMux);
    noteMotorRx();
    return;
  }

  // 2) Goi Reply tu xe do line (LineRunner v6)
  if (memcmp(mac, MOTOR_MAC, 6) == 0 && len == (int)sizeof(LrReply)) {
    LrReply r;
    memcpy(&r, data, sizeof(r));
    if (!lrValid(r, LR_KIND_REPLY)) return;
    noteMotorRx();
    portENTER_CRITICAL(&lrMux);
    uint8_t next = (lrHead + 1) % 8;
    if (next == lrTail) lrTail = (lrTail + 1) % 8;
    lrQueue[lrHead] = r;
    lrHead = next;
    portEXIT_CRITICAL(&lrMux);
    return;
  }

  // 3) v6.21b-OLED: trang thai xe (bo motor ban moi gui 5 lan/s)
  if (memcmp(mac, MOTOR_MAC, 6) == 0 && len == (int)sizeof(LrStatus)) {
    LrStatus s;
    memcpy(&s, data, sizeof(s));
    if (s.magic != LR_STATUS_MAGIC || s.version != 1) return;
    portENTER_CRITICAL(&stMux);
    stLatest = s; stTime = millis(); stHave = true;
    motorRxAt = stTime; motorRxSeen = true;
    portEXIT_CRITICAL(&stMux);
  }
}

#if ESP_ARDUINO_VERSION_MAJOR >= 3
void onEspNowRecv(const esp_now_recv_info_t* info, const uint8_t* data, int len) {
  if (info) handleIncoming(info->src_addr, data, len);
}
#else
void onEspNowRecv(const uint8_t* mac, const uint8_t* data, int len) {
  handleIncoming(mac, data, len);
}
#endif

bool checkRadioStep(const char* step, esp_err_t result) {
  Serial.printf("[RADIO] %s: %s (%d)\n", step, esp_err_to_name(result), (int)result);
  return result == ESP_OK;
}

bool addPeer(const char* label, const uint8_t mac[6]) {
  esp_now_peer_info_t peer = {};
  memcpy(peer.peer_addr, mac, 6);
  peer.channel = WIFI_CHANNEL;
  peer.ifidx   = WIFI_IF_STA;
  peer.encrypt = false;
  return checkRadioStep(label, esp_now_add_peer(&peer));
}

bool initRadio() {
  WiFi.persistent(false);
  WiFi.setAutoReconnect(false);
  if (!WiFi.mode(WIFI_STA)) { Serial.println("[LOI] WiFi.mode"); return false; }
  WiFi.disconnect(false, false);

  // Dam bao MAC tay cam luon khop HANDSET_MAC (D8:85:AC:CB:02:6C) cho ca 2 peer
  if (esp_wifi_stop() == ESP_OK) {
    esp_wifi_set_mac(WIFI_IF_STA, HANDSET_MAC);
    esp_wifi_start();
  }
  WiFi.setSleep(false);

  if (!checkRadioStep("set channel", esp_wifi_set_channel(WIFI_CHANNEL, WIFI_SECOND_CHAN_NONE))) return false;

  uint8_t own[6];
  if (esp_wifi_get_mac(WIFI_IF_STA, own) == ESP_OK) {
    Serial.printf("MAC tay cam (STA): %02X:%02X:%02X:%02X:%02X:%02X\n",
                  own[0], own[1], own[2], own[3], own[4], own[5]);
  }

  if (!checkRadioStep("esp_now_init", esp_now_init())) return false;
  if (!checkRadioStep("register recv cb", esp_now_register_recv_cb(onEspNowRecv))) return false;
  if (!addPeer("add MOTOR peer", MOTOR_MAC)) return false;
  return true;
}

// ============================================================================
// GUI LENH CANH TAY (toi MOTOR_MAC, bo motor chuyen sang bo sensor)
// ============================================================================
void sendArmState(uint8_t button, bool pressed) {
  // Loai bo bit cua BTN8 (bit7) va BTN9 (bit8) truoc khi gui sang canh tay
  uint16_t armMask = buttonMask & ~((1U << 7) | (1U << 8));
  ControlPacket packet = {0x5243, 1, button, (uint8_t)pressed, 0, armMask};
  esp_err_t result = esp_now_send(MOTOR_MAC, reinterpret_cast<const uint8_t*>(&packet), sizeof(packet)); // v6.10: qua bo motor
  ++txAttempts;
  if (result == ESP_OK) ++txQueued;
  lastSend = millis();

  if (button != 0) {
    Serial.printf("[ARM] GUI BTN%u | %s | mask=0x%03X\n",
                  button, pressed ? "NHAN" : "THA", (unsigned)armMask);
  }
  if (result != ESP_OK && (uint32_t)(millis() - lastErrorPrint) >= 1000) {
    lastErrorPrint = millis();
    Serial.printf("[LOI] gui ESP-NOW canh tay: %d\n", (int)result);
  }
}

// ============================================================================
// GUI LENH & XU LY 2 NUT LINERUNNER (BTN8 = CAL, BTN9 = RUN, BTN8+9 = STOP)
// ============================================================================
const char* lrActionName(uint8_t a) {
  if (a == LR_CALIBRATE) return "CALIBRATE";
  if (a == LR_RUN_COMMAND) return "RUN";
  if (a == LR_STOP) return "STOP";
  return "?";
}

void sendLineRunnerCmd(uint8_t action) {
  if (!radioOK) return;
  lrCmd = {};
  lrCmd.h = LrHeader{LR_MAGIC, lrBootId, ++lrCmdId, LR_VERSION, LR_KIND_CMD};
  lrCmd.action = action;
  lrSeal(lrCmd);
  lrPending = true;
  lrLastResult = 0;
  lrSentAt = lrCmdAt = millis();
  esp_now_send(MOTOR_MAC, reinterpret_cast<const uint8_t*>(&lrCmd), sizeof(lrCmd));
  Ui::onSend(action);   // v6.21b-OLED
  Serial.printf("[LINERUNNER] GUI lenh %s (id=%lu)\n", lrActionName(action), (unsigned long)lrCmdId);
}

void lineRunnerButtonsTick() {
  // BTN8 -> index 7 (CAL), BTN9 -> index 8 (RUN)
  uint8_t raw = (digitalRead(BUTTON_PIN[7]) == LOW ? 1 : 0) |
                (digitalRead(BUTTON_PIN[8]) == LOW ? 2 : 0);
  uint32_t now = millis();
  if (raw != lrRawBtns) {
    lrRawBtns = raw;
    lrChangedAt = now;
  }
  if ((uint32_t)(now - lrChangedAt) < 30) return;

  if (lrBtns != lrRawBtns) {
    uint8_t before = lrBtns;
    lrBtns = lrRawBtns;
    lrGestureAt = now;
    if (!lrStartup && !lrBtns && !lrGestureSent && (before == 1 || before == 2)) {
      sendLineRunnerCmd(before == 1 ? LR_CALIBRATE : LR_RUN_COMMAND);
    }
  }
  if (lrStartup) {
    if (!lrBtns) lrStartup = false;
    return;
  }
  if (lrBtns == 3) {
    if (!lrChordSent) sendLineRunnerCmd(LR_STOP);
    lrChordSent = lrGestureSent = true;
    return;
  }
  if (!lrBtns) {
    lrGestureSent = lrChordSent = false;
    return;
  }
  if (!lrGestureSent && (uint32_t)(now - lrGestureAt) >= 80) {
    sendLineRunnerCmd(lrBtns == 1 ? LR_CALIBRATE : LR_RUN_COMMAND);
    lrGestureSent = true;
  }
}

void lineRunnerRadioTick() {
  while (true) {
    LrReply r;
    bool hasReply = false;
    portENTER_CRITICAL(&lrMux);
    if (lrHead != lrTail) {
      r = lrQueue[lrTail];
      lrTail = (lrTail + 1) % 8;
      hasReply = true;
    }
    portEXIT_CRITICAL(&lrMux);
    if (!hasReply) break;

    if (r.requestBoot != lrBootId || r.requestId != lrCmdId || r.action != lrCmd.action) continue;
    if (!lrPending && r.result == LR_PENDING) continue;
    lrLastResult = r.result;
    Ui::onReply(r.action, r.result, r.mode, r.fault);   // v6.21b-OLED
    if (r.result != LR_PENDING) {
      lrPending = false;
      Serial.printf("[LINERUNNER REPLY] action=%s result=%u mode=%u fault=%u\n",
                    lrActionName(r.action), r.result, r.mode, r.fault);
    }
  }

  uint32_t now = millis();
  if (lrPending && (uint32_t)(now - lrCmdAt) > 6000) {
    lrPending = false;
    lrLastResult = LR_TIMED_OUT;
    Ui::onReply(lrCmd.action, LR_TIMED_OUT, 0, 0);   // v6.21b-OLED
    Serial.println("[LINERUNNER] TIMED OUT (khong thay xe do line phan hoi)");
  }
  if (lrPending && (uint32_t)(now - lrSentAt) >= 180) {
    lrSentAt = now;
    esp_now_send(MOTOR_MAC, reinterpret_cast<const uint8_t*>(&lrCmd), sizeof(lrCmd));
  }
}

void printDiagnostics() {
  static uint32_t last = 0;
  if ((uint32_t)(millis() - last) < 1000) return;
  last = millis();

  AckPacket ack;
  uint32_t stamp, count;
  portENTER_CRITICAL(&ackMux);
  ack = ackLatest; stamp = ackTime; count = ackCount;
  portEXIT_CRITICAL(&ackMux);

  Serial.printf("[TX] mask=0x%03X ARM_ACK=%lu LR_lastRes=%u\n",
                (unsigned)buttonMask, (unsigned long)count, lrLastResult);
  if (count == 0 || (uint32_t)(millis() - stamp) >= 1000) {
    Serial.println("[CANH TAY MAT ACK] Kiem tra: bo motor bat? day UART motor<->sensor? bo sensor da nap v6.10?");
  } else {
    Serial.printf("[ARM ACK] EN=%u BOM=%u VAN=%u MOVING=%u axes=%u speed=%u\n",
                  !!(ack.flags & 1), !!(ack.flags & 2), !!(ack.flags & 4),
                  !!(ack.flags & 8), ack.motion, ack.speedMode);
  }
}

void setup() {
  Serial.begin(115200);
  for (uint8_t i = 0; i < 12; ++i) {
    pinMode(BUTTON_PIN[i], INPUT_PULLUP);
    rawDown[i] = digitalRead(BUTTON_PIN[i]) == LOW;
    changedAt[i] = millis();
  }
  lrBootId = lrNonce();
  delay(500);
  Ui::begin();   // v6.21b-OLED: GPIO1 / GPIO2
  radioOK = initRadio();
  if (!radioOK) {
    Serial.println("LOI KHOI TAO ESP-NOW. Kiem tra MAC va reset.");
  } else {
    Serial.println("=== TAY CAM 12 NUT TICH HOP (CANH TAY + XE DO LINE) ===");
    Serial.println("Canh tay : BTN1/7=Y | BTN2/10=X | BTN5/11=Z | BTN6=BOM | BTN12=VAN | BTN3/4=Cham/Nhanh");
    Serial.println("Do line  : BTN8=CALIBRATE | BTN9=RUN | BTN8+BTN9=STOP");
  }
}

// v6.21b-OLED: chep trang thai tu callback ESP-NOW roi cap nhat man hinh (moi lan toi da 1 trang ~3 ms)
void oledTick() {
  LrStatus s; uint32_t at, rx; bool have, seen;
  portENTER_CRITICAL(&stMux);
  s = stLatest; at = stTime; have = stHave; rx = motorRxAt; seen = motorRxSeen;
  portEXIT_CRITICAL(&stMux);
  uint32_t now = millis();
  if (seen) Ui::link(rx);
  if (have) Ui::status(s, at, now);
  Ui::tick(now);
}

void loop() {
  if (!radioOK) { delay(1); return; }
  uint32_t now = millis();
  uint16_t changedMask = 0;

  for (uint8_t i = 0; i < 12; ++i) {
    bool down = digitalRead(BUTTON_PIN[i]) == LOW;
    if (down != rawDown[i]) {
      rawDown[i] = down;
      changedAt[i] = now;
    }
    if (down != stableDown[i] && (uint32_t)(now - changedAt[i]) >= DEBOUNCE_MS) {
      stableDown[i] = down;
      changedMask |= (1U << i);
      if (down) buttonMask |= (1U << i);
      else buttonMask &= ~(1U << i);
    }
  }

  // Gui trang thai cac nut canh tay (bo qua BTN8 index 7 va BTN9 index 8)
  for (uint8_t i = 0; i < 12; ++i) {
    if (i == 7 || i == 8) continue;
    if (changedMask & (1U << i)) sendArmState(i + 1, stableDown[i]);
  }

  // Heartbeat 50ms sang canh tay
  if ((uint32_t)(now - lastSend) >= HEARTBEAT_MS) sendArmState(0, false);

  // Xu ly 2 nut LineRunner (BTN8 = CALIBRATE, BTN9 = RUN, BTN8+9 = STOP)
  lineRunnerButtonsTick();
  lineRunnerRadioTick();
  oledTick();   // v6.21b-OLED

  printDiagnostics();
  delay(1);
}