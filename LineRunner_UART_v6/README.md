# LineRunner v6.21e — Dò line / rẽ / quặt góc y hệt v6.17, giữ các cải tiến khác của 6.21d

Bản này = 6.21d. Chỉ đổi **bo dò line** (`FenceRing.h` mặc định, `.ino` phần đọc cài đặt hàng rào) và tên bản trên web.
Bo motor, tay cầm (OLED), Pi v6.27 giữ nguyên.

**Giống hệt v6.17:**
- Các file dò line vốn đã trùng từng byte với v6.17: `LineProcessor.h` (đọc 8 mắt, hiệu chuẩn), `LinePID.h`, `LineGeometry.h`,
  `PidConfig.h`, `RoutePlan.h`, `HomeReverse.h`.
- `Navigation.h` (giao lộ, rẽ, tìm line) và `EdgeGuard.h` chỉ khác v6.17 ở phần quặt mép sân (6.19/6.19b) và bám lệch 8 mm.
  6.21e **tắt mặc định** hai phần này, nên xe rẽ / quặt góc như v6.17.
- Kiểm chứng: mô phỏng **không có rác**, 162 lượt (theo lộ trình, ưu tiên trái, ưu tiên phải × 3 sa bàn × 3 tốc độ × 2 lần × lệch motor ±7 %).
  Đường đi của xe **trùng từng byte** với v6.17. Bản 6.21d thì khác v6.17 ở mọi lượt chạy theo lộ trình.

**Giữ của 6.21d:**
- Tắt cảm biến hông phía hàng rào trên cạnh vòng ngoài.
- Dừng giữa cụm, lùi cho camera.
- Nhớ vị trí rác.
- Giao tiếp Pi v6.27 (`CHECK` không kèm khoảng cách), số rác trên OLED.
- Không dừng / quét / lùi ở giao lộ (6.21d).

**Cài đặt đã lưu:** cài đặt hàng rào lưu từ 6.19b–6.21d vẫn được đọc (tắt cảm biến, lùi, PWM...), nhưng **quặt mép sân và bám lệch bị đặt về TẮT / 0**.
Bấm "Lưu cài đặt hàng rào" thì lưu khoa mới `fence3`. Muốn thử lại cách quặt mới: bật "Quặt ở mép sân" trên web.
PID lưu trong Flash giữ nguyên qua các bản: nếu v6.17 chạy tốt với bộ PID khác, nhập lại đúng bộ đó trên web.

**Lưu ý — hàng rào:** quặt góc kiểu v6.17 là kiểu xe từng đập hàng rào. Mô phỏng xe 32 × 32 cm, hàng rào 20 cm, có rác:
- đập rào 23/36 lượt ở 6.21e (v6.17: 24/36; 6.21d: 0/36);
- còi đúng 1 lần: 308/342 cụm (v6.17: 291; 6.21d: 307).

Chưa thử trên xe thật.

---

# LineRunner v6.21d — Bỏ dừng / quét / lùi về ở giao lộ: rẽ giao lộ bình thường

Bản này = 6.21c, chỉ đổi **bo dò line** (`PiLink.h`, 2 chỗ) và tên bản trên web. Bo motor, tay cầm, Pi (v6.27 Binary) giữ nguyên.

**Bỏ (theo yêu cầu, do gây lỗi ở cạnh hình thoi):** toàn bộ phần "rác sát giao lộ" thêm từ v6.17a:
- tới giao lộ mà đang cần dừng thì **đóng băng tại giao lộ**, lùi cho camera vào giữa cụm, rồi **chạy về đúng chỗ** để rẽ;
- đang qua cụm rác mà tới giao lộ thì chạy thẳng chậm qua hết cụm, dừng, kiểm, rồi **lùi về giao lộ**;
- giao lộ sẽ rẽ thì **chạy thẳng thêm ~24 cm để quét** rồi lùi về.

Nay giao lộ (+, T) **rẽ ngay như v6.17**. Cảm biến hông chỉ làm xe dừng trên đoạn line thẳng.

**Giữ:** đang rẽ / tìm line thì bỏ qua cảm biến hông. Nếu bỏ luôn phần này, xe có thể dừng ngay sau khi rẽ ở chỗ lệch và còi 2 lần cho 1 cụm.
Muốn y hệt v6.17: `#define LR_TURN_IGNORE 0`. Muốn bật lại phần v6.17a: `#define LR_JUNCTION_STOP 1` (đầu `PiLink.h`).

**Mô phỏng** (36 lượt, xe 32 cm, sa bàn hình thoi / cung 150 / 200):

| Bộ rác | 6.21c | 6.21d | 6.21d mà không bỏ qua cảm biến khi rẽ |
|---|---|---|---|
| Ngẫu nhiên, 351 cụm đỏ: còi đúng 1 lần | 328 | 313 | 292 (+20 lần còi 2 lần) |
| Rác ngay trước giao lộ sẽ rẽ (252 cụm) | 252 | 216 | 216 |

Không lượt nào còi sai, cả 36 lượt về đích. **Đổi lại:** rác nằm sát giao lộ mà xe rẽ ở đó có thể bị bỏ sót (mỗi lượt khoảng 1 cụm ở bộ thứ hai).
Mô phỏng không có lỗi cạnh hình thoi như xe thật, nên không đo được phần lợi. Chưa thử trên xe thật.

---

# LineRunner v6.21c — khớp Pi KMA v6.27 Binary: bỏ khoảng cách trong CHECK

Bản này = 6.21b-OLED, chỉ đổi **bo dò line** (`PiLink.h`) và trang web. **Thuật toán dò line, giao lộ, hình thoi, quặt mép sân, dừng/lùi giữa cụm, nhớ rác giữ nguyên 100 %.** Bo motor, tay cầm (OLED) giữ như 6.21b-OLED.

**Vì sao:** Pi v6.27 Binary chỉ xét màu (KNN Lab theo mẫu từng camera) và vùng dưới ảnh (`lower_y_frac` 65 %), hình học tắt, nên **không dùng khoảng cách**. Gửi khoảng cách chỉ thừa.

| | 6.21b | 6.21c |
|---|---|---|
| CHECK thường | `CHECK,<mã>,<L\|R>,<mm>` | `CHECK,<mã>,<L\|R>` |
| CHECK nhiều điểm (nếu bật) | `CHECK,<mã>,<L\|R>,<mm>,<điểm>,<số điểm>` | `CHECK,<mã>,<L\|R>,0,<điểm>,<số điểm>` (0 = không có khoảng cách, Pi vẫn lọc dải giữa ảnh) |
| Pi trả lời | `RESULT,<mã>,<L\|R>,RED,<n>` / `NO_RED` / `UNKNOWN` / `CALIBRATE` / `BUSY`, `PI_STATUS,<L>,<R>` | không đổi |

- Cảm biến hông vẫn đo khoảng cách như cũ (dùng cho nhớ vị trí rác, hiện trên web "cảm biến đo … mm, không gửi Pi").
- Muốn gửi lại khoảng cách (Pi cũ v6.17c–6.21): `SEND_DIST=true` trong `PiLink.h`.
- Pi: dùng thư mục `KMA_v6.27_Binary` của bạn, không đổi gì. Gói này không còn kèm `Pi_KMA_v6.21`.
- Đã thử: chạy `main.py` v6.27 với UART và camera giả lập, gửi đúng các dòng ESP 6.21c (thường, gửi lại cùng mã, nhiều điểm với mm = 0, BUSY, CALIBRATE): đều đúng. Chưa thử trên xe thật.

---

# LineRunner v6.21b-OLED — OLED 0.96" trên tay cầm: báo lệnh CAL / RUN / STOP đã được xe nhận chưa

Bản này = 6.21b + màn hình OLED trên tay cầm. **Bo dò line và Pi giữ nguyên.** Nạp lại **tay cầm** (bắt buộc) và **bo motor** (nên nạp, để OLED biết hiệu chuẩn ĐẠT hay HỎNG).

**Nối dây OLED 0.96" (SSD1306 128×64, I2C) vào tay cầm:**

| OLED | Tay cầm ESP32-S3 |
|---|---|
| SDA | GPIO1 |
| SCL | GPIO2 |
| VCC | 3,3 V |
| GND | GND |

Lắp ngược SDA/SCL vẫn chạy: lúc bật, code tự thử cả hai chiều và in ra Serial `[OLED] Thay man hinh 0x3C: SDA=GPIO.. SCL=GPIO..`. Không cắm OLED thì tay cầm vẫn chạy như cũ. Không cần cài thư viện.
Màn 1.3" (SH1106): đặt `SH1106 = true` ở đầu `HandsetOled.h`. Chữ bị lộn ngược: đặt `FLIP = true`.

**Màn hình hiện gì:**
- Dòng trên: `XE: CO SONG` / `XE: MAT SONG` (có nhận gói từ bo motor trong 1 s gần nhất), bên phải `RAC DO:n`.
- Vừa bấm nút: tên lệnh (`HIEU CHUAN` / `RUN` / `STOP`), rồi `DANG GUI` → `DA NHAN` (bo motor đã nhận) → kết quả:
  - RUN: `XE CHAY`, hoặc `XE DUNG` (RUN lần 2 = dừng). Đang chờ nhặt rác thì RUN = đi tiếp, cũng hiện `XE CHAY`.
  - HIỆU CHUẨN: `DANG QUET` đếm ngược 8 s → `DAT` hoặc `HONG` (cần bo motor bản mới; bo motor cũ hiện `XONG?`).
  - Lỗi hiện **chữ tối trên nền sáng**: `CHUA CAL`, `DANG CAL`, `LOI LINE` (bo dò line không gửi), `LOI MOTOR`, `KO TRA LOI` (không thấy bo motor trả lời), `BI HUY`.
- Bo motor bản mới: 4 s sau khi bấm, màn hình về **trạng thái xe**: `XE DUNG` / `XE CHAY` / `CHO RAC` và `CAL OK` / `CHUA CAL` / `DANG CAL` / `CAL HONG`. Bo motor mất liên lạc bo dò line thì hiện `LOI BO DO LINE`.
- Mất sóng bo motor quá 1 s: `MAT SONG`.

**Thay đổi code:** tay cầm thêm `HandsetOled.h` và vài dòng trong `.ino`. Mỗi vòng lặp chỉ gửi tối đa 1 trang màn hình (khoảng 3 ms), nên nút STOP không bị chậm. Bo motor thêm `handsetStatusTick()`: gửi gói trạng thái 10 byte, 5 lần/s. Tay cầm cũ sẽ bỏ qua gói này.

---

# LineRunner v6.21b (= 6.21a + quặt mép sân 6.19b) — Quặt góc mép sân: lùi thêm + vòng cung rộng, bám lệch vào trong (xe to, hàng rào cách line 20 cm)

Bản này = 6.21a (sửa bộ đếm, chẩn đoán Pi) + phần quặt mép sân giống hệt 6.19b. Chỉ đổi **bo dò line** (`Navigation.h`, `FenceRing.h`, `EdgeGuard.h`, `UsbConsole.h`, `.ino`) và **web**. Bo motor, tay cầm, Pi giữ nguyên.
Chỉ có tác dụng khi "Ưu tiên tại giao lộ" = theo lộ trình (như 6.19).

**Vì sao 6.19 vẫn đập hàng rào:** 6.19 lùi tới khi thanh dò chạm lại vạch mép rồi quay quanh **bánh trong đứng yên**:
- đuôi xe phía ngoài văng ra hàng rào bên hông ~2,5 cm;
- đầu xe quét về phía hàng rào phía trước.

Theo mô phỏng, xe rộng 34 cm (chạy thẳng còn 3 cm tới rào) chỉ còn ~0,2 cm ở góc. Xe có đầu dài hơn thanh dò thì đập rào phía trước.

**Cách quặt mới (mặc định):**
1. Dừng hẳn, lùi tới vạch mép như 6.19, rồi **lùi thêm 1100 ms** dọc line cũ.
2. **Quặt vòng cung rộng**: bánh ngoài = PWM quặt, **bánh trong vẫn chạy PWM 44**. Tâm quay nằm sâu trong sân, xe cắt góc vào trong nên đuôi và đầu xe văng ra ít hơn.
3. Thanh dò cắt line mới 2 lần. Lần 1 (xe còn lệch ~40°) không bắt. Lần 2 line quay về giữa từ phía trong, xe gần thẳng hàng, thì mới bắt.
   Nếu line chạy sang phía trong thanh dò (xe đang vượt ra ngoài), xe tự khép vòng (giảm bánh trong, tới mức quay tại chỗ), nên tự sửa khi "lùi thêm" chưa khớp xe.
   Hết "vòng cung tối đa" (4000 ms) mà chưa bắt được line thì quay tại chỗ như cũ.
4. Trên cạnh vòng ngoài (khi biết vị trí), xe **bám line lệch vào trong 8 mm**, nên chạy thẳng cũng xa rào hơn. Chỉ áp dụng khi line mảnh; vùng giao lộ / góc vẫn bám như cũ.

Đặt **lùi thêm 0, bánh trong 0, lệch 0** thì xe chạy giống hệt 6.19 (mô phỏng so từng byte, có cả rác).

**Mô phỏng** (cả sa bàn, lộ trình Vòng 1, PID ảnh web; 54 lượt mỗi cỡ thân xe = 3 sa bàn × 3 tốc độ × 2 lần × lệch motor ±7 %).
Khe hở nhỏ nhất là khoảng cách gần nhất từ thân xe tới hàng rào trong suốt lộ trình; số âm là lấn vào rào.

| Thân xe: rộng × đầu × đuôi (tính từ trục) | 6.19: lượt đập rào | 6.19b: lượt đập rào | Khe hở nhỏ nhất 6.19 → 6.19b |
|---|---|---|---|
| 30 × 18 × 13 cm | 0 | 0 | 1,7 → 2,8 cm |
| 34 × 18 × 13 cm | 18 | **0** | −0,2 → 0,9 cm |
| 30 × 23 × 13 cm | 54 | **0** | −1,1 → 2,2 cm |
| 34 × 23 × 13 cm | 54 | **0** | −2,7 → 0,4 cm |
| 32 × 21 × 16 cm | 48 | **0** | −0,7 → 1,0 cm |
| 36 × 19 × 13 cm | 54 | 6 | −1,3 → −0,1 cm |

- **Motor có vùng chết lớn** (PWM < 25 không quay, 27 lượt, xe 34 cm): đập rào 12 → 0.
- **Chậm hơn:** mỗi vòng thêm ~13–22 s (7 lần quặt mép sân).
- **Rác** (36 lượt, 342 cụm đỏ): còi đúng 1 lần 324 → 321. Vài cụm sát góc bị lỡ (mất 4 cụm, được 1 cụm).
- **Trùng khớp:** bản 6.19b và 6.21b cho cùng kết quả mô phỏng quặt góc (chung `Navigation.h` / `FenceRing.h` / `EdgeGuard.h`).

**Web** (mục "Sân có hàng rào"), 3 ô mới:

| Ô | Mặc định | Ghi chú |
|---|---|---|
| Lùi thêm sau khi chạm vạch | 1100 ms | 0..3000 |
| PWM bánh trong khi quặt | 44 | 0..80, phải nhỏ hơn PWM quặt |
| Bám lệch vào trong | 8 mm | 0..15 |

- Vòng cung tối đa nay tới 6000 ms, mặc định 4000 ms.
- Lệnh: `@id FENCE <0/1> <lùi tối đa> <PWM lùi> <vòng cung> <0/1> <lùi thêm> <bánh trong> <lệch>`. Web cũ gửi 5 số thì 3 ô mới giữ nguyên.
- **Cài đặt 6.19 đã lưu** vẫn được đọc: giữ bật/tắt, lùi tối đa, PWM lùi, tắt cảm biến; vòng cung 2000 tự nâng lên 4000.
- Dòng trạng thái hàng rào cho biết:
  - số lần vòng cung rộng;
  - số lần phải quay tại chỗ (tăng = "lùi thêm" quá lớn);
  - xe đang bám lệch bao nhiêu mm.

**Chỉnh trên xe thật:** giữ PWM bánh trong 44, chỉ chỉnh "lùi thêm".
- Lúc gặp line mới mà thanh dò vượt ra ngoài line / đầu xe sát rào → **tăng** 150–200 ms.
- Quặt xong xe còn ở trong sân, thanh dò không với tới line, phải quay tại chỗ → **giảm** 150–200 ms.
- Mô phỏng chạy tốt trong 750–1650 ms.
- **Đừng để lùi thêm quá nhỏ** (mô phỏng: ≤ 450 ms). Khi đó vòng cung bắt đầu quá sớm, xe chạy đè qua line mới ra rào.

**Chưa kiểm trên xe thật.** Kích thước thật của xe chưa biết; các con số trên là mô phỏng với thân xe giả định.

**Giới hạn đã biết:**
- Nếu ngoài mép sân có vạch tối cách line ngoài ~6 cm (băng dính, bóng), cả 6.19 lẫn 6.19b đều đập rào. 6.19b về đích kém hơn (mô phỏng 19/27 so với 26/27). Cách 9 cm thì không sao.
- Vòng cung rộng cắt góc vào trong sân ~10–20 cm; rác đặt sát góc phía trong có thể bị thân xe quệt.

---

# v6.21a — sửa lỗi bộ đếm + chẩn đoán "Pi thấy đỏ mà xe không dừng / không còi"

- **Bo dò line (`PiLink.h`):** bản 6.21 có lỗi chú thích nuốt mất dòng đếm `NO_RED` / `UNKNOWN` / `CALIBRATE` / "Pi không trả lời"
  → web luôn hiện 0 ở các ô này (không ảnh hưởng dừng xe / còi khi RED, chỉ làm sai chẩn đoán). Đã sửa. Nạp lại bo dò line.
- **Pi (`kma_camera_dual.py`):** mỗi lần trả lời in thêm 1 dòng: số khung đã xét theo loại (RED / UNK / NON / EMPTY / BAD),
  khung/s thực, số lần đứt quãng ảnh > 0,35 s, số khung trễ > 0,5 s bị bỏ. Không đổi cách kết luận.
- Luồng hoạt động (không đổi): **Pi KHÔNG ra lệnh dừng xe.** Xe chỉ dừng khi cảm biến hông đo < "khoảng cách nhận" (mặc định 10 cm),
  chạy qua hết cụm, lùi về giữa cụm, rồi mới gửi `CHECK` cho Pi. Còi chỉ kêu khi Pi trả `RED` trong 3 s.

# LineRunner v6.21 — Pi đếm nhiều vật trong 1 khung (camera nhìn gần), bỏ lọc chân vật

Cần chép **Pi** (`Pi_KMA_v6.21`: `kma_nhi_phan.py`, `kma_camera_dual.py`, `run_kma.sh`, thêm `kma_cap.py`, `bench_pi.py`) và nạp
**bo dò line** (`LineRunner_Sensor_v6`, chỉ đổi `PiLink.h` + `.ino`), mở web mới. Bo motor, tay cầm giữ nguyên.
Hướng dẫn cài đặt, hiệu chuẩn, ngưỡng cũ/mới, giới hạn: `Pi_KMA_v6.21/HUONG_DAN_PI.md` **mục 10**.

**Pi (phần chính):**
- Bỏ hẳn lọc chân vật / sàn. Vật bị cắt trên, dưới, mép trái/phải vẫn xét màu từ phần thân thấy được.
- 1 khung đếm cả cụm: tách vật dính nhau (khe, đổi màu, rãnh tối giữa 2 thân trụ), đếm vật bên cạnh lọt mép ảnh (≥ 25 % bề ngang).
  Đỏ–Cam–Hồng → `RED,1`; Đỏ–Cam–Đỏ → `RED,2`; Đỏ–Đỏ–Đỏ → `RED,3`; Cam–Hồng–Cam → `NO_RED`.
- Áo đỏ ở xa: loại vì quá thấp / hẹp / tối (không được LED chiếu) / nằm trên vật gần — không dùng chân vật.
- `MODE=bin` mặc định: chỉ mô hình nhị phân, không chạy Detector cũ mỗi khung; thiếu mẫu → `CALIBRATE` (không lặng lẽ đổi mô hình).
- Sửa lỗi KNN trộn vector 3/4 chiều; "sẵn sàng" chặt hơn (bỏ-một-ra không nhầm đỏ, mẫu kiểm chứng).
- Màn hình thường chỉ hiện rác đỏ đã xác nhận; phím D hiện mọi ứng viên + lý do + mặt nạ. Hiện độ phân giải thật, FPS chụp / xử lý, CPU.
- ROI mặc định cả ảnh (`0 0 1 1`), không xoay camera.

**Bo dò line:** "kiểm từng vật" (6.20) **mặc định tắt** — xe lùi về giữa cụm như trước, Pi đếm cả cụm. OLED cộng số rác đỏ Pi đếm
(`RED,2` → +2). Cài đặt 6.20 đã lưu bị bỏ qua 1 lần; muốn dùng lại thì bật trên web. Dò line / tiến lùi / quặt / hàng rào không đổi.

---

# (v6.20) Cụm 2–3 vật sát nhau: camera dừng lần lượt ở vật CUỐI, GIỮA, ĐẦU cụm

Cần nạp **bo dò line** (`LineRunner_Sensor_v6`) và chép **Pi** (`Pi_KMA_v6.21`, chỉ đổi `kma_camera_dual.py` + `run_kma.sh`), mở web mới.
Bo motor, tay cầm giữ nguyên.

**Bài toán.** Camera nhỏ chỉ thấy ~1 vật, nhưng cảm biến hông thấy 2–3 vật sát nhau thành 1 cụm liền. Trước đây xe chỉ dừng 1 lần ở
giữa cụm, nên vật đỏ ở đầu / cuối cụm bị sót.

**Cách làm.**
1. Xe chạy qua hết cụm như cũ, ước số vật từ độ dài cụm cảm biến thấy:
   `n = 1 + round((X − cụm 1 vật) / dài thêm mỗi vật)`, giới hạn 1..3 (có tính thêm khoảng cách ngang của vật).
2. Lùi lại, dừng cho camera ngay **vật cuối** (mốc: cảm biến hông thấy lại mép cụm khi lùi, như bản cũ).
   Sau đó **lùi tiếp sang vật giữa, rồi vật đầu**:
   - n = 1: 1 điểm giữa cụm, như cũ;
   - n = 2: vật cuối, vật đầu;
   - n = 3: vật cuối, giữa, đầu.
3. Mỗi điểm hỏi Pi 1 lần (mã riêng):
   - **RED** → còi 2,2 s, chờ RUN (nhặt vật đó);
   - **không đỏ** → tự lùi sang vật kế, không cần bấm.
4. Hết cụm:
   - chưa có vật đỏ → chờ RUN như cũ;
   - đã có vật đỏ → tự đi.
5. Xe tiến về **đúng chỗ đã dừng** (quãng lùi cộng dồn), Navigator chạy tiếp đúng lộ trình.
- Nhớ vị trí (không báo lặp lần sau): nhớ cả cụm một lần.
- Đếm OLED: mỗi vật đỏ +1.
- Không có Pi (không nhận `PI_STATUS`) hoặc tắt trên web → 1 điểm giữa cụm như v6.19.

**Pi.** Gửi `CHECK,<mã>,<L|R>,<mm>,<điểm>,<số điểm>`. Khi kiểm từng vật, Pi chỉ tính vật có tâm trong **dải giữa ảnh**
(`BAND=0.5`), để vật bên cạnh lọt mép ảnh không bị còi 2 lần. Chi tiết: `Pi_KMA_v6.21/HUONG_DAN_PI.md` mục 9.

**Web** (mục "Cụm nhiều vật"):
- Bật/tắt; "cụm 1 vật" (mm, mặc định 90); "mỗi vật dài thêm" (mm, mặc định 50).
- Lệnh `@id MULTI <0/1> <mm> <mm>`, lưu Flash.

**Đo trên xe (quan trọng):**
1. Đặt 1 vật cạnh line như lúc thi, cho xe chạy qua. Đọc "thấy suốt ~X mm" ở dòng Cảm biến hông → điền "cụm 1 vật".
2. Đặt 2 vật sát nhau, đọc X2 → "dài thêm" = X2 − X1.
- Đo theo đơn vị web thì sai số "tốc độ xe chạy thẳng" (`CRUISE_CM_S`) tự bù.
- Camera dừng lệch đều về một phía → chỉnh "Camera sau cảm biến (mm)".

**Kết quả mô phỏng** (cụm 1–3 vật 4 cm cách 5 cm, màu ngẫu nhiên; camera chỉ thấy vật có tâm trong ±3 cm; 72 lượt):

| Tốc độ khai báo | Bản | Vật đỏ còi đúng 1 lần | Còi 2 lần cho 1 vật | Còi sai |
|---|---|---|---|---|
| Đúng | v6.19 (1 điểm giữa cụm) | 184/316 | — | 0 |
| Đúng | **v6.20** | **297/316** | 2 | 0 |
| Sai ±14 % | v6.20 | 278–281/316 | 5–23 | 0 |

- Còi 2 lần ở dòng "Sai ±14 %" giảm khi đo lại 2 ô cài đặt theo web như trên.
- Vật sót còn lại phần lớn là chỗ xe không dừng (chạy qua lúc rẽ), có từ trước.
- Bộ vật cũ (đa số vật lẻ) có hàng rào: 479 → 498/552, 0 còi lặp, 0 còi sai.
- Mỗi cụm nhiều vật chậm thêm ~2–4 s.

---

# LineRunner v6.19 — Sân có hàng rào (cách line vòng ngoài ~20 cm)

Chỉ đổi **bo dò line** (`LineRunner_Sensor_v6`) và web. Bo motor, tay cầm, Pi (`Pi_KMA_v6.18`) giữ nguyên. Chỉ có tác dụng khi
"Ưu tiên tại giao lộ" = theo lộ trình. Tắt cả hai mục trên web thì giống hệt v6.18 (mô phỏng 36 lượt cả rác: kết quả trùng từng byte).

**1. Quặt ở mép sân** — góc sân và giao lộ chữ T giữa cạnh đi vào từ trục giữa (chạy thẳng là ra hàng rào, lộ trình Vòng 1: 7 lần):
- Trước: thăm dò → vòng cung + quay ngay khi xe còn đang chạy → đầu xe vượt vạch mép xa rồi mới quay, đập hàng rào.
- Nay: **dừng hẳn 0,5 s → lùi (PWM 50) tới khi thanh dò chạm lại vạch mép → đứng 0,3 s → quặt vòng cung** (bánh trong đứng, bánh
  ngoài chạy tới khi bắt line mới; quá "vòng cung tối đa" thì quay tại chỗ).
  - Thanh dò đứng trên vạch mép rồi quay quanh bánh trong → thanh dò quét qua line mới ở ~70–85°.
    Lùi rồi **quay tại chỗ** thì KHÔNG được: thanh dò quay quanh giữa trục, không với tới line mới.
  - Vạch tối ngoài mép sân (bóng, băng dính) xe đã đi qua lúc thăm dò được đếm; khi lùi, xe lùi qua đủ số vạch đó rồi dừng ở vạch thật.
  - 350 ms đầu khi quặt không nhận line (line cũ còn dưới thanh dò nếu lùi hơi quá).
- Mô phỏng (xe 28 cm, thanh dò trước trục 16 cm, thân rộng 30 cm, hàng rào 20 cm), PID ảnh web, 3 sa bàn × 3 tốc độ ×
  quán tính 0,1/0,2 × lệch motor ±12 %: **đập hàng rào 12/108 → 0/108**, cả 108 về đích. Mỗi lượt chậm hơn ~9 s.
  Quét rộng hơn (rất nhanh và rất nặng): 91 → 34 lần đập.

**2. Tắt cảm biến hông phía hàng rào** trên các cạnh vòng ngoài (lộ trình này: luôn bên phải). Phía trong sân vẫn nhặt rác.
- Vị trí xe theo lưới giao lộ (như phần nhớ rác nhưng không dùng thời gian).
- Không chắc vị trí → không tắt bên nào; thấy giao lộ khác bản đồ → bỏ vị trí.
- Mô phỏng có hàng rào và rác trong sân: rác đỏ còi đúng 1 lần **300/480 → 477/480**, 0 còi sai.
- Không "quét giao lộ" (chạy thẳng mù, v6.17a) dọc cạnh vòng ngoài: xe sát hàng rào, dễ trôi vào. Hai chỗ đó lộ trình đi qua ở lượt khác.

**Web** (mục "Sân có hàng rào"): bật/tắt từng phần, lùi tối đa (ms), PWM lùi, vòng cung tối đa (ms) — lưu Flash bo dò line
(lệnh `@id FENCE <0/1> <lùi ms> <PWM> <vòng cung ms> <0/1>`).
- Dòng trạng thái cho biết:
  - vị trí trên sân và hướng xe;
  - bên đang tắt cảm biến;
  - số lần quặt mép sân và số lần chạm lại vạch.
- Hai dấu hiệu cần chỉnh:
  - Đã quặt mép sân mà số lần chạm vạch bằng 0: xe lùi chưa tới vạch → tăng "lùi tối đa".
  - Quặt xong xe bắt nhầm line cũ / quay vòng: thử giảm vòng cung, hoặc báo lại.

**Chưa đổi — cần lưu ý:** lộ trình kết thúc bằng `E` (lùi bám line qua góc trên-trái, ra khỏi line = hoàn thành) sẽ đưa **đuôi xe** vào
hàng rào phía trên nếu chỗ đó có rào. Nếu đích có rào, đổi chữ `E` cuối `ROUTE_PLAN` (RoutePlan.h) thành `F`.

# LineRunner v6.18 — Pi: nhận diện NHỊ PHÂN rác đỏ / không phải rác theo khoảng cách, lọc vật đỏ ở xa

- Chỉ đổi phía Pi (`Pi_KMA_v6.18/`). Code ESP32 (3 bo) và web **giữ nguyên v6.17c**, không cần nạp lại.
- `kma_nhi_phan.py` (mới): tách mọi vật có màu trên sàn trắng, mỗi vật 1 khung; phân loại 2 nhóm RÁC ĐỎ / NHIỄU (cam, hồng, vàng,
  tím… gộp chung) bằng k láng giềng trên màu Lab **+ khoảng cách ESP gửi**, có biên an toàn → `RED` / `NO_RED` / `UNKNOWN`.
- Chống vật đỏ ở xa: chỉ tin vật có **chân vật đúng hàng ảnh** và **kích thước đúng** với khoảng cách cảm biến đo (học từ mẫu) + ROI.
- Bỏ khung mờ / cháy sáng (không đếm). Ngưỡng nhiều khung: RED 5 khung cùng vật, NO_RED 6 khung nhiễu / 8 khung trống.
- `kma_camera_dual.py`: phím R/N (O/P) lấy mẫu, Shift = mẫu kiểm chứng, U, B báo cáo, X X, [ ] 0 khoảng cách thử, S lưu ảnh;
  `--rot-left/--rot-right` xoay ảnh trước mọi xử lý; `--mode auto|bin|old` (chưa đủ mẫu nhị phân → mô hình cũ).
- `run_kma.sh`: mặc định trái = GENERAL `/dev/video2` xoay trái 90°, phải = Rapoo `/dev/video0` (theo tài liệu).
- Cách thử khi gắn camera + xử lý vật đỏ ở xa: `Pi_KMA_v6.21/HUONG_DAN_PI.md` mục 8.

# LineRunner v6.17c — Gửi khoảng cách kèm lệnh hỏi màu cho Pi

- Xe dừng ở rác → ESP gửi `CHECK,<mã>,<L|R>,<mm>`. `<mm>` = khoảng cách cảm biến hông bên đó → bề mặt vật (đã bù sai số ở bo motor),
  lấy **trung vị các số đo trong 0,3 s gần nhất lúc xe đã đứng yên** (gửi lúc dừng được 0,15 s). Thiếu số đo → khoảng cách gần nhất
  lúc xe chạy qua cụm. Không có → `0` (không đo được).
- Một mã = một khoảng cách: gửi lại cùng mã thì gửi cùng số. Pi báo UNKNOWN → hỏi lại mã mới → đo lại.
- Pi (`kma_camera_dual.py`): nhận cả `CHECK` 3 trường (ESP cũ) và 4 trường. Khoảng cách nằm ở `active.dist_mm` và
  `cams[side].dist_mm` (None = không biết) để chọn mức nhận màu theo xa/gần; màn hình hiện `CHECKING 85mm`, log in `[UART] CHECK ... khoang cach 85 mm`.
  Phần nhận màu chưa đổi — chỗ để thêm các mức là `SideCamera.process()` / `Check.update()`.
- **Phải cập nhật Pi cùng lúc**: Pi bản cũ bỏ qua `CHECK` 4 trường (xe sẽ báo "Pi không trả lời"). Chưa cập nhật Pi được thì đặt
  `SEND_DIST=false` trong `PiLink.h`.
- Web: dòng Camera màu Pi hiện "cách vật … mm". SNAP: `chk` thêm phần tử thứ 7 = khoảng cách.
- Cấu hình (`PiLink.h`): `SEND_DIST`, `DIST_WIN_MS` 300, `DIST_MIN_SAMPLES` 2, `DIST_MAX_MM` 1200.

# LineRunner v6.17b — OLED 1.3" đếm số rác đỏ

- OLED 1.3" (SH1106 128×64, I2C 0x3C/0x3D) nối **bo motor**, chung bus với 2 VL53L0X: SDA **39**, SCL **40**, VCC 3,3 V, GND.
- Màn hình chỉ hiện **số rác đỏ** to giữa màn (chữ số cao 56 điểm, 0–99). Chưa nhận được số từ bo dò line thì hiện dấu "–".
- Đếm = số lần Pi báo RED khi xe dừng kiểm (= số lần còi). Bấm RUN chạy mới → về 0. Nút "Thử camera" trên web không tính.
- Bo dò line gửi số trong khung ARM_STATE (100 ms/lần, trường commandBoot = "REDC", commandId = số); bo motor cũ bỏ qua, không lỗi.
- Không cần thư viện. Màn vẽ trong cùng task với VL53L0X (không tranh bus I2C), mỗi lần 1 hàng (~3 ms), chỉ vẽ lại khi số đổi.
- Màn hiện chữ lệch 2 cột / rác: đó là chip SSD1306 → `Oled::SH1106=false` trong `LineRunner_Motor_v6/OledCount.h`.
- Không có màn hình: tự bỏ qua.

# LineRunner v6.17a — Rác sát giao lộ chữ T / +: dừng TRƯỚC khi rẽ

**Lỗi cũ:** rác nằm ngay trước giao lộ mà xe phải rẽ → xe quặt trước rồi mới dừng, không lùi được, camera/cánh tay đã đi quá rác.
Lý do: (1) muốn dừng thì phải đợi đoạn line thẳng (để không làm hỏng việc đếm giao lộ), (2) cảm biến hông nằm sau thanh dò line
~22 cm nên khi thanh dò line chạm vạch giao lộ, cảm biến hông còn chưa tới rác.

**Cách sửa (`PiLink.h`, không đổi thuật toán bám line / Navigator):** "đóng băng" Navigator tại chỗ, tự lái xe đi/lùi, xong đưa xe
về đúng chỗ đó rồi Navigator đi tiếp như chưa có gì:
1. **Đang phanh mà gặp vạch giao lộ** → đóng băng ngay trước khi Navigator thấy vạch, phanh, lùi cho camera vào giữa cụm, kiểm màu / chờ RUN,
   rồi tiến về **trước** chỗ đóng băng 1,5 cm (sai số không bao giờ đẩy xe qua vạch) → Navigator thấy vạch như lần đầu → rẽ đúng.
2. **Đang chạy qua một cụm mà tới giao lộ** → đóng băng ở giao lộ, dừng hẳn, chạy thẳng chậm (`SCAN_PWM`) tới hết cụm → dừng / căn giữa /
   kiểm → lùi về đúng chỗ giao lộ (chạy thẳng và lùi cùng PWM, cùng thời gian, nên về chính xác) → rẽ.
3. **Giao lộ xe sẽ RẼ (lộ trình L/R) mà đi thẳng vẫn còn trong sân** (giữa sân, giữa cạnh trên / dưới): luôn **quét** — chạy thẳng chậm thêm
   (thanh dò line → cảm biến hông) + 2 cm để cảm biến hông đi qua tâm giao lộ, có rác thì xử lý như trên, không có thì lùi về rồi rẽ.
   Giao lộ chữ T ở mép sân / góc sân không quét (chạy thẳng là ra ngoài); đang quét mà mất line quá 3 cm cũng thôi ngay.
4. **Đang quặt / tìm line / đã hết lộ trình**: không xét cảm biến hông (vật thấy lúc xe đang quay không dừng đúng chỗ được).

**Cần đo:** `BAR_TO_TOF_MM` trong `TrashMemo.h` (thanh dò line → cảm biến hông, dọc thân xe) — giờ dùng cho cả độ dài quét.
Quét chạy bằng `REV_PWM` (50, như khi lùi): xe lùi yếu thì tăng `REV_PWM`.

**Đổi thêm:**
- Nhớ vị trí phân biệt 2 bên line: rác cách line 5 cm → 2 vật 2 bên chỉ cách nhau ~17–25 cm. Nay cùng hướng line thì lệch ngang phải ≤ 8 cm
  mới coi là cùng vật (`LAT_MATCH_MM`), trước đây 25 cm (có thể nhận nhầm vật bên kia là "đã kiểm").
- `REMEMBER_NOT_RED` mặc định **false**: vật Pi báo không phải rác đỏ thì lần đi sau vẫn dừng kiểm lại (lần đầu có thể dừng lệch vì nắng làm
  cảm biến hông đo sai → camera không thấy rác). Rác đỏ vẫn nhớ → không còi lặp. Muốn đi nhanh hơn: đặt true.
- Sửa lỗi cũ (từ 6.15a): đang tăng tốc sau khi dừng mà gặp cụm kế tiếp ở chỗ line chưa thẳng → đồng hồ Navigator nhảy cả thời gian vừa dừng.
- Web: trạng thái "Quét rác sát giao lộ", dòng Camera màu Pi thêm số lần dừng trước khi rẽ / số lần quét giao lộ. SNAP thêm `jun`.
- `LR_JUNCTION_STOP 0` → như v6.17.

**Kiểm thử (mô phỏng cả sa bàn):**
- Rác đặt trước 5 giao lộ xe rẽ (giữa sân, giữa cạnh trên, giữa cạnh dưới, 2 chữ T ở mép sân), cách tâm giao lộ 0–50 cm, từng bên:
  v6.17 còi đúng 56/98 (13 lần dừng sau khi rẽ không thấy rác), v6.17a **83/98**, không lần nào dừng sau khi rẽ, không còi lặp.
  Còn sót: rác cách chữ T **ở mép sân** < 15 cm (xe phải rẽ, không chạy thẳng ra ngoài được) — trên sân thật rác này cách line mép sân
  5 cm nên thường được thấy khi xe chạy trên line mép sân. Như nhau ở 3 tốc độ, sa bàn hình thoi / cung R150 / cung R200, lệch motor ±7 %.
- 243 lượt × 3 cấu hình (thường / nắng 2 % / khai báo tốc độ sai 2,4 lần): **729/729 đúng 15 giao lộ, về đích**, 0 còi lặp, 0 còi sai,
  0 lần bỏ qua nhầm, 0 lần mất vị trí. Cụm có rác đỏ được còi đúng 1 lần: 1404/1458 (v6.17: 1337), không còn lần nào dừng mà không lùi về được.
- Thời gian thêm: mỗi giao lộ quét ~2–5 s (5 giao lộ/lượt). Mô phỏng xe chậm (17 cm/s): trung bình 214 s → 252 s.
- Tất cả bài thử bo dò line cũ đạt; `LR_PI_CHECK 0` + `LR_JUNCTION_STOP 0` vẫn giống v6.16 (54 lượt sa bàn giống từng byte).
- Chưa thử trên xe thật: nên thử riêng từng giao lộ có rác trước khi chạy cả lượt.

# LineRunner v6.17 — Camera màu trên Pi: còi CHỈ khi rác đỏ, không báo lặp

**Luồng:** cảm biến hông thấy vật → xe chạy qua hết cụm, lùi cho camera vào giữa cụm (như v6.16) → dừng hẳn →
ESP gửi `CHECK,<mã>,<L|R>` cho Pi → Pi (`kma_camera_dual.py`) kiểm camera bên đó:
- **RED** → còi + LED 2,2 s (1 lần). Nhặt bằng tay cầm (cánh tay điều khiển tay), xong bấm **RUN tay cầm** → đi tiếp.
- **Không phải rác đỏ** / Pi không chắc / chưa hiệu chuẩn / Pi không trả lời 3 s → **không còi**, xe đứng chờ, bấm **RUN** → đi tiếp.
- Bấm RUN sớm khi Pi chưa trả lời: được giữ lại, có kết quả (và còi đủ 2,2 s nếu đỏ) xe mới đi.

**Dây:** Pi 5 UART2 GPIO4 (TX) → ESP **GPIO21**, Pi GPIO5 (RX) ← ESP **GPIO6** (từ 6.21e-TX38: **GPIO38**), GND chung.
Cài đặt Pi: `Pi_KMA_v6.17/HUONG_DAN_PI.md` (`dtoverlay=uart2-pi5`, `/dev/ttyAMA2`, chạy `run_kma.sh`).

## Chống báo 2 lần (4 lớp)

1. **Mỗi lần dừng = 1 mã.** Chưa có trả lời thì gửi lại **cùng mã**; Pi nhớ kết quả mã cuối nên trả lại kết quả cũ, không kiểm lại.
   ESP chỉ nhận đúng 1 kết quả cho mã đang hỏi, đúng bên; kết quả lặp / mã cũ / sai bên bị bỏ (web: "trả lời cũ/lặp đã bỏ").
   → 1 lần dừng tối đa 1 hồi còi. Mã bắt đầu ngẫu nhiên mỗi lần bật nguồn (không trùng mã Pi còn nhớ).
2. **1 cụm = 1 lần dừng** (v6.15): 3 vật sát nhau là 1 lần hỏi, Pi thấy rác đỏ trong khung là còi 1 lần.
3. **Nhớ vị trí** (`TrashMemo.h`, mới): lộ trình `RSLRLLRLSE` đi **lại** cạnh phải phía trên và cạnh trên phía phải.
   Mỗi vật đã kiểm (đỏ, hoặc không đỏ khi xe đã lùi về đúng cụm) được ghi tọa độ. Lần đi sau qua chỗ cũ (lệch ≤ 25 cm):
   **không dừng, không còi** (web: "vật đã kiểm gặp lại, không dừng").
   Tọa độ không cần encoder: mỗi lần Navigator nhận giao lộ = đúng 1 ô 150 cm (giao lộ / góc trên lộ trình cách nhau 150 cm),
   hướng theo rẽ trái/phải; trong 1 đoạn: thời gian ÷ tốc độ đo được ở chính đoạn đó. Không cộng dồn sai số.
4. **Không chắc thì không bỏ qua:** đoạn nào dài/ngắn bất thường (> 35 %, có thể lỡ / thừa 1 giao lộ) → tắt nhớ cho hết lượt
   (chỉ có thể dừng lại vật cũ, **không bao giờ bỏ sót vật chưa kiểm**). Mất line giữa đoạn → vật trong đoạn đó không ghi.
   Không phải rác đỏ mà xe dừng lệch (không lùi về được cụm) → không ghi, lần sau kiểm lại.
   Hai cụm gần nhau trong **cùng** một lần đi luôn được dừng đủ (chỉ so với vật của lần đi khác).

## Cần đo trên xe (đầu `TrashMemo.h`, ±3 cm là đủ)

- `BAR_TO_TOF_MM` (220): từ thanh dò line lùi về cảm biến hông, dọc thân xe.
- `TOF_SIDE_MM` (120): từ đường giữa xe ra mặt cảm biến hông.
- `CRUISE_CM_S` trong `PiLink.h` vẫn nên đo đúng (căn giữa cụm dùng nó; nhớ vị trí thì tự đo tốc độ từng đoạn).

## Tùy chọn (`PiLink.h`)

- `LR_PI_CHECK 0` → hành vi y hệt v6.16 (còi mọi lần dừng, không hỏi Pi).
- `AUTO_GO_NOT_RED_MS` / `AUTO_GO_RED_MS` (mặc định 0 = chờ RUN): luật vòng 1 ghi "di chuyển & nhận diện tự động hoàn toàn" —
  nếu ban tổ chức không cho bấm RUN, đặt vd 500 / 300 để xe tự đi sau khi kiểm xong / còi xong (đã thử: 1,05 s và 3,05 s mỗi lần dừng).
- `BEEP_EACH_RED true`: cụm có n rác đỏ → n hồi còi (Pi gửi số vật đỏ trong khung). Mặc định 1 hồi / lần dừng.
- `CHECK_TIMEOUT_MS` 3000, `UNKNOWN_RETRY` 1.

## Web

Thẻ "Nhặt rác": dòng **Camera màu Pi** (camera trái/phải OK / chưa hiệu chuẩn / không mở được, kết quả lần kiểm vừa rồi, thời gian,
số lần gửi, tổng đỏ / không đỏ / không chắc / Pi im, trạng thái nhớ vị trí). Nút **Thử camera TRÁI / PHẢI** (xe đứng yên:
hỏi Pi, đỏ thì còi). Lệnh USB `@id PICHECK <0|1>`. Dòng trạng thái xe: "đang hỏi màu camera Pi…", "RÁC ĐỎ — nhặt xong bấm RUN",
"Không phải rác đỏ — bấm RUN". SNAP thêm `chk`, `chkN`, `piCam`, `memo` (Console TX 1024 → 2048 byte).

## Giới hạn

- Rác đặt sát **trước** giao lộ mà xe rẽ (< ~35 cm tính từ tâm giao lộ, vì cảm biến hông nằm sau thanh dò line ~22 cm):
  xe phanh xong đã vào giao lộ / rẽ → không lùi về được → camera không thấy → không còi (v6.16 còi mù ở chỗ này).
- Rác chỉ lướt qua tầm cảm biến trong lúc xe đang rẽ: không dừng (như v6.16).

## Kiểm thử

- Bo dò line giả lập + Pi giả (`pitest`, 42 mục): còi chỉ khi RED, 1 lần dù RESULT lặp 3 lần; NO_RED / CALIBRATE / UNKNOWN×2 / Pi im 3 s → không còi;
  gửi lại cùng mã mỗi 0,6 s; UNKNOWN → hỏi lại mã mới; BUSY → hỏi lại sau 0,3 s; mã cũ / sai bên bị bỏ; STOP giữa lúc hỏi → kết quả đến trễ không còi;
  RUN bấm sớm được giữ; PICHECK; PI_STATUS hết hạn. `memotest` (17 mục): ước vị trí, nhận ra vật cũ lệch 3 cm, vật cách 40 cm / bên kia line
  là vật mới, dừng chỉnh hướng, mất line, lỡ / thừa giao lộ → tắt nhớ, pin yếu −10 %/đoạn vẫn theo dõi.
- `kma_camera_dual.py` với camera / UART giả (14 mục): RED kèm số, gửi lại cùng mã → kết quả cũ không kiểm lại, BUSY, UNKNOWN, ROI, CALIBRATE,
  NOCAM, dòng rác.
- Mô phỏng cả sa bàn (Navigation + PiLink + TrashMemo thật, cảm biến hông theo hình học, Pi giả trả lời theo màu vật):
  3 sa bàn × 3 tốc độ × 3 hạt × 3 lệch motor × 3 bộ vật (cố định trên 2 đoạn đi lặp, cụm 3 vật sát nhau, 14 vật ngẫu nhiên) = 243 lượt,
  chạy 3 lần (tốc độ khai báo đúng / khai báo sai 2,4 lần / thêm nhiễu nắng 2 %): **729/729 về đích, 0 lần còi lặp, 0 còi sai,
  0 lần bỏ qua nhầm vật chưa kiểm, 0 lần mất vị trí**. Sai số vị trí ghi ≤ 19 cm, so khớp lần 2 ≤ 19 cm (ngưỡng 25 cm),
  vật khác gần nhất chưa từng bị nhận nhầm cách ≥ 43 cm. Cụm có rác đỏ được còi đúng 1 lần: 1337/1458; còn lại là cụm xe
  không dừng được (127, giống hệt v6.16) hoặc dừng nhưng không lùi về được cụm vì đã vào giao lộ (31).
- `LR_PI_CHECK 0`: tất cả bài thử cũ cho kết quả **giống từng byte** v6.16 (trừ HELLO dài thêm `picheck`); mô phỏng sa bàn 54 lượt giống hệt v6.16.
- Chưa thử trên xe thật.

# LineRunner v6.16 — Camera hai bên, vị trí riêng từng bên

- Mỗi bên có camera + cảm biến hông riêng, khoảng lệch có thể khác nhau → web có **"Camera TRÁI sau cảm biến (mm)"**
  và **"Camera PHẢI sau cảm biến (mm)"**. Đo dọc theo thân xe, từ giữa chip VL53L0X tới giữa ống kính (camera về phía đuôi = số dương).
- Dòng "Cảm biến hông" hiện thêm khoảng cách đo tới cụm và chiều dài cụm thật ước tính (= đoạn cảm biến thấy − 0,44 × khoảng cách).
- Flash khóa mới `pick3` (đọc được `pick2`, `pick` cũ). Lệnh USB: `@id PICK <mm> <ms> <chế độ> <camera trái mm> <camera phải mm>`.
- Kiểm thử thêm: 3 vật 4 cm khe 1 cm, cách ~20 cm, camera phải lệch 45 mm, bên trái 20 mm → camera lệch tâm cụm 0,1 cm cả hai bên.

# LineRunner v6.15a — Cụm 2, 3, nhiều vật; vật cách xa nhau

- Áp dụng cho **mọi số vật**: 1 vật, cụm 2, 3, 5 vật... Cảm biến thấy liên tục bao nhiêu thì là 1 cụm, camera vào giữa cụm (tối đa 40 cm).
- **Vật cách xa hơn** (5, 7, 10, 15 cm): khe chỉ "nhìn thấy" được khi khe > vùng nhìn (≈ 0,44 × khoảng cách tới vật) + ~3 lần đo.
  Khe nhỏ hơn → các vật gộp thành 1 cụm, camera vào giữa cả nhóm. Khe đủ lớn → mỗi vật / cụm dừng riêng, camera vào giữa từng cái.
- Sửa lỗi v6.15 khi 2 cụm gần nhau:
  - phanh lấn sang cụm sau → trước đây đứng luôn ở đó (camera lệch). Nay lùi ra khỏi cụm sau rồi mới căn giữa cụm trước;
  - cụm sau bắt đầu ngay trong lúc phanh / lúc xe đang tăng tốc lại → trước đây bị bỏ qua. Nay vẫn nhận và căn giữa;
  - vật ngắn (lùi lố qua tâm do quán tính) → tiến lại một đoạn tính theo mô hình bo motor; quãng tiến lại cũng được trừ khi trả xe về chỗ cũ.
- Kiểm thử (vật 3 cm, vùng nhìn ±2,2 cm ≈ vật cách 10 cm): khe 1/3/5/7 cm → gộp, camera lệch tâm nhóm ≤ 0,3 cm; 5 vật khe 1 cm → 0 cm;
  khe 10 cm → 2 lần dừng, lệch 0,1 và 1,9 cm; khe 15 cm → 2 lần dừng, lệch 0,1 và 0,3 cm. Vùng nhìn ±4,4 cm (≈ cách 20 cm): khe tới 10 cm gộp
  (lệch ≤ 0,4 cm), khe 15 cm → 2 lần dừng (lệch 0 và 1,3 cm). Sa bàn có rác 135/135 về đích; có nhiễu nắng 450/450 vật.

# LineRunner v6.15 — Dừng để camera nằm GIỮA cụm vật

**Yêu cầu:** nhiều vật sát nhau (vd 3 vật cách nhau 1 cm) → xe phải dừng sao cho camera (gắn sau cảm biến hông 2 cm)
thấy trọn cả cụm để nhận diện rác.

**Vì sao không thể dừng từng vật:** VL53L0X nhìn hình nón ~25° (rộng ~4,4 cm ở 10 cm, ~9 cm ở 20 cm) → khe 1 cm không thấy,
cả cụm là MỘT "vật dài". Nhưng chính vì vậy cảm biến đo được chiều dài cả cụm.

**Cách làm (`PiLink.h`, chế độ "Giữa cụm vật", mặc định):**
1. Cảm biến hông thấy vật (3 số đo liên tiếp như v6.14) → **không dừng ngay**, xe vẫn bám line chạy tiếp.
2. Cảm biến thấy **trống 3 lần liên tiếp** → hết cụm. Ghi đầu cụm (lần thấy đầu tiên) và cuối cụm (lần trống đầu tiên).
3. Phanh → lùi tới khi cảm biến thấy lại cuối cụm → lùi thêm **½ chiều dài cụm − khoảng camera**
   (trừ độ trễ nhận lại và quãng xe trôi), để camera vào giữa cụm. Còi, chờ RUN như cũ, rồi tiến lại và chạy tiếp.
4. Đi tiếp: cảm biến phải thấy trống mới xét cụm mới → không dừng lại trong cùng cụm.
- Vùng nhìn rộng làm cụm "dài thêm" đều cả hai đầu nên tâm vẫn đúng. Tốc độ thật lệch so với `CRUISE_CM_S` ±30% vẫn lệch ≤ ~1 cm
  (chiều dài đo và quãng lùi cùng tính theo một mô hình tốc độ).
- Thấy liên tục > 40 cm (thành sa bàn...) → dừng luôn, không căn giữa.

**Web (thẻ Nhặt rác):** "Dừng ở: Giữa cụm vật / Đầu vật (kiểu cũ)", "Camera sau cảm biến (mm)" (mặc định 20; −100..200).
Camera dừng lệch về phía đầu xe → tăng số mm; lệch về phía đuôi → giảm. Dòng cảm biến hông hiện "Cụm vừa rồi dài ~X mm → lùi thêm Y ms".
Lưu Flash khóa mới `pick2` (bản cũ `pick` vẫn đọc được). Lệnh USB: `@id PICK <mm> <ms> <chế độ 0/1> <camera mm>`.

**Kiểm thử** (firmware chạy trên máy, cảm biến giả có vùng nhìn, camera sau cảm biến 2 cm):
- 3 vật 3 cm khe 1 cm: dừng 1 lần, camera lệch tâm cụm −0,1 cm. 1 vật 3 cm: −1,0 cm. 3 vật 5 cm (vùng nhìn ±4 cm, bên phải): −0,3 cm.
  2 vật 4 cm: +0,5 cm. 3 vật 2 cm ở xa (vùng nhìn ±6,5 cm): +0,8 cm.
- Xe thật chậm hơn 30% hoặc nhanh hơn 30% so với cài đặt: lệch −0,8..+1,0 cm (riêng 1 vật nhỏ khi xe nhanh: −2,5 cm).
- Mô phỏng cả sa bàn có rác: 135/135 về đích, không dừng sai; có nhiễu nắng 1%: 27/27, 450/450 vật, 0 lần dừng sai.
- Các bài cũ (lùi về đích, góc sát mép, chống nhiễu nắng, kiểu "đầu vật") vẫn đạt.

**Nạp:** chỉ bo sensor (bo motor giữ v6.14) + mở trang web mới.

# LineRunner v6.14 — Cảm biến hông VL53L0X chống nhiễu nắng

**Triệu chứng:** chạy ngoài trời, cảm biến hông thỉnh thoảng (vài giây 1 lần) nhảy xuống 1 / 7–8 / 15 mm → xe tưởng có rác, dừng.

**Nguyên nhân (3 cái cộng lại):**
1. Bo sensor đếm "2 lần liên tiếp" theo **khung UART**, không theo **số đo**. Bo motor gửi khung mỗi khi 1 trong 2 con có số mới,
   nên 1 số nhiễu của con trái nằm trong 2 khung liền nhau (khung của nó + khung của con phải) → bị đếm 2 lần → dừng ngay.
2. Không loại số đo vô lý: nắng làm VL53L0X trả về 1–20 mm (trạng thái "phase fail"/"min range"), code cũ vẫn dùng.
3. Mỗi lần đo chỉ 20 ms → ngoài nắng nhiễu nhiều hơn.

**Sửa — bo motor (`TofSides.h`):**
- Đọc cả khối kết quả như thư viện ST: trạng thái, tín hiệu, ánh sáng nền, mm. Trạng thái ≠ "hợp lệ", tín hiệu < 0,25 MCPS
  hoặc < 30 mm (sau bù sai số) → gửi `0xFFFE` = **bỏ qua mẫu này** (không tính là có vật, cũng không tính là trống).
- Thời gian đo 20 → **33 ms** (~30 lần/s mỗi con). Nắng gắt: `BUDGET_US=50000`.
- Khung TOF có bit "con này có số đo mới" (bit2/bit3) + chẩn đoán (số mẫu nhiễu, tín hiệu, nền).
- `AMBIENT_RATIO` (mặc định tắt): bỏ số đo khi ánh sáng nền > tín hiệu × hệ số — chỉ bật nếu vẫn còn nhiễu ≥ 30 mm lọt qua.

**Sửa — bo sensor (`PiLink.h`):**
- Chỉ đếm **số đo mới, hợp lệ** của từng bên; mẫu nhiễu bị bỏ qua, giữ số hợp lệ trước đó.
- Cần **3 số đo mới liên tiếp** < khoảng cách nhận rác (trước 2), lệch nhau ≤ 60 mm (vật thật đứng yên, nhiễu thì nhảy).
- Khi lùi tìm lại vật: cần 2 số đo liên tiếp. Số < 30 mm cũng bị bỏ ở bo sensor (kể cả khi bo motor còn bản cũ).

**Kiểm thử** (firmware chạy trên máy với phần cứng giả):
- Nhiễu 1 mm, 8 mm, 15 mm (2 mẫu liền), 0xFFFE, 50 mm, 70 mm (2 mẫu liền), mỗi 1,5 s: v6.13 dừng sai ở 7/8 kiểu, v6.14 không dừng lần nào.
- Vật thật 80 mm (1/3 mẫu bị nhiễu xen vào): vẫn dừng, 120 ms sau khi vật vào tầm.
- Mô phỏng cả sa bàn, gai nhiễu 1–90 mm với xác suất 1% mỗi lần đo: v6.13 dừng sai 1375 lần / 27 vòng (chỉ 2 vòng về đích);
  v6.14: 0 lần dừng sai ở cả 1% và 3%, nhặt 449/450 vật, 27/27 về đích — y như khi không có nhiễu.

**Web:** dòng "Cảm biến hông" thêm "Nhiễu (nắng) đã bỏ qua: trái N · phải M mẫu" và "Tín hiệu/nền (MCPS)". Nền lớn hơn tín hiệu
nhiều lần = nắng đang chiếu vào mặt cảm biến.

**Phần cứng nên làm thêm:** ống che nắng (loa che) quanh cảm biến, mặt trong sơn đen nhám; nghiêng cảm biến hơi chúc xuống
để không nhìn lên trời; lau sạch kính. VL53L0X vốn kém ngoài nắng — nếu vẫn không đủ, đổi sang loại chịu nắng (TF-Luna/TFmini-S)
hoặc siêu âm.

**Nạp:** bo motor **và** bo sensor (chỉ nạp bo sensor cũng đã đỡ nhiều, nhưng chưa lọc theo trạng thái cảm biến). Tay cầm giữ nguyên.

# LineRunner v6.13a — Góc vuông sát mép sân

**Triệu chứng:** lề trắng giữa line ngoài cùng và mép sân hẹp; rẽ ở góc vuông thì xe văng hết mắt ra ngoài rồi chạy luôn theo mép sân.

**Nguyên nhân:** khi rẽ góc, thanh cảm biến vượt ra ngoài line 5–9 cm (đi thăm dò + vòng cung). Nếu mép sân có vạch tối
(bóng của mép thảm, băng dính, viền in, khe sàn) trong khoảng đó, xe nhận nó là line rồi bám theo. Nền ngoài sân trắng
hoàn toàn thì xe không thể "bám mép" — có bám tức là mép có thứ gì đó tối.

**Sửa (`EdgeGuard.h`, mới) — không đổi Navigator / PID / nhận giao lộ:** chỉ lọc mẫu cảm biến đưa vào Navigator trong
"vùng góc" (từ lúc nhận góc vuông 1 lối cho tới khi đã bám lại line mới ổn định ~0,3 s):
- lúc thăm dò ở góc (line đã hết): vạch mới hiện ra phía trước = vạch ngoài sân → bỏ qua;
- lúc quay: vạch mới chỉ xuất hiện ở 3 mắt phía **ngược chiều quay** = vạch ngoài sân → bỏ qua
  (line thật luôn đi vào từ đầu thanh phía đang quay về);
- vừa bám lại line: chỉ tính vị trí từ line thật, vạch ngoài sân (kể cả viền mờ) không kéo lệch.
Ngoài vùng góc, mọi thứ y hệt v6.13. Tắt hẳn: `EdgeCfg::ENABLED=false`.

**Nên chỉnh trên web:** "Vòng cung khi quặt góc vuông" **400 → 150 ms** (vòng cung dài đẩy thanh cảm biến ra ngoài thêm ~3 cm).

**Mô phỏng** (vạch tối 2 cm ở mép sân, cách tâm line ngoài cùng d; 27 lần/ô; line 2 cm):

| d | v6.13, cung 400 | v6.13a, cung 400 | v6.13, cung 150 | **v6.13a, cung 150** |
|---|---|---|---|---|
| 7 cm | 0 | 0 | 0 | 3 |
| 7,5 cm | 9 | 25 | 18 | **26** |
| 8 cm | 9 | 23 | 26 | **27** |
| 9 cm | 18 | 25 | 27 | **27** |
| 10 cm | 27 | 27 | 27 | **27** |

Không có vạch ngoài: kết quả **giống hệt** v6.13 (81/81 không rác, 135/135 có rác; cung 150 cũng 81/81 và 135/135).
Dưới ~7,5 cm thì ngay cả lúc chạy thẳng mắt ngoài cùng cũng chạm vạch mép → dán băng/giấy trắng che vạch tối hoặc nới lề.

**Chẩn đoán trên web:** dòng "Góc vuông sát mép sân: đã bỏ qua vạch tối ngoài mép N mẫu" (SNAP `edge:[số góc, số mẫu bỏ, đang canh]`).

# LineRunner v6.13 — Đi hết bản đồ rồi lùi về đích, ra khỏi line

## Lộ trình mới `RSLRLLRLSE` (`RoutePlan.h`)

Giống hệt trước tới bước 9 (đi thẳng ở giữa-trên). Sau đó:
1. Góc trên-trái: **tự rẽ trái** như mọi góc (trước đây dừng ở đây).
2. Chạy hết **cạnh trái phía trên** — đoạn duy nhất trước đây chưa đi qua — vẫn nhặt rác bằng cảm biến hông như bình thường.
3. Giao lộ giữa-cạnh-trái (chữ **E**): dừng (chạy thêm `finishMs`).
4. **Lùi bám line** ngược lên, qua góc trên-trái, ra khỏi line, lùi thêm một chút rồi dừng = **hoàn thành** (web: "Đã về đích").

Chữ `E` = dừng ở giao lộ kế tiếp có từ 2 lối (góc vuông vẫn tự rẽ). Muốn như cũ (dừng ở góc trên-trái): đổi `E` cuối thành `F`.
Thuật toán dò line / PID / nhận giao lộ giữ nguyên; `Navigation.h` chỉ thêm xử lý chữ `E` (2 dòng).

## Lùi bám line (`HomeReverse.h`) — thẻ "Lùi về đích" trên web

Khi lùi, thanh cảm biến ở **đuôi** xe theo chiều chạy (như lùi xe kéo moóc): kiểu PID khi tiến sẽ lắc to dần. Code dùng
Kp nhỏ + Kd lớn ("đánh đuôi về phía line"), cộng bù lệch tốc 2 motor đo được lúc chạy tiến trên cạnh trái.

| Ô web | Mặc định | Chỉnh |
|---|---|---|
| PWM lùi | 50 | Xe không lùi nổi → tăng |
| Kp lùi | 0.6 | Xe trôi dần khỏi line → tăng 0.1 |
| Kd lùi | 2.5 | Xe lắc qua lại ngày càng mạnh → tăng 0.3 (hoặc giảm Kp) |
| Lùi thêm khi ra khỏi line | 500 ms | Thân xe chưa ra hẳn → tăng |

Mất line giữa đường lùi (chưa tới góc): xe dừng an toàn, web báo "Mất line khi lùi về đích" (lý do 8).

## Bo motor

Trước đây bo motor bỏ qua khung trạng thái "về đích" (7) nên dừng sau ~250 ms thay vì chạy hết `finishMs`. Đã sửa (cần để lùi tiếp).

## Nạp

Bo **sensor** và bo **motor**. Tay cầm không đổi.

## Kiểm thử (mô phỏng cả sa bàn, Navigation.h + PiLink.h + HomeReverse.h thật)

- Có rác (3 sa bàn × 3 tốc độ × 5 hạt × motor phải lệch −7/0/+7 %): **135/135 hoàn thành**; 2255/2268 lần dừng nhặt rác (sót: vạch đích, góc rẽ).
- Không rác (81 lượt): **81/81**. Lúc ra khỏi line: lệch ngang ≤ 4.5 cm, thanh cảm biến vượt vạch trên 9.5–14 cm.
- Chưa thử trên xe thật: lùi phụ thuộc nhiều vào xe (khoảng cách thanh cảm biến–trục bánh, lệch motor) → chỉnh Kp/Kd lùi trên web.

---

# v6.12c — chỉnh khoảng cách nhận rác và lùi thêm trên web

Thẻ **Nhặt rác · cảm biến hông** có 2 ô, bấm **Lưu cài đặt nhặt rác** (dừng xe trước), lưu Flash bo dò line (khóa riêng, không đụng PID):
- **Khoảng cách nhận rác** 10–30 cm (mặc định 10). Cảm biến hông đọc nhỏ hơn số này là dừng. Càng xa càng dễ dừng nhầm vì thành sa bàn / vật bên cạnh.
- **Lùi thêm** 0–1500 ms (mặc định 300, trước là 120). Chỉ dùng khi xe trôi qua rác phải lùi: lùi tới khi thấy lại rác rồi lùi thêm chừng này.
  Mô phỏng: 120 ms → ngang tâm rác; 300 ms → sau tâm ~3–4 cm; mỗi +100 ms ≈ +2 cm (xe thật nặng hơn có thể ít hơn). Tiến lại đúng quãng đã lùi.
Lệnh console: `@id PICK <mm 100..300> <ms 0..1500>`.

---

# v6.12b — chẩn đoán 2 cảm biến hông

Bo motor quét I2C lúc khởi động và tự khởi động lại con bị lỗi mỗi 2 s. Web, dòng **Cảm biến hông**, hiện thêm **Chẩn đoán**:
- "Lúc khởi động cả 2 XSHUT đã tắt mà vẫn có cảm biến trả lời": dây XSHUT của 1 con không có tác dụng (nhầm chân / lỏng / chưa nối)
  → con đó bị đổi địa chỉ chung với con kia → báo lỗi. Kiểm tra XSHUT con phải → GPIO12, con trái → GPIO38 (bo motor).
- "Không thấy con TRÁI (0x30) / PHẢI (0x31)": con đó không trả lời I2C: SDA/SCL đảo, chưa cấp nguồn, module hỏng.
- Số lần đã thử khởi động lại mỗi bên.

---

# LineRunner v6.12 — Nhặt rác bằng 2 cảm biến hông (không cần camera), bấm RUN để đi tiếp

Nền: bản 6.10 của bạn (giữ nguyên `ArmLink.h` đã sửa) + cảm biến hông / lùi / giữ lộ trình của 6.11.
Thuật toán dò line, lộ trình, PID **giữ nguyên từng byte**.

## Hoạt động

1. Xe chạy lộ trình bình thường. Cảm biến hông **bên nào** đọc < `SEE_MM` (100 mm; rác cách hông xe ~6 cm) 2 lần liền → dừng.
   - Đang qua vạch / rẽ: chờ đoạn line ổn định rồi phanh. Trôi quá rác: lùi chậm lại tới rác.
2. Còi 2.2 s, xe **đứng chờ** (không tự chạy). Nhặt rác bằng cánh tay.
3. Bấm **RUN trên tay cầm (BTN9, GPIO14)** → xe đi tiếp (nếu đã lùi thì tiến lại đúng quãng đó trước), **đúng bước lộ trình**.
   Trên web: nút **Đi tiếp (đã nhặt rác)** làm việc tương tự. Bấm sớm khi còi chưa đủ 2.2 s: xe chờ hết còi rồi mới đi.
4. Vật vừa dừng không làm xe dừng lại lần nữa: cảm biến phải thấy **trống** lại (xe đã qua vật) mới xét vật mới.
   Lúc bấm RUN bắt đầu, vật đang ngang xe cũng bị bỏ qua.

RUN lúc **không** chờ nhặt rác vẫn như cũ: lần 1 chạy, lần 2 dừng. BTN8+BTN9 = STOP (dừng hẳn, RUN lại sẽ chạy lộ trình từ đầu).

Không dừng được: vật ngay vạch đích; vật ngay góc rẽ (xe rẽ xong mới dừng, không lùi qua khúc rẽ — có thể chỉ kêu còi).
Camera Pi: tắt (dòng `TRASH_STOP` bị bỏ qua, web vẫn hiện nhịp). Bật lại: `#define LR_USE_CAMERA 1` đầu `PiLink.h` → như 6.11.

## Nạp

Bo **motor** và bo **sensor** (tay cầm không đổi). Thư viện: "VL53L0X" (Pololu) cho bo motor, AccelStepper cho bo sensor.

## Chân bo motor

| Chức năng | GPIO |
|---|---|
| Motor LPWM | 2, 14, 42, **10** (motor 4 dời từ 12) |
| Motor RPWM | 1, 13, 41, 11 |
| VL53L0X SDA / SCL (chung) | 39 / 40 |
| XSHUT cảm biến **PHẢI** / **TRÁI** | **12 / 38** |
| UART sang bo sensor | 4 / 5 |

## Hiệu chỉnh cảm biến (`LineRunner_Motor_v6/TofSides.h`)

- `OFFSET_L_MM=-55`, `OFFSET_R_MM=0`: bù sai số (trái đọc dư ~5–6 cm). Cách đo: đặt vật phẳng cách mặt cảm biến đúng 60 mm,
  xem web dòng **Cảm biến hông**, lấy `60 − số hiển thị` cộng dồn vào offset bên đó. Web hiện số **đã bù**.
- VL53L0X đo kém khi vật < 2–3 cm: gắn cảm biến **lùi vào trong thân xe ≥ 3 cm** so với mép ngoài để rác không thể sát hơn.
- `SEE_MM` (đầu `LineRunner_Sensor_v6/PiLink.h`): ngưỡng "có vật". Rác 6 cm → 100. Bánh xe/thành sa bàn/dây lọt vào tầm < SEE_MM sẽ làm xe dừng:
  đưa xe chạy 1 vòng không rác, xem web số đo 2 bên luôn > SEE_MM.
- `CRUISE_CM_S` (PiLink.h): tốc độ chạy thẳng, dùng cho giới hạn lùi. `REV_PWM` (50): tăng nếu xe nặng không lùi được.

---

# v611b — chẩn đoán UART Pi trên web

Thẻ "Pi 5 · báo rác" hiện thêm: **dòng đúng** (VISION_OK / TRASH_STOP đọc được), **BYTE RÁC** (byte không phải chữ:
tín hiệu méo do thiếu GND chung, sai baud, dây lỏng) và **16 byte cuối** nhận được (hex + chữ, ↵ = xuống dòng).
Pi gửi đúng thì 16 byte cuối phải đọc ra kiểu `VISION_OK↵VISION_OK↵`. Không đổi gì khác.

---

# v6.11c — đổi chân bo motor

Motor 4 (LPWM) **GPIO12 → GPIO10**. XSHUT cảm biến trái **GPIO12**, phải **GPIO38** (SDA 39, SCL 40 giữ nguyên).
Trên một số bo ESP32-S3 DevKit, GPIO38 nối LED RGB trên bo: LED có thể sáng lẻ khi khởi động, không ảnh hưởng cảm biến.

---

# LineRunner v6.11 — 2 cảm biến hông VL53L0X: dừng đúng chỗ rác, lùi nếu trôi quá, đứng 5 s

Thuật toán dò line, lộ trình, PID **giữ nguyên từng byte** (Navigation.h, LineProcessor.h, LinePID.h, LineGeometry.h,
RoutePlan.h, PidConfig.h). Cánh tay (6.10) giữ nguyên.

## Luồng khi có rác

1. Pi thấy rác đỏ (kể cả rác **lệch trái/phải**, không chỉ ở giữa) cách ~40 cm → gửi `TRASH_SEEN,L,35` (bên + cm), kèm `TRASH_STOP`.
2. Xe **chạy tiếp bình thường**, chờ cảm biến hông **bên đó** thấy vật (< `SEE_MM`) trong cửa sổ quãng đường hợp lý.
   Vật bên kia, hoặc vật bên này nhưng còn quá gần lúc camera báo, đều bị bỏ qua.
3. Phanh. Nếu xe trôi qua rác: **lùi chậm** tới khi cảm biến thấy lại rác, lùi thêm một chút cho vào giữa vật.
4. **Đứng 5 s** (`HOLD_MS`), còi 2.2 s đầu (luật ≥ 2 s). Gắp rác bằng tay cầm trong lúc này.
5. Nếu đã lùi: **tiến lại đúng quãng vừa lùi** rồi mới chạy tiếp. Trong lúc lùi / đứng / tiến lại, Navigator "nhắm mắt"
   (không đọc vạch, đồng hồ dừng hẳn) → không đếm vạch 2 lần, **lộ trình cứng sa bàn vẫn đúng bước**.

An toàn:
- Cảm biến thấy rác đúng lúc xe đang qua vạch/rẽ: chờ đoạn line ổn định mới phanh.
- Sau khi thấy rác mà xe đã **rẽ** thì **không lùi** (lùi thẳng qua khúc rẽ sẽ mất line), dừng tại chỗ 5 s.
- Trôi quá rác > 35 cm: không lùi.
- Không có số đo cảm biến hông (chưa cắm, bo motor cũ): tự quay về cách dừng của 6.9e (dừng ở đoạn line ổn định gần nhất).

## Nối dây 2 VL53L0X (GY-530) vào **bo motor**

| Chân GY-530 | Cảm biến TRÁI | Cảm biến PHẢI |
|---|---|---|
| VCC | 3.3 V | 3.3 V |
| GND | GND | GND |
| SDA | **GPIO39** (chung) | **GPIO39** (chung) |
| SCL | **GPIO40** (chung) | **GPIO40** (chung) |
| XSHUT | **GPIO12** | **GPIO38** |
| GPIO1 (ngắt) | không nối | không nối |

**Phải có XSHUT:** hai con cùng địa chỉ I2C 0x29. Lúc khởi động bo motor giữ cả hai ở reset, bật từng con và đổi địa chỉ
(trái 0x30, phải 0x31). Không nối XSHUT thì hai con tranh địa chỉ, không đọc được.

Bo motor cần thư viện **"VL53L0X" của Pololu** (Library Manager). Cảm biến đọc trong task riêng: rút dây hay lỗi I2C không làm treo motor.

**Lắp:** mỗi bên hông 1 con, chiếu ngang ra ngoài, cao khoảng giữa thân rác, **thẳng hàng với điểm gắp của tay gắp**.

## Phải đo trên xe thật (đầu file `LineRunner_Sensor_v6/PiLink.h`)

| Thông số | Mặc định | Cách đặt |
|---|---|---|
| `CRUISE_CM_S` | 40 | **Tốc độ chạy thẳng (cm/s)**: bấm giờ xe chạy hết 1 m. Quan trọng nhất |
| `CAM_TO_TOF_CM` | 12 | Khoảng cách (cm) từ điểm Pi lấy làm gốc đo khoảng cách tới cảm biến hông, theo chiều dọc xe |
| `SEE_MM` | 200 | Cảm biến đọc nhỏ hơn số này = đang ngang rác. Đặt lớn hơn khoảng cách rác → hông xe một chút |
| `REV_PWM` | 50 | PWM lùi / tiến lại. Xe không nhúc nhích khi lùi thì tăng |
| `REV_EXTRA_MS` | 120 | Lùi thêm sau khi thấy lại rác (cho cảm biến vào giữa vật) |
| `HOLD_MS` | 5000 | Thời gian đứng ở rác |
| `SWAP_SIDES` | false | Xe dừng nhầm bên (lắp đảo trái/phải, camera lật gương) → true |

Web 6.11, thẻ Pi có dòng **Cảm biến hông**: số đo trái/phải (mm), số lần dừng nhờ cảm biến, số lần lùi.
Đưa tay qua từng cảm biến để kiểm tra trái/phải đúng.

## Pi

Dùng gói `Pi5_RacDo_v6.11` (build lại `bash build.sh`). Mặc định báo cả rác lệch bên; `--center-only` = chỉ dải giữa như cũ.
Pi cũ (chỉ `TRASH_STOP`) vẫn dùng được: xe chờ cảm biến hông **bất kỳ bên nào**.

---

# LineRunner v6.10 — Cánh tay 3 trục gắn vào bo dò line (sensor)

Thuật toán dò line, lộ trình và PID **giữ nguyên từng byte** so với 6.9d/6.9e (`Navigation.h`, `LineProcessor.h`,
`LinePID.h`, `LineGeometry.h`, `RoutePlan.h`, `PidConfig.h` không đổi). Phần báo rác Pi giữ nguyên, chỉ đổi chân.

## Đường đi lệnh cánh tay

Tay cầm 12 nút → (ESP-NOW) **bo motor** → (dây UART 4/5 có sẵn) → **bo sensor** → stepper / bơm / van.

Bo sensor **không bật WiFi/ESP-NOW** được: 4 LDR GPIO11–14 dùng ADC2, bật WiFi sẽ làm sai số đọc line.
Vì vậy tay cầm gửi gói cánh tay tới MAC bo motor; bo motor chuyển nguyên mặt nạ nút sang bo sensor
và trả ACK cánh tay về tay cầm. **MAC giữ như cũ:** tay cầm `D8:85:AC:CB:02:6C`, bo motor `48:27:E2:F1:AC:38`.
Board cánh tay riêng cũ (`98:C3:77:B4:28:64`) không dùng nữa.

## Chân bo sensor (ESP32-S3)

| Chức năng | GPIO | Ghi chú |
|---|---|---|
| Trục X STEP / DIR | 16 / 17 | BTN10 vươn ra, BTN2 thu vào |
| Trục Y STEP / DIR | 39 / 40 | BTN7 nâng, BTN1 hạ |
| Trục Z STEP / DIR | 41 / 42 | BTN11 / BTN5 xoay (đảo chiều Z) |
| EN driver (qua 4.7k → NPN) | 18 | Bật khi có lệnh tay cầm và đã nhả hết nút |
| MOSFET bơm hút (soft-start) | 1 | BTN6 bật/tắt |
| MOSFET van xả | 2 | BTN12 mở/đóng |
| **Pi TX (Pi 5 GPIO4, chân 7) → ESP RX** | **21** | **ĐỔI** (trước 18) |
| ESP TX → Pi RX (Pi 5 GPIO5, chân 29), tùy chọn | **6** | **ĐỔI** (trước 17) |
| Còi (qua NPN/MOSFET) | **47** | **ĐỔI** (trước 16) |
| LED báo rác | 15 | Giữ nguyên |
| LDR | 7–14 | Giữ nguyên |
| UART bo motor | RX4 / TX5 | Giữ nguyên |
| Console web | RX44 / TX43 | Giữ nguyên |

BTN3 = tốc độ chậm, BTN4 = nhanh. Mất lệnh tay cầm > 300 ms: dừng xung ngay (như code cánh tay gốc).
Đổi chiều trục / vi bước / tốc độ: sửa đầu file `LineRunner_Sensor_v6/ArmLink.h`. Đổi chân Pi/còi: đầu file `PiLink.h`.

## Tay cầm 12 nút (`LineRunner_Handheld_v6`)

Code tay cầm mới của bạn, giữ nguyên chân nút. BTN8 (GPIO10) = CALIBRATE, **BTN9 (GPIO14) = RUN: nhấn lần 1 chạy,
nhấn lần 2 dừng** (như tay cầm cũ), BTN8+BTN9 = STOP. Chỉ đổi: gói cánh tay gửi tới MAC bo motor.

## Nạp

1. Cài thư viện **AccelStepper** (Library Manager) cho bo sensor.
2. Nạp cả 3 bo: sensor, motor, tay cầm (bo motor bắt buộc nạp lại để chuyển tiếp lệnh cánh tay).
3. Web 6.10, thẻ "Pi 5 · báo rác" có thêm dòng **Cánh tay**: nhận lệnh / EN / bơm / van / số gói.

Stepper chạy trong task riêng trên **lõi 0** (vòng dò line ở lõi 1), nên xung bước không làm chậm việc đọc line.

---

# LineRunner UART6.9e — Pi 5 báo rác: dừng + còi 2,2 s rồi chạy tiếp đúng lộ trình

Chỉ nạp lại bo **sensor** (bo dò line) và mở **LineRunner_UART.html** mới (tiêu đề "LineRunner 6.9e"). Đọc đường, PID và lộ trình giữ nguyên 6.9d (bản đã chạy sa bàn 10/10). Motor và tay cầm giữ nguyên. Code Pi 5 **không phải sửa**.

## Nối dây (bo sensor ESP32-S3)

| Pi 5 / thiết bị | ESP32-S3 sensor | Ghi chú |
|---|---|---|
| Pi TX — GPIO14 (chân vật lý 8), hoặc TX của USB-TTL | **GPIO18** (RX UART2) | Bắt buộc. Mức 3,3 V. USB-TTL phải gạt jumper 3,3 V |
| Pi GND (chân 6) | **GND** | Bắt buộc, chung mass |
| Pi RX — GPIO15 (chân 10) | GPIO17 (TX UART2) | Tùy chọn: ESP gửi `TRASH_ACK` / `TRASH_DONE` |
| Còi chủ động (qua NPN/MOSFET, nguồn 5 V) | **GPIO16** | HIGH = kêu. Module còi kích mức thấp: đổi `BUZZER_ON=LOW` |
| LED + trở 220–330 Ω | GPIO15 | Tùy chọn, sáng cùng còi |

Đổi chân / còi thụ động / thời gian: sửa đầu file `LineRunner_Sensor_v6/PiLink.h` (`RX_PIN`, `BUZZER_PIN`, `BUZZER_TONE_HZ=2700` cho còi thụ động, `ALERT_MS`, `REARM_MS`). Chân trống còn lại trên bo sensor: 1, 2, 21, 39–42, 47 (tránh 4/5/7–14/43/44 đang dùng, 0/3/45/46 strapping, 19/20 USB, 38/48 LED RGB).

Chạy Pi (giữ nguyên giao thức `TRASH_STOP` / `VISION_OK`, 115200):
```
./run_range.sh ... --uart-device /dev/ttyAMA0 --uart-baud 115200     # UART header GPIO14/15 (bật UART bằng raspi-config, tắt serial console)
./run_range.sh ... --uart-device /dev/ttyUSB0 --uart-baud 115200     # nếu dùng USB-TTL
```
(Trên Pi 5, `/dev/serial0` có thể là cổng debug riêng; dùng `/dev/ttyAMA0` cho GPIO14/15.)

## Xe làm gì khi nhận `TRASH_STOP`

1. **Đang chạy:** chờ xe đang bám đoạn line mảnh ổn định (≥ 8 mẫu, không ở vạch giao lộ / hình thoi / đang quặt), rồi cắt lệnh motor để bo motor tự ramp xuống.
2. Nếu trong lúc trôi xe chạm vạch hoặc mất line thì **hủy lần dừng đó**: xe chạy lại ngay, qua vạch ở tốc độ gần bình thường, rồi dừng ở đoạn line kế tiếp (tối đa 3 lần, trong 3 s). Như vậy xe không bao giờ đứng trên vạch giao lộ.
3. Xe đã đứng trên line thì **còi + LED 2,2 s**, sau đó chạy tiếp **đúng bước lộ trình**. Navigator không "biết" mình bị dừng: đồng hồ của nó chạy theo tốc độ mô phỏng của bo motor, nên các khoảng khóa sau quặt / sau đi thẳng / vùng giảm tốc vẫn đúng quãng đường.
4. Quá 3 s mà chưa dừng được thì **chỉ kêu còi 2,2 s, xe vẫn chạy**, để không phá lộ trình.
5. **Xe đang đứng** (chưa RUN): chỉ kêu còi, dùng để thử Pi.
6. Chống báo lặp: 3 lần gửi lại của Pi bị bỏ qua, và sau khi xe chạy lại có **2 s khóa** (`REARM_MS`). Pi còn tự khóa 3,5 s và chờ mất vật 10 khung. Nếu 2 vật rác đặt rất gần nhau (< ~40 cm) thì giảm `REARM_MS`.
7. Pi chết hoặc rút dây: xe vẫn chạy hết lộ trình (không chặn). Web báo "Mất nhịp Pi".

Trên web, thẻ **"Pi 5 · báo rác"** hiện: nhịp `VISION_OK`, số lần báo / bỏ qua, byte nhận được, dòng lỗi (nếu có dòng lỗi thì nghi sai baud hoặc nhiễu). Có nút **Thử báo rác** (như Pi gửi `TRASH_STOP`). Nhật ký giao lộ ghi `RÁC(dừng)` / `rác(chỉ còi)` đúng chỗ xảy ra.

## Lưu ý phát hiện thêm (không đổi)

Trạng thái `FINISH`=7 bị bo motor bỏ qua (bo motor chỉ nhận state ≤ 6), nên khi về đích bo motor tự dừng sau ~250 ms mất khung (lỗi 2), chưa chạy đủ `finishMs`. Bạn đã test 10/10 với hành vi này nên mình **giữ nguyên**. Nếu sau này muốn chỉnh `finishMs` có tác dụng, cần sửa điều kiện `f.state>6` bên bo motor.

# LineRunner UART6.9d — đọc đường của 6.9, PID của 6.9c, sửa riêng chế độ sa bàn

Chỉ nạp lại bo **sensor** và mở **LineRunner_UART.html** mới (tiêu đề "LineRunner 6.9d"). PID/PWM đang lưu trên bo (bộ 6.9c: Kp 18, Ki 0,15, Kd 2, nền 70, giao lộ 60, quặt 70) giữ nguyên. Motor và tay cầm giữ nguyên.

## Giữ nguyên như 6.9 (bản đã chạy sa bàn gần chuẩn)

- **Toàn bộ phần đọc đường** (nhận T/+, hình thoi, góc/nhánh một bên, ngã tư có cung) giống hệt 6.9 từng dòng code. Đã kiểm lại từng hàm, và bộ thử nhận diện cho kết quả trùng từng lượt với 6.9. Các thay đổi đọc đường của 6.9c (ngưỡng 600) đã bỏ hết.
- **Quặt ở giao lộ có từ 2 lối** (+, T, nhánh): y như 6.9, gồm vòng cung 100 ms rồi quay tại chỗ và thời gian giữ lệnh 0,7 s.

## Lấy từ 6.9b/6.9c

- PID 18 / 0,15 / 2, PWM nền 70, giảm tốc khi lệch line theo tỷ lệ 85 % / 70 % PWM nền. Đây là phần giúp bám line ổn định và về tâm nhanh.
- Vòng cung 400 ms (ô "Vòng cung khi quặt góc vuông") **chỉ dùng ở góc vuông một lối**, nơi không có quyết định lộ trình. Đặt 100 để giống hệt 6.9.
- Về đích: lệnh F dừng ở góc/giao lộ kế tiếp, hoặc ngay khi hết line.
- Dòng "Đã qua … giao lộ/góc" trên web.

## Thêm cho chế độ "Theo lộ trình sa hình" (chế độ khác không đổi)

- **Đi thẳng qua giao lộ xong, 1,2 s không xét giao lộ.** Đỉnh hình thoi nằm ngay sau giao lộ (27–31 cm) nên không bị đếm thành giao lộ. Nhờ vậy nó không làm lệch các bước lộ trình, cũng không làm xe dừng đích sớm (ví dụ ngay sau giao lộ giữa cạnh trên, cách đích 1,2 m). Giao lộ thật trên sa bàn cách nhau 1,5 m. Sau khi quặt vẫn khóa 1,8 s như 6.9.
- **Vừa thấy vùng đen rộng (đỉnh hình thoi, vạch, cung) thì chạy bằng PWM qua giao lộ (60) thêm 1,5 s.** Giao lộ + nằm sau đỉnh hình thoi nên được băng qua với tốc độ của bản 6.9, còn đoạn thẳng vẫn chạy 70.

## Vì sao 6.9b/6.9c chạy sai (mô phỏng + mô tả của bạn)

1. **Quặt ở giao lộ.** 6.9b/6.9c chạy vòng cung 400 ms ở mọi lần quặt. Ở giao lộ còn đường thẳng phía trước, nếu bánh ngoài chưa xoay xe đủ thì hết thời gian giữ lệnh, xe lại bắt line thẳng cũ và đi thẳng. Đó đúng là kiểu "định quặt nhưng không quặt". Mô phỏng 2 bánh không tái hiện được cách xe 4 bánh trượt khi chỉ một bên chạy, nên điểm này dựa trên việc 6.9 (vòng cung 100 ms) chạy đúng.
2. **Tốc độ khi băng qua vạch.** Các mắt LDR tối nhanh chậm khác nhau. Khi băng nhanh qua vạch T, có khoảnh khắc mắt chậm còn sáng nằm giữa các mắt đã tối, trông giống khe hoặc vùng đen loang của hình thoi, nên vạch bị bỏ qua. Mô phỏng tái hiện được điều này khi cho từng mắt có hằng số thời gian riêng (15–50 ms). Ở tốc độ của 6.9 lỗi này hiếm hơn nhiều.

## Kết quả mô phỏng

| | 6.9 (PID cũ, nền 60) | 6.9c | **6.9d** |
|---|---:|---:|---:|
| 7 kiểu motor × sa bàn hình thoi + cung R150/R200 × 3 lần: về đúng đích | 62/63 | 63/63 | **63/63** |
| Mắt LDR tối nhanh chậm khác nhau 15–50 ms, 2 tốc độ × 24 lần | 48/48 | 47/48 | **47/48** |
| Thời gian TB cả lộ trình | 145 s | 116 s | **116 s** |

- Sa bàn hình thoi, cung R150 và R200 (đốm 9/13 mm, 3 hệ số tốc độ, 5 lần) vẫn 30/30, thời gian 95–135 s.
- Góc đích cố ý không nhận được vẫn dừng đúng góc.
- Giới hạn còn lại: nếu các mắt chênh nhau rất nhiều (tới 70 ms) và xe nhanh, phần đọc đường của 6.9 kém hơn 6.9c. Khi đó giảm PWM nền như hướng dẫn dưới.

## Khi thử

Xem dòng **"Đã qua … giao lộ/góc"** trên web (lối thấy → chọn, CHỮ HOA = bước lộ trình). Một lượt đúng có 14 mục:
`T+Th+P→PHẢI · T→trái · T+Th→THẲNG · T→trái · T+Th+P→TRÁI · T+Th+P→PHẢI · T+P→TRÁI · T→trái · T+Th+P→TRÁI · T+Th+P→PHẢI · T+P→TRÁI · T→trái · T+Th+P→THẲNG · ĐÍCH`

- **Thiếu một giao lộ** (xe đi thẳng qua mà không ghi): giảm PWM nền 70 → 65.
- **Có ghi TRÁI/PHẢI mà xe vẫn đi thẳng:** chụp lại dòng này gửi mình.
- **Thừa một mục ở chỗ không có giao lộ** (đỉnh hình thoi): chụp lại dòng này gửi mình.

Thông số mới trong `Navigation.h` → `Settings`: `crossArcMs` 100, `straightMuteMs` 1200, `zoneHoldMs` 1500 (0 = tắt).

---

# LineRunner UART6.9 — T/+ phải bão hòa đủ 8 mắt, hình thoi có khe, chạy theo lộ trình

Chỉ nạp lại **LineRunner_Sensor_v6/LineRunner_Sensor_v6.ino** (đổi `Navigation.h`, `PidConfig.h`, `UsbConsole.h`, file `.ino`; thêm `RoutePlan.h`) và mở **LineRunner_UART.html** mới (tiêu đề "LineRunner 6.9"). Motor, tay cầm, PID/PWM đã lưu giữ nguyên.

Sau khi nạp: **Đọc PID từ bo** → *Ưu tiên tại giao lộ* = **Theo lộ trình sa hình (RoutePlan.h)** → **Áp dụng & lưu PID** → CAL (GPIO8) → đặt xe ở đoạn xuất phát, đầu hướng lên → RUN (GPIO9).

## v6.8 sai ở đâu

- **Khựng.** Trong lúc thăm dò, chỉ một mẫu chuyển tiếp (LDR trễ, line lệch nhẹ) là v6.8 đã kết luận "hết đường thẳng" và ra lệnh quặt; mẫu sau thấy lại line nên quay về. Quặt từ đường còn thẳng lại chỉ được giữ 250 ms — xe nặng chưa kịp xoay đã bị thả.
- **Hình thoi thành T, quay vòng.** "Đọc trước T" của v6.8 chấp nhận ≥ 7 mắt ≥ 350 mà chưa bão hòa, nên đỉnh hình thoi (cảm biến hơi nhòe) bị nhận là T. Ngay sau khi quặt, xe còn lệch hướng ~20–25° và cắt qua đỉnh hình thoi giống hệt vạch T → quặt tiếp → vòng lặp.

## Quy tắc v6.9 (đúng mô tả của bạn)

| Hình | Dấu hiệu trên 8 mắt | Xử lý |
|---|---|---|
| **T / +** | Cả 8 mắt ≥ 900 **cùng lúc**, 2 mẫu liền (giữa vạch) | Chốt giao lộ ngay |
| T/+ khi xe xiên | 8 mắt cùng đen, mỗi mắt đều từng ≥ 800, không có khe | Chốt khi vừa qua vạch |
| **Đỉnh hình thoi tỏa** | Dải đen loang đều **hai phía** từ line ra, A0 và A7 còn trắng ≥ 3 mẫu, rồi hở khe | Bỏ qua — kể cả khi lỡ bão hòa 8/8 |
| **Đỉnh hình thoi chụm** | Hở khe hai bên (mắt sáng giữa line và nét chéo) rồi mới khép | Bỏ qua |
| Góc vuông / nhánh 1 bên | Dải đen từ giữa ra **một** mép, phía kia trắng suốt cả đợt | Chốt khi dải đen đã qua hết |
| Ngã tư có cung (sân chính thức) | Trong cùng một vùng đen: **khe → bão hòa 8/8 → khe** | Chốt ngã tư (web ghi "NGÃ TƯ CÓ CUNG") |

**Khe** = một mắt < 500 nằm giữa line và một cụm đen phía ngoài, thấp hơn **cả hai** mắt bên cạnh ít nhất 100. So tương đối như vậy nên mắt LDR yếu không tạo khe giả. Đỉnh hình thoi chỉ đổi pha một lần (tỏa: bão hòa → khe; chụm: khe → bão hòa), nên không lẫn với ngã tư có cung.

## Hết khựng, hết vòng lặp

- Thăm dò cần **3 mẫu mới liền nhau** mới kết luận còn/hết đường thẳng.
- Quặt khi đường thẳng còn dưới hàng mắt: chỉ thả khi line cũ đã trôi ≥ 1,5 mắt về phía ngược chiều quặt (xe đã thật sự xoay) hoặc tối đa 700 ms.
- **1,8 s sau mỗi lần quặt** không xét giao lộ (vẫn bám line). Trên sa bàn, đỉnh hình thoi cách giao lộ 26–31 cm, giao lộ thật kế tiếp ≥ 123 cm.
- Bỏ qua một đỉnh hình thoi xong phải thấy lại line mảnh 2 mẫu mới xét tiếp.
- Đang quặt, ngoài line mảnh ở giữa còn nhận: line giữa kẹp giữa các cụm rời, và (sau 0,4 s) vùng đen liền ≤ 6 mắt chứa A3/A4 — chỗ nét chéo/cung nhập vào line.

## Nên cho xe quặt hướng nào

Không có một quy tắc rẽ cố định nào vừa đi qua đủ 8 rác đỏ vừa dừng ở đích. Vì vậy thêm chế độ **4 = Theo lộ trình**: chuỗi `RSLRLLRLSF` trong `RoutePlan.h` (13 đoạn × 1,5 m = 19,5 m, không quay đầu; với điều kiện không quay đầu thì đây là đường ngắn nhất qua đủ 8 đoạn có rác).

| Bước | Giao lộ | Lệnh | Đoạn có rác đỏ đi qua sau đó |
|---|---|---|---|
| 1 | Giữa cạnh dưới (+) | **R** phải | Cạnh dưới, nửa phải |
| — | Góc dưới-phải | tự rẽ trái | Cạnh phải, nửa dưới |
| 2 | Giữa cạnh phải | **S** thẳng | Cạnh phải, nửa trên |
| — | Góc trên-phải | tự rẽ trái | |
| 3 | Giữa cạnh trên (+) | **L** trái | Trục dọc, nửa trên |
| 4 | Trung tâm (+) | **R** phải | Trục ngang, nửa trái |
| 5 | Giữa cạnh trái | **L** trái | |
| — | Góc dưới-trái | tự rẽ trái | Cạnh dưới, nửa trái |
| 6 | Giữa cạnh dưới (+) | **L** trái | |
| 7 | Trung tâm (+) | **R** phải | Trục ngang, nửa phải |
| 8 | Giữa cạnh phải | **L** trái | |
| — | Góc trên-phải | tự rẽ trái | |
| 9 | Giữa cạnh trên (+) | **S** thẳng | Cạnh trên, nửa trái |
| F | Góc trên-trái = ĐÍCH | chạy thêm 0,45 s rồi dừng | |

Góc vuông chỉ có 1 lối nên tự rẽ và **không** tiêu thụ ký tự. Mọi góc đều rẽ trái (xe chạy ngược chiều kim đồng hồ quanh từng ô). Đổi lộ trình: sửa `ROUTE_PLAN` trong `RoutePlan.h` (L/R/S cho giao lộ ≥ 2 lối, F = dừng ở giao lộ kế tiếp) rồi nạp lại sensor. Web hiển thị "Lộ trình bước x/10" và lý do dừng "Đã về đích theo lộ trình".

Nếu không dùng lộ trình, quy tắc đơn tốt nhất là **Rẽ nhánh bên nếu có + trái ở chữ T**: qua 4/8 đoạn có rác (cạnh dưới trái, trục ngang trái, trục dọc trên, cạnh trên trái), đi ngang đích nhưng không dừng mà lặp vòng ĐÍCH → giữa cạnh trái → trung tâm → giữa cạnh trên.

## Thông số (`Navigation.h` → `Settings`, sửa rồi nạp lại)

| Tên | Mặc định | Ý nghĩa |
|---|---:|---|
| `satLevel` | 900 | Mắt ≥ mức này = đen 100 % |
| `satFrames` | 2 | Số mẫu liền cả 8 mắt bão hòa để chốt T/+ |
| `gapDip` | 100 | Mắt khe phải sáng hơn cả hai mắt bên cạnh ít nhất mức này |
| `gapBothFrames` / `gapOneFrames` | 2 / 6 | Khe hai bên cùng lúc / khe một bên kéo dài → đỉnh hình thoi |
| `growFrames` | 3 | Dải đen loang đều hai phía bao nhiêu mẫu thì coi là nét chéo đang tỏa |
| `whiteLevel` | 350 | Góc vuông/nhánh 1 bên: phía kia phải sáng hơn mức này |
| `straightFrames` | 3 | Thăm dò: số mẫu liền để kết luận còn/hết thẳng |
| `guardMaxMs` / `guardShift` | 700 / 1500 | Giữ lệnh quặt tối đa / line cũ phải trôi 1,5 mắt |
| `wideRecoverMs` | 400 | Quặt sau bao lâu thì nhận cả vùng đen liền ≤ 6 mắt |
| `afterTurnMuteMs` | 1800 | Thời gian không xét giao lộ sau khi quặt (0 = tắt) |
| `finishMs` | 450 | Chạy thêm sau lệnh F rồi dừng |

`afterTurnMuteMs` phải đủ để hàng mắt đi hết đỉnh hình thoi sau khi quặt (~30 cm) nhưng ngắn hơn quãng tới vạch giao lộ kế tiếp (~125 cm): 1,8 s hợp với xe chạy khoảng 0,17–0,7 m/s. Xe chậm hơn thì tăng, nhanh hơn thì giảm.

## Mô phỏng (chưa thử xe thật)

**Một lần đi qua** — hàng 8 mắt quét hình học thật, LDR trễ, nhiễu, độ nhạy từng mắt ngẫu nhiên; 150/250/350 mm/s × lệch góc −8…8° × lệch tâm −8/0/8 mm × 4 lần = 180 lượt mỗi hình ("khó": ±12°, 150/400 mm/s, 120 lượt).

| Cảm biến | T/+/góc/nhánh | Ngã tư có cung R150–220 | Ngã tư có cung R120 | Đỉnh + cả hình thoi 35–50° |
|---|---|---|---|---|
| Chuẩn (đốm 7 mm, τ15 ms) | 100 % | 100 % | 100 % | 100 % |
| Đốm 5 mm | 100 % | 100 % | 100 % | 100 % |
| Đốm 11 mm | 100 % | 100 % | 8 % | 100 % |
| Đốm 13 mm (rất nhòe) | 100 % | 100 % | 5 % | 100 % |
| LDR τ30 ms | 100 % | 100 % | 81 % | 100 % |
| Lệch ±12°, 400 mm/s | 100 % | 100 % | 98 % | 100 % |
| Độ nhạy mắt 85–100 % | 100 % | 100 % | 100 % | 99,9 % |
| ±12° + đốm 13 mm | 100 % | 100 % | 9 % | 99,3 % |

Cùng mô hình, bản cũ: v6.6 nhận **mọi** đỉnh hình thoi là giao lộ; v6.8 đúng 100 % ở cảm biến chuẩn nhưng sai 233 lượt hình thoi khi cảm biến nhòe 13 mm — khớp lỗi bạn thấy ngoài sa bàn.

**Chạy cả sa bàn** — xe 2 bên bánh có quán tính, motor v6 (ramp, ngắt đảo chiều 80 ms), code sensor v6.9 thật, PID 11/0,15/0,204; đốm 9/13 mm × 3 hệ số tốc độ × 5 lần = 30 lượt mỗi sân, chế độ lộ trình:

| Sân | Về đích đúng, đúng 14 giao lộ | Thời gian |
|---|---|---|
| Sa bàn tập có 3 hình thoi (như ảnh) | 30/30 | 113–161 s |
| Sân chính thức, cung R200 | 30/30 | 114–165 s |
| Sân chính thức, cung R150 | 30/30 | 115–163 s |
| Sân chính thức, cung R120 | 15/30 về đích (đốm 9 mm 15/15, đốm 13 mm 0/15) | |

Chạy 300 s với "Rẽ nhánh bên nếu có": v6.8 nhận nhầm 2 (đốm 9 mm) và 9 (đốm 13 mm) đỉnh hình thoi thành giao lộ; v6.9 nhận nhầm 0.

## Giới hạn

- Chỉ mới mô phỏng, chưa chạy xe thật. Kích thước hình thoi (≈ 53 × 62 cm) ước lượng từ ảnh sa bàn.
- Bán kính cung trên sân chính thức chưa công bố (thể lệ: "theo tài liệu kỹ thuật của BTC"); ảnh sơ đồ cho khoảng 15–20 cm, mô phỏng đạt. Nếu cung chỉ ~12 cm và cảm biến nhòe, ngã tư có thể bị bỏ qua như hình thoi.
- Lộ trình giả định xuất phát ở đoạn dưới giữa, đầu hướng lên, và mọi giao lộ được nhận đúng. Bỏ sót hoặc nhận thừa một giao lộ sẽ lệch các bước sau: theo dõi "Lộ trình bước x/10" trên web khi thử.
- Không có encoder: điểm quặt do hàng mắt đặt trước tâm xe 160 mm quyết định, như bản gốc.

---

Lịch sử: v6.7 và v6.8 (đọc khe nhị phân / đọc trước T chưa bão hòa) đã được thay hoàn toàn bằng quy tắc trên. Phần dưới là tài liệu bản gốc v6.6 (dây, chân, PID, NVS) — vẫn đúng.

# LineRunner UART6.6 — khôi phục bắt line, bỏ suy đoán hình thoi

Bản sửa lỗi giao lộ 19/11/2026. Khôi phục luồng thăm dò ngắn và tìm lại line của bản quặt mạnh trước khi thêm hình thoi. Không dùng encoder, không thêm PID motor.

## Nạp bản sửa

Đang dùng UART6 quặt mạnh hoặc bản hình thoi: chỉ nạp **LineRunner_Sensor_v6/LineRunner_Sensor_v6.ino**, rồi mở **LineRunner_UART.html mới**. Motor và tay cầm không thay đổi. Nếu chuyển từ bản 4/5, nạp cả ba sketch. Chọn ESP32S3 Dev Module, Core Debug Level None, Flash/PSRAM đúng bo. Không xóa toàn bộ Flash: Kp/Ki/Kd, PWM và ưu tiên nhánh cũ được giữ.

NVS bản hình thoi vẫn đọc được, nhưng diamondMode/advanceMs bị vô hiệu hóa ngay khi khởi động, không cần người dùng nhớ tắt. Web mới không có hai ô này. Đọc PID từ bo để xem giá trị thực đang dùng trước khi sửa.

## Hai nguyên nhân được sửa

1. Vùng đen rộng hoặc nhiều dải đã bị suy đoán là hình thoi, khiến xe tiếp tục tiến theo thời gian 160/210 mm ngay cả ở chữ T thông thường. Đã xóa đường xử lý này.
2. Quặt bị khóa bởi yêu cầu A3/A4 phải rời vạch trước. Khi hai mắt giữa không trắng hoàn toàn, code không cho nhận lại line và cuối cùng hết hạn quặt. Đã bỏ điều kiện bắt buộc rời vạch.

## Luồng điều khiển

Tay cầm gửi ESP-NOW chỉ tới motor. Motor ↔ UART1 ↔ sensor. PID và xử lý line ở sensor; sensor tắt Wi-Fi nên không chiếm ADC2. HTML chỉ dùng USB–UART0 sensor, hỏi tối đa 4 lần/giây khi tab hiện và xem live bật. Không có AP/HTTP, heartbeat máy tính hoặc luồng log tự in. UART1 vẫn gửi dữ liệu điều khiển nhị phân có CRC.

GPIO8 tay cầm: dừng và hiệu chuẩn 8 giây; quét bằng tay đủ cả đen và trắng cho 8 mắt, mỗi span ADC ≥150. GPIO9 bật/tắt RUN. Cả hai STOP, hủy quét/lệnh. Nút kéo GND, INPUT_PULLUP; nhả cả hai trước thao tác tiếp. RUN sau CAL đạt vẫn do bạn bấm, không tự chạy khi boot.

## Dây và chân

| UART1, 115200 baud, 8N1 | Đấu nối |
|---|---|
| Sensor → motor | TX GPIO5 sensor → RX GPIO4 motor |
| Motor → sensor | TX GPIO5 motor → RX GPIO4 sensor |
| Tham chiếu | GND chung, logic 3,3 V |

Web dùng HardwareSerial(0), TX43/RX44, 115200 baud ở sensor. Dùng USB–UART hoặc adapter TTL 3,3 V; USB native GPIO19/20 không thay UART0. Đóng Arduino Serial Monitor trước khi mở COM trên Chrome/Edge.

| Bo | MAC |
|---|---|
| Motor | 48:27:E2:F1:AC:38 |
| Tay cầm | D8:85:AC:CB:02:6C |
| Sensor, Wi-Fi tắt | 84:FC:E6:5E:A3:D0 |

| Motor | Vị trí theo hướng xe tiến | LPWM | RPWM | Encoder chưa dùng |
|---|---|---:|---:|---|
| M1 | Trước trái, nhãn 333 RPM | 2 | 1 | A17/B18 |
| M2 | Sau trái, nhãn 251 RPM | 14 | 13 | A8/B9 |
| M3 | Trước phải, nhãn 333 RPM | 42 | 41 | A15/B16 |
| M4 | Sau phải, nhãn 251 RPM | 12 | 11 | A6/B7 |

| Mắt trái → phải | A0 | A1 | A2 | A3 | A4 | A5 | A6 | A7 |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| GPIO sensor | 7 | 8 | 9 | 10 | 11 | 12 | 13 | 14 |

Line 30 mm, bước mắt 12,5 mm. Bên phải thực tế phải sáng A6/A7, vị trí dương. Nguồn và enable driver theo mạch cũ, GND chung. PWM motor 1 kHz, 8 bit; trần firmware 100/255. M1/M3 bù sơ bộ 251/333; M2/M4 nhân 1, chưa cân RPM kín.

## Xử lý các trường hợp trên sa bàn

| Tín hiệu quan sát | Cách xử lý |
|---|---|
| Line hẹp thẳng/đường cong | PID bám vị trí, giảm bánh phía trong; không tự xoay ngược ở lệch nhẹ |
| Line hẹp ra sát trái/phải | Hỗ trợ cung rẽ mạnh hơn; trả lại PID ngay khi mẫu mới rời mép |
| Góc vuông trái/phải | Ghi nhớ phía đã thấy; thăm dò ngắn rồi cung rẽ/pivot; bắt lại line giữa thì bám tiếp |
| Chữ T hết đường thẳng | Chọn phía có nhánh; có cả hai thì dùng lựa chọn trái/phải phụ |
| Thẳng + nhánh trái/phải | Áp dụng ưu tiên đường trên web; không mặc định thẳng trong mọi chế độ |
| Ngã tư | Ưu tiên thẳng hoặc bên theo cấu hình và chuỗi quan sát |
| Nét chéo tách riêng + line giữa | Bám cụm nhỏ giữa, bỏ các cụm rời khỏi phép tính PID; chưa xem nét chéo đó là giao lộ |
| Các nét nhập thành vùng đen rộng | Xử lý như giao lộ thường; không gán tên hình thoi, không cộng thời gian tiến |
| Mất line | Tìm theo phía nhớ gần nhất, tối đa 3 s; không tìm được thì dừng và chờ GPIO9 |

Nhận giao lộ cần hai mẫu mới, khoảng 10–20 ms ở chu kỳ lấy mẫu 10 ms. Thăm dò ngắn 70–350 ms; đây là cửa sổ quan sát, không phải phép đo đi 16 cm. Quặt cung ban đầu 100 ms, sau đó hai bên ngược chiều nếu vẫn chưa bắt lại line.

Trong quặt, **ba mẫu mới của line hẹp ở giữa** (khoảng 20–30 ms) cho phép về PID. Không bắt quay đủ 90°/360°. Ngoại lệ nhỏ: khi chủ động chọn nhánh bên trong lúc vẫn thấy đường thẳng, cho motor một khoảng khởi động quặt tối đa **250 ms** để tránh vừa ra lệnh đã hủy trước khi bánh phản ứng. Khoảng này kết thúc sớm ngay khi một mẫu mới không còn line giữa; không đòi cả A3/A4 cùng trắng. Nếu line giữa vẫn liên tục tồn tại, hết 250 ms vẫn cho bắt lại, không khóa đến timeout.

Đổi trạng thái về PID không chèn lệnh dừng cả hai bên. Motor vẫn giữ khoảng ngắt đảo chiều 80 ms và ramp PWM vốn có; không thể hứa bánh đổi chiều cơ học tức thời. Timeout quặt 4,5 s vẫn dừng nếu thực sự chưa nhận lại line.

Sau khi trở về PID, line hẹp ổn định 60 ms mới cho ghi nhận giao lộ tiếp. Vệt đen tách rời không được tính là line hẹp hợp lệ chỉ vì trọng tâm nằm giữa.

## Chọn đường

| Ưu tiên | Quy tắc |
|---|---|
| Ưu tiên thẳng | Còn line giữa thì tiếp tục; hết thẳng mới chọn nhánh |
| Trái → thẳng → phải | Nhánh trái được ưu tiên, sau đó thẳng, sau đó phải |
| Phải → thẳng → trái | Nhánh phải được ưu tiên, sau đó thẳng, sau đó trái |
| Rẽ nhánh bên nếu có | Có nhánh bên thì phát lệnh rẽ, cả hai bên dùng lựa chọn phụ |

Quy tắc dựa trên phía đã quan sát, không phải bản đồ sân. Khi đang quặt mà thấy line giữa hợp lệ, xe ưu tiên bám line đó. Một hàng mắt không thể chứng minh đó là line cũ hay nhánh mới; vì vậy không cam kết luôn rẽ đúng một góc hoặc chọn đúng nhánh ở mọi giao lộ. Đây là chủ ý khôi phục phản ứng bắt line, tránh ép quay gây lỗi người dùng báo.

Hàng mắt cách tâm xe 160 mm, nét hình thoi 50 mm đã ghi nhận nhưng **không dùng để ép tiến một quãng theo thời gian** trong bản này. Không có encoder/IMU nên không đo được tâm đã tới giao lộ hay góc quay thực. Cần kiểm tra trực tiếp chữ T, ngã tư và cụm nét chéo dưới tải; mô phỏng tín hiệu không thay thử xe.

## PID, PWM và lưu cấu hình

Giữ bộ đã chạy được hình vuông trong lượt đối chiếu đầu. Ảnh gần nhất của bạn là Kp=9, Ki=0.83, Kd=0.15; nền=75, trần=100, giao lộ=55, quặt=75. Code không tự ghi đè bộ đã lưu bằng giá trị mặc định. Bo chưa có cấu hình dùng 14/0.8/0.14, nền55/trần80/giao lộ55/quặt75.

Dừng bằng tay cầm, chờ 0,3 s, đọc PID từ bo, sửa và Áp dụng & lưu PID. Chỉ đổi một nhóm thông số mỗi lượt. PWM quặt có thể cao hơn PWM nền, không vượt trần100/255; đây không phải RPM đo thật.

JSON schema6 đơn vị PWM gồm 9 tham số: kp, ki, kd, base, maximum, leftAtT, probe, turn, junctionPolicy. File JSON hình thoi cũ vẫn nạp được, bỏ hai trường hình học. NVS schema6/7/8 được chuyển; lần lưu tiếp ghi schema9, 56 byte có CRC. Hai vị trí cấu trúc dành cho hình học giữ bằng0 để tương thích dữ liệu cũ. SET mới9 số, vẫn chấp nhận6/8/11 số cũ; trường hình học cũ không thể bật lại hành vi đã bỏ. Web xác minh reactiveJunction trước khi ghi.

## Chạy độc lập và giới hạn

Không cần mở web để xe chạy. Rút USB máy tính vẫn chạy khi có nguồn riêng; phải giữ UART1 giữa motor và sensor. Mất dữ liệu sensor→motor dừng theo tuổi mẫu tối đa250 ms; mất trạng thái motor→sensor dừng sau500 ms. Có lại UART cần bấm RUN. Reset sensor cần CAL lại. Mất sóng tay cầm không tự dừng; STOP cần còn liên lạc.

Encoder chưa dùng nên tốc độ bốn bánh chưa được cân bằng bằng phản hồi. Sai số motor, tải, bánh mecanum, độ bám và nếp gấp mặt sân vẫn có thể gây dạt. Bản này sửa luồng xử lý cảm biến, không cam kết khắc phục mọi sai số cơ khí. Xem BAT_DAU_NHANH.md để thử tuần tự, KIEM_THU.md để biết phạm vi đã kiểm tra.


## v6.21e-TX38 — đổi chân ESP gửi sang Pi

- Chỉ đổi 1 dòng: `PiLink.h` `TX_PIN=6` → `TX_PIN=38`. Dây: ESP **GPIO38** → Pi **chân 29** (GPIO5, RX của UART2). Chiều Pi → ESP giữ nguyên: Pi chân 7 (GPIO4) → ESP GPIO21. GND chung.
- GPIO38 không trùng chân nào khác trong code (line 7..14, motor UART 4/5, tay 16/17/18/39..42, bơm 1, van 2, LED 15, còi 47).
- Thuật toán, giao thức UART, cài đặt Flash: giữ nguyên 6.21e. Chỉ nạp lại mạch cảm biến.


## v6.21f — VÒNG 1 TỰ ĐỘNG (không cần bấm RUN sau mỗi vật)

Gốc: 6.21e (thuật toán dò line / rẽ kiểu 6.17, tắt cảm biến hông phía hàng rào, dừng giữa vật, giao thức UART Pi v6.27) + `TX_PIN=38`.

**Mặc định VÒNG 1** (`LR_AUTO_RUN 1`): xe dừng ở vật → hỏi camera Pi đúng như 6.21e → khi có kết quả:

| Kết quả Pi | Xe làm gì |
|---|---|
| RED (rác đỏ) | còi **2,2 s** (xe đứng yên), xong **0,3 s** tự chạy tiếp |
| NO_RED (không phải rác đỏ) | 0,3 s sau kết quả tự chạy tiếp, không còi |
| UNKNOWN | hỏi lại 1 lần (mã mới); vẫn UNKNOWN → 0,3 s sau tự chạy, không còi |
| CALIBRATE (camera chưa hiệu chuẩn) | 0,3 s sau tự chạy, không còi |
| Pi không trả lời | chờ tối đa 3 s (gửi lại 5 lần) → tự chạy, không còi |

Chạy tiếp đúng đường như khi bấm RUN ở 6.21e (về chỗ đã dừng, chạy tiếp lộ trình) cho tới hết sa bàn. Nút "Đi tiếp" / RUN tay cầm
vẫn dùng được để đi sớm; bấm giữa lúc còi thì còi vẫn kêu đủ 2,2 s rồi mới đi.

**VÒNG 2** (nhặt rác bằng tay): web → mục Nhặt rác → "Sau khi kiểm màu ở vật" → **VÒNG 2** → **Lưu chế độ** (xe phải đứng yên).
Lưu Flash khóa "auto", khởi động lại vẫn giữ. Lệnh USB: `@id AUTO 1` (vòng 1) / `@id AUTO 0` (vòng 2). HELLO có `autoRun`, `autoSaved`.
Dòng "Camera màu Pi" trên web hiện chế độ và số lần tự đi tiếp.

Đổi thời gian chờ: `PiLink.h` `AUTO_RED_MS` (sau còi) / `AUTO_NOT_RED_MS` (sau kết quả không đỏ), mặc định 300 ms.

**Kiểm thử (mô phỏng, chưa phải xe thật):**
- `AUTO 0`: mọi bài kiểm thử cho kết quả giống hệt 6.21e-TX38.
- Bài mới `autotest`: 20/20 (đỏ: còi 2,2 s rồi đi sau 0,3 s; không đỏ: dừng ~0,95 s; Pi không chắc ~3,45 s; Pi im ~3,3 s; xe đứng yên suốt lúc dừng; tắt AUTO → chờ RUN).
- Sa bàn mô phỏng 36 lượt (OBJSET 5), **không ai bấm RUN**: về đích 36/36, còi đúng 1 lần 310/342 cụm đỏ (6.21e có người bấm RUN: 308/342), 0 còi sai, 0 còi 2 lần.
  6.21e không bấm RUN: kẹt ở vật đầu tiên. Không có vật: quỹ đạo giống hệt 6.21e (9/9).


## v6.22 — Rác sát khúc cua · vật sát nhau (trụ / hộp) · vật bên cạnh lọt khung camera

Gốc: 6.21f (vòng 1 tự chạy tiếp, dò line / rẽ kiểu 6.17, tắt cảm biến hông phía hàng rào, `TX_PIN=38`). Không có vật: quỹ đạo giống hệt 6.21f.
**Đi cùng Pi KMA v6.28** (chỉ xét vật giữa ảnh). Pi v6.27 vẫn chạy được nhưng còn lỗi vật bên cạnh lọt khung.

**1. Rác sát khúc cua — "khóa rẽ khi đang có vật"** (`LR_JUNCTION_STOP 1`, `LR_JUNCTION_SCAN 0`)
- Thanh dò line tới giao lộ / góc mà cảm biến hông ĐANG thấy vật (hoặc vừa hết vật, đang phanh / lùi về vật) → Navigator đóng băng,
  KHÔNG rẽ: đi thẳng chậm tới hết vật (tối đa 40 cm; mất line quá 3 cm thì thôi), phanh, lùi cho camera vào giữa vật, hỏi Pi,
  về đúng chỗ giao lộ rồi rẽ như thường. Đây là phần "khóa rẽ" của 6.17a; phần "quét thẳng ở MỌI giao lộ rẽ" (xe tiến rồi lùi ở mọi
  giao lộ) vẫn TẮT. Giao lộ không có vật: rẽ ngay như 6.21f.
- Vật phía trong góc cách tâm giao lộ < ~20 cm: cảm biến chưa tới thì xe đã rẽ → thường được thấy và kiểm SAU khi rẽ (cạnh mới);
  vật phía ngoài góc sát góc vẫn có thể sót. Vật thấy từ 2 cạnh: "nhớ vị trí" (6.17) không báo lần 2.

**2. Vật sát nhau, nhiều cỡ (trụ, hộp đặt dọc / ngang)**
- Cảm biến hông thấy vật → **chạy chậm** (mặc định 50 % tốc độ trên ngưỡng PWM 32) tới hết vật: mép vật đo chính xác gấp đôi,
  hết vật khi 2 lần đo trống (trước 3). Đồng hồ Navigator vẫn tính theo quãng đường (mô hình tốc độ như lúc phanh / lùi).
- Vật cách cảm biến 5–10 cm: hình nón cảm biến làm vật dài thêm ~24 mm + 0,44 × khoảng cách, nên **khe 5 cm thường vẫn bị gộp**
  thành 1 cụm. Cụm được tách theo **chiều dài thật** = chiều dài đo − (24 + 0,44 × khoảng cách) mm, với **vật hẹp nhất** (30),
  **vật rộng nhất** (80), **khe nhỏ nhất** (50 mm) trên web: số vật = số NHIỀU NHẤT còn vừa (không bao giờ đếm thiếu), tối đa 5,
  dừng ở tâm từng vật (từ vật cuối lùi dần về vật đầu). Dư 1 điểm → camera rơi vào khe → Pi không thấy vật đỏ ở giữa → không còi.
- **Đổi cm ↔ thời gian theo tốc độ ĐO THẬT** (đo từ các đoạn 1,5 m giữa 2 giao lộ, phần "nhớ vị trí") thay cho `CRUISE_CM_S`:
  kích thước vật, camera lệch cảm biến, cụm tối đa 40 cm, lùi tối đa... đúng cả khi chưa khai tốc độ xe. Chưa đi hết đoạn 1,5 m đầu
  (chưa đo được) → cụm gộp kiểm 1 điểm giữa như cũ. Nếu trước đây đã chỉnh "Camera sau cảm biến" để bù sai tốc độ → kiểm tra lại
  (camera ngay trên cảm biến → đặt 0).
- **Vật 2 bên line ngang nhau:** kiểm xong bên này mà cảm biến bên kia đang thấy vật → hỏi luôn camera bên kia tại cùng chỗ dừng;
  2 vật đỏ → 2 hồi còi riêng (cách 0,6 s). Kết quả bên kia cũng được nhớ vị trí.
- Web / USB: `@id MULTI <bật> <hẹp mm> <khe mm> [<rộng mm>] [<chậm %>]`, Flash khóa mới "multi2" (cài đặt "multi" cũ 6.20..6.21f
  bỏ qua → mặc định 6.22). HELLO: `mpWmin mpGap mpWmax mpSlow`. SNAP `mp[5]` = số lần chạy chậm qua vật.

**3. Vật bên cạnh lọt khung:** ESP gửi `CHECK,<mã>,<L|R>,0,<k>,<n>` ở MỌI lần kiểm (cả `1,1`, cả nút thử) → Pi v6.28 chỉ xét vật
có tâm gần giữa ảnh nhất. Pi v6.27 nhận `1,1` như cũ (cả khung). `LR_SEND_POINT 1` = kiểu 6.21f.

**Kiểm thử (mô phỏng, CHƯA phải xe thật):**
- Bài cũ với cấu hình cũ (`LR_JUNCTION_STOP 0, LR_MULTI_POINT 0, LR_SLOW_PCT 0, LR_SEND_POINT 1`): kết quả như 6.21f.
- Mặc định 6.22: `multitest22` 22/22 (camera lệch tâm từng vật ≤ 0,3 cm), `t622` 10/10 (chạy chậm, CHECK 6 trường, vật 2 bên,
  chưa đo tốc độ → 1 điểm), `autotest` 20/20, `memotest` 20/20, `fencetest` 72/72, `clustertest` 16/16.
- Sa bàn mô phỏng, cụm 1–3 vật (trụ D60 / hộp 80×40 dọc / ngang), khe 5–9 cm, mặt vật cách cảm biến 5–10 cm, 36 lượt, không ai bấm RUN:
  6.21f + Pi v6.27: 204/324 vật đỏ còi đúng 1 lần, 10 lần còi ở vật KHÔNG đỏ (vật đỏ bên cạnh lọt khung).
  6.22 + Pi v6.28: 272/324, 0 lần còi ở vật không đỏ, 5 vật còi 2 lần; thời gian chạy +11 %. Về đích 36/36.
- Vật đặt trước giao lộ xe rẽ (1 bên), cách tâm giao lộ 20–40 cm: 6.21f có chỗ sót tới 22/36 và dừng khi đang rẽ;
  6.22: 100 %, không dừng khi đang rẽ. Vật 2 bên ngang nhau 20–40 cm: 6.21f sót tới 42/63; 6.22: 63/63. Cách < 15 cm: cả hai còn sót.
- Không có vật: quỹ đạo giống hệt 6.21f (9/9).

---

## v6.23 — Chạy nhanh hơn (PID chỉnh theo tốc độ) · VÒNG 2: không phải rác thì tự đi, rác đỏ thì chờ nút

Gốc: 6.22. Giữ nguyên các thuật toán dò line, rẽ, quặt, giao lộ, nhớ vị trí, chạy chậm qua vật, chia cụm, kiểm camera bên kia và giao tiếp Pi v6.28.
Bo motor, tay cầm và Pi không đổi. Chỉ nạp lại **mạch cảm biến** và mở web mới.

**Hai bản (chỉ khác 1 dòng `#define LR_ROUND` trong `PiLink.h`):**

| Bản | `LR_ROUND` | Gặp rác đỏ | Gặp vật không phải rác đỏ |
|---|---|---|---|
| `..._VONG1` | 1 | còi 2,2 s, 0,3 s sau tự chạy | 0,3 s sau khi có kết quả thì tự chạy |
| `..._VONG2` | 2 | còi, **đứng chờ** RUN / nút tay cầm / web "Đi tiếp" để gắp | dừng kiểm xong, 0,3 s sau **tự chạy** (như vòng 1) |

- Bản cố định không đọc ô Flash "auto" cũ. Lệnh `AUTO` (web/USB) bị từ chối. Web hiện "BẢN VÒNG 1/2 CỐ ĐỊNH" và khóa ô chọn vòng.
  Đặt `LR_ROUND 0` thì chọn vòng trên web như 6.22. Khi đó "VÒNG 2" trên web cũng chạy theo luật mới ở trên.
- Vòng 2, các trường hợp đặc biệt:
  - Cụm nhiều vật: chỉ chờ nút ở vật đỏ. Vật không đỏ trong cụm thì đi tiếp ngay.
  - Hai bên line cùng chỗ dừng: chỉ cần một bên đỏ là chờ nút.
  - Pi báo không chắc (sau khi hỏi lại 1 lần), Pi không trả lời 3 s, hoặc camera chưa hiệu chuẩn: **chờ nút**, vì vật có thể vẫn là rác.
    Muốn các trường hợp này tự đi thì đặt `LR_R2_UNSURE_GO 1`.
  - Dừng mà không hỏi được Pi (báo rác kiểu cũ): chờ nút.
- Nút "Thử dừng nhặt rác" và "Thử camera" vẫn như cũ.

**Tốc độ + PID** (`PidConfig.h`, `PID_mac_dinh_PWM.json`):

| | 6.22 | 6.23 |
|---|---|---|
| PWM nền | 70 | **85** |
| Kp | 18 | **24** |
| Kd | 2,0 | **2,6** |
| Ki, PWM tối đa | 0,15, 100 | giữ nguyên |
| PWM qua giao lộ / quặt, vòng cung, chạy thêm về đích | 60 / 70, 400 ms, 450 ms | giữ nguyên |

- Bánh trong giảm theo lệnh `Kp × lệch`. Xe nhanh gấp k lần thì đi hết cùng một quãng trong ít thời gian hơn k lần.
  Vì vậy Kp tăng theo tốc độ (phần PWM trên ngưỡng kéo 32): 18 × (85−32)/(70−32) ≈ 25, chọn 24.
- Kd giữ như cũ, cộng thêm khoảng 30 % để bù trễ motor (trễ 0,1 s ở tốc độ cao ứng với quãng đường dài hơn).
- Bảng đã thử trên mô phỏng (chưa thử xe thật):

  | PWM nền | Kp | Kd |
  |---|---|---|
  | 70 (cũ) | 18 | 2,0 |
  | 80 | 22 | 2,6 |
  | **85 (mặc định)** | **24** | **2,6** |
  | 90 | 27 | 3,0 |

- **Đã lưu PID trên web từ bản cũ:**
  - Bản ghi đúng bộ mặc định cũ (70 / 18 / 2) → tự đổi sang 85 / 24 / 2,6. Ki, giao lộ, quặt, vòng cung, chạy thêm đã lưu thì giữ.
  - Bộ đã tự chỉnh → **giữ nguyên** (xe không tự nhanh lên). Web báo đỏ và có nút **"Điền mặc định 6.23 (nhanh)"**.
    Bấm nút đó rồi bấm "Áp dụng & lưu PID".
- **Tốc độ qua vật giữ như 6.22.** Phần trăm chạy chậm giờ tính trên PWM nền tham chiếu 70 (`LR_SLOW_REF_PWM`):
  50 % → 51 PWM ở cả nền 70 lẫn 85. Đo mép vật, khe 5 cm và điểm dừng camera vì thế giữ như cũ.
- Tốc độ mặc định trước khi đo được đoạn 1,5 m đầu = 40 cm/s × (nền − 32)/(70 − 32), tức 55,8 cm/s ở nền 85. Sau đó dùng tốc độ đo thật như 6.22.
- Bộ đệm HELLO tăng từ 800 lên 1024 byte. HELLO thêm `round`, `r2Unsure`, `pidOld`. SNAP `chkN[11]` = số lần đi tiếp bằng nút.

**Kiểm thử (mô phỏng và stub, CHƯA phải xe thật):**

*Bám line không có vật*: 90 lượt = 3 sa bàn × 5 tốc độ motor × ngưỡng kéo 12 / 32 × 3 lần.

| | Về đích | Thời gian TB | Tốc độ bám TB | Lệch line trên đường thẳng (RMS) | Ổn định sau rẽ | Mất line |
|---|---|---|---|---|---|---|
| 6.22 (70 / 18 / 2) | 83/90 | 129,8 s | 195 mm/s | 0,356 | 0,43 s | 14 lần |
| 6.23 (85 / 24 / 2,6) | **90/90** | **116,3 s (−10 %)** | **238 mm/s (+22 %)** | **0,331** | **0,42 s** | 1 lần |
| Nền 85 mà giữ Kp 18 / Kd 2 | 90/90 | 117,6 s | 239 mm/s | 0,399 (kém hơn) | 0,51 s (chậm hơn) | 0 lần |

- Thời gian cả vòng chỉ giảm khoảng 10 % vì giao lộ / quặt giữ tốc độ cũ.
- Vào góc nhanh hơn nên xe trôi xa hơn vài mm. Ở mô phỏng nhanh nhất, chỗ lấn hàng rào sâu nhất tăng từ 37 lên 61 mm.

*Có vật* (bộ 6: trụ / hộp, khe 5–9 cm, 36 lượt, Pi v6.28):

| Mô hình motor trong mô phỏng | Phiên bản | Rác đỏ còi đúng 1 lần (/324) | Còi 2 lần | Về đích |
|---|---|---|---|---|
| Ngưỡng kéo 32 (khớp `MOVE_PWM`) | 6.22 | 198 | 51 | 28/36 |
| | 6.23 | **252** | **26** | **34/36** |
| Ngưỡng kéo 12 (lệch mô hình) | 6.22 | **261** | 6 | 36/36 |
| | 6.23 | 234 | 11 | 36/36 |

- Code 6.23 chạy ở nền 70 cho kết quả trùng 6.22: không vật 6/6 lượt giống từng byte, có vật 261 / 6 / 48 y hệt.
- Lệch camera trung bình so với tâm vật:
  - ngưỡng 32: 11,6 → 12,2 mm (không đổi);
  - ngưỡng 12: 14,9 → 17,9 mm.

*Vật trước giao lộ rẽ*, 20–40 cm, 2 bên:

| Mô hình | 6.22 | 6.23 |
|---|---|---|
| Ngưỡng 12 | 63/63 | 63/63 |
| Ngưỡng 32 | 42–63/63 (5/9 về đích ở 30–40 cm) | 52–62/63 (9/9 về đích) |

Dưới 15 cm vẫn còn sót như 6.22.

*Stub*:
- `pidtest` 18/18, `r2test` 16/16 (+ bản `LR_ROUND` 1 và 2: 5/5 mỗi bản), `autotest` 21/21, `hometest` 14/14, `t622` 10/10,
  `memotest` 20/20, `fencetest` 72/72, `cfgtest` 10/10.
- Web (`node`): bản 0 / 1 / 2 và PID cũ: hiện chữ, khóa ô, cảnh báo, nút điền mặc định đều đúng.
- Một số bài cũ có vật lý motor "cắt PWM về 0 ngay" (bo motor thật hạ dần 300 PWM/s) giờ lệch thêm ở tốc độ cao:
  - `multitest22`: 22 → 20 / 22;
  - `clustertest`: 16 → 15 / 16;
  - `toftest` (camera): 27 → 25 / 27.
  Viết lại các bài đó với vật lý giống bo motor v6 (`*r.cpp`) thì 6.22 và 6.23 ngang nhau:
  - `multitest22r`: 21/22 so với 20/22;
  - `t622r`: 10/10 cả hai;
  - `clustertestr`: 15/16 cả hai;
  - `toftestr` (camera): 25/27 cả hai; sai lệch quãng đường Navigator 0,3 cm so với 0,1 cm.

**Cần thử trên xe thật:**
1. Chạy 1 vòng không vật. Xe lắc qua lại trên đường thẳng → Kp −2 hoặc Kd +0,2. Bám lại line chậm sau cua → Kp +2.
2. Kiểm `MOVE_PWM 32` (`PiLink.h`) = PWM nhỏ nhất làm xe nhích. Nếu xe thật nhích từ khoảng 15–20 PWM, mô hình tốc độ lệch,
   điểm dừng ở vật lệch hơn khi chạy nhanh (mô phỏng ngưỡng 12: còi đúng 261 → 234). Khi đó sửa `MOVE_PWM` cho đúng, hoặc dùng nền 80 (Kp 22, Kd 2,6).
3. Quặt góc sát hàng rào: nếu xe chạm rào → nền 80.
4. Vòng 2: đặt 1 vật đỏ và 1 vật không đỏ. Xe phải tự đi qua vật không đỏ và đứng chờ ở vật đỏ cho tới khi bấm RUN.

---

## v6.24 — Một firmware, chọn VÒNG 1 / VÒNG 2 trên web · tốc độ riêng cho từng vòng · vật không phải rác đi ngay

Gốc: 6.23. Các thuật toán dò line, rẽ, quặt, giao lộ, chạy chậm qua vật, chia cụm, kiểm camera bên kia và Pi v6.28 giữ nguyên.
Chỉ nạp lại **mạch cảm biến** và mở web mới (tiêu đề 6.24). Bo motor, tay cầm, Pi không đổi.

**Một bản cho cả hai vòng** (`LR_ROUND 0` như 6.22). Chọn vòng trên web, ô "Sau khi kiểm màu ở vật", rồi bấm "Lưu chế độ".
Đổi vòng thì tốc độ đổi theo ngay. Phải dừng xe mới đổi được.

| | VÒNG 1 (tự động) | VÒNG 2 (gắp rác) |
|---|---|---|
| PWM nền / Kp / Kd | **95 / 29 / 3,0**, ô "Tốc độ VÒNG 1" bên phần Pi | **88 / 26 / 2,8**, ô "PID bám line" |
| Rác đỏ | còi **đúng 2,0 s**, 0,1 s sau tự chạy | còi 2,2 s, đứng chờ RUN / tay cầm / "Đi tiếp" |
| Không phải rác đỏ | chạy **ngay** khi Pi trả lời | chạy **ngay** khi Pi trả lời |
| Pi không chắc / im / chưa hiệu chuẩn | chạy ngay | đứng chờ nút (`LR_R2_UNSURE_GO 1` để chạy ngay) |

- Hai vòng dùng chung: Ki, PWM tối đa, PWM qua giao lộ / quặt (60 / 70), vòng cung 400 ms, chạy thêm 450 ms.
  Nếu PWM tối đa nhỏ hơn nền vòng 1, vòng 1 chạy bằng PWM tối đa.
- Thời gian dừng khi vật không phải rác: bỏ 0,3 s chờ (`AUTO_NOT_RED_MS`, `R2_NOT_RED_MS` = 0). Rác đỏ ở vòng 1: còi 2,2 → 2,0 s, chờ sau còi 0,3 → 0,1 s.
- USB: `@id SPEED <nền> <Kp> <Kd>` lưu tốc độ vòng 1 (khóa Flash "spd1"). HELLO thêm `r1Base r1Kp r1Kd r1Saved cruiseNow alertR1`.
- Kd tối đa 3 → 5 (firmware và web), để còn chỗ tăng Kd khi chạy nhanh.
- PID đã lưu từ bản cũ:
  - Bộ mặc định 6.22 (70 / 18 / 2) hoặc 6.23 (85 / 24 / 2,6) → tự đổi sang 88 / 26 / 2,8 cho vòng 2.
  - Bộ đã tự chỉnh → giữ nguyên, web báo đỏ, có nút "Điền mặc định 6.24 (VÒNG 2)".
- **Sửa lỗi kẹt (có từ 6.22):**
  - Khi xe đang chạy chậm qua vật mà Navigator bẻ gắt (một bánh dừng) hoặc mất line, lệnh trung bình xuống dưới ngưỡng kéo 32.
  - Mô hình tốc độ khi đó coi xe đứng yên, nên đồng hồ Navigator dừng. Xe không bao giờ hết thời gian mất line và đứng mãi.
  - Giờ chỉ chạy chậm khi đang bám line bình thường (lệnh > 37 PWM).
  - Mô phỏng ngưỡng 32: về đích 34 / 30 / 29 trên 36 lượt (nền 85 / 90 / 95) → 36/36 ở cả 3 mức.
  - Mô phỏng ngưỡng 12: còi đúng 1 lần ở nền 85 tăng 234 → 248.

**Kiểm thử (mô phỏng và stub, CHƯA phải xe thật):**

*Bám line không vật* (90 lượt):

| Bộ | Về đích | Thời gian vòng | Tốc độ bám | Lệch line (RMS) | Ổn định sau rẽ |
|---|---|---|---|---|---|
| 6.22 (70 / 18 / 2) | 83/90 | 129,8 s | 195 mm/s | 0,356 | 0,43 s |
| 6.23 (85 / 24 / 2,6) | 90/90 | 116,3 s | 238 mm/s | 0,331 | 0,42 s |
| 6.24 VÒNG 2 (88 / 26 / 2,8) | 90/90 | 113,5 s | 247 mm/s | 0,323 | 0,40 s |
| 6.24 VÒNG 1 (95 / 29 / 3,0) | 90/90 | 106,3 s | 265 mm/s | 0,314 | 0,43 s |
| (thử) 100 / 31 / 3,0 | 90/90 | 103,5 s | 278 mm/s | 0,302 | 0,44 s |

- Ở góc, xe trôi sâu nhất (lấn rào) 61 mm ở nền 85, 65 mm ở 88, 72 mm ở 95 (6.22: 37 mm).
- Nền 100 chỉ nhanh hơn 95 khoảng 3 % mà còi đúng giảm thêm (mô phỏng ngưỡng 12: 233 → 212–223), nên không chọn.

*Thời gian dừng ở vật* (mô phỏng, Pi trả lời sau 0,4 s), đoạn đứng kiểm màu:
- vật không đỏ: 0,83 s → **0,58 s**;
- rác đỏ (vòng 1): 3,05 s → **2,65 s**.

Cả lần dừng tính từ lúc phanh (trung vị): 2,61 → 2,52 s và 4,82 → 4,35 s. Đoạn phanh / lùi về đúng vật giữ nguyên.

*Có vật* (bộ 6, 36 lượt, 324 vật đỏ). Báo nhầm ở vật không phải rác: 0 ở mọi bộ.

| Mô hình motor | Bộ | Còi đúng 1 lần | Còi 2 lần | Sót | Thời gian TB |
|---|---|---|---|---|---|
| ngưỡng 12 | 6.23 (85) | 234 | 11 | 70 | 213 s |
| | 6.24 VÒNG 2 (88) | 244 | 3 | 77 | 196 s |
| | 6.24 VÒNG 1 (95) | 233 | 4 | 87 | 190 s |
| ngưỡng 32 | 6.23 (85) | 252 | 26 | 28 (về đích 34/36) | 303 s |
| | 6.24 VÒNG 2 (88) | 252 | 40 | 31 (36/36) | 287 s |
| | 6.24 VÒNG 1 (95) | 251 | 45 | 28 (36/36) | 278 s |

*Vật trước giao lộ rẽ*, ngưỡng 32: chạy càng nhanh càng dễ **còi 2 lần**.
- Cách giao lộ 20–30 cm, cộng 3 vị trí, ở nền 85 (6.24): còi đúng 161, còi 2 lần 28.
- Nền 88: 138 / 51. Nền 95: 115 / 72.
- Mô hình ngưỡng 12 thì gần như không đổi (95: 60–63/63).

*Stub*:
- `pidtest` 22/22 (tốc độ theo vòng, `SPEED`, đổi PID cũ, Kd ≤ 5), `r2test` 17/17 (vòng 2 còi 2,2 s, nền 88; không đỏ chạy ngay),
  `autotest` 21/21 (vòng 1 còi 2000 ms, chạy sau 100 ms; không đỏ chạy 1 ms sau kết quả), `hometest` 14/14, `cfgtest` 10/10,
  `memotest` 20/20, `fencetest` 72/72, `t622r` 10/10, `clustertestr` 16/16.
- Web (`node`): ô tốc độ vòng 1, nút lưu gửi `SPEED`, Kd ≤ 5, cảnh báo PID cũ: đúng.
- `multitest22r` (cụm 3 vật 4 cm khe 1 cm, camera phải trúng ±1,5 cm, vật lý motor như bo thật):
  - 6.22 nền 70: 21/22; 6.23 nền 85: 20/22; 6.24 vòng 2 (88): 19/22; vòng 1 (95): 18/22.
  - Chạy nhanh, mép đầu cụm đo kém chính xác hơn nên đôi khi đếm thiếu 1 vật trong cụm khít.

**Cần thử trên xe thật:**
1. Vòng 1 chạy 1 vòng không vật:
   - lắc trên đường thẳng → Kp −2 hoặc Kd +0,2;
   - chạm rào ở góc hoặc văng khỏi line → hạ nền vòng 1 xuống 90 (Kp 27, Kd 3,0).
2. Vòng 2: nếu thấy còi / dừng 2 lần ở rác đặt gần giao lộ rẽ → về nền 85, Kp 24, Kd 2,6 (ô "PID bám line").
3. Đo đồng hồ: còi rác đỏ vòng 1 = 2,0 s (nếu trọng tài bấm giờ khắt khe, sửa `ALERT_MS_R1` thành 2100).
4. Kiểm `MOVE_PWM 32` (PWM nhỏ nhất làm xe nhích), như ở 6.23.

---

## v6.25 — Bỏ trần PWM 100/255 của bo motor (chạy nhanh thật), PID vòng 1 chỉnh theo tốc độ mới

**Nguyên nhân xe chậm ở các bản trước:**
- Bo motor xuất PWM 8 bit, thang 0..255, nhưng firmware gốc chặn ở 100.
- Vì vậy "PWM 95" chỉ là 95/255 ≈ 37 % điện áp pin, và cả xe tối đa chỉ 39 %.
- 6.25 nâng trần lên 255 (= 100 %). Motor 12 V + pin 3S nên an toàn.

**Phải nạp CẢ HAI bo:**
- `LineRunner_Motor_v6` (`MAX_PWM 100 → 255`) và `LineRunner_Sensor_v6`, rồi mở web 6.25. Tay cầm, Pi giữ nguyên.
- Chỉ nạp bo cảm biến mà không nạp bo motor thì bo motor cũ bỏ qua mọi lệnh > 100, và xe dừng vì "mất lệnh".

| | VÒNG 1 (mặc định 6.25) | VÒNG 2 (giữ như 6.24) |
|---|---|---|
| PWM nền / Kp / Kd | **120 / 44 / 3,0** (47 % điện áp, 6.24: 95 / 37 %) | 88 / 26 / 2,8 |
| PWM tối đa | 255 | 255 |

- Thang PWM mới 0..255. Các tốc độ khác giữ nguyên số: giao lộ 60, quặt 70, qua vật 51, lùi 50. Vì vậy giao lộ, quặt và xử lý vật như cũ; chỉ chạy thẳng nhanh hơn.
- Tốc độ chạy thẳng tỉ lệ với (PWM − 32): nền 95 → 120 nhanh hơn khoảng 40 %, nền 140 khoảng 70 %.
- **PID khi chạy nhanh:** Kp tăng theo (nền − 32), Kd giữ 3. Mô phỏng cho thấy Kd lớn hơn 3,5 ở nền ≥ 120 làm xe mất line sau giao lộ.

  | Nền | Kp | Kd |
  |---|---|---|
  | 95 | 29 | 3,0 |
  | 110 | 38 | 3,0 |
  | **120** | **44** | **3,0** |
  | 130 | 46 | 3,0 |
  | 140 | 48 | 3,0 |
  | 160 | 52 | 3,0 |

- Kp tối đa 60 → 100, PWM tối đa 100 → 255 (firmware và web).
- **Bộ nhớ Flash cũ:**
  - PID có PWM tối đa = 100 → tự nâng lên 255.
  - Tốc độ vòng 1 đã lưu ở 6.24:
    - đúng mặc định 95 / 29 / 3 → dùng 120 / 44 / 3;
    - tự chỉnh → giữ, web nhắc đây là giá trị theo thang cũ (`r1Old`).
- HELLO thêm `r1Old`, `pwmTop`. Lệnh `@id SPEED <nền 20..255> <Kp 0..100> <Kd 0..5>`.

**Mô phỏng (CHƯA phải xe thật).** Motor 3,35 ± 0,6 mm/s mỗi đơn vị PWM trên ngưỡng kéo. Đây là ước lượng cho motor 251 vòng/phút, bánh khoảng 65 mm, ở 12 V.

| Vòng 1 | Một vòng không vật (54 lượt) | Lệch line | Mất line | Bộ 6, ngưỡng 12: còi đúng / thời gian | Bộ 6, ngưỡng 32: còi đúng / thời gian |
|---|---|---|---|---|---|
| 95 / 29 / 3 (6.24) | 124,1 s | 0,39 | 0 | 233 / 190 s | 251 / 278 s |
| 110 / 38 / 3 | 114,5 s | 0,35 | 0 | 198 / 181 s | 249 / 256 s |
| **120 / 44 / 3** | **110,0 s** | **0,32** | **0** | **182 / 178 s** | **223 / 242 s** |
| 140 / 48 / 3 | 102,2 s | 0,31 | 0 | 160 / 174 s | 217 / 217 s |

- Cả vòng chỉ nhanh hơn 10–20 %, vì giao lộ (PWM 60 trong 1,5 s), quặt và dừng ở vật không đổi.
- Chạy càng nhanh càng dễ dừng lệch rác: rác bị sót tăng 87 → 123 (ngưỡng 12) và 28 → 63 (ngưỡng 32).
- Báo nhầm ở vật không phải rác: 0. Không lần nào dừng sau khi đã rẽ.
- Thử bỏ ngưỡng giao lộ hoặc tăng PWM giao lộ để nhanh thêm: chỉ được 2–7 % mà mất line hoặc không về đích. Đã giữ như cũ.

**Stub:**
- `pidtest` 31/31 (thang mới, đổi Flash 6.24, `SPEED 200`), `r2test` 17/17, `autotest` 21/21, `hometest` 14/14, `cfgtest` 10/10,
  `memotest` 20/20, `fencetest` 72/72. Web: thang mới, nút lưu, nhắc thang cũ đều đúng.
- Một số bài cụm vật khít / camera ±1,5 cm (`multitest22r` 17/22, `clustertestr` 13/16, `t622r` 9/10) thua thêm.
  Vật lý của bài stub cho xe chạy 93 cm/s ở nền 120, nhanh khoảng 3 lần ước lượng xe thật.

**Thử trên xe thật (theo thứ tự):**
1. Nạp bo motor + bo cảm biến. Mở web: dòng "Đang chạy: VÒNG 1 – PWM nền 120".
2. Chạy 1 vòng không vật:
   - lắc trên đường thẳng → Kp −3;
   - bám lại line chậm sau cua → Kp +3;
   - văng ở góc / chạm rào → hạ nền.
3. Chạy có rác: còi sót hoặc dừng lệch nhiều → hạ nền vòng 1 xuống 110 (Kp 38). Ổn thì thử 130 (Kp 46), 140 (Kp 48).
4. Vòng 2 vẫn 88. Muốn nhanh hơn thì 95 / 29 / 3 hoặc 110 / 38 / 3 ở ô PID.

## v6.26 — Pi nói chuyện qua cáp USB (cổng Type-C "USB" D+/D−), dây GPIO giữ làm dự phòng

Dò line, rẽ, PID, tốc độ, vòng 1/vòng 2, nhớ rác: **giữ nguyên 6.25**. Giao thức `CHECK/RESULT/PI_STATUS` không đổi. Đi cùng Pi **KMA v6.29**.

- Bo dò line mở thêm cổng **USB gốc** của ESP32-S3 (GPIO19/20) cho Pi. Pi thấy `/dev/ttyACM0` (`/dev/esp_lr` sau khi cài luật udev).
  Cổng "UART" (UART0, GPIO43/44) vẫn để **web**, không đổi.
- Nghe **cả hai đường** (USB và dây GPIO21/38). Trả lời về đường mà Pi đang gửi `PI_STATUS` (trong 3 s gần nhất).
  Chưa nghe thấy Pi ở đâu thì gửi cả hai. Đang đọc dở 1 dòng thì chỉ đọc tiếp cổng đó (không trộn byte 2 cổng).
  Rút cáp giữa dòng: 200 ms sau bỏ dòng đó.
- Ghi USB **không bao giờ chờ** (`setTxTimeoutMs(0)` + kiểm chỗ trống): Pi chưa mở cổng / rút cáp → bỏ dòng, vòng dò line không khựng.
- Web (mục Nhặt rác): `Kênh Pi: USB / dây GPIO / USB + dây GPIO`, số byte nhận từ mỗi đường. SNAP thêm `"piLink":[có USB, kênh, byte GPIO, byte USB]`.

**Nạp (Arduino IDE, bo dò line):** Tools → **USB Mode = "Hardware CDC and JTAG"**, **USB CDC On Boot = "Disabled"**
(bật "Enabled" thì web không chạy ở cổng UART nữa). Chọn sai USB Mode: trình dịch báo `#warning LR_PI_USB…`, code vẫn chạy
nhưng Pi chỉ nói được qua dây GPIO (web hiện "bản nạp KHÔNG bật USB"). Muốn tắt hẳn USB: `#define LR_PI_USB 0` đầu `PiLink.h`.
Bo motor và tay cầm **không cần nạp lại** (giữ 6.25).

**Phần cứng:** VBUS có diode Schottky trên mạch ESP nên không cần cắt dây 5 V. Nên đo một lần: cấp nguồn xe, tắt Pi, chân VBUS ở
đầu cáp phía Pi ≈ 0 V. Cáp ngắn, đi xa dây motor. Nạp code qua cổng "UART" như cũ. Nạp qua cổng "USB" thì tắt chương trình Pi trước.
Khi ESP khởi động lại, ROM in vài dòng chữ ra cổng USB; Pi bỏ qua vì không phải `CHECK`.

**Kiểm thử (stub trên máy tính, KHÔNG phải xe thật):**
- Toàn bộ bộ stub (dịch với USB tắt và với USB bật giả) cho kết quả **giống hệt 6.25** từng dòng.
  Các bài cũ trượt sẵn từ 6.23 vẫn trượt như trước (mô hình motor cũ).
- `usbtest`: 15/15 (chọn cổng trả lời, xen 2 cổng, rút cáp giữa dòng, bộ đệm USB đầy không chặn, SNAP piLink).
- `pitest2` chạy với Pi giả nối USB: giống hệt khi nối dây GPIO.
- Web (node, giả lập): hiện `Kênh Pi: USB`.
- **Chưa dịch bằng lõi Arduino ESP32 thật** (máy này không có toolchain/mạng). `HWCDCSerial`, `setTxTimeoutMs` có ở lõi
  arduino-esp32 2.0.x và 3.x. Nếu trình dịch báo thiếu tên nào, gửi nguyên dòng lỗi.

**Thử trên xe:** web báo `Kênh Pi: USB`, bấm thử camera TRÁI/PHẢI có kết quả. Tắt/bật chương trình Pi 5 lần: ESP không khởi động lại.
Rút cáp USB khi xe đang đứng: web chuyển "Mất nhịp Pi", cắm lại tự hết. Chạy 1 vòng có rác: không có "Dòng không hiểu".

## v6.29 — Sửa lùi về đích bị lệch khi chặng cuối có dừng rác (dựa trên 6.26)

Bản này làm tiếp từ **6.26**, không có nhật ký web của 6.27 và không có cảnh báo OLED của 6.28.
Chỉ nạp lại **bo dò line**. Cấu hình Arduino như 6.26. Bo motor, tay cầm và Pi (KMA v6.29) giữ nguyên.

**Nguyên nhân:**
- Khi lùi, xe bù lệch hai motor bằng một con số đo lúc đi tiến trên chặng cuối (chênh lệch PWM trái − phải khi bám thẳng).
- Chặng cuối có rác thì xe dừng rồi tăng tốc lại. Ngay sau khi chạy lại, PID đang sửa hướng mạnh và hai motor khởi động lệch nhau, nên chênh lệch hai bánh rất lớn và kéo sai con số bù. Có thể sai cả dấu (stub: đáng ra −5, bị kéo thành +3).
- Mô phỏng cho thấy con số này quyết định lần lùi: bù đúng thì lệch 24–48 mm và về đích; bù sai hoặc không bù thì lệch trên 60 mm, mất line.

**Sửa:**
- Xe đo thêm **con số bù trung bình cả lượt**: cùng PWM nền, cùng hai motor, chỉ lấy lúc chạy đều. Bỏ 1 s sau mỗi cú rẽ, 1 s sau mỗi lần dừng rác hoặc chạy chậm qua vật, và 1 s đầu lượt.
- **Chặng cuối có dừng rác hoặc chạy chậm qua vật:** lùi dùng con số cả lượt thay cho con số chặng cuối.
- **Chặng cuối không có rác:** giữ y hệt 6.26.

**Kiểm thử (stub và mô phỏng, KHÔNG phải xe thật):**
- Toàn bộ stub cũ của bo dò line: giống hệt 6.25/6.26 từng dòng.
- `hometrim29`: 6/6.
- Mô phỏng, chặng cuối không có rác, motor lệch 85–115 %: 6.29 giống hệt 6.26 (18/18 ca).
- Mô phỏng ép dừng rác ở 5 vị trí trên chặng cuối, motor lệch ±10 %: về đích **6.29 20/20, 6.26 17/20**.
- Nếu luôn dùng con số cả lượt: về đích 14/18 so với 11/18. Bản này vẫn chỉ dùng nó khi chặng cuối có dừng rác, để không đổi trường hợp đang chạy tốt.

## v6.30 — Bỏ hẳn kiểm rác ở đoạn đường đã chạy qua (bật/tắt trên web)

Dựa trên 6.29 (đã có sửa lùi về đích). Chỉ nạp lại **bo dò line**. Cấu hình Arduino như 6.26.

- Web, thẻ Nhặt rác, ô **"Đoạn đường đã chạy rồi (đi lại lần 2)"**:
  - **VẪN KIỂM RÁC (như cũ)**: mặc định, chạy y hệt 6.29.
  - **BỎ HẲN KIỂM RÁC**: ở các bước đi lại đường cũ, xe không xét rác, không chạy chậm qua vật, không dừng, không quét giao lộ.
  - Bấm **Lưu** (lưu Flash, chỉ lưu được khi xe đứng). Áp dụng cho cả vòng 1 và vòng 2.
- Khi khởi động, xe tự tính từ lộ trình `ROUTE_PLAN` trên sa bàn 3×3 nút những bước nào đi lại **toàn bộ** đường đã chạy.
  Với `RSLRLLRLSE` chỉ có **bước 8**: cạnh phải phía trên, qua góc trên-phải, sang cạnh trên phía phải, đúng khúc quặt ngoài hàng rào gần đích.
  Web hiện danh sách bước. Đổi lộ trình thì xe tự tính lại.
- Xe dựa vào **bộ đếm bước lộ trình**, thứ luôn đúng (xe vẫn rẽ đúng, về đích chuẩn), không dựa vào bộ tính tọa độ vốn có thể mất vị trí.
  Sang bước mới, cảm biến hông phải thấy trống lại một lúc rồi mới xét rác.

**Kiểm thử (stub và mô phỏng, KHÔNG phải xe thật):**
- Tắt (mặc định): toàn bộ stub giống hệt 6.25/6.29 từng dòng.
- `skiptest`: 11/11 (tính đúng bước 8, lệnh SKIP, lưu/đọc Flash, chỉ bỏ ở bước 8).
- Mô phỏng 6 bộ vật mẫu × 2 vùng chết, tắt so với bật: rác đỏ báo được **y hệt**, không sót thêm, không báo lặp.
  Bật thì bớt 0–1 lần dừng, nhanh hơn 0–7 s. Với vật ngẫu nhiên thì bớt 1–2 lần dừng, nhanh hơn tới ~29 s.
