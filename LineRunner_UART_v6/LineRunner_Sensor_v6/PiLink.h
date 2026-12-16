#pragma once
// Raspberry Pi 5 bao rac qua UART2 cua bo DO LINE.
//   Pi -> ESP32 : "TRASH_SEEN,<L|R|C>,<cm>\n" (v6.11: ben + khoang cach phia truoc), "TRASH_STOP\n" (cu, van nhan)
//                 va "VISION_OK\n" (nhip song ~300 ms).
//   ESP32 -> Pi : "TRASH_ACK\n" khi nhan, "TRASH_DONE\n" khi xong (tuy chon).
// v6.11 - CO 2 CAM BIEN HONG (VL53L0X o bo motor, so do qua UART khung Robot::TOF):
//   ARMED   camera da thay rac: xe chay tiep binh thuong, cho cam bien hong ben do thay vat (trong cua so quang duong)
//   (WAIT)  cam bien thay rac nhung xe dang o vach/re: cho doan line manh roi moi phanh
//   BRAKE   lenh motor = 0, xe troi (Navigator van theo quang duong nhu v6.9e)
//   REVERSE neu troi qua rac: lui cham toi khi cam bien thay lai rac (+ them chut cho vao giua vat)
//   HOLD    dung HOLD_MS (5 s), coi ALERT_MS dau tien (>= 2 s theo luat)
//   RETURN  tien lai dung quang duong vua lui (Navigator "nham mat": khong thay lai doan vua lui)
//   PICKUP  chay lai, Navigator tiep tuc DUNG buoc lo trinh (ke ca lo trinh cung sa ban)
// Khong co cam bien hong (bo motor cu / khong co khung TOF): y het v6.9e (dung o doan line manh gan nhat).
// v6.12 - CHE DO NHAT RAC KHONG CAMERA (mac dinh): dang chay, cam bien hong BAT KY ben nao thay vat < SEE_MM la dung
//   (cung BRAKE / REVERSE / RETURN nhu tren), coi ALERT_MS, roi DUNG CHO toi khi bam RUN tay cam (hoac "Di tiep" tren web).
//   Vat vua dung se khong lam dung lai: cam bien phai thay TRONG lai (xe da qua vat) moi xet vat moi.
//   Dong TRASH_STOP / TRASH_SEEN cua Pi bi bo qua (van dem, van hien nhip tren web). USE_CAMERA=1 -> nhu v6.11.
// Navigator khong biet minh bi dung: dong ho cua no chay theo toc do MO PHONG; luc lui / tien lai thi dong ho dung han.
// v6.17 - CAMERA MAU TREN PI (v6.27: KMA_v6.27_Binary/main.py; truoc: kma_camera_dual.py, UART2 Pi GPIO4/5 <-> ESP GPIO21/6, 115200):
//   xe dung giua cum -> ESP gui "CHECK,<ma>,<L|R>" -> Pi kiem camera ben do -> "RESULT,<ma>,<L|R>,<RED|NO_RED|UNKNOWN|CALIBRATE|BUSY>[,so rac do]"
//   v6.17c: CHECK kem khoang cach cam bien hong ben do luc xe DA DUNG: "CHECK,<ma>,<L|R>,<mm>" (0 = khong do duoc)
//   -> Pi chon muc nhan mau theo xa / gan. Pi cu (chi nhan 3 truong) phai cap nhat: SEND_DIST=false de gui kieu cu.
//   COI CHI KEU khi RED. Khong phai rac / khong chac / Pi khong tra loi: im lang, cho RUN nhu cu.
//   Moi lan dung = 1 ma; gui lai dung ma do (Pi tra lai ket qua da co, khong kiem lai); ket qua khac ma / lap lai bi bo
//   -> 1 lan dung toi da 1 hoi coi. Pi gui "PI_STATUS,<L>,<R>" (OK / CAL / NOCAM) ~0,5 s/lan de web hien trang thai.
//   Vat da kiem (do / khong phai rac) duoc nho vi tri (TrashMemo.h): lan sau di qua lai cho do -> khong dung, khong coi.
// v6.17a - RAC SAT GIAO LO (chu T / +): truoc day xe RE truoc roi moi dung (khong lui duoc, camera lech). Nay:
//   - can dung ma line chua "em" (dang o vach giao lo) -> DONG BANG Navigator ngay tai do, phanh, lui cho camera vao giua cum,
//     kiem mau / cho RUN, roi chay ve DUNG cho da dong bang -> Navigator di tiep (re) nhu chua co gi.
//   - dang chay qua cum ma toi giao lo (Navigator vao PROBE) -> dong bang, chay thang cham cho cam bien hong qua het cum
//     -> dung / can giua / kiem -> ve cho cu -> re.
//   - giao lo xe se RE (lo trinh L/R) ma chay thang van con trong san: cam bien hong nam sau thanh do line nen chua toi duoc
//     rac sat giao lo -> chay thang cham them (thanh do line -> cam bien hong + 2 cm) de "quet", khong co gi thi lui ve roi re.
//   - het line (giao lo chu T sat mep san, goc san) qua 3 cm thi thoi quet ngay.
//   - dang RE: khong xet cam bien hong (vat thay luc xe quay khong dung duoc cho; vat sat giao lo da duoc quet truoc khi re).
#include <driver/gpio.h>
#include "TrashMemo.h"   // v6.17: nho vi tri vat da kiem mau
#include "FenceRing.h"   // v6.19: san co hang rao: tat cam bien hong phia hang rao tren canh vong ngoai

namespace PiCfg {
constexpr int RX_PIN=21;              // v6.10 (truoc 18, nay la EN canh tay). ESP32 NHAN <- TX cua Pi 5 (UART2: GPIO4 chan 7) hoac USB-TTL 3.3 V
constexpr int TX_PIN=38;              // v6.21e-TX38: doi tu GPIO6 sang GPIO38 (day moi). v6.10: truoc 17, nay la DIR truc X. ESP32 GUI -> RX cua Pi (UART2: GPIO5 chan 29). Khong noi cung duoc
constexpr bool SEND_ACK=true;         // gui TRASH_ACK / TRASH_DONE ve Pi
constexpr int BUZZER_PIN=47;          // v6.10 (truoc 16, nay la STEP truc X). coi qua transistor NPN/MOSFET (hoac module coi). -1 = khong dung
constexpr uint8_t BUZZER_ON=HIGH;     // module coi kich muc THAP -> doi thanh LOW
constexpr uint32_t BUZZER_TONE_HZ=0;  // 0 = coi CHU DONG (cap dien la keu). Coi THU DONG -> 2700
constexpr int LED_PIN=15;             // LED bao rac (tuy chon, noi tiep tro 220-330 ohm). -1 = khong dung
constexpr uint8_t LED_ON=HIGH;
constexpr uint32_t BAUD=115200;       // trung --uart-baud ben Pi
constexpr uint32_t ALERT_MS=2200;     // coi khi xe da dung - VONG 2 (cho nut, khong ton thoi gian)
constexpr uint32_t ALERT_MS_R1=2000;  // v6.24: VONG 1 coi DUNG 2,0 s (luat >= 2 s) - bot 0,2 s moi rac do
constexpr uint32_t HOLD_MS=5000;      // v6.11: xe dung tai rac bao lau (nhat rac). >= ALERT_MS
constexpr uint8_t CALM_SAMPLES=8;     // so mau line manh lien tiep truoc khi dung (~80 ms, nhu vung ket thuc rgThin>=8)
constexpr uint32_t MAX_DEFER_MS=3000; // qua han ma chua dung duoc -> CHI coi, xe van chay (khong pha lo trinh)
constexpr uint8_t MAX_TRIES=3;        // so lan thu dung (huy khi troi vao vach)
constexpr uint32_t REARM_MS=2000;     // sau khi xe chay lai: bo qua bao rac moi (chong bao lai cung vat; Pi cung tu khoa 3.5 s)
constexpr uint32_t VISION_TIMEOUT_MS=2000;
// --- v6.11: 2 cam bien hong VL53L0X (noi o bo motor) ---
constexpr bool USE_TOF=true;          // false = bo qua cam bien hong, dung nhu v6.9e
constexpr uint16_t SEE_MM=100;        // MAC DINH: cam bien hong doc < 100 mm = dang ngang vat. v6.12c: chinh tren web 10..30 cm (luu Flash)
constexpr uint16_t SEE_MIN_MM=100,SEE_MAX_MM=300;
// --- v6.12: che do nhat rac ---
#ifndef LR_USE_CAMERA
#define LR_USE_CAMERA 0
#endif
#ifndef LR_WAIT_BUTTON
#define LR_WAIT_BUTTON 1
#endif
constexpr bool USE_CAMERA=LR_USE_CAMERA;   // 0: bo qua bao rac tu Pi, cam bien hong tu kich. 1: nhu v6.11 (camera bao truoc)
constexpr bool SIDE_AUTO=!USE_CAMERA;      // cam bien hong thay vat la dung (khong can camera)
constexpr bool WAIT_BUTTON=LR_WAIT_BUTTON; // 1: dung o rac cho bam RUN tay cam / "Di tiep" tren web. 0: dung HOLD_MS roi tu di
constexpr uint32_t WAIT_MAX_MS=0;          // 0 = cho mai. >0: cho qua thoi gian nay thi tu di tiep
constexpr uint8_t CLEAR_SAMPLES=5;         // luc RUN va sau khi di tiep: cam bien phai thay TRONG >= 5 lan lien (~0.1 s) moi xet vat moi
constexpr uint8_t TOF_CONFIRM=3;      // v6.14: so lan DO MOI lien tiep < SEE_MM moi tinh (truoc 2, va dem theo khung -> 1 so nhieu bi dem 2 lan)
constexpr uint16_t TOF_MIN_MM=30;     // v6.14: so doc < 30 mm = nhieu (nang chieu cho 1..20 mm) -> bo qua mau (khong tinh co vat / trong)
constexpr uint16_t TOF_JUMP_MM=60;    // v6.14: cac lan thay vat lien tiep phai lech nhau <= 60 mm (vat that dung yen, nhieu thi nhay)
constexpr uint32_t TOF_FRESH_MS=300;  // qua lau khong co so do -> coi nhu khong co cam bien hong
constexpr bool SWAP_SIDES=false;      // lap nguoc trai/phai thi doi thanh true
#ifndef LR_CRUISE_CM_S
#define LR_CRUISE_CM_S 40
#endif
constexpr float CRUISE_CM_S=LR_CRUISE_CM_S;   // TOC DO XE CHAY THANG (cm/s): do thoi gian chay het 1 m roi sua. Dung de doi cm -> thoi gian
constexpr float SLOW_FACTOR=2.5f;     // cua so cho van mo neu xe cham hon CRUISE_CM_S toi 2.5 lan (cua, pin yeu)
constexpr float CAM_TO_TOF_CM=12;     // camera nhin tu diem truoc cam bien hong bao nhieu cm (do tren xe)
constexpr float EARLY_CM=15,LATE_CM=25; // nhan cam bien hong khi da di [d-12-15, d-12+25] cm ke tu luc camera bao rac o d cm
constexpr float DEFAULT_CM=40;        // "TRASH_STOP" cu (khong co khoang cach)
constexpr int REV_PWM=50;             // PWM khi lui / tien lai (cham, phai > 32 moi keo). Lui yeu thi tang
constexpr uint32_t REV_EXTRA_MS=300;  // MAC DINH: lui thay lai rac -> lui them chung nay (v6.12c: 120 -> 300, chinh tren web 0..1500 ms)
constexpr uint32_t REV_EXTRA_MAX_MS=1500;
// --- v6.15: DUNG GIUA CUM VAT CHO CAMERA ---
// Cam bien hong nhin hinh non ~25 do (rong ~4-13 cm o 10-30 cm) nen KHONG thay khe 1 cm: 3 vat sat nhau = 1 "vat dai".
// Che do 1: thay vat thi KHONG dung ngay, chay tiep (van bam line) toi khi cam bien TRONG -> biet dau + cuoi cum ->
// phanh, lui thay lai cuoi cum roi lui them nua chieu dai cum - khoang camera, de camera nam GIUA cum (giua 1 vat neu chi co 1).
constexpr uint8_t PICK_MODE=1;           // MAC DINH: 1 = giua cum cho camera, 0 = dung o dau vat (nhu v6.14). Chinh tren web
constexpr int16_t CAM_MM=20;             // MAC DINH: camera nam SAU cam bien bao nhieu mm (duong = phia duoi xe). Web: -100..200
constexpr int16_t CAM_MIN_MM=-100,CAM_MAX_MM=200;
constexpr uint8_t END_CLEAR=3;           // 3 so do moi lien tiep TRONG = het cum (1 so trong le giua cum khong tinh)
constexpr float CLUSTER_MAX_CM=40;       // thay lien tuc qua 40 cm (vach, thanh sa ban) -> dung luon, khong can giua
constexpr uint32_t REACQ_LAG_MS=50;      // luc lui: can 2 so do moi (~1,5 x 33 ms) moi nhan ra lai cuoi cum
constexpr uint32_t CENTER_MAX_MS=3000;   // lui them toi da
// v6.20: CUM NHIEU VAT (camera nho chi thay ~1 vat): dung lan luot o tung vat - CUOI, GIUA, DAU cum (xe dang o sau cum nen lui dan).
//  So vat uoc tu chieu dai cum CAM BIEN THAY (dong "cam bien thay suot ~X mm" tren web): n = 1 + round((X - CUM_1_VAT) / THEM_1_VAT), 1..3.
//  Do tren xe: dat 1 vat -> X1 = CUM_1_VAT; dat 2 vat sat nhau -> X2, THEM_1_VAT = X2 - X1 (cung don vi web -> sai toc do khai bao tu bu).
//  Vat xa / gan hon 60 mm: cam bien thay rong them / bot 0,44 x chenh lech (non chieu ~25 do). Moi diem hoi Pi 1 lan; RED -> coi + cho RUN (nhat vat do);
//  khong phai rac -> tu sang diem ke. Het cum: chua diem nao RED -> cho RUN nhu cu; da co RED -> tu chay tiep.
//  v6.21: MAC DINH TAT - xe lui ve GIUA cum va Pi dem moi vat trong 1 khung (ca vat bi cat o mep). Bat lai tren web neu can.
//  v6.22: MAC DINH BAT LAI + tach cum theo KICH THUOC THAT cua vat (vat hep nhat / rong nhat / khe nho nhat), toi da 5 vat.
//  So vat = so LON NHAT con vua chieu dai that cua cum (khong bao gio dem thieu -> khong bo sot vat). Du 1 diem: camera roi vao khe,
//  Pi v6.28 chi xet vat gan giua anh -> "khong chac", khong coi.
#ifndef LR_MULTI_POINT
#define LR_MULTI_POINT 1
#endif
constexpr bool MULTI_POINT=LR_MULTI_POINT; // MAC DINH bat (web, luu Flash)
constexpr uint16_t W_MIN_MM=30;           // v6.22 MAC DINH: vat HEP NHAT doc theo line (mm) - hop dat ngang / tru nho
constexpr uint16_t W_MAX_MM=80;           // v6.22 MAC DINH: vat RONG NHAT doc theo line (mm) - hop dat doc
constexpr uint16_t GAP_MIN_MM=50;         // v6.22 MAC DINH: khe NHO NHAT giua 2 vat (mm)
constexpr float APERTURE_MM=24;           // v6.22: cam bien thay 1 vat dai them ~24 mm + 2 x CONE_K x khoang cach (v6.20: vat 4 cm cach 6 cm -> 90 mm)
constexpr float SIZE_TOL_MM=20;           // v6.22: sai so do chieu dai cum (mm): +-1 lan do moi dau + sai mo hinh non. Du -> dung thua 1 diem (an toan), thieu -> bo sot
constexpr uint8_t MAX_POINTS=5;           // v6.22: toi da 5 vat / cum (truoc 3)
// v6.22: CHAY CHAM KHI CAM BIEN HONG DANG THAY VAT -> do mep vat chinh xac hon, khe 5 cm khong bi gop (vat cach cam bien <= ~8 cm)
#ifndef LR_SLOW_PCT
#define LR_SLOW_PCT 50
#endif
constexpr uint8_t SLOW_PCT=LR_SLOW_PCT;   // % toc do chay (phan tren nguong MOVE_PWM) khi dang qua vat. 0 = tat (nhu 6.21f). Web, luu Flash
constexpr uint8_t SLOW_END_CLEAR=2;       // dang bat chay cham: 2 so do moi TRONG lien tiep = het vat (3 nhu cu neu tat chay cham)
// v6.23: % chay cham tinh tren PWM nen THAM CHIEU 70 (6.22), khong tren PWM nen moi -> tang toc chay thang ma TOC DO QUA VAT GIU NHU 6.22
// (50 % -> ~51 PWM o ca nen 70 lan 85): do mep vat / khe 5 cm / diem dung camera chinh xac nhu cu.
#ifndef LR_SLOW_REF_PWM
#define LR_SLOW_REF_PWM 70
#endif
constexpr float SLOW_REF_PWM=LR_SLOW_REF_PWM;
constexpr float REF_MM=60;                // khoang cach ngang luc do CUM_1_VAT
constexpr float CONE_K=0.22f;             // nua non cam bien hong: moi ben thay rong them 0,22 x khoang cach
#ifndef LR_SEND_POINT
#define LR_SEND_POINT 2
#endif
constexpr uint8_t SEND_POINT=LR_SEND_POINT;  // gui "CHECK,<ma>,<L|R>,<mm>,<diem>,<so diem>". 2 (v6.22): MOI lan kiem, ca 1/1. 1: chi khi cum >= 2 diem (6.20..6.21f). 0: kieu v6.17c
// --- v6.17: HOI MAU RAC TU PI (camera hong) ---
#ifndef LR_PI_CHECK
#define LR_PI_CHECK 1
#endif
constexpr bool PI_CHECK=LR_PI_CHECK&&!LR_USE_CAMERA;   // 1: dung giua cum -> hoi Pi; coi CHI khi Pi bao RED. 0: coi moi lan dung (nhu v6.16)
constexpr uint32_t CHECK_DELAY_MS=150;    // xe dung han them chut roi moi hoi (Pi con tu cho them 0,2 s)
constexpr uint32_t CHECK_RESEND_MS=600;   // chua co tra loi -> gui lai CUNG ma (mat dong UART)
constexpr uint32_t CHECK_TIMEOUT_MS=3000; // qua lau khong tra loi -> "Pi khong tra loi": KHONG coi, cho RUN
constexpr uint32_t BUSY_RETRY_MS=300;     // Pi dang ban kiem lan truoc -> hoi lai sau 0,3 s
constexpr uint8_t UNKNOWN_RETRY=1;        // Pi "UNKNOWN" (khong chac) -> hoi lai them 1 lan (ma moi = kiem lai tu dau)
constexpr bool BEEP_EACH_RED=false;       // true: cum co n rac do -> n hoi coi (Pi gui so rac do). false: 1 hoi / lan dung
constexpr uint32_t BEEP_GAP_MS=600;       // nghi giua cac hoi coi (khi BEEP_EACH_RED)
constexpr uint32_t PI_STATUS_TIMEOUT_MS=2000;
// v6.17c: gui khoang cach kem CHECK
// v6.21c: Pi KMA v6.27 Binary KHONG dung khoang cach (chi xet mau + vung duoi anh) -> KHONG gui nua.
//   Cam bien van do khoang cach nhu cu (de nho vi tri rac + hien tren web), chi bo khoi dong CHECK.
//   CHECK thuong: "CHECK,<ma>,<L|R>". Kiem nhieu diem (neu bat): "CHECK,<ma>,<L|R>,0,<diem>,<so diem>" (0 = khong co khoang cach, Pi van loc dai giua anh).
constexpr bool SEND_DIST=false;           // true: gui them "<mm>" nhu v6.17c..6.21b (Pi v6.27 nhan nhung bo qua)
constexpr uint32_t DIST_WIN_MS=300;       // trung vi cac so do trong 0,3 s gan nhat (xe dang dung yen)
constexpr uint8_t DIST_MIN_SAMPLES=2;     // it hon -> dung khoang cach gan nhat luc xe chay qua cum
constexpr uint16_t DIST_MAX_MM=1200;      // xa hon / khong co vat -> coi nhu khong do duoc
// v6.17a: rac sat giao lo
// v6.21d: TAT mac dinh (theo yeu cau): khong dong bang o giao lo, khong chay thang quet giao lo roi lui ve, khong lui ve giao lo.
//   Giao lo (+, T) xe re binh thuong nhu v6.17 -> tranh loi o canh hinh thoi. Doi lai: rac sat giao lo de bi bo sot hon.
#ifndef LR_JUNCTION_STOP
#define LR_JUNCTION_STOP 1   // v6.22: BAT LAI phan "khoa re" cua v6.17a: CHI khi dang co vat o giao lo (khong con quet thang o moi giao lo)
#endif
constexpr bool JUNCTION_STOP=LR_JUNCTION_STOP;   // 0: nhu v6.17 (cho doan line thang roi moi dung -> co the re truoc roi moi dung). 1: nhu v6.17a..6.21c
#ifndef LR_TURN_IGNORE
#define LR_TURN_IGNORE 1
#endif
constexpr bool TURN_IGNORE=LR_TURN_IGNORE;   // v6.21d: dang re / tim line / het lo trinh: bo qua cam bien hong (tach khoi JUNCTION_STOP; 0 = y het v6.17)
#ifndef LR_JUNCTION_SCAN
#define LR_JUNCTION_SCAN 0   // v6.22: TAT quet thang o moi giao lo xe re (6.17a..6.21c: bat -> xe tien roi lui o moi giao lo)
#endif
constexpr bool JUNCTION_SCAN=LR_JUNCTION_SCAN;   // chi co tac dung khi JUNCTION_STOP=1: giao lo xe se RE ma KHONG co vat: van chay thang quet
constexpr int SCAN_PWM=REV_PWM;           // chay thang cham qua giao lo (= REV_PWM: lui ve doi xung thoi gian)
constexpr float SCAN_MAX_CM=40;           // dang qua 1 cum: chay thang toi da (tinh tu diem nhan giao lo)
constexpr int32_t SCAN_EXTRA_MM=20;       // quet: thanh do line -> cam bien hong (MemoCfg::BAR_TO_TOF_MM) + 2 cm
constexpr float SCAN_OFF_LINE_CM=3;       // dang quet ma mat line qua 3 cm (het line chu T / goc san) -> thoi
constexpr float FOLLOW_AIM_CM=1.5;        // dong bang TRUOC vach (dang phanh gap vach): ve truoc diem do 1,5 cm (Navigator thay vach nhu lan dau, khong bao gio qua vach)
// Tu di tiep (khong can RUN) - 0 = dung cho RUN (theo yeu cau). Vong 1 "tu dong hoan toan": dat vd 500 / 300.
constexpr bool REMEMBER_NOT_RED=false;   // true: vat Pi bao KHONG phai rac do cung nho -> lan sau khong dung (nhanh hon). false: lan sau kiem lai
                                          // (cam bien hong bi nang lam dung lech -> camera khong thay rac do -> van con co hoi thu 2)
constexpr uint32_t AUTO_GO_NOT_RED_MS=0;  // Pi bao khong phai rac do / khong chac / im lang: cho bao lau roi tu di
constexpr uint32_t AUTO_GO_RED_MS=0;      // rac do: coi xong cho bao lau roi tu di (vong 2 can nhat tay -> de 0)
// v6.21f: VONG 1 TU DONG. Dung o vat -> hoi mau Pi nhu cu -> co ket qua (RED: coi xong; khong do / khong chac / Pi im / chua hieu chuan)
// -> TU CHAY TIEP toi het sa ban, KHONG can bam RUN. Tat (web, luu Flash) = vong 2: dung cho RUN / "Di tiep" de nhat rac nhu 6.21e.
// v6.23: BAN VONG CO DINH (nap ban nao chay vong do, khong phu thuoc o Flash "auto" cu):
//   LR_ROUND 1 = VONG 1: moi ket qua -> tu chay tiep;  2 = VONG 2: rac do -> coi, DUNG CHO NUT (RUN / tay cam / web "Di tiep"),
//   khong phai rac do -> dung kiem xong TU DI TIEP nhu vong 1;  0 = chon vong tren web (luu Flash) nhu 6.22.
#ifndef LR_ROUND
#define LR_ROUND 0
#endif
constexpr uint8_t ROUND=LR_ROUND;
static_assert(LR_ROUND<=2,"LR_ROUND = 0, 1 hoac 2");
#ifndef LR_AUTO_RUN
#define LR_AUTO_RUN 1
#endif
constexpr bool AUTO_RUN=ROUND?ROUND==1:LR_AUTO_RUN;   // MAC DINH bat (vong 1)
// v6.23: VONG 2 - Pi tra NO_RED -> 0,3 s sau tu di. Khong chac (UNKNOWN) / Pi im / chua hieu chuan: R2_UNSURE_GO 0 = CHO NUT
// (co the van la rac - nguoi nhin roi bam), 1 = tu di nhu NO_RED. Dung ma khong hoi duoc Pi (bao rac kieu cu, nut thu): luon cho nut.
#ifndef LR_R2_UNSURE_GO
#define LR_R2_UNSURE_GO 0
#endif
constexpr bool R2_UNSURE_GO=LR_R2_UNSURE_GO;
constexpr uint32_t R2_NOT_RED_MS=0;      // v6.24: 300 -> 0: Pi bao khong phai rac do la di ngay
constexpr uint32_t AUTO_RED_MS=100;       // tu dong: rac do -> coi xong (2,0 s, xe dung yen) them 0,1 s roi chay (v6.24: 300 -> 100)
constexpr uint32_t AUTO_NOT_RED_MS=0;     // tu dong: khong phai rac do / khong chac / Pi im -> chay NGAY khi co ket qua (v6.24: 300 -> 0)
constexpr uint32_t REV_MAX_MS=2500;   // lui toi da (khong thay lai rac thi dung tai do)
constexpr float REV_MAX_CM=35;        // da troi qua rac xa hon (vi phai cho het vach) -> khong lui, dung tai cho. Da RE / tim line sau khi thay rac -> khong lui
constexpr uint32_t SETTLE_MS=350;     // cho xe dung han sau khi cat lenh lui / tien
// Mo phong ramp cua bo motor (LineRunner_Motor_v6/MotorConfig.h). Doi MotorConfig thi doi theo.
constexpr float DECEL_PWM=300,ACCEL_PWM=180,TURN_DECEL_PWM=600,TURN_ACCEL_PWM=420;
constexpr float MOVE_PWM=32;          // duoi muc PWM nay banh coi nhu khong keo
constexpr float TAU_V=0.12f;          // quan tinh xe (s): toc do tre sau PWM -> xe con troi sau khi PWM ve 0
constexpr float STOPPED_V=0.03f;      // toc do mo phong < 3% toc do chay = coi nhu da dung
constexpr uint32_t BRAKE_MAX_MS=900,PICKUP_MAX_MS=1200;
// Mau co mat nao doi >= CHANGE_DEN (thang 0..1000) so voi mau da nap gan nhat = xe con nhich -> van nap.
constexpr uint16_t CHANGE_DEN=90;
}

HardwareSerial PiUart(2);   // day GPIO (RX_PIN 21 / TX_PIN 38): giu lam du phong
// v6.26: Pi noi qua cong USB goc cua ESP32-S3 (GPIO19/20, cap USB-C "D+ D-") -> Pi thay /dev/ttyACM0.
// Can Arduino IDE: USB Mode = "Hardware CDC and JTAG", USB CDC On Boot = "Disabled" (Serial/Console van la UART0).
// LR_PI_USB 0 = tat (nhu 6.25, chi dung day GPIO). Khong dung che do khac -> tu tat va bao khi dich.
#ifndef LR_PI_USB
#define LR_PI_USB 1
#endif
#if LR_PI_USB && (defined(LR_PI_USB_FORCE) || (defined(ARDUINO_USB_MODE) && ARDUINO_USB_MODE==1))
#include <HWCDC.h>
#define LR_PI_USB_OK 1
// Doi tuong cong USB goc. Loi arduino-esp32 3.x KHONG khai bao san HWCDCSerial khi USB CDC On Boot = Disabled
// -> code tu tao 1 doi tuong HWCDC rieng (PiUsb). Loi 2.0.x da co HWCDCSerial -> dung lai no (tranh 2 doi tuong).
// Cach cu "HWCDC USBSerial;" van dung duoc neu muon: -DLR_PI_USB_OWN=1.
#ifndef LR_PI_USB_OWN
#if defined(ESP_ARDUINO_VERSION_MAJOR) && ESP_ARDUINO_VERSION_MAJOR>=3
#define LR_PI_USB_OWN 1
#else
#define LR_PI_USB_OWN 0
#endif
#endif
#else
#define LR_PI_USB_OK 0
#if LR_PI_USB
#warning "LR_PI_USB: can USB Mode = Hardware CDC and JTAG -> Pi chi nghe duoc qua day GPIO (nhu 6.25)"
#endif
#endif
namespace PiIO {
#if LR_PI_USB_OK
#if LR_PI_USB_OWN && !defined(LR_PI_USB_FORCE)
HWCDC PiUsb;
#else
HWCDC& PiUsb=HWCDCSerial;
#endif
#endif
constexpr uint32_t HEARD_MS=3000;   // coi cong nao "con song" neu nhan duoc DONG DUNG tu Pi trong 3 s
uint32_t heardAt[2]={0,0};bool heard[2]={false,false};   // [0]=GPIO [1]=USB
uint32_t rxCnt[2]={0,0};
inline bool fresh(int k,uint32_t now){return heard[k]&&now-heardAt[k]<HEARD_MS;}
inline void mark(int k,uint32_t now){heard[k]=true;heardAt[k]=now;}
// Tra ve bit 0 = GPIO, bit 1 = USB: cong nao Pi dang noi -> tra loi ve cong do. Chua nghe thay cong nao -> gui ca hai.
inline uint8_t src(uint32_t now){uint8_t m=(fresh(0,now)?1:0)|(fresh(1,now)?2:0);return m;}
inline int usbAvail(){
#if LR_PI_USB_OK
  return PiUsb.available();
#else
  return 0;
#endif
}
inline int usbRead(){
#if LR_PI_USB_OK
  return PiUsb.read();
#else
  return -1;
#endif
}
void begin(){
#if LR_PI_USB_OK
  PiUsb.begin();
  PiUsb.setTxTimeoutMs(0);   // KHONG BAO GIO cho: Pi chua mo cong -> bo dem day thi bo dong, vong do line khong khung
#endif
}
// Ghi mot dong (them \n) vao cong dung. Khong chan.
void send(const char* s,size_t n,uint32_t now){
  uint8_t m=src(now);bool g=m?(m&1):true,u=m?(m&2):true;
  if(g&&PiUart.availableForWrite()>=(int)n+1){PiUart.write((const uint8_t*)s,n);PiUart.write((const uint8_t*)"\n",1);}
#if LR_PI_USB_OK
  if(u&&PiUsb.availableForWrite()>=(int)n+1){PiUsb.write((const uint8_t*)s,n);PiUsb.write((const uint8_t*)"\n",1);}
#else
  (void)u;
#endif
}
}

namespace Pi {
using namespace PiCfg;
enum Phase : uint8_t { IDLE=0, WAIT=1, HOLD=2, PICKUP=3, BEEP=4, BRAKE=5, ARMED=6, REVERSE=7, RETURN=8, JSCAN=9, STEP=10 };   // STEP: v6.20 lui sang vat ke trong cum   // JSCAN: v6.17a chay thang qua giao lo do het cum
Phase phase=IDLE;
uint32_t junkBytes=0,goodLines=0;uint8_t lastRx[16]={},lastN=0,lastPos=0;   // chan doan: byte rac, dong dung, 16 byte cuoi
uint32_t events=0,ignored=0,rxBytes=0,badLines=0,aborts=0,lastVision=0,phaseAt=0,eventAt=0,beepUntil=0,holdUntil=0,lockUntil=0,lastTick=0,rapidAt=0;
uint32_t navClock=0,offset=0,lastNavAt=0;   // offset = tong thoi gian Navigator "khong thay" (xe dung bao rac)
bool visionSeen=false,locked=false,rapidSeen=false,sound=false,retry=false,brakeBad=false;
uint8_t calmRun=0,tries=0;float frac=0,model=0,vel=1,cmd0=1;uint16_t lastDen[8]={};
char text[48];uint8_t used=0;bool junk=false;   // v6.17: 24 -> 48 (RESULT,<10 so>,L,CALIBRATE,n)
// v6.11: cam bien hong
uint16_t seeMm=SEE_MM;uint32_t revExtraMs=REV_EXTRA_MS;   // v6.12c: gia tri dang dung (web chinh, luu Flash)
uint8_t pickMode=PICK_MODE;int16_t camMm=CAM_MM,camMmR=CAM_MM;   // v6.15 (web, luu Flash). v6.16: camMm = camera TRAI, camMmR = camera PHAI
inline int16_t camOf(int s){return s==1?camMmR:camMm;}
uint16_t runMin[2]={0xFFFF,0xFFFF},lastDistMm=0;   // v6.16: khoang cach gan nhat toi cum (de uoc chieu dai that)
// v6.15: theo doi cum vat tung ben (thoi gian Navigator ~ quang duong o toc do chay)
uint32_t runStart[2]={0,0},firstClear[2]={0,0};uint8_t clearRun[2]={255,255};int8_t passSide=-1;uint32_t lastClusterNav=0,revNeedMs=0;uint32_t centered=0;
// v6.15a: cuoi cum vua dung (de nhan cum KE TIEP da bat dau trong luc phanh), so trong lien tiep luc lui, chinh tien them
uint32_t lastEnd[2]={0,0};bool lastEndOk[2]={false,false},needClear=false,fixing=false;uint8_t rawClear[2]={0,0};uint32_t fixMs=0,fixAt=0,fixSubMs=0,nextStarts=0;
uint8_t tofDiag=0,tofRetry[2]={0,0};   // v6.12b: chan doan khoi dong cam bien (tu bo motor)
uint16_t hMm[2][8]={};uint32_t hAt[2][8]={};uint8_t hPos[2]={0,0};   // v6.17c: 8 so do hop le gan nhat moi ben
uint16_t tofMm[2]={0,0};bool tofOk[2]={false,false},tofSeen=false;uint32_t tofAt=0,tofSeq=0,tofUsed=0;
// v6.14: theo TUNG BEN: so do hop le moi (dem 1 lan), luc co so hop le, so mau nhieu da bo, tin hieu / nen (chan doan tu bo motor)
uint32_t sideSeq[2]={0,0},sideUsed[2]={0,0},tofValidAt[2]={0,0},tofNoise[2]={0,0};uint16_t tofSig[2]={0,0},tofAmb[2]={0,0},lastSee[2]={0,0};uint8_t seeRun[2]={0,0};uint8_t motorNoise[2]={0,0};bool motorV614=false;
char armSide='?';float armCm=DEFAULT_CM;uint32_t armAt=0,trigAt=0,stopAt=0,revCmdMs=0,acqAt=0;
int8_t trigSide=-1;uint8_t confirm[2]={0,0};bool tofMode=false,blind=false,revStop=false,acq=false,turned=false;
bool frozen=false,fzProbe=false,scanAbort=false,lineOk=true,scanTimed=false;uint8_t scanStage=0;uint32_t scanGoAt=0,scanCmdMs=0,fzBrakeNav=0;uint8_t lineMask=0x18;uint32_t fzClock=0,scanFrom=0,scanLen=0,lineAt=0,lastScanJ=0xFFFFFFFF,jStops=0,scans=0,scanAborts=0;int8_t retDir=1;uint16_t fzSeq=0;   // v6.17a: Navigator dong bang tai fzClock (xe phai ve dung cho do)
uint32_t sideStops=0,reverses=0,reacquired=0,fallbacks=0,camIgnored=0;   // dem cho web / kiem thu
bool skipSeg=false;   // v6.30: dang o buoc lo trinh di lai duong cu va bat che do bo kiem (SegSkip.h) -> khong xet rac
bool armedSide[2]={false,false},waitPick=false,resumeReq=false,suspended=false;uint8_t clearCnt[2]={0,0};      // v6.12; suspended: v6.13 dang lui ve dich, khong xet rac
// v6.17: hoi mau Pi
enum : uint8_t { CK_IDLE=0, CK_WAIT=1, CK_DONE=2 };
enum : uint8_t { CR_NONE=0, CR_RED=1, CR_NOT=2, CR_UNKNOWN=3, CR_CAL=4, CR_NOANS=5 };
uint8_t ckState=CK_IDLE,ckResult=CR_NONE,ckCount=0,ckRetry=0,beepsLeft=0;char ckSide='L';bool ckTest=false;
uint16_t ckDist=0;uint32_t ckDistId=0;   // v6.17c: khoang cach gui kem ma hien tai (chot theo ma: gui lai cung ma = cung so)
uint32_t ckId=0,ckBase=0,ckSeq=0,ckStart=0,ckNext=0,ckSends=0,ckFirst=0,ckMs=0,ckDoneAt=0;
uint32_t runRed=0;   // v6.17b: so rac do trong lan chay nay (OLED; v6.21: cong so vat Pi dem); RUN -> 0
uint32_t nRed=0,nNot=0,nUnk=0,nCal=0,nNoAns=0,nStale=0,nBusy=0,nMissed=0,redObjects=0,nKnown=0;
uint8_t piCam[2]={0,0};uint32_t piStatusAt=0;bool piStatusSeen=false;   // 0 chua biet, 1 OK, 2 CAL (chua hieu chuan), 3 NOCAM
bool pendOk=false;uint32_t pendT=0;int8_t pendSide=0;uint16_t pendDist=0,pendVisit=0;int32_t pendX=0,pendY=0;bool aimOk=false,pendNode=false;   // vi tri cum dang kiem (de nho)

uint8_t slowSt=0;uint32_t slowAt=0,slowPasses=0;   // v6.22: 0 binh thuong, 1 dang cham (qua vat), 2 dang tang toc lai (dong ho van theo mo hinh)
inline bool waitingPick(){return phase==HOLD&&waitPick;}   // v6.12: dang dung cho nhat rac (bao bo motor: RUN = di tiep)
inline bool scaled(){return phase==BRAKE||phase==HOLD||phase==PICKUP||phase==REVERSE||phase==RETURN||phase==JSCAN||phase==STEP||slowSt!=0;}   // v6.22: chay cham -> dong ho Navigator = quang duong
// v6.20: kiem nhieu diem trong 1 cum
bool multiOn=MULTI_POINT;uint16_t wMinMm=W_MIN_MM,gapMm=GAP_MIN_MM,wMaxMm=W_MAX_MM;uint8_t slowPct=SLOW_PCT;   // gia tri dang dung (web, Flash "multi2")
inline uint8_t endClr(){return slowPct?SLOW_END_CLEAR:END_CLEAR;}   // v6.22
bool autoOn=AUTO_RUN;uint32_t autoGoes=0;   // v6.21f: vong 1 tu chay tiep (web, Flash); so lan tu di tiep
inline uint32_t alertMs(){return autoOn?ALERT_MS_R1:ALERT_MS;}   // v6.24: vong 1 coi 2,0 s, vong 2 2,2 s
bool holdRed=false;uint32_t btnGoes=0;   // v6.23: lan dung nay da co RED (ca camera ben kia) -> vong 2 cho nut; so lan di tiep bang NUT (RUN / web)
uint8_t mpN=1,mpIdx=0,mpRed=0;float mpPos[MAX_POINTS]={0,0,0,0,0};float mpStepMs=0;uint32_t stepCmdMs=0,multiStops=0,multiPoints=0;bool stepStop=false;
inline bool holding(){return phase==BRAKE||phase==HOLD||((phase==REVERSE||phase==RETURN||phase==STEP)&&(phase==STEP?stepStop:revStop));}   // lenh motor = 0
inline bool slowPhase(){return phase==IDLE||phase==WAIT||phase==PICKUP;}   // v6.22: Navigator dang lai xe
inline float slowK(){float k=(float)slowPct/100.0f,c=(float)nav.cfg.cruise;if(c>SLOW_REF_PWM)k*=(SLOW_REF_PWM-MOVE_PWM)/(c-MOVE_PWM);return k;}   // v6.23
inline float slowF(float c){return c<=MOVE_PWM?c:MOVE_PWM+(c-MOVE_PWM)*slowK();}
inline int slowPwm(int x){int a=x<0?-x:x;if(a<=(int)MOVE_PWM)return x;int v=(int)lroundf(slowF((float)a));return x<0?-v:v;}
// Lenh motor thay cho Navigator khi dang bao rac. Tra ve true = da thay.
inline bool drive(int& l,int& r){
  if(phase==STEP&&!stepStop){l=r=-REV_PWM;return true;}   // v6.20: lui sang vat ke trong cum
  if((phase==REVERSE||phase==RETURN)&&!revStop){l=r=(phase==REVERSE?-REV_PWM:retDir*REV_PWM);return true;}
  if(phase==JSCAN){l=r=scanStage?SCAN_PWM:0;return true;}   // v6.17a: dung han roi chay thang (khong bam line, Navigator dong bang)
  if(phase==REVERSE&&fixing&&lastTick-fixAt<fixMs){l=r=REV_PWM;return true;}   // v6.15a: tien lai chut sau khi lui qua tam
  if(holding()){l=r=0;return true;}
  if(slowSt==1&&slowPhase()){l=slowPwm(l);r=slowPwm(r);return true;}   // v6.22: qua vat: giu ty le 2 banh (cung duong cong), cham hon
  return false;
}
inline int outL(){int l=nav.left,r=nav.right;drive(l,r);return l;}
inline int outR(){int l=nav.left,r=nav.right;drive(l,r);return r;}
// Dong ho cua Navigator. Khong bao rac: dung millis() (offset=0) -> hanh vi y het v6.9d.
inline uint32_t navAt(uint32_t realNow){return scaled()?navClock:realNow-offset;}
inline bool changed(const uint16_t* den){
  for(uint8_t i=0;i<8;i++){int d=(int)den[i]-(int)lastDen[i];if(d>=(int)CHANGE_DEN||d<=-(int)CHANGE_DEN)return true;}
  return false;
}
// Khong bao rac: luon nap. Dang dung/khoi dong: du ~10 ms "quang duong" mo phong HOAC mau doi that.
// Dang lui / dung sau khi lui / tien lai: KHONG nap (cam bien thay lai doan line cu -> khong duoc dem vach 2 lan).
inline bool navDue(const uint16_t* den){return !blind&&!frozen&&(!scaled()||navClock-lastNavAt>=(slowSt==1?2u:10u)||changed(den));}   // v6.22: chay cham van bam line deu
inline void navDone(uint32_t t,bool calm,const uint16_t* den){
  lastNavAt=t;memcpy(lastDen,den,sizeof(lastDen));calmRun=calm?(calmRun<255?calmRun+1:255):0;
  if(phase==BRAKE&&!calm&&!frozen)brakeBad=true;   // dang troi ma gap vach / mat line -> huy lan dung nay (v6.17a: preNav() thuong da dong bang truoc)
  if(tofMode&&(nav.state==Drive::TURN_LEFT||nav.state==Drive::TURN_RIGHT||nav.state==Drive::SEARCH))turned=true;   // da re: khong lui qua khuc re
}
inline bool alive(uint32_t now){return visionSeen&&now-lastVision<VISION_TIMEOUT_MS;}
inline uint32_t age(uint32_t now){if(!visionSeen)return 65535;uint32_t a=now-lastVision;return a>65535?65535:a;}
inline float command(){return (abs(nav.left)+abs(nav.right))*0.5f;}
inline float effCmd(){float c=command();return (slowSt==1&&slowPhase())?slowF(c):c;}   // v6.22: lenh that (dang cham)
inline float speedOf(float pwm){float v=(pwm-MOVE_PWM)/(cmd0-MOVE_PWM);return v<0?0:v>1?1:v;}
// v6.22: ms Navigator / mm DO THAT tu cac doan 1,5 m da di (nho vi tri); chua co -> theo CRUISE_CM_S (nhu cu).
// Moi doi cm <-> ms (cum toi da 40 cm, lui toi da, quet, kich thuoc vat, camera) dung toc do do that -> khong can khai dung CRUISE_CM_S.
inline float navPerMm(){return Memo::msPerMm>0?Memo::msPerMm:Memo::defaultMsPerMm();}
inline uint32_t cmMs(float cm){return cm<=0?0:(uint32_t)(cm*10.0f*navPerMm());}   // cm -> ms Navigator (o toc do chay)
// Cam bien hong
inline bool tofAlive(uint32_t now){return USE_TOF&&tofSeen&&now-tofAt<TOF_FRESH_MS&&(tofOk[0]||tofOk[1]);}
inline bool sees(int s,uint32_t now){return s>=0&&s<2&&tofOk[s]&&now-tofValidAt[s]<TOF_FRESH_MS&&tofMm[s]<seeMm;}
// v6.14: chac chan dang thay (>= 2 so do moi lien tiep) - dung khi lui tim lai vat
inline bool seesSure(int s,uint32_t now){return sees(s,now)&&seeRun[s]>=2;}
// Goi tu readMotor() khi nhan khung TOF (mm, 0xFFFF = khong co vat, 0xFFFE = nhieu/bo). bit0/bit1 = trai/phai hoat dong.
// v6.14: bit4 = bo motor v6.14 -> bit2/bit3 = trai/phai co so do MOI trong khung nay (khung cu: coi nhu ca hai moi).
void tof(int16_t l,int16_t r,uint8_t flags,uint32_t now){
  uint16_t v[2]={(uint16_t)l,(uint16_t)r};bool o[2]={(flags&1)!=0,(flags&2)!=0};
  motorV614=(flags&0x10)!=0;bool f[2]={!motorV614||(flags&4),!motorV614||(flags&8)};
  if(SWAP_SIDES){uint16_t t=v[0];v[0]=v[1];v[1]=t;bool b=o[0];o[0]=o[1];o[1]=b;b=f[0];f[0]=f[1];f[1]=b;}
  for(int s=0;s<2;s++){
    tofOk[s]=o[s];
    if(!o[s]){seeRun[s]=0;continue;}
    if(!f[s])continue;                                   // so cu gui lai: khong dem lan nua
    if(v[s]==0xFFFE||v[s]<TOF_MIN_MM){++tofNoise[s];continue;}   // nhieu: bo qua, giu so hop le truoc
    tofMm[s]=v[s];tofValidAt[s]=now;++sideSeq[s];hMm[s][hPos[s]]=v[s];hAt[s][hPos[s]]=now;hPos[s]=(hPos[s]+1)&7;   // v6.17c
    if(v[s]<seeMm)rawClear[s]=0;else if(rawClear[s]<255)++rawClear[s];
    if(!blind){uint32_t t=navAt(now);   // v6.15: dau cum = so thay dau tien sau >= END_CLEAR so trong; cuoi cum = so trong dau tien
      if(v[s]<seeMm){if(clearRun[s]>=endClr()){runStart[s]=t;runMin[s]=0xFFFF;}clearRun[s]=0;if(v[s]<runMin[s])runMin[s]=v[s];}   // v6.15a: luc lui / tien lai (mu) khong ghi
      else{if(clearRun[s]==0)firstClear[s]=t;if(clearRun[s]<255)++clearRun[s];}}
    if(v[s]<seeMm){seeRun[s]=(seeRun[s]&&(v[s]>lastSee[s]?v[s]-lastSee[s]:lastSee[s]-v[s])>TOF_JUMP_MM)?1:(seeRun[s]<255?seeRun[s]+1:255);lastSee[s]=v[s];}
    else seeRun[s]=0;
  }
  tofAt=now;tofSeen=true;++tofSeq;
}
// v6.14: chan doan tu bo motor (khung TOF): so mau nhieu (dem vong 8 bit), tin hieu & nen (1/128 MCPS)
void tofRates(uint16_t age,uint32_t sigs,uint32_t ambs){
  if(!motorV614)return;uint16_t sg[2]={(uint16_t)(sigs>>16),(uint16_t)sigs},am[2]={(uint16_t)(ambs>>16),(uint16_t)ambs};uint8_t nz[2]={(uint8_t)age,(uint8_t)(age>>8)};
  if(SWAP_SIDES){uint16_t t=sg[0];sg[0]=sg[1];sg[1]=t;t=am[0];am[0]=am[1];am[1]=t;uint8_t u=nz[0];nz[0]=nz[1];nz[1]=u;}
  for(int s=0;s<2;s++){tofSig[s]=sg[s];tofAmb[s]=am[s];motorNoise[s]=nz[s];}
}

void tell(const char* s){
  size_t n=strlen(s);
  if(SEND_ACK)PiIO::send(s,n,millis());
}
void setOut(bool on){
  if(on==sound){return;}
  sound=on;
  if(BUZZER_PIN>=0){
    if(BUZZER_TONE_HZ){if(on)tone(BUZZER_PIN,BUZZER_TONE_HZ);else noTone(BUZZER_PIN);}
    else digitalWrite(BUZZER_PIN,on?BUZZER_ON:(BUZZER_ON==HIGH?LOW:HIGH));
  }
  if(LED_PIN>=0)digitalWrite(LED_PIN,on?LED_ON:(LED_ON==HIGH?LOW:HIGH));
}
// ===== v6.17: hoi mau Pi =====
void leaveScaled(uint32_t now);
void sendLine(const char* s){size_t n=strlen(s);PiIO::send(s,n,millis());}
void newId(){ckId=1+(ckBase+(++ckSeq))%999999999UL;}   // <= 9 chu so; ckBase ngau nhien moi lan bat nguon -> khong trung ma cu Pi con nho
void ckBegin(uint32_t now,int side,bool test){
  ckState=CK_WAIT;ckResult=CR_NONE;ckCount=0;ckSide=side==1?'R':'L';ckTest=test;ckRetry=UNKNOWN_RETRY;
  newId();ckStart=ckFirst=now;ckNext=now+CHECK_DELAY_MS;ckSends=0;ckMs=0;
}
// v6.17c: khoang cach (mm, mat cam bien -> be mat vat) ben s luc xe dung: trung vi so do trong DIST_WIN_MS. Thieu so -> khoang cach
// gan nhat luc chay qua cum (runMin). Khong co -> 0.
uint16_t distNow(int s,uint32_t now){
  if(s<0||s>1)return 0;
  uint16_t v[8];uint8_t n=0;
  if(tofOk[s])for(int i=0;i<8;i++)if(hAt[s][i]&&now-hAt[s][i]<=DIST_WIN_MS)v[n++]=hMm[s][i];
  if(n>=DIST_MIN_SAMPLES){
    for(int i=1;i<n;i++){uint16_t x=v[i];int j=i-1;while(j>=0&&v[j]>x){v[j+1]=v[j];--j;}v[j+1]=x;}
    uint16_t m=v[n/2];if(m>0&&m<=DIST_MAX_MM)return m;
  }
  return (runMin[s]>0&&runMin[s]<=DIST_MAX_MM)?runMin[s]:0;
}
void ckSend(uint32_t now){
  if(ckDistId!=ckId){ckDist=distNow(ckSide=='R'?1:0,now);ckDistId=ckId;}
  char b[40];
  if(SEND_POINT==2||(SEND_POINT==1&&mpN>1&&!ckTest))snprintf(b,sizeof(b),"CHECK,%lu,%c,%u,%u,%u",(unsigned long)ckId,ckSide,(unsigned)(SEND_DIST?ckDist:0),(unsigned)(ckTest?1:mpIdx+1),(unsigned)(ckTest?1:mpN));   // v6.22: LUON gui diem k/n (ca 1/1, ca nut thu) -> Pi v6.28 chi xet vat gan giua anh; Pi v6.27: 1/1 nhu cu   // v6.20; v6.21c: khong gui khoang cach -> truong mm = 0
  else if(SEND_DIST)snprintf(b,sizeof(b),"CHECK,%lu,%c,%u",(unsigned long)ckId,ckSide,(unsigned)ckDist);
  else snprintf(b,sizeof(b),"CHECK,%lu,%c",(unsigned long)ckId,ckSide);sendLine(b);++ckSends;ckNext=now+CHECK_RESEND_MS;}
void ckEnd(uint32_t now,uint8_t r,uint8_t cnt){
  ckState=CK_DONE;ckResult=r;ckCount=cnt;ckMs=now-ckFirst;ckDoneAt=now;
  // v6.21: OLED cong SO rac do Pi dem (RED,2 -> +2). v6.21a: sua loi chu thich nuot mat cac bo dem NO_RED / UNKNOWN / CALIBRATE / khong tra loi
  if(r==CR_RED){++nRed;redObjects+=cnt?cnt:1;if(!ckTest){runRed+=cnt?cnt:1;++mpRed;holdRed=true;}}   // v6.23: holdRed
  else if(r==CR_NOT)++nNot;else if(r==CR_UNKNOWN)++nUnk;else if(r==CR_CAL)++nCal;else if(r==CR_NOANS)++nNoAns;
  // nho: RED luon; NO_RED chi khi REMEMBER_NOT_RED va xe da lui ve DUNG cum (cam bien nhan lai vat)
  if(r==CR_RED){   // COI: chi o day, 1 lan cho 1 ma
    uint8_t ex=(BEEP_EACH_RED&&cnt>1)?cnt-1:0;
    if(!ckTest&&(int32_t)(beepUntil-now)>0)beepsLeft+=1+ex;   // v6.22: dang coi cho vat truoc (ben kia / diem truoc) -> them 1 hoi coi RIENG sau quang nghi
    else{beepUntil=now+alertMs();beepsLeft=ex;}
    if(ckTest&&phase==IDLE){phase=BEEP;phaseAt=now;}
  }
  // v6.20: cum nhieu diem: nho 1 lan cho ca cum (diem RED dau tien; khong co RED thi o diem cuoi)
  bool last=ckTest||mpIdx+1>=mpN;
  bool rem=!ckTest&&pendOk&&(r==CR_RED||(REMEMBER_NOT_RED&&r==CR_NOT&&aimOk&&last&&!mpRed));
  if(rem)Memo::remember(pendT,pendSide,pendDist,r==CR_RED?Memo::RED:Memo::NOT_RED,cnt,pendVisit,pendX,pendY,pendNode);
  if(rem||last)pendOk=false;
}
void ckTick(uint32_t now){
  if(ckState!=CK_WAIT)return;
  if(now-ckStart>=CHECK_TIMEOUT_MS){ckEnd(now,CR_NOANS,0);return;}
  if((int32_t)(now-ckNext)>=0)ckSend(now);
}
void ckCancel(){if(ckState==CK_WAIT){ckState=CK_IDLE;pendOk=false;}}
// RESULT,<ma>,<L|R>,<tu>[,<so>]
void onResult(const char* p,uint32_t now){
  char* end=nullptr;unsigned long id=strtoul(p,&end,10);
  if(!end||end==p||end-p>10||*end!=','){++badLines;return;}
  char side=end[1];if((side!='L'&&side!='R')||end[2]!=','){++badLines;return;}
  const char* w=end+3;char word[12];uint8_t k=0;while(*w&&*w!=','&&k<sizeof(word)-1)word[k++]=*w++;word[k]=0;
  int cnt=0;if(*w==','){char* e2=nullptr;long c=strtol(w+1,&e2,10);if(e2&&e2!=w+1&&*e2==0&&c>=0&&c<=20)cnt=(int)c;}
  ++goodLines;
  if(ckState!=CK_WAIT||id!=ckId||side!=ckSide){++nStale;return;}   // ket qua cu / lap lai / khac ben -> bo (KHONG coi lan 2)
  if(!strcmp(word,"BUSY")){++nBusy;ckNext=now+BUSY_RETRY_MS;return;}
  if(!strcmp(word,"RED")){ckEnd(now,CR_RED,(uint8_t)(cnt>0?cnt:1));return;}
  if(!strcmp(word,"NO_RED")){ckEnd(now,CR_NOT,0);return;}
  if(!strcmp(word,"CALIBRATE")){ckEnd(now,CR_CAL,0);return;}
  if(ckRetry){--ckRetry;newId();ckStart=now;ckNext=now;return;}   // UNKNOWN: kiem lai 1 lan (ma moi)
  ckEnd(now,CR_UNKNOWN,0);
}
// PI_STATUS,<L>,<R>: OK / CAL / NOCAM
void onStatus(const char* p,uint32_t now){
  uint8_t v[2]={0,0};
  for(int s=0;s<2;s++){
    if(!strncmp(p,"OK",2)){v[s]=1;p+=2;}else if(!strncmp(p,"CAL",3)){v[s]=2;p+=3;}else if(!strncmp(p,"NOCAM",5)){v[s]=3;p+=5;}else{++badLines;return;}
    if(s==0){if(*p!=','){++badLines;return;}++p;}
  }
  if(*p){++badLines;return;}
  piCam[0]=v[0];piCam[1]=v[1];piStatusAt=now;piStatusSeen=true;visionSeen=true;lastVision=now;++goodLines;
}
inline bool piStatusAlive(uint32_t now){return piStatusSeen&&now-piStatusAt<PI_STATUS_TIMEOUT_MS;}
// Xe dang chay / dang lui: ma gioi thieu khong lien quan. Dung xe (khong chay) moi cho thu.
bool testCheck(int side,uint32_t now){
  if(!PI_CHECK||running||phase!=IDLE||ckState==CK_WAIT)return false;
  pendOk=false;ckBegin(now,side,true);return true;
}
// Khong dung duoc o cum (dang re / vach) qua lau: KHONG coi (chua biet mau), bo qua cum do
void skipSilent(uint32_t now){if(scaled())leaveScaled(now);frozen=false;Memo::fzNow=0;blind=false;phase=IDLE;retry=false;tofMode=false;pendOk=false;++nMissed;nav.markTrash(false);}
void begin(){
  if(BUZZER_PIN>=0){pinMode(BUZZER_PIN,OUTPUT);digitalWrite(BUZZER_PIN,BUZZER_ON==HIGH?LOW:HIGH);}
  if(LED_PIN>=0){pinMode(LED_PIN,OUTPUT);digitalWrite(LED_PIN,LED_ON==HIGH?LOW:HIGH);}
  PiUart.begin(BAUD,SERIAL_8N1,RX_PIN,TX_PIN);PiIO::begin();
  ckBase=esp_random()%999999999UL;   // v6.17
  gpio_pullup_en((gpio_num_t)RX_PIN);   // rut day Pi: chan RX khong tha noi -> khong ra rac
  lastTick=millis();
}
void leaveScaled(uint32_t now){if(frozen){navClock=fzClock;frozen=false;Memo::fzNow=0;}offset=now-navClock;frac=0;}
void startBrake(uint32_t now){
  if(!scaled()){navClock=now-offset;frac=0;cmd0=fmaxf(MOVE_PWM+5,command());model=cmd0;vel=1;}  // Navigator di tiep tu day
  phase=BRAKE;phaseAt=now;brakeBad=false;calmRun=0;++tries;
}
void startHold(uint32_t now){
  phase=HOLD;phaseAt=now;waitPick=WAIT_BUTTON;resumeReq=false;nav.markTrash(true);beepsLeft=0;holdRed=false;
  if(PI_CHECK&&tofMode&&trigSide>=0){beepUntil=now;holdUntil=now+HOLD_MS;ckBegin(now,trigSide,false);}   // v6.17: chua coi - hoi mau truoc
  else{beepUntil=now+alertMs();holdUntil=now+(HOLD_MS>alertMs()?HOLD_MS:alertMs());ckState=CK_IDLE;pendOk=false;}
}
// v6.12: bam RUN tay cam (bo motor gui RESUME) / nut web khi dang cho nhat rac. Coi van keu du ALERT_MS.
bool resume(uint32_t){if(phase==HOLD&&waitPick){resumeReq=true;return true;}return false;}
void disarm(){for(int s=0;s<2;s++){armedSide[s]=false;clearCnt[s]=0;confirm[s]=0;}passSide=-1;}
// v6.22: VAT 2 BEN LINE NGANG NHAU: kiem xong ben trigSide (diem cuoi) ma cam bien BEN KIA dang thay vat -> hoi Pi luon camera ben kia
// tai cho dung nay (truoc day xe chi theo 1 ben -> vat ben kia bi bo sot). Pi v6.28 chi xet vat giua anh: lech nhieu -> "khong chac", khong coi.
bool otherAsk=true,otherAsked=false;uint32_t otherChecks=0;
inline bool otherWanted(uint32_t now){
  if(!otherAsk||otherAsked||!PI_CHECK||!tofMode||trigSide<0||ckState!=CK_DONE||ckTest||mpIdx+1<mpN||!piStatusAlive(now))return false;
  int o=1-trigSide;return sees(o,now)&&!Fence::muted(o,nav.cfg.junctionPolicy==4);
}
void startOther(uint32_t now){
  otherAsked=true;int o=1-trigSide;int32_t ox=0,oy=0;uint16_t dB=distNow(o,now);
  bool okB=PI_CHECK&&pendT&&Memo::locate(pendT,(int8_t)o,dB,ox,oy);   // vat ben kia ~ ngang vat vua kiem (cung thoi diem cam bien qua)
  if(okB&&Memo::known(ox,oy)){++nKnown;++Memo::skipped;return;}   // da kiem o lan di truoc: khong hoi lai
  pendOk=okB;pendSide=(int8_t)o;pendDist=dB;pendX=ox;pendY=oy;   // nho ket qua ben kia (RED) -> lan di sau khong dung lai
  ++otherChecks;ckBegin(now,o,false);
}
void startBeep(uint32_t now,bool moving){
  if(scaled())leaveScaled(now);
  blind=false;phase=BEEP;phaseAt=now;beepUntil=now+alertMs();retry=false;tofMode=false;if(moving)nav.markTrash(false);
}
void finish(uint32_t now){locked=true;lockUntil=now+REARM_MS;if(!PI_CHECK)tell("TRASH_DONE");}
// Xe bi dung tay (STOP) giua chung: thoat che do bao rac, coi cho du neu dang coi.
void abandon(uint32_t now){mpN=1;mpIdx=0;slowSt=0;if(scaled())leaveScaled(now);frozen=false;scanAbort=false;Memo::fzNow=0;blind=false;tofMode=false;waitPick=false;resumeReq=false;phase=IDLE;ckCancel();}
// Xe da dung sau BRAKE: chua toi / da qua rac?
// v6.15a: thoi gian tien (PWM REV_PWM, tu dung yen) de xe di them 'dist' (don vi ms Navigator ~ quang duong o toc do chay),
// theo mo hinh bo motor: PWM tang ACCEL_PWM/s, toc do tre TAU_V, cat lenh thi con troi v*TAU_V.
uint32_t moveMs(float dist){
  float pwm=0,v=0,d=0;
  for(uint32_t t=0;t<=1500;t+=5){
    if(d+v*TAU_V*1000.0f>=dist)return t;
    pwm=fminf((float)REV_PWM,pwm+ACCEL_PWM*0.005f);v+=(speedOf(pwm)-v)*0.005f/(TAU_V+0.005f);d+=v*5.0f;
  }
  return 1500;
}
// Xe da dung sau BRAKE: chua toi / da qua rac?
// ===== v6.17a: dong bang Navigator (rac sat giao lo) =====
inline uint8_t bits(uint8_t m){uint8_t n=0;while(m){n+=m&1;m>>=1;}return n;}
inline uint8_t groupsOf(uint8_t m){uint8_t g=0;bool in=false;for(int i=0;i<8;i++){bool b=(m>>i)&1;if(b&&!in)++g;in=b;}return g;}
inline bool oddMask(uint8_t m){return m==0||bits(m)>=4||groupsOf(m)>1;}   // khong con la line manh (vach giao lo / nhanh / mat line)
// Tu luc nay Navigator KHONG duoc cap nhat; dong ho mo phong van chay theo quang duong (cho cum / phanh / lui).
// Xong lan dung: xe chay ve dung cho dong bang, tra dong ho ve fzClock -> Navigator tiep tuc nhu chua dung.
void freezeNav(uint32_t now){
  if(frozen)return;
  scanTimed=false;
  fzProbe=nav.state==Drive::PROBE;   // PROBE: Navigator da nhan giao lo (xe dang tren vach). FOLLOW: chua thay vach
  if(!scaled()){navClock=now-offset;frac=0;cmd0=fmaxf(MOVE_PWM+5,fmaxf((float)nav.cfg.cruise,command()));model=command();vel=speedOf(model);}
  frozen=true;fzClock=navClock;fzSeq=(uint16_t)(fzSeq%60000+1);Memo::fzNow=fzSeq;
}
void unfreezeNav(){
  if(!frozen)return;
  for(int s=0;s<2;s++){if((int32_t)(runStart[s]-fzClock)>0)runStart[s]=fzClock;if((int32_t)(firstClear[s]-fzClock)>0)firstClear[s]=fzClock;if((int32_t)(lastEnd[s]-fzClock)>0)lastEnd[s]=fzClock;}
  navClock=fzClock;frozen=false;Memo::fzNow=0;
}
inline float revPerNav(){float sp=speedOf(REV_PWM);return sp>0.05f?1.0f/sp:0;}   // 1 ms dong ho Navigator = ? ms o REV_PWM
// Dang o diem dung: chay (mu, REV_PWM) ve diem dong bang. pos = vi tri hien tai so voi diem dong bang (ms o REV_PWM, + = phia truoc)
// Quang da tien tu diem dong bang, doi ra ms chay o REV_PWM. Quet giao lo: dung han roi chay SCAN_PWM (= REV_PWM) tu luc dung
// -> lui lai DUNG bang thoi gian do (doi xung, khong phu thuoc mo hinh toc do); chi doan phanh truoc khi quet tinh theo mo hinh.
inline float fwdSinceFreeze(){
  if(scanTimed&&scanCmdMs)return (float)scanCmdMs+(float)fzBrakeNav*revPerNav();
  return (float)(int32_t)(navClock-fzClock)*revPerNav();
}
void backToFreeze(uint32_t now,float pos){
  if(!fzProbe)pos+=(float)cmMs(FOLLOW_AIM_CM)*revPerNav();   // ve hoi truoc diem dong bang: sai so mo hinh khong day xe qua vach giao lo
  retDir=pos>0?-1:1;revCmdMs=(uint32_t)fabsf(pos);phase=RETURN;phaseAt=now;revStop=false;blind=true;model=0;vel=0;
}
inline bool tracking(uint32_t now){return passSide>=0||(armedSide[0]&&sees(0,now))||(armedSide[1]&&sees(1,now));}
// Vua nhan giao lo (PROBE), moi giao lo toi da 1 lan: dang qua 1 cum, HOAC (lo trinh) se re ma chay thang van trong san
inline bool scanWanted(uint32_t now){
  if(!JUNCTION_STOP||pickMode!=1||!running||suspended||skipSeg||frozen||nav.state!=Drive::PROBE||nav.junctions==lastScanJ||!tofAlive(now))return false;
  char c=nav.cfg.junctionPolicy==4?ROUTE_PLAN[nav.planIndex]:0;bool inside=Memo::forwardInside(MemoCfg::BAR_TO_TOF_MM+SCAN_EXTRA_MM);   // giao lo chu T / goc o mep san: chay thang la ra ngoai
  if(tracking(now))return !(c=='S'&&inside&&Memo::ok);   // lo trinh di THANG qua giao lo nay: Navigator tu di tiep, cum duoc xet nhu thuong
  if(!JUNCTION_SCAN||(c!='L'&&c!='R'))return false;   // di thang: cam bien hong tu qua giao lo; ve dich: khong can
  if(Fence::NO_EDGE_SCAN&&(Fence::edgeOn||Fence::muteOn)&&nav.cfg.junctionPolicy==4&&Fence::outerSide()>=0)return false;   // v6.19: doc canh vong ngoai (sat hang rao): khong chay thang mu
  return inside;
}
// Goi TRUOC nav.update: dang phanh (chua dong bang) ma mau line moi la vach / nhanh / mat line -> dong bang NGAY,
// KHONG cho Navigator thay mau nay. Ve sau xe chay ve dung mep vach do, Navigator thay vach nhu lan dau.
bool preNav(uint8_t mask,uint32_t now){
  if(JUNCTION_STOP&&phase==BRAKE&&!frozen&&tofMode&&oddMask(mask)){freezeNav(now);fzClock=navClock;++jStops;return false;}
  return !frozen;
}
void startScan(uint32_t now){freezeNav(now);phase=JSCAN;phaseAt=now;scanStage=0;scanTimed=true;scanCmdMs=0;fzBrakeNav=0;scanFrom=lineAt=navClock;scanLen=cmMs((float)(MemoCfg::BAR_TO_TOF_MM+SCAN_EXTRA_MM)/10.0f);lastScanJ=nav.junctions;++scans;}
// v6.20: vi tri camera can dung (tinh tu CUOI cum = cho cam bien hong thay lai cum khi lui), don vi ms Navigator o toc do chay.
// Cam bien hong thay 1 vat dai hon vat that (non chieu): vat cuoi nam cach cuoi cum h1 = 0,22 x d + cum_1_vat / 2.
void planPoints(uint32_t now){
  mpN=1;mpIdx=0;mpRed=0;mpStepMs=0;float L=(float)lastClusterNav;for(uint8_t i=0;i<MAX_POINTS;i++)mpPos[i]=L*0.5f;
  if(!PI_CHECK||!multiOn||!L||!piStatusAlive(now))return;   // khong co Pi (khong nhan PI_STATUS): 1 diem giua nhu cu
  if(Memo::msPerMm<=0)return;   // v6.22: chua do duoc toc do that (chua di het 1 doan 1,5 m) -> chua doi duoc ms ra mm: 1 diem giua nhu cu
  float d=(lastDistMm>0&&lastDistMm<1200)?(float)lastDistMm:REF_MM,k=navPerMm(),Lmm=L/k;   // v6.22: doi theo toc do DO THAT
  float extra=APERTURE_MM+2.0f*CONE_K*d;   // v6.22: cam bien thay cum dai hon cum that chung nay (mm)
  float Lt=Lmm-extra;if(Lt<(float)wMinMm)Lt=(float)wMinMm;   // chieu dai THAT cua cum (mm)
  int n=(int)floorf((Lt+(float)gapMm+SIZE_TOL_MM)/(float)(wMinMm+gapMm));if(n<1)n=1;if(n>MAX_POINTS)n=MAX_POINTS;   // so vat NHIEU NHAT con vua
  if(n<2)return;   // 1 vat: giua cum nhu cu
  float wt=0.5f*(float)(wMinMm+wMaxMm);if(wt>Lt/(float)n)wt=Lt/(float)n;   // be rong uoc 1 vat
  float h1=0.5f*(extra+wt)*k;   // tam vat cuoi (/ dau) cach mep cum bao xa (ms Navigator)
  if(L-2.0f*h1<10.0f*k)return;
  mpN=(uint8_t)n;for(int i=0;i<n;i++)mpPos[i]=h1+(L-2.0f*h1)*(float)i/(float)(n-1);   // tu CUOI cum lui dan ve DAU cum, cach deu
  ++multiStops;
}
// HOLD xong 1 diem (khong phai diem cuoi): lui tu dung yen sang diem ke
void nextPoint(uint32_t now){
  float d=mpPos[mpIdx+1]-mpPos[mpIdx],sp=speedOf(REV_PWM);++mpIdx;
  stepCmdMs=d>0?moveMs(d):0;mpStepMs+=sp>0.05f?d/sp:0;   // tien lai: cong vao quang lui (ms o REV_PWM, chay deu)
  waitPick=false;resumeReq=false;phase=STEP;phaseAt=now;stepStop=false;blind=true;model=0;vel=0;++multiPoints;
}
void stopped(uint32_t now){
  if(scanAbort){scanAbort=false;backToFreeze(now,fwdSinceFreeze());return;}   // v6.17a: quet giao lo khong co cum -> ve cho cu
  mpN=1;mpIdx=0;mpRed=0;mpStepMs=0;
  bool cl=pickMode==1&&lastClusterNav;   // v6.15a: che do giua cum: LUON lui ve cum vua qua (ke ca khi phanh lan sang cum ke)
  if(tofMode&&trigSide>=0&&!turned&&(cl||!sees(trigSide,now))&&tofAlive(now)&&navClock-trigAt<=cmMs(REV_MAX_CM)){
    revNeedMs=revExtraMs;fixMs=0;needClear=cl&&sees(trigSide,now);fixing=false;
    if(cl){   // v6.15: lui them = nua cum - camera (doi tu thoi gian o toc do chay sang toc do lui)
      planPoints(now);   // v6.20: 1 diem (giua) hoac 2-3 diem (cuoi, [giua], dau); diem dau tien = mpPos[0]
      float half=mpPos[0]-(float)camOf(trigSide)*navPerMm(),sp=speedOf(REV_PWM);   // v6.22: mm camera -> ms theo toc do do that
      // tru do tre nhan lai cuoi cum + quang xe troi sau khi cat lenh lui
      float ms=sp>0.05f?half/sp-(float)REACQ_LAG_MS-TAU_V*1000.0f:0;
      if(ms>=0)revNeedMs=ms>CENTER_MAX_MS?CENTER_MAX_MS:(uint32_t)ms;
      else{revNeedMs=0;float over=-ms*sp;if(over>=cmMs(0.5f)){fixMs=moveMs(over);fixSubMs=(uint32_t)(-ms);}}   // tien lai 'over'; tien lai sau nay bot 'over' (= -ms o toc do lui)   // vat ngan: lui qua tam -> tien lai chut
      ++centered;
    }
    phase=REVERSE;phaseAt=now;blind=true;revStop=false;acq=false;revCmdMs=0;model=0;vel=0;++reverses;return;   // troi qua -> lui
  }
  startHold(now);
}
void trigger(int s,uint32_t now){     // cam bien hong ben s thay rac
  if(phase==JSCAN&&scanStage)scanCmdMs=now-scanGoAt;   // v6.17a: thoi gian da chay thang luc quet
  tofMode=true;turned=false;trigSide=s;trigAt=navAt(now);otherAsked=false;eventAt=now;tries=0;++sideStops;aimOk=false;
  bool turning=nav.state==Drive::TURN_LEFT||nav.state==Drive::TURN_RIGHT||nav.state==Drive::SEARCH;
  if(JUNCTION_STOP&&!turning&&(frozen||nav.state==Drive::PROBE)){   // v6.17a: Navigator dang o giao lo -> dung NGAY (dong bang), khong cho re
    freezeNav(now);trigAt=navClock;++jStops;startBrake(now);return;}
  if(calmRun>=CALM_SAMPLES)startBrake(now);else{if(scaled())leaveScaled(now);phase=WAIT;phaseAt=now;}   // v6.17a: tu PICKUP sang WAIT: tra dong ho (truoc day dong ho Navigator nhay ca thoi gian dung)
}
// Mot tin hieu rac moi. side: 'L','R','C','?'; cm: khoang cach phia truoc camera.
// Tra ve 0 = bo qua, 1 = dung ngay, 2 = cho doan line on dinh, 3 = chi coi, 4 = cho cam bien hong.
uint8_t trashSeen(char side,float cm,uint32_t now){
  if(phase!=IDLE||(locked&&(int32_t)(now-lockUntil)<0)){++ignored;return 0;}
  locked=false;++events;tries=0;retry=false;eventAt=now;tofMode=false;trigSide=-1;if(!PI_CHECK)tell("TRASH_ACK");
  if(!running){startBeep(now,false);return 3;}
  if(USE_CAMERA&&tofAlive(now)){phase=ARMED;phaseAt=now;armAt=navAt(now);armSide=side;armCm=cm>0?cm:DEFAULT_CM;confirm[0]=confirm[1]=0;tofUsed=tofSeq;sideUsed[0]=sideSeq[0];sideUsed[1]=sideSeq[1];return 4;}
  if(calmRun>=CALM_SAMPLES){startBrake(now);return 1;}
  phase=WAIT;phaseAt=now;return 2;
}
uint8_t trash(uint32_t now){return trashSeen('?',DEFAULT_CM,now);}
void handle(const char* s,uint32_t now){
  if(!strcmp(s,"VISION_OK")){++goodLines;visionSeen=true;lastVision=now;return;}
  if(!strncmp(s,"RESULT,",7)){onResult(s+7,now);return;}       // v6.17
  if(!strncmp(s,"PI_STATUS,",10)){onStatus(s+10,now);return;}  // v6.17
  if(!strcmp(s,"TRASH_STOP")){++goodLines;visionSeen=true;lastVision=now;if(USE_CAMERA)trash(now);else ++camIgnored;return;}
  if(!strncmp(s,"TRASH_SEEN,",11)){          // TRASH_SEEN,L,35
    char side=s[11];const char* p=s+12;
    if((side=='L'||side=='R'||side=='C')&&*p==','){
      char* end=nullptr;long cm=strtol(p+1,&end,10);
      if(end&&end!=p+1&&*end==0&&cm>0&&cm<=300){++goodLines;visionSeen=true;lastVision=now;if(USE_CAMERA)trashSeen(side,(float)cm,now);else ++camIgnored;return;}
    }
  }
  ++badLines;
}
// 16 byte cuoi dang hex, cu nhat truoc: "56 49 53 ..." (toi da 47 ky tu + 0)
void lastHex(char* out){
  static const char H[]="0123456789ABCDEF";uint8_t n=lastN,start=(uint8_t)((lastPos+16-n)&15);char* p=out;
  for(uint8_t i=0;i<n;i++){uint8_t b=lastRx[(start+i)&15];if(i)*p++=' ';*p++=H[b>>4];*p++=H[b&15];}
  *p=0;
}
void readPi(uint32_t now){
  // v6.26: 2 cong (GPIO + USB). Dang giua 1 dong thi chi doc tiep cong do (khong tron byte 2 cong);
  // im > 200 ms giua dong (rut cap giua chung) -> bo dong do, nhan cong nao cung duoc.
  static int8_t lineSrc=-1;static uint32_t lineAt=0;
  if(lineSrc>=0&&now-lineAt>200){lineSrc=-1;used=0;junk=false;}
  uint8_t budget=64;
  while(budget--){
    int8_t k=lineSrc;
    if(k<0)k=PiUart.available()?0:PiIO::usbAvail()?1:-1;
    else if(!(k==0?PiUart.available():PiIO::usbAvail()))k=-1;
    if(k<0)break;
    int v=k==0?PiUart.read():PiIO::usbRead();if(v<0)break;++rxBytes;++PiIO::rxCnt[k];char c=(char)v;lineAt=now;lineSrc=k;
    lastRx[lastPos]=(uint8_t)v;lastPos=(lastPos+1)&15;if(lastN<16)++lastN;
    if(c!='\n'&&c!='\r'&&(c<0x20||c>0x7E))++junkBytes;   // byte khong phai chu: tin hieu meo (GND / baud / day)
    if(c=='\n'||c=='\r'){lineSrc=-1;if(used&&!junk){text[used]=0;uint32_t g0=goodLines;handle(text,now);if(goodLines!=g0)PiIO::mark(k,now);}else if(junk)++badLines;used=0;junk=false;continue;}
    if(c<0x20||c>0x7E||used>=sizeof(text)-1){junk=true;continue;}
    text[used++]=c;
  }
}
// Ghi lai khung DRIVE vua gui, de mo phong ramp "nhanh" cua bo motor (re/lech lon trong 200 ms gan nhat).
inline void noteSent(uint32_t now,uint8_t state,int l,int r){if((state>=1&&state<=4)||abs(l-r)>=45){rapidSeen=true;rapidAt=now;}}
void onRun(uint32_t now){            // RUN moi: Navigator reset, bo lan dung dang do (coi thi cho keu du)
  mpN=1;mpIdx=0;mpRed=0;mpStepMs=0;   // v6.20
  runRed=0;   // v6.17b: OLED ve 0
  slowSt=0;   // v6.22
  if(scaled())leaveScaled(now);
  if(phase==HOLD)phase=BEEP;else if(phase!=BEEP)phase=IDLE;
  blind=false;tofMode=false;retry=false;waitPick=false;resumeReq=false;fixing=false;needClear=false;lastEndOk[0]=lastEndOk[1]=false;calmRun=0;lastNavAt=now-offset;disarm();ckCancel();   // vat dang ngang xe luc RUN: bo qua
}
// v6.12: dang chay binh thuong (IDLE). Cam bien hong ben nao da "trong" roi lai thay vat < SEE_MM (2 lan) -> dung nhat rac.
void sideAutoTick(uint32_t now){
  if(!SIDE_AUTO||!running||suspended||skipSeg||!tofAlive(now)){passSide=-1;return;}
  if(TURN_IGNORE&&!frozen&&(nav.state==Drive::TURN_LEFT||nav.state==Drive::TURN_RIGHT||nav.state==Drive::SEARCH||nav.state==Drive::FINISH||nav.state==Drive::FAILED)){   // v6.17a: dang re / tim line / da het lo trinh
    for(int s=0;s<2;s++){sideUsed[s]=sideSeq[s];armedSide[s]=false;clearCnt[s]=0;confirm[s]=0;}passSide=-1;return;}   // het re: phai thay trong lai moi xet
  bool any=false,route=nav.cfg.junctionPolicy==4;
  for(int s=0;s<2;s++){
    if(sideSeq[s]==sideUsed[s])continue;                  // v6.14: chi xet khi ben nay co so do HOP LE MOI
    sideUsed[s]=sideSeq[s];any=true;
    if(Fence::muted(s,route)){Fence::countMuted(s);armedSide[s]=false;clearCnt[s]=0;confirm[s]=0;if(passSide==s)passSide=-1;continue;}   // v6.19: ben nhin ra hang rao (canh vong ngoai)
    bool see=sees(s,now);
    if(!armedSide[s]){clearCnt[s]=see?0:(clearCnt[s]<255?clearCnt[s]+1:255);confirm[s]=0;if(clearCnt[s]>=(pickMode==1?endClr():CLEAR_SAMPLES)){armedSide[s]=true;lastEndOk[s]=false;}continue;}
    confirm[s]=see?(seeRun[s]<confirm[s]+1?seeRun[s]:(confirm[s]<255?confirm[s]+1:255)):0;   // nhay xa (> TOF_JUMP_MM) -> dem lai
  }
  if(!any)return;
  if(pickMode==1){   // v6.15: chay qua het cum roi moi dung
    if(passSide<0){
      for(int k=0;k<2;k++)if(lastEndOk[k]&&!armedSide[k]&&!Fence::muted(k,route)&&clearRun[k]==0&&(int32_t)(runStart[k]-lastEnd[k])>0&&seeRun[k]>=TOF_CONFIRM){
        lastEndOk[k]=false;armedSide[k]=true;passSide=k;lastClusterNav=0;++nextStarts;return;}   // v6.15a: cum ke tiep da bat dau luc phanh
      int s=(armedSide[0]&&confirm[0]>=TOF_CONFIRM)?0:(armedSide[1]&&confirm[1]>=TOF_CONFIRM)?1:-1;
      if(s>=0){passSide=s;lastClusterNav=0;}
      return;
    }
    int s=passSide;uint32_t t=navAt(now);
    if(clearRun[s]>=endClr()){
      lastClusterNav=firstClear[s]-runStart[s];lastDistMm=runMin[s];lastEnd[s]=firstClear[s];lastEndOk[s]=true;passSide=-1;
      uint32_t tc=runStart[s]+(firstClear[s]-runStart[s])/2;int32_t ox=0,oy=0;   // v6.17: vat nay da kiem o lan di truoc? -> khong dung
      pendOk=PI_CHECK&&Memo::locate(tc,(int8_t)s,runMin[s],ox,oy);
      if(pendOk&&Memo::known(ox,oy)){pendOk=false;lastEndOk[s]=false;++nKnown;++Memo::skipped;return;}   // khong dung: khong coi la 'cum vua dung'
      pendT=tc;pendSide=(int8_t)s;pendDist=runMin[s];pendVisit=Memo::curVisit();pendNode=Memo::lastAtNode;pendX=ox;pendY=oy;
      trigger(s,now);
    }
    else if(t-runStart[s]>=cmMs(CLUSTER_MAX_CM)){   // qua dai: dung luon
      lastClusterNav=0;passSide=-1;uint32_t tc=runStart[s]+cmMs(CLUSTER_MAX_CM)/2;int32_t ox=0,oy=0;   // v6.17: nho theo diem giua doan da thay
      pendOk=PI_CHECK&&Memo::locate(tc,(int8_t)s,runMin[s],ox,oy);
      if(pendOk&&Memo::known(ox,oy)){pendOk=false;lastEndOk[s]=false;++nKnown;++Memo::skipped;armedSide[s]=false;clearCnt[s]=0;return;}   // da kiem: cho het vat moi xet lai ben nay
      pendT=tc;pendSide=(int8_t)s;pendDist=runMin[s];pendVisit=Memo::curVisit();pendNode=Memo::lastAtNode;pendX=ox;pendY=oy;
      trigger(s,now);
    }
    return;
  }
  // (khong dung khoa REARM_MS: vat vua dung da bi bo qua cho toi khi cam bien thay trong -> 2 vat gan nhau van dung du)
  bool okL=armedSide[0]&&confirm[0]>=TOF_CONFIRM,okR=armedSide[1]&&confirm[1]>=TOF_CONFIRM;
  if(!okL&&!okR)return;
  int s=(okL&&okR)?(tofMm[0]<=tofMm[1]?0:1):(okL?0:1);
  locked=false;++events;retry=false;disarm();   // vat nay: khong kich lai cho toi khi cam bien thay trong
  pendOk=false;trigger(s,now);
}
void armedTick(uint32_t now){
  if(!running){startBeep(now,false);return;}
  uint32_t travel=navAt(now)-armAt;
  float base=armCm-CAM_TO_TOF_CM;
  uint32_t lo=cmMs(base-EARLY_CM),hi=(uint32_t)(cmMs(base+LATE_CM)*SLOW_FACTOR);
  if(!tofAlive(now)||travel>hi){            // mat cam bien / qua cua so ma khong thay: dung o doan line manh gan nhat
    ++fallbacks;eventAt=now;tofMode=false;
    if(calmRun>=CALM_SAMPLES)startBrake(now);else{phase=WAIT;phaseAt=now;}
    return;
  }
  bool any=false;
  for(int s=0;s<2;s++){if(sideSeq[s]==sideUsed[s])continue;sideUsed[s]=sideSeq[s];any=true;   // v6.14: theo so do moi tung ben
    confirm[s]=sees(s,now)?(seeRun[s]<confirm[s]+1?seeRun[s]:(confirm[s]<255?confirm[s]+1:255)):0;}
  if(!any)return;                            // chua co so do moi
  if(travel<lo)return;                       // con xa: bo qua vat ben hong (vat nhieu dat truoc rac)
  bool okL=armSide!='R'&&confirm[0]>=TOF_CONFIRM,okR=armSide!='L'&&confirm[1]>=TOF_CONFIRM;
  if(okL&&okR)trigger(tofMm[0]<=tofMm[1]?0:1,now);
  else if(okL)trigger(0,now);
  else if(okR)trigger(1,now);
}
inline bool autoGo(uint32_t now){   // v6.17: tu di tiep sau khi kiem mau (AUTO_GO_*; mac dinh tat). v6.21f: autoOn -> vong 1 tu dong
  if(autoOn&&ckState==CK_IDLE)return (int32_t)(now-beepUntil)>=(int32_t)AUTO_RED_MS;   // dung khong hoi Pi (bao rac kieu cu / nut thu): coi xong la di
  if(ckState!=CK_DONE||ckTest)return false;
  bool red=ckResult==CR_RED;
  if(!autoOn){   // v6.23 VONG 2: rac do (o diem nay hoac camera ben kia cung lan dung) -> CHO NUT; NO_RED -> tu di nhu vong 1
    if(red||holdRed){if(!AUTO_GO_RED_MS)return false;return (int32_t)(now-beepUntil)>=(int32_t)AUTO_GO_RED_MS;}
    if(ckResult==CR_NOT||R2_UNSURE_GO)return (int32_t)(now-ckDoneAt)>=(int32_t)R2_NOT_RED_MS;   // v6.24: R2_NOT_RED_MS = 0 -> di ngay
    if(!AUTO_GO_NOT_RED_MS)return false;   // khong chac / Pi im / CAL: cho nut (R2_UNSURE_GO 0)
    return (int32_t)(now-ckDoneAt)>=(int32_t)AUTO_GO_NOT_RED_MS;
  }
  uint32_t ms=red?AUTO_RED_MS:AUTO_NOT_RED_MS;
  return (int32_t)(now-(red?beepUntil:ckDoneAt))>=(int32_t)ms;
}
// v6.22: cam bien hong (ben khong tat) dang thay vat -> chay cham; het vat -> tang toc lai (dong ho Navigator van tinh theo mo hinh toc do)
inline bool slowSee(uint32_t now){
  if(passSide>=0||(phase==WAIT&&tofMode))return true;
  bool route=nav.cfg.junctionPolicy==4;
  for(int s=0;s<2;s++)if(armedSide[s]&&!Fence::muted(s,route)&&sees(s,now))return true;
  return false;
}
void slowTick(uint32_t now){
  if(!slowPhase()){if(slowSt){bool was=scaled();slowSt=0;if(was&&!scaled())leaveScaled(now);}return;}
  // v6.24 SUA KET: lenh Navigator <= nguong keo (be gat 1 banh dung / mat line -> probe/2 = 30) thi mo hinh = xe dung yen -> dong ho Navigator
  // dung luon -> khong bao gio het 20 ms mat line / bam lai -> xe dung mai (mo phong nguong keo 32). Chi chay cham khi dang bam line binh thuong.
  bool want=slowPct&&running&&!suspended&&!skipSeg&&!frozen&&nav.state==Drive::FOLLOW&&command()>MOVE_PWM+5.0f&&tofAlive(now)&&slowSee(now);
  if(want){
    if(slowSt!=1){if(!scaled()){navClock=now-offset;frac=0;cmd0=fmaxf(MOVE_PWM+5,command());model=cmd0;vel=1;}if(!slowSt)++slowPasses;slowSt=1;}
    return;}
  if(slowSt==1){slowSt=2;slowAt=now;}
  if(slowSt==2){float c=command();if((model>=c-0.5f&&vel>=speedOf(c)-0.03f)||now-slowAt>=PICKUP_MAX_MS){slowSt=0;if(!scaled())leaveScaled(now);}}
}
inline bool quiet(uint32_t now){return (int32_t)(now-beepUntil)>=0&&!beepsLeft&&ckState!=CK_WAIT;}   // v6.17: khong con coi, khong con dang hoi mau
void tick(uint32_t now){
  uint32_t dt=now-lastTick;lastTick=now;
  if(blind){model=0;vel=0;}                   // lui / tien lai: dong ho Navigator dung han
  else if(scaled()&&dt){   // mo phong: PWM theo ramp bo motor, toc do tre theo quan tinh; dong ho Navigator chay theo toc do
    float sec=(dt>50?50:dt)/1000.0f;bool fast=rapidSeen&&now-rapidAt<200;
    float down=(fast?TURN_DECEL_PWM:DECEL_PWM)*sec,up=(fast?TURN_ACCEL_PWM:ACCEL_PWM)*sec;
    float target=holding()?0:(phase==JSCAN?(scanStage?(float)SCAN_PWM:0.0f):effCmd());   // v6.22: effCmd = lenh that (dang cham)
    model=model<target?fminf(target,model+up):fmaxf(target,model-down);
    vel+=(speedOf(model)-vel)*sec/(TAU_V+sec);
    frac+=dt*vel;uint32_t whole=(uint32_t)frac;navClock+=whole;frac-=whole;
  }
  ckTick(now);   // v6.17
  slowTick(now);   // v6.22
  if(beepsLeft&&(phase==HOLD||phase==BEEP)&&(int32_t)(now-beepUntil)>=(int32_t)BEEP_GAP_MS){beepUntil=now+alertMs();--beepsLeft;}
  switch(phase){
    case IDLE:if(scanWanted(now)){startScan(now);break;}sideAutoTick(now);break;
    case JSCAN:   // v6.17a: Navigator dong bang o giao lo; chay thang cham toi khi cam bien hong qua het cum
      if(!running){abandon(now);break;}
      sideAutoTick(now);if(phase!=JSCAN)break;   // het cum -> trigger() -> phanh
      if(!scanStage){   // dung han truoc (de chay thang / lui ve doi xung tu luc dung)
        if(vel<STOPPED_V||now-phaseAt>=BRAKE_MAX_MS){scanStage=1;scanGoAt=now;fzBrakeNav=navClock-fzClock;scanFrom=lineAt=navClock;}
        break;}
      if(lineOk)lineAt=navClock;
      {bool off=navClock-lineAt>=cmMs(SCAN_OFF_LINE_CM),tr=passSide>=0;
       if(off||navClock-scanFrom>=(tr?cmMs(SCAN_MAX_CM):scanLen)){
        int s=passSide;bool stopHere=false;
        if(tr){   // cum chua het ma phai thoi: dung tai day (camera ngang phan da thay)
          passSide=-1;lastClusterNav=0;uint32_t tc=runStart[s]+(navClock-runStart[s])/2;int32_t ox=0,oy=0;
          pendOk=PI_CHECK&&Memo::locate(tc,(int8_t)s,runMin[s],ox,oy);
          if(pendOk&&Memo::known(ox,oy)){pendOk=false;++nKnown;++Memo::skipped;}
          else{pendT=tc;pendSide=(int8_t)s;pendDist=runMin[s];pendVisit=Memo::curVisit();pendNode=Memo::lastAtNode;pendX=ox;pendY=oy;stopHere=true;}
        }
        if(stopHere)trigger(s,now);
        else{scanCmdMs=now-scanGoAt;scanAbort=true;++scanAborts;startBrake(now);}   // khong co rac: dung, ve cho cu, re
       }}
      break;
    case ARMED:armedTick(now);break;
    case WAIT:
      if(running&&JUNCTION_STOP&&tofMode&&!frozen&&nav.state==Drive::PROBE){freezeNav(now);trigAt=navClock;++jStops;startBrake(now);break;}   // v6.17a: toi giao lo truoc khi duoc dung -> dung tai day, khong re
      if(!running){if(PI_CHECK&&tofMode)skipSilent(now);else startBeep(now,false);}
      else if(calmRun>=CALM_SAMPLES)startBrake(now);
      else if(now-eventAt>=MAX_DEFER_MS){if(PI_CHECK&&tofMode)skipSilent(now);else startBeep(now,true);}   // v6.17: chua biet mau -> khong coi
      break;
    case BRAKE:
      if(!running){leaveScaled(now);phase=IDLE;tofMode=false;finish(now);}
      else if(brakeBad){++aborts;phase=PICKUP;phaseAt=now;retry=tries<MAX_TRIES;}   // troi vao vach: chay lai, thu sau
      else if(vel<STOPPED_V||now-phaseAt>=BRAKE_MAX_MS)stopped(now);
      break;
    case REVERSE:
      if(!running){abandon(now);finish(now);break;}
      if(!revStop){
        if(needClear&&rawClear[trigSide]>=2)needClear=false;   // v6.15a: dang nam tren cum ke -> lui ra khoi no truoc
        if(!acq&&!needClear&&seesSure(trigSide,now)){acq=true;acqAt=now;++reacquired;aimOk=true;}   // v6.14: 2 so do moi lien tiep
        if((acq&&now-acqAt>=revNeedMs)||(!acq&&now-phaseAt>=REV_MAX_MS)||now-phaseAt>=REV_MAX_MS+revNeedMs){revStop=true;stopAt=now;revCmdMs=now-phaseAt;}
      }else if(fixing){if(now-fixAt>=fixMs+SETTLE_MS){revCmdMs=revCmdMs>fixSubMs?revCmdMs-fixSubMs:0;fixing=false;fixMs=0;startHold(now);}}
      else if(now-stopAt>=SETTLE_MS){if(fixMs){fixing=true;fixAt=now;}else startHold(now);}   // v6.15a: vat ngan -> tien lai fixMs
      break;
    case HOLD:
      if(!running){bool b=(int32_t)(now-beepUntil)<0;abandon(now);if(b)phase=BEEP;else finish(now);}   // dung tay giua chung: chi coi cho du
      else if(otherWanted(now))startOther(now);   // v6.22: hoi luon camera ben kia (vat ngang nhau 2 ben line)
      else if(mpIdx+1<mpN&&quiet(now)&&ckState==CK_DONE&&(ckResult!=CR_RED||(waitPick?(resumeReq||autoGo(now)):(int32_t)(now-holdUntil)>=0)))nextPoint(now);   // v6.20: con vat trong cum: khong do -> sang ngay; do -> nhat xong (RUN) roi sang
      else if(quiet(now)&&(waitPick?(resumeReq||autoGo(now)||(WAIT_MAX_MS&&now-phaseAt>=WAIT_MAX_MS)||(mpN>1&&mpRed&&ckState==CK_DONE&&ckResult!=CR_RED)):(int32_t)(now-holdUntil)>=0)){   // v6.17: cho kiem mau + coi xong. v6.20: diem cuoi khong do ma cum da co do -> di luon
        if(waitPick){if(!resumeReq)++autoGoes;else ++btnGoes;}   // v6.21f: di tiep khong can RUN; v6.23: dem lan bam nut
        finish(now);retry=false;waitPick=false;resumeReq=false;disarm();
        if(blind)revCmdMs+=(uint32_t)lroundf(mpStepMs);mpStepMs=0;   // v6.20: ve ca quang da lui sang cac vat ke
        if(frozen){   // v6.17a: ve dung cho dong bang Navigator
          for(int k=0;k<2;k++){clearRun[k]=0;runStart[k]=lastEnd[k]-1;lastEndOk[k]=false;}   // xe co the ve hoi truoc -> cam bien hong thay lai duoi cum vua kiem: KHONG coi la cum moi (phai thay trong lai)
          backToFreeze(now,fwdSinceFreeze()-(blind?(float)revCmdMs:0.0f));}
        else if(blind){phase=RETURN;phaseAt=now;revStop=false;retDir=1;}   // da lui: tien lai dung quang duong do
        else{phase=PICKUP;phaseAt=now;}
      }
      break;
    case STEP:   // v6.20: lui sang vat ke trong cum, dung han, hoi mau lai
      if(!running){abandon(now);finish(now);break;}
      if(!stepStop){if(now-phaseAt>=stepCmdMs){stepStop=true;stopAt=now;}}
      else if(now-stopAt>=SETTLE_MS)startHold(now);
      break;
    case RETURN:
      if(!running){abandon(now);break;}
      if(!revStop){if(now-phaseAt>=revCmdMs){revStop=true;stopAt=now;}}
      else if(now-stopAt>=SETTLE_MS){blind=false;model=0;vel=0;unfreezeNav();retDir=1;phase=PICKUP;phaseAt=now;retry=false;}
      break;
    case PICKUP:
      if(pickMode==1&&running&&!retry){if(scanWanted(now)){startScan(now);break;}sideAutoTick(now);if(phase!=PICKUP)break;}   // v6.15a: dang tang toc van theo doi cum ke tiep
      if(!running){leaveScaled(now);phase=IDLE;tofMode=false;}
      else if((model>=effCmd()-0.5f&&vel>=speedOf(effCmd())-0.03f)||now-phaseAt>=PICKUP_MAX_MS){   // v6.22: dang cham -> du toc do cham la xong
        leaveScaled(now);
        if(!retry){phase=IDLE;tofMode=false;}
        else if(now-eventAt>=MAX_DEFER_MS){if(PI_CHECK&&tofMode)skipSilent(now);else startBeep(now,true);}
        else{phase=WAIT;calmRun=0;}
      }
      break;
    case BEEP:
      if((int32_t)(now-beepUntil)>=0&&!beepsLeft){phase=IDLE;finish(now);}
      break;
    default:break;
  }
  if(phase==WAIT&&retry&&calmRun>=CALM_SAMPLES&&running)startBrake(now);
  setOut((phase==HOLD||phase==BEEP)&&(int32_t)(now-beepUntil)<0);
}
}
