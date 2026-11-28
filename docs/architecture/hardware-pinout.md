# Sơ đồ chân và đấu nối phần cứng SmartParking

Sơ đồ chân và quy ước cấp nguồn áp dụng cho board **ESP32 (CH340) bản 30 chân** (15 chân mỗi bên, tương thích dòng NodeMCU-32S trong đề xuất) cùng danh mục linh kiện tại [PROPOSAL.md](../references/PROPOSAL.md) và [tech-stack.md](tech-stack.md). Toàn bộ hệ thống dùng 7 chân GPIO sạch, không đụng chân strapping, không xung đột ADC2 khi bật Wi-Fi và tách theo hai bên board để dễ đi dây trên breadboard MB-102.

Chức năng `WiFiManager` (ID 8) tự mở Captive Portal khi chưa có mạng hoặc không kết nối được Wi-Fi cũ, không dùng thêm nút nhấn vật lý ngoài.

## Bảng phân bổ chân GPIO

| GPIO | Vị trí (bản 30 chân) | Chức năng | Linh kiện và chân nối | Kiểu chân | Lý do chọn chân |
| --- | --- | --- | --- | --- | --- |
| `GPIO 34` | Mặt trái | ID 4: giám sát ánh sáng | Cảm biến quang trở LDR MKE-S02 (`SIG`) | Analog Input (`ADC1_CH6`) | Thuộc ADC1 nên đọc analog ổn định khi bật Wi-Fi; tận dụng chân chỉ nhập (input-only). |
| `GPIO 35` | Mặt trái | ID 1: giám sát ô đỗ xe | HC-SR04 (`ECHO`, qua cầu chia áp 1 kΩ và 2 kΩ) | Digital Input | Chân chỉ nhập; cầu chia áp kéo sẵn điện trở 2 kΩ xuống `GND` nên không cần kéo nội. |
| `GPIO 32` | Mặt trái | ID 1: giám sát ô đỗ xe | HC-SR04 (`TRIG`) | Digital Output | Chân I/O sạch, không phát xung nhiễu lúc khởi động, nằm sát `GPIO 35`. |
| `GPIO 33` | Mặt trái | ID 3: cảnh báo vật cản | Cảm biến hồng ngoại IR (`OUT`) | Digital Input | Chân I/O sạch, có hỗ trợ kéo lên hoặc kéo xuống nội nếu cần. |
| `GPIO 25` | Mặt trái | ID 3: cảnh báo vật cản | Còi Active Buzzer MKE-M03 (`SIG`) | Digital Output | Chân I/O sạch, không kích còi nhầm lúc khởi động (chỉ tránh dùng làm ADC2 khi bật Wi-Fi, xuất tín hiệu số bình thường). |
| `GPIO 18` | Mặt phải | ID 2: điều khiển thanh chắn | Servo SG90 (`PWM`, dây cam hoặc vàng) | PWM Output | Hỗ trợ PWM ổn định cho `ESP32Servo`, không phát xung nhiễu làm giật thanh chắn khi bật nguồn. |
| `GPIO 19` | Mặt phải | ID 5: điều khiển đèn chỉ dẫn | LED RGB WS2812B MKE-M22 (`DIN` / `SIG`) | Digital Output | Chân I/O sạch nằm cạnh `GPIO 18`, truyền tín hiệu dữ liệu ổn định cho `Adafruit_NeoPixel`. |

Nhóm chân mặt trái (`GPIO 34, 35, 32, 33, 25`) thuộc các luồng ID 1, ID 3 và ID 4; nhóm chân mặt phải (`GPIO 18, 19`) thuộc các luồng ID 2 và ID 5. Trên board 30 chân, nhãn chân thường in dạng `D34`, `G34` hoặc `IO34` tùy lô mạch và tương ứng trực tiếp với số GPIO trong mã nguồn. Hai chân I2C mặc định (`GPIO 21, 22`) và UART2 (`GPIO 16, 17`) vẫn để trống.

## Nhóm chân tránh dùng trên ESP32 bản 30 chân

Trên bản 30 chân, 6 chân SPI Flash nội bộ (`GPIO 6-11`) và `GPIO 0` (chỉ nối nút `BOOT` trên mạch) không đưa ra hàng chân cắm ngoài. Các chân cần tránh hoặc lưu ý khi đấu nối gồm:

- **`GPIO 1, 3` (`TX0`, `RX0`):** đường UART0 nối chip CH340 phục vụ nạp firmware và Serial Monitor.
- **`GPIO 2, 12, 15`:** chân strapping quyết định chế độ boot và điện áp flash (đặc biệt `GPIO 12` bị kéo mức cao lúc bật nguồn sẽ làm mạch không khởi động, `GPIO 2` kéo cao dễ gây lỗi nạp code).
- **`GPIO 4, 13, 14, 25, 26, 27` (ADC2):** không dùng để đọc tín hiệu analog (`analogRead`) vì bộ ADC2 bị khóa khi ESP32 bật Wi-Fi; vẫn dùng được cho tín hiệu số thông thường.
- **`GPIO 34, 35, 36, 39` (`D34`, `D35`, `VP`, `VN`):** chỉ hỗ trợ đầu vào (input-only) và không có điện trở kéo lên hoặc kéo xuống nội.

## Quy ước cấp nguồn và đấu nối an toàn

Nguồn chính của mô hình là **Adapter 5 V, 2 A** nối qua jack DC cái đấu vít vào hai thanh nguồn `+5 V` và `GND` trên breadboard MB-102. Trên bản 30 chân (hướng cổng USB xuống dưới), chân `VIN` (`5V`) nằm ở góc dưới mặt trái cạnh một chân `GND`, còn chân `3V3` nằm ở góc dưới mặt phải cạnh chân `GND` thứ hai; đối chiếu đúng nhãn in trên mạch trước khi cấp nguồn và nối chung toàn bộ `GND` về cùng thanh `GND`. Nếu thân mạch rộng che kín một bên hàng lỗ trên breadboard MB-102, đi dây trước ở mặt dưới hoặc cắm bằng dây Dupont đực-cái.

| Linh kiện | Nguồn cấp | Ghi chú điện áp và đấu nối |
| --- | --- | --- |
| ESP32 bản 30 chân (CH340) | Thanh `+5 V` vào chân `VIN` (`5V`) | Chỉ cấp vào `VIN` khi chạy độc lập không cắm cáp USB máy tính. |
| HC-SR04 | Thanh `+5 V` | Chân `ECHO` xuất mức 5 V nên bắt buộc đi qua cầu chia áp 1 kΩ và 2 kΩ trước khi vào `GPIO 35`. |
| Servo SG90 | Thanh `+5 V` | Không lấy nguồn từ chân `3V3` hay nguồn USB yếu vì dòng kéo khi quay dễ làm sụt áp và reset ESP32. |
| LED RGB WS2812B MKE-M22 | Thanh `+5 V` | Cấp từ thanh `+5 V` chung; dây tín hiệu từ `GPIO 19` giữ ngắn để nhận tốt mức logic 3,3 V. |
| Cảm biến quang trở LDR MKE-S02 | Chân `3V3` của ESP32 | Cấp 3,3 V để điện áp ngõ ra analog `SIG` nằm trong dải `0-3,3 V`, không vượt ngưỡng chịu áp của ADC ESP32. |
| Cảm biến hồng ngoại IR | Chân `3V3` của ESP32 | Cấp 3,3 V để tín hiệu số `OUT` ở mức logic 3,3 V an toàn cho `GPIO 33`. |
| Còi Active Buzzer MKE-M03 | Chân `3V3` của ESP32 (hoặc thanh `+5 V`) | Ưu tiên thử trước ở 3,3 V để tránh nguy cơ điện áp 5 V dội ngược vào `GPIO 25`; chỉ đổi sang thanh `+5 V` nếu còi nhỏ và đo kiểm chứng chân `SIG` không bị kéo lên 5 V. |

### Cầu chia áp cho chân `ECHO` của HC-SR04

```text
HC-SR04 ECHO (5 V) ---[ R1 = 1 kOhm ]---+--- GPIO 35 ESP32 (~3.33 V)
                                        |
                                  [ R2 = 2 kOhm ]
                                        |
                                       GND
```

Điện áp mức cao đưa vào `GPIO 35` đạt khoảng `5 × 2 / (1 + 2) = 3,33 V`, nằm trong giới hạn làm việc của ESP32.

### Quy tắc an toàn khi nạp firmware qua USB

- **Khi nạp code bằng cáp USB CH340:** rút jack Adapter 5 V ra khỏi mạch (hoặc rút dây nối từ thanh `+5 V` vào chân `VIN` của ESP32). Không cấp đồng thời Adapter 5 V vào `VIN` và cáp USB từ máy tính để tránh xung đột nguồn hoặc ngược áp về cổng USB.
- **Khi cần thử Servo lúc đang cắm USB xem Serial Monitor:** rút riêng dây vào chân `VIN` để ESP32 dùng nguồn USB, giữ Adapter 5 V cấp cho thanh `+5 V` nuôi Servo, HC-SR04 và LED, đồng thời vẫn nối chung `GND` giữa ESP32 và thanh `GND` của breadboard.

## Tệp hằng số chân dùng chung cho firmware

Hai thành viên đặt toàn bộ định nghĩa chân trong một tệp tiêu đề dùng chung (ví dụ `include/pins.h` trong dự án PlatformIO) để đồng bộ khi ghép mã và dễ đổi nếu cần điều chỉnh dây lúc lắp vào hộp 3D:

```cpp
#pragma once
#include <stdint.h>

namespace Pins {
constexpr uint8_t SLOT_TRIG   = 32; // ID 1: HC-SR04 TRIG
constexpr uint8_t SLOT_ECHO   = 35; // ID 1: HC-SR04 ECHO (qua cầu chia áp 1 kOhm / 2 kOhm)
constexpr uint8_t GATE_SERVO  = 18; // ID 2: Servo SG90 PWM
constexpr uint8_t OBSTACLE_IR = 33; // ID 3: Cảm biến hồng ngoại IR OUT
constexpr uint8_t BUZZER      = 25; // ID 3: Active Buzzer MKE-M03 SIG
constexpr uint8_t LIGHT_LDR   = 34; // ID 4: LDR MKE-S02 SIG (ADC1_CH6)
constexpr uint8_t STATUS_LED  = 19; // ID 5: LED RGB WS2812B MKE-M22 DIN
} // namespace Pins
```

## Kiểm tra phần cứng trước khi ghép toàn hệ thống

Một số thông số phụ thuộc vào lô linh kiện và kết cấu mô hình thật nên cần đo kiểm nhanh trước khi cố định cấu hình trong firmware:

1. **Kiểm tra cầu chia áp trước khi nối vào ESP32:** cấp 5 V vào đầu `R1` (1 kΩ) khi chưa cắm dây vào `GPIO 35`, dùng đồng hồ đo điện áp giữa nút chung `R1-R2` và `GND` phải xấp xỉ `3,3 V`.
2. **Xác nhận mức logic cảm biến IR và còi MKE-M03:** kiểm tra bằng Serial Monitor xem cảm biến IR xuất `LOW` hay `HIGH` khi có vật cản (đa số mạch LM393 tích cực mức thấp) và còi MKE-M03 kêu ở mức `HIGH` hay `LOW`, sau đó lưu thành hằng số cấu hình.
3. **Hiệu chỉnh dải ADC cho LDR MKE-S02:** đọc giá trị `analogRead(Pins::LIGHT_LDR)` (thang 12 bit `0-4095`) lúc che tối và lúc chiếu sáng mạnh để xác định chiều tăng giảm và mốc quy đổi sang `0-100%`.
4. **Hiệu chỉnh góc đóng mở cho Servo SG90:** thử góc quay trước khi gắn thanh chắn cố định để tránh thanh chắn va khung hộp làm kẹt bánh răng.
5. **Rà nguồn lần cuối trước khi cấp điện:** xác nhận đúng cực tính `+5 V` và `GND` từ jack DC, các dây `GND` đã thông mạch chung và không cắm song song Adapter vào `VIN` với cáp USB.

### Kết quả đo kiểm thực tế (Chặng 2a)

| Hạng mục / Linh kiện | Thông số & Kết quả đo kiểm |
| --- | --- |
| Cầu chia áp (`GPIO 35`) | Ghép 3 điện trở `1 kΩ` (`R1 = 1 kΩ`, `R2 = 1 kΩ + 1 kΩ = 2 kΩ`); đã kiểm chứng tỉ lệ 2/3 bằng ADC ESP32 (`3,3 V → ~2,2 V`). |
| HC-SR04 (`GPIO 32`, `GPIO 35`) | Đọc đúng khoảng cách; khi rút dây `ECHO` (timeout) trả `distance_cm = null`, `status = UNKNOWN`. |
| Cảm biến hồng ngoại IR (`GPIO 33`, `3,3 V`) | `IR_OBSTACLE_LEVEL = LOW`. |
| Còi Active Buzzer MKE-M03 (`GPIO 25`, `3,3 V`) | `BUZZER_ON_LEVEL = HIGH`, âm lượng đạt ở nguồn `3,3 V` (chốt dùng nguồn `3,3 V`). |
| LDR MKE-S02 (`GPIO 34`, `3,3 V`) | Biến thiên ngược (`ADC_DARK ≈ 2388` → `0%`, `ADC_BRIGHT = 0` → `100%`), đọc ổn định khi bật Wi-Fi. |
| Servo SG90 (`GPIO 18`, `+5 V`) | 10 chu kỳ đóng/mở liên tiếp ổn định, không reset ESP32, không giật lúc khởi động; góc `0°` êm không rít (tạm chốt `0°` đóng / `90°` mở, hiệu chỉnh lại khi lắp hộp 3D). |
| LED RGB WS2812B MKE-M22 (`GPIO 19`, `+5 V`) | Đúng chuẩn `NEO_GRB + NEO_KHZ800` (`LED_COUNT = 1`); lên chuẩn 3 màu `RED`, `GREEN`, `OFF`, không đảo kênh màu, không chớp loạn. |
