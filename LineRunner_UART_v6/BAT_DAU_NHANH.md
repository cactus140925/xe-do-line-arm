# v6.30 — nhanh (bỏ kiểm rác ở đoạn đã chạy)
1. Chỉ nạp lại bo dò line (cấu hình Arduino như 6.26).
2. Web → Nhặt rác → "Đoạn đường đã chạy rồi" → chọn **BỎ HẲN KIỂM RÁC** → Lưu. Muốn quay lại như cũ thì chọn VẪN KIỂM RÁC → Lưu.
   Bỏ ở bước nào thì web ghi rõ (lộ trình hiện tại: bước 8).

# v6.29 — nhanh (sửa lùi về đích khi chặng cuối có rác)
1. Chỉ nạp lại bo dò line (cấu hình Arduino như 6.26). Bo motor, tay cầm, Pi giữ nguyên.
2. Thử: đặt rác trên chặng cuối, cho xe dừng rác rồi đi tiếp tới đích và lùi về. So với một lượt không có rác.

# v6.26 — nhanh (Pi qua cáp USB)
1. Arduino IDE (bo dò line): Tools → USB Mode = **Hardware CDC and JTAG**, USB CDC On Boot = **Disabled**. Nạp `LineRunner_Sensor_v6`
   qua cổng "UART" như cũ. Bo motor, tay cầm giữ 6.25.
2. Cáp Type-C cổng **"USB"** của bo dò line → USB Pi. Dây GPIO cũ để nguyên cũng được (dự phòng).
3. Pi: cài **KMA v6.29** (`main.py` + `esp_link.py`, `config.json` sửa `"port": "auto"`, luật udev `99-kma-esp32.rules`).
4. Web 6.26 → mục Nhặt rác phải thấy **Kênh Pi: USB**. Tắt/bật chương trình Pi vài lần: ESP không được khởi động lại.

# v6.25 — nhanh (bỏ trần PWM: xe chạy nhanh thật)

- **Nạp CẢ bo motor** (`LineRunner_Motor_v6`) **và bo cảm biến** (`LineRunner_Sensor_v6`), mở web mới (tiêu đề 6.25).
  Chỉ nạp một bo thì xe sẽ dừng ngay vì bo motor cũ bỏ qua lệnh > 100.
- Thang PWM mới **0..255** (255 = 100 % pin). Bản cũ chặn ở 100 (= 39 %), vì vậy trước đây "95" vẫn chậm.
- Vòng 1 mặc định **nền 120, Kp 44, Kd 3** (ô "Tốc độ VÒNG 1"). Vòng 2 giữ 88 / 26 / 2,8.
- Web phải hiện "Đang chạy: VÒNG 1 – PWM nền 120". Nếu web nhắc "giá trị đã lưu từ 6.24", điền 120 / 44 / 3 rồi "Lưu tốc độ VÒNG 1".
- Tăng hoặc giảm từng nấc 10, đổi Kp theo bảng:

  | Nền | Kp |
  |---|---|
  | 110 | 38 |
  | 120 | 44 |
  | 130 | 46 |
  | 140 | 48 |

  Kd giữ 3. Xe lắc → Kp −3; sót rác hoặc dừng lệch → hạ nền.

---

# v6.24 — nhanh (1 bản cho cả 2 vòng · vòng 1 nhanh hơn · vật không phải rác đi ngay)

- Nạp **mạch cảm biến** (`LineRunner_Sensor_v6`) + mở web mới (tiêu đề 6.24). Bo motor, tay cầm, Pi v6.28 giữ nguyên.
- Trên web, ô **"Sau khi kiểm màu ở vật"**: chọn VÒNG 1 hoặc VÒNG 2 → **Lưu chế độ** (dừng xe trước). Tốc độ đổi theo vòng:
  - **VÒNG 1:** nền 95, Kp 29, Kd 3,0 (ô "Tốc độ VÒNG 1" ngay dưới). Rác đỏ còi đúng 2 s rồi tự chạy; không phải rác thì chạy ngay.
  - **VÒNG 2:** nền 88, Kp 26, Kd 2,8 (ô "PID bám line"). Rác đỏ còi rồi chờ RUN / "Đi tiếp"; không phải rác thì chạy ngay.
- Nếu web báo đỏ "PID VÒNG 2 đang là giá trị bạn ĐÃ LƯU từ bản cũ" → bấm **"Điền mặc định 6.24 (VÒNG 2)"** → **"Áp dụng & lưu PID"**.
- Chạy thử không vật:
  - Vòng 1 văng ở góc → nền vòng 1 90 / Kp 27 / Kd 3,0.
  - Vòng 2 còi 2 lần ở rác gần giao lộ → nền 85 / Kp 24 / Kd 2,6.

---

# v6.23 — nhanh (chạy nhanh hơn · VÒNG 1 / VÒNG 2 riêng)

- Có 2 thư mục:
  - `LineRunner_UART_v6.23_VONG1`: vòng 1, mọi vật đều tự chạy tiếp.
  - `LineRunner_UART_v6.23_VONG2`: vòng 2, rác đỏ thì còi và **chờ RUN / "Đi tiếp"** để gắp; vật không phải rác thì dừng kiểm rồi **tự chạy**.
  Vòng nào thì nạp **mạch cảm biến** (`LineRunner_Sensor_v6`) của thư mục đó. Bo motor, tay cầm, Pi v6.28 giữ nguyên.
- Mở web mới (tiêu đề 6.23) → kết nối → ô "Sau khi kiểm màu" phải hiện **BẢN VÒNG 1 (hoặc 2) CỐ ĐỊNH**.
- PID: nếu ô báo đỏ "giá trị ĐÃ LƯU từ bản cũ" → bấm **"Điền mặc định 6.23 (nhanh)"** → **"Áp dụng & lưu PID"**.
  Mặc định mới: nền 85, Kp 24, Kd 2,6. Giao lộ / quặt giữ 60 / 70.
- Chạy thử không vật trước:
  - lắc trên đường thẳng → Kp −2 hoặc Kd +0,2;
  - chạm hàng rào ở góc → nền 80, Kp 22, Kd 2,6.

---

# v6.22 — nhanh (rác sát khúc cua · vật sát nhau · vật lọt khung)

- Nạp lại **mạch cảm biến** (`LineRunner_Sensor_v6`) + mở web mới (tiêu đề 6.22). Pi: chép `main.py` + `kma_nhi_phan.py` của **KMA v6.28**.
- Web → "Vật sát nhau · dừng ở từng vật": điền **vật hẹp nhất / rộng nhất** (mm, đo vật thật dọc line), **khe nhỏ nhất** 50 mm, chạy chậm 50 % → Lưu.
- Camera ngay trên cảm biến hông → ô **"Camera TRÁI/PHẢI sau cảm biến (mm)" = 0**.
- Giữ "Khoảng cách nhận rác" 15 cm. Dây Pi: ESP GPIO38 → Pi chân 29; Pi chân 7 → ESP GPIO21; GND chung.

---

# v6.21f — nhanh (VÒNG 1 TỰ ĐỘNG)

- Chỉ nạp lại mạch cảm biến (`LineRunner_Sensor_v6`) + mở web `LineRunner_UART.html` mới (tiêu đề 6.21f). Pi giữ nguyên v6.27.
- Mặc định **VÒNG 1**: xe dừng ở vật → hỏi camera Pi → rác đỏ: còi 2,2 s rồi 0,3 s sau tự chạy; không đỏ / Pi không chắc / Pi im: tự chạy (Pi im: tối đa ~3 s). Không cần bấm RUN.
- **VÒNG 2** (nhặt rác bằng tay): web → "Sau khi kiểm màu ở vật" → VÒNG 2 → **Lưu chế độ** (xe đứng yên). Lưu Flash.
- Dây Pi: ESP **GPIO38** → Pi chân 29; Pi chân 7 → ESP GPIO21; GND chung.

---

# v6.17a — nhanh

- Nạp lại bo dò line + web. Đo `BAR_TO_TOF_MM` (thanh dò line → cảm biến hông) trong `TrashMemo.h`.
- Rác sát giao lộ: xe dừng TRƯỚC khi rẽ, lùi cho camera vào giữa rác, kiểm / chờ RUN, rồi quay lại giao lộ và rẽ.
  Giao lộ giữa sân / giữa cạnh trên, dưới: xe chạy thẳng chậm ~25 cm rồi lùi về trước khi rẽ (quét rác) — bình thường.
- Thử từng giao lộ có rác trước khi chạy cả lượt.

---

# v6.17 — nhanh (camera màu Pi)

- Dây: Pi GPIO4 (chân 7) → ESP GPIO21, Pi GPIO5 (chân 29) ← ESP **GPIO38** (bản 6.21e-TX38; trước là GPIO6), GND chung. Pi: `dtoverlay=uart2-pi5` → `/dev/ttyAMA2`.
- Pi: chép `Pi_KMA_v6.17/kma_camera_dual.py` + `run_kma.sh` vào cùng thư mục `kma_rac_do_v3_1.py`; hiệu chuẩn màu `bash run_kma.sh`; thi đấu `bash run_kma.sh --headless`.
- Nạp bo dò line (`LineRunner_Sensor_v6`), web mới. Dòng "Camera màu Pi" phải hiện `trái OK · phải OK`. Thử: **Thử camera TRÁI / PHẢI**.
- Xe dừng giữa cụm → hỏi Pi → rác đỏ: còi 2,2 s; không phải: im. Cả hai: bấm **RUN tay cầm** để đi tiếp. Vật đã kiểm, đi lại không dừng.
- Đo `BAR_TO_TOF_MM`, `TOF_SIDE_MM` (đầu `TrashMemo.h`).

---

# v6.12 — nhanh

- Nạp bo motor + bo sensor. Cảm biến hông: SDA 39, SCL 40, XSHUT phải 12, trái 38. Motor 4 LPWM = GPIO10.
- Cảm biến thấy vật < 10 cm → dừng, còi. Nhặt xong bấm **RUN tay cầm** → đi tiếp đúng lộ trình.
- Bù sai số cảm biến trong `TofSides.h` (`OFFSET_L_MM=-55`). Camera đang tắt.

---

# v6.11 — nhanh

- 2 VL53L0X vào **bo motor**: SDA 39, SCL 40 (chung), XSHUT trái 12, XSHUT phải 38 (v6.11c; motor 4 LPWM dời sang GPIO10), VCC 3.3 V. Cài thư viện Pololu "VL53L0X".
- Nạp lại bo motor + bo sensor + Pi (`bash build.sh`). Tay cầm không đổi.
- Đo tốc độ xe chạy thẳng → sửa `CRUISE_CM_S` trong `PiLink.h`. Đặt `SEE_MM` theo khoảng cách rác → hông xe.
- Web: dòng "Cảm biến hông" phải hiện số mm khi đưa tay qua từng bên.

---

# v6.10 — nhanh

- Cài thư viện AccelStepper. Nạp lại **cả 3 bo** (sensor, motor, tay cầm 12 nút).
- Dời dây: Pi TX → ESP **GPIO21** (trước 18); còi → **GPIO47** (trước 16); ESP TX → Pi RX dùng **GPIO38** (6.21e-TX38; trước GPIO6).
- Cánh tay: X 16/17, Y 39/40, Z 41/42, EN 18, bơm 1, van 2 (đúng sơ đồ code cánh tay).
- Tay cầm: BTN9 nhấn 1 lần chạy, lần 2 dừng; BTN8 hiệu chuẩn.

---

# Bắt đầu với UART6.9e (Pi 5 báo rác)

1. Nạp `LineRunner_Sensor_v6` vào bo sensor (bo motor và tay cầm không đổi).
2. Nối Pi TX (GPIO14, chân 8) → ESP GPIO18, GND ↔ GND. Còi chủ động qua transistor → GPIO16. (Xem README.)
3. Mở web 6.9e, kết nối COM. Thẻ "Pi 5 · báo rác" phải hiện **Pi đang gửi** và nhịp VISION_OK khoảng 300 ms.
4. Xe đứng yên: bấm **Thử báo rác** hoặc đưa vật đỏ trước camera. Còi kêu 2,2 s.
5. Chạy sa bàn, đặt rác. Xe dừng ở đoạn line thẳng gần nhất, kêu 2,2 s rồi chạy tiếp đúng lộ trình.

# Bắt đầu với UART6.9d

1. Dừng xe. Nạp lại **LineRunner_Sensor_v6/LineRunner_Sensor_v6.ino** (cả thư mục). Motor và tay cầm giữ nguyên, không xóa Flash.
2. Mở **LineRunner_UART.html** mới (tiêu đề "LineRunner 6.9d"), kết nối COM bo sensor, bấm **Đọc PID từ bo**. Bộ cần có: Kp 18, Ki 0,15, Kd 2, nền 70, tối đa 100, giao lộ 60, quặt 70, vòng cung góc 400, về đích 450, *Theo lộ trình sa hình*. Nếu khác thì **Nạp PID JSON** (`PID_mac_dinh_PWM.json`) rồi **Áp dụng & lưu PID**.
3. **GPIO8** hiệu chuẩn 8 giây (quét đủ 8 mắt), đặt xe ở xuất phát, đầu hướng lên, **GPIO9**.
4. Sau mỗi lượt, đọc dòng **"Đã qua … giao lộ/góc"**. Lượt đúng có 14 mục và kết thúc bằng ĐÍCH. Nếu sai, chụp dòng này gửi lại.

Bản này mới kiểm tra bằng mô phỏng, chưa thử trên xe thật.
