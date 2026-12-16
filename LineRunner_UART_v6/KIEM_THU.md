# v6.20 — kiểm thử

- `multitest` (18 mục, bo dò line + xe + Pi giả; camera thấy vật có tâm trong ±1,5 cm):
  - 1 / 2 / 3 vật, mọi kiểu màu → đúng số điểm, mỗi điểm camera ở 1 vật khác nhau, còi đúng số vật đỏ;
  - bấm RUN chỉ ở vật đỏ (không có đỏ: 1 lần cuối cụm);
  - camera lệch tâm vật ≤ 0,2 cm; xe về đúng chỗ đã dừng (lệch 0,0 cm);
  - tắt → 1 điểm như cũ; lệnh MULTI lưu / đọc Flash / từ chối sai.
- `pitest` chạy với tắt kiểm từng vật (bài này thử giao thức 1 điểm). Bài cũ khác: đạt
  (picktest "còi 2.2 s lúc dừng": lỗi bài cũ từ v6.17).
- Pi `test_pi.py` 38 mục:
  - `CHECK` 6 trường;
  - vật đỏ ở mép ảnh + vật cam ở giữa: kiểm từng vật → NO_RED, kiểm thường → RED;
  - điểm sai (4/3, 0/3, 5 trường) bị bỏ.
- Web: ô cài đặt, dòng trạng thái "vật 2/3", nút lưu.
- Sa bàn: xem README.

---

# v6.19 — kiểm thử

- `fencetest` (45 mục, bo dò line giả lập):
  - lệnh FENCE lưu / đọc Flash / từ chối sai;
  - chuỗi dừng → lùi → chạm vạch → đứng → vòng cung; không nhận line 350 ms đầu;
  - vạch ngoài lúc thăm dò được lùi qua; vạch gặp lúc xe còn trôi tới;
  - không lùi khi đứng sẵn trên vạch; không có rào / tắt / còn line thẳng → như cũ;
  - vị trí + bên hàng rào cả lộ trình Vòng 1; mất vị trí khi sai bản đồ;
  - cảm biến phía rào bị bỏ, phía trong vẫn dừng; SNAP < 2000 byte.
- Bài thử cũ (`pitest`, `memotest`, hometest, cfgtest, edgetest, suntest, clustertest, fwtest, toftest): đạt
  (giới hạn HELLO 600 → 800 byte vì thêm cài đặt hàng rào). `picktest` lỗi "còi 2.2 s lúc dừng" có từ v6.17 (bài cũ chưa sửa theo hỏi màu Pi).
- Web: HELLO điền ô cài đặt, SNAP → dòng trạng thái, nút lưu gửi đúng lệnh, chặn giá trị sai.
- Sa bàn mô phỏng có hàng rào 20 cm: xem README.

---

# v6.17a — kiểm thử

- Rác trước 5 giao lộ xe rẽ, 0–50 cm, từng bên (98 trường hợp): còi đúng 83 (v6.17: 56), 0 lần dừng sau khi rẽ, 0 còi lặp; 3 tốc độ, 3 kiểu sa bàn
  (hình thoi, cung R150, cung R200), lệch motor ±7 %. Sót còn lại: rác < 15 cm trước chữ T ở mép sân.
- 729 lượt cả sa bàn (thường / nắng / tốc độ khai báo sai): 15/15 giao lộ mọi lượt, 0 còi lặp, 0 còi sai, 0 bỏ qua nhầm, 0 mất vị trí.
- `memotest` thêm: 2 vật 2 bên line không nhầm nhau; vị trí vật tìm thấy lúc dừng ở giao lộ.
- Bài thử cũ: như v6.17.

---

# v6.17 — kiểm thử

- `pitest` (42 mục, bo dò line giả lập + Pi giả): còi chỉ khi RED, đúng 1 lần dù RESULT lặp; NO_RED / CALIBRATE / UNKNOWN 2 lần / Pi im 3 s → không còi;
  gửi lại cùng mã 0,6 s/lần; BUSY → hỏi lại 0,3 s; mã cũ / sai bên bị bỏ; STOP giữa lúc hỏi; RUN bấm sớm được giữ; PICHECK; SNAP < 2000 byte.
- `memotest` (17 mục): vị trí theo giao lộ + thời gian; vật cũ lệch 3 cm nhận ra; vật cách 40 cm / bên kia line là vật mới; lỡ / thừa giao lộ → tắt nhớ.
- `autotest`: AUTO_GO 500 / 300 ms → tự đi sau 1,05 s (không đỏ) / 3,05 s (đỏ).
- Pi: `Pi_KMA_v6.17/kiem_thu/test_pi.py` (14 mục, camera + UART giả).
- Sa bàn: 729 lượt (3 sa bàn × 3 tốc độ × 3 hạt × 3 lệch motor × 3 bộ vật × 3 cấu hình): 729 về đích, 0 còi lặp, 0 còi sai, 0 bỏ qua nhầm.
- `LR_PI_CHECK 0`: mọi bài thử cũ giống v6.16 từng byte (trừ HELLO thêm `picheck`).

---

# v6.12 — kiểm thử

- Bo sensor giả lập + mô hình xe: vật ngang xe lúc RUN bỏ qua; Pi TRASH_STOP bỏ qua; dừng cạnh rác (lùi khi trôi quá); chờ 20 s không tự chạy;
  còi 2.2 s; cờ PICK_WAIT gửi bo motor; RESUME → tiến lại, chạy tiếp, đồng hồ Navigator đứng yên lúc chờ/lùi/tiến lại; không dừng lại vì vật cũ;
  vật thứ 2 bên kia dừng; bấm sớm vẫn đủ còi; STOP lúc chờ; mất cảm biến → chạy bình thường. Chế độ camera cũ + cánh tay: tất cả bài thử cũ đạt.
- Bo motor: RUN lúc chờ → RESUME (không dừng xe), trả lời ACCEPTED; hết chờ RUN = dừng; XSHUT phải 12 / trái 38; bù −55 mm bên trái.
- Mô phỏng cả sa bàn (Navigation.h + PiLink.h thật, lộ trình cứng), 3 sa bàn × 3 tốc độ × 5 hạt × 2 mật độ vật (1,1 m và 0,7 m), vật đặt ngẫu nhiên
  2 bên kể cả sát giao lộ: **90/90 lượt đúng lộ trình**, 1787 lần dừng chờ + đi tiếp; vật trên đoạn thẳng: 1572/1581 lần dừng lệch ≤ 3 cm.
  Sót: vật ngay vạch đích, vài vật ngay góc rẽ.
- Chưa thử trên xe thật.

---

# v6.11 — kiểm thử

- Bo sensor, giả lập Arduino + mô hình xe (ramp motor, quán tính, cảm biến hông thấy vật ở vị trí cố định):
  trôi quá rác 3 cm → lùi, dừng lệch 0.1 cm; đứng 5 s, còi 2.2 s; tiến lại lệch 0.2 cm; quãng đường Navigator khớp thật (lệch 2.3 cm);
  vật nhiễu đặt trước rác / bên kia bị bỏ qua; không thấy rác → dự phòng 6.9e; STOP lúc lùi; mất cảm biến → như 6.9e; dòng Pi sai bị bỏ.
  Toàn bộ bài thử 6.9e/6.10 (Pi, còi, cánh tay) vẫn đạt, đổi thời gian đứng sang 5 s.
- Bo motor: thứ tự XSHUT / đổi địa chỉ 0x30-0x31, khung TOF, lỗi I2C một con không ảnh hưởng con kia, rút một con.
- Mô phỏng vòng kín cả sa bàn (Navigation.h + PiLink.h thật, lộ trình cứng policy 4), 3 kiểu sa bàn × 3 tốc độ × 5 hạt × 2 nhịp
  đặt rác (7 s, 9 s): **90/90 lượt về đích đúng lộ trình, 14 giao lộ**; 1458 lần dừng nhờ cảm biến hông;
  rác trên đoạn thẳng: 476/477 lần dừng lệch ≤ 3 cm.
- Chưa thử trên phần cứng thật: số đo VL53L0X thật, tốc độ thật, độ trơn khi lùi.

---

# v6.10 — kiểm thử

- Firmware sensor chạy giả lập Arduino: toàn bộ bài thử 6.9e (Pi, còi, dừng/chạy lại) đạt với chân mới; số đo thời gian
  trùng 6.9e (còi bật sau 491 ms, đồng hồ ảo 2907 ms). Bài thử cánh tay: chờ nhả nút mới bật EN, tốc độ chậm/nhanh 480/1120
  bước/s, 3 trục cùng lúc, mất lệnh 300 ms dừng xung, bơm soft-start 80→255, van, trạng thái gửi bo motor 100 ms/lần.
- Firmware motor giả lập: chuyển gói cánh tay sang bo sensor, lọc gói sai, ACK về tay cầm, RUN nhấn 2 lần = dừng.
- Chưa thử trên phần cứng thật: độ mượt xung stepper khi xe đang dò line.

---

# Kiểm thử UART6.9e — 21/11/2026

- Firmware sensor biên dịch với mock Arduino (-Wall -Wextra, không cảnh báo ở code mới): UART2 RX18/TX17 115200 có kéo lên; còi/LED; đứng yên chỉ kêu còi; 2 lần gửi lại bị bỏ qua; đang chạy thì phanh rồi dừng, còi đúng 2,2 s, lệnh motor 0/0 suốt lúc dừng, sau đó chạy lại; khóa 2 s; mất line → chờ → dừng khi có line lại; quá hạn → chỉ còi, xe không dừng; STOP giữa lúc dừng → còi vẫn đủ; dòng rác trên UART bị bỏ qua; SNAP 648 byte, JSON hợp lệ; mất VISION_OK > 2 s → pi:0. Tất cả đạt.
- Navigation.h so với 6.9d chỉ thêm cờ `thinNow` và 2 hàm (`calmForPause`, `markTrash`), không đổi quyết định nào. Không có tín hiệu rác thì mô phỏng trùng từng ms với 6.9d.
- Mô phỏng vòng kín (chạy PiLink.h thật), sa bàn hình thoi / cung R150 / R200, 3 tốc độ, 5 lần mỗi loại, báo rác mỗi 7 s (~26 lần dừng mỗi lượt, 1160 lần dừng): **45/45 về đích đúng chỗ, lộ trình y hệt khi không có rác**. Bản thử đầu (chưa có bước hủy dừng khi trôi vào vạch) sai khoảng 0,3 % mỗi lần dừng, đã sửa.

# Kiểm thử UART6.9d — 21/11/2026

Chỉ mô phỏng, chưa thử xe thật.

- **Đọc đường giống 6.9:** so từng hàm (`classify`, `fallbackKind`, `gapSide`, `crossInArcs`, `centralBand`, `recovered`) với bản 6.9 bạn gửi lại: giống hệt. Bộ thử nhận diện (jx3) cho kết quả trùng từng lượt.
- **Chạy cả sa bàn:** 7 kiểu motor × 3 sân × 3 lần, cùng bộ chạy cũ 120 lượt. Thêm bài thử mới: mỗi mắt LDR có hằng số thời gian riêng 15–50 ms và 15–70 ms, 24 lần × 2 tốc độ.
  - Đã thử và bỏ: giữ lệnh lái khi thấy vùng đen rộng (kém hơn); điều kiện "mắt khe phải trắng rõ / không đang tối dần" (nhiều lỗi hình thoi hơn).
  - Đã thử ở nền 60 với PID 18/2: kém (lái quá mạnh với motor có ngưỡng kẹt lớn), nên giữ nền 70 như 6.9c.
- **Biên dịch:** sketch sensor với mock Arduino không cảnh báo; SNAP dài nhất 612 byte. Phần JS của web qua `node --check`.

---

# Kiểm thử UART6.9 — 20/11/2026

Chỉ mô phỏng trên máy tính, chưa nạp bo, chưa thử xe thật.

- **Biên dịch**: sketch sensor biên dịch C++17 với mock Arduino, không cảnh báo; gói SNAP dài nhất 533 byte (bộ đệm 1200). Web qua `node --check`.
- **Phân loại một lần đi qua** (jx3): 8 mắt quét hình học thật, đốm 5–13 mm, LDR τ15/30 ms, độ nhạy từng mắt 85–100 %, nhiễu, 150–400 mm/s, lệch góc tới ±12°, lệch tâm ±8 mm. Các hình: +, T cụt, nhánh trái, góc vuông, ngã tư có cung R120/150/180/220, đỉnh tỏa, đỉnh chụm và cả hình thoi với nét chéo 35/40/45/50°. Kết quả trong README.
- **Chạy cả sa bàn** (course): xe 2 bên bánh có quán tính, motor v6, code `Navigation.h` thật; sa bàn tập 3 hình thoi và sân cung R120/150/200; 30 lượt mỗi sân ở chế độ lộ trình, thêm 300 s chế độ "Rẽ nhánh bên nếu có" để đếm nhận nhầm.
- **So sánh**: cùng mô hình, v6.6 nhận mọi đỉnh hình thoi là giao lộ; v6.8 sai 233 lượt hình thoi khi cảm biến nhòe và nhận nhầm 2–9 đỉnh hình thoi trong 300 s chạy sa bàn; v6.9 không nhận nhầm.

Chưa kiểm: lực/trượt bánh mecanum thật, độ cao mắt thật, ánh sáng sân thi, kích thước thật của cung trên sân chính thức.

---

# Kiểm thử UART6.6 — 19/11/2026

68 lệnh biên dịch/chạy trên host C++17 với mock Arduino-ESP32 nhánh2.x/3.x, cùng Node DOM/Web Serial. Không phải build SDK ESP32 đầy đủ, chưa nạp bo hoặc thử xe thật.

## Hồi quy ba bo

- CAL8s đủ/thiếu mắt, hủy, retry/dedup, giữ nút lúc boot, debounce, RUN toggle và STOP tổ hợp.
- UART CRC/sequence/reset/timeout hai chiều, tuổi ADC; không tự RUN lại sau lỗi.
- PWM attach/write lỗi và không kích đồng thời RPWM/LPWM cùng motor.
- GPIO7..14 A0..A7 trái→phải; motor giữ nguyên M1/M2 trái, M3/M4 phải.
- UART0 im lặng nếu không có yêu cầu;4SNAP dưới3000byte; chạy độc lập không heartbeat máy tính.

## Tái hiện lỗi và navigation

- Vùng0xFF/0x1F/0xF8 → quặt →0x18 hoặc0x38: bắt lại giữa trả về PID, không cần A3/A4 từng trắng hoàn toàn.
- Đủ4ưu tiên ×2phía với đường thẳng còn tiếp tục; T cụt chọn trái/phải, góc vuông, bốn góc hình vuông liên tiếp theo cả hai chiều.
- Quặt từ đường còn thẳng: cửa sổ khởi động tối đa250ms tự hết dù không rời giữa; nếu mẫu mới lệch giữa, kết thúc cửa sổ sớm rồi nhận lại line.
- Cụm rời0x99/0x19 có dải giữa: PID dùng dải giữa, không tạo nhánh vì tín hiệu ngoài; vùng hợp nhất0xFF sau đó vẫn bắt được giao lộ.
- Cặp đen tách hai phía không giả thành line giữa; mẫu cũ lặp không đủ xác nhận nhánh/phục hồi.
- Nhận lại line gần hạn quặt, millis tràn32bit; mất line thật vẫn dừng theo giới hạn và không tự RUN lại.
- Tích hợp sensor+motor+tay cầm: ảnh lỗi không rời giữa phục hồi; T cụt pivot rồi cả hai bên tiến; kiểm tra sau khoảng ngắt đảo chiều80ms và ramp motor vốn có.

## Cấu hình và web

- Schema8 có diamondMode=1/advanceMs=1300 nạp lại giữ PID/PWM nhưng ép hai trường cũ=0.
- Migration schema6/7 còn được kiểm tra trong hồi quy. SET9 và SET11 cũ, đọc lạiCRC schema9; thông số ngoài giới hạn bị từ chối.
- Web bỏ hai điều khiển hình học; nạp JSON cũ bỏ hai trường đó, xuất9tham số. HELLO reactiveJunction chặn web mới ghi vào firmware hình thoi cũ.
- Hiển thị8mắt/position đúng chiều; COM timeout, ID, stream chia đoạn, tabẩn, tắtLIVE, disconnect, save/readback. Không lệnh chạy/dừng/heartbeat từ web.

Motor, tay cầm, pin, MAC, UART32byte, ADC estimator, LinePID và LineGeometry giữ nguyên. Nav dựa trên bản quặt mạnh trước hình thoi, thêm ưu tiên nhánh và lọc cụm tách biệt.

Mô phỏng là chuỗi tín hiệu giả lập; không chứng minh xe nặng mecanum rẽ chính xác trên mọi hình dạng đường. Một hàng8mắt không xác nhận góc quay hoặc phân biệt mọi nhánh cũ/mới. Cần thử thực tế, đặc biệt T có đường thẳng và tâm có nét chéo. Không có kết quả đo lực, trượt, quãng đường hay thời gian thực trên xe.
