# Lộ trình triển khai SmartParking

Lộ trình chia quá trình thực hiện SmartParking thành 5 giai đoạn trong khung 4 tuần theo [PROPOSAL.md](../../references/PROPOSAL.md), bám sát quy định tích hợp chung và sản phẩm thật tại [TCTA_QUY ĐỊNH ĐỒ ÁN CUỐI KỲ.pdf](../../references/TCTA_QUY%20ĐỊNH%20ĐỒ%20ÁN%20CUỐI%20KỲ.pdf). Toàn bộ đầu việc tuân theo công nghệ tại [tech-stack.md](../../architecture/tech-stack.md), sơ đồ chân tại [hardware-pinout.md](../../architecture/hardware-pinout.md) và hợp đồng dữ liệu tại [data-contract.md](../../contract/data-contract.md).

Phân công chức năng theo đề xuất:
- **Nguyễn Thế Quân:** ID 1 (giám sát ô đỗ xe), ID 3 (cảnh báo vật cản IR và còi), ID 4 (giám sát ánh sáng), ID 8 (cấu hình Wi-Fi).
- **Nguyễn Minh Phát:** ID 2 (điều khiển thanh chắn), ID 5 (điều khiển đèn chỉ dẫn), ID 6 (thông báo mất kết nối), ID 7 (chatbot tra cứu).

## Tổng quan các giai đoạn

Giai đoạn 1 và Chặng 2a chạy song song để rút ngắn thời gian vì cả hai thành viên đã chốt chung hợp đồng dữ liệu và sơ đồ chân GPIO.

| Giai đoạn | Khung thời gian | Phụ trách chính | Đầu ra chính |
| --- | --- | --- | --- |
| GĐ 1: Hạ tầng MQTT, Node-RED và mock dữ liệu | Tuần 1-2 (song song Chặng 2a) | Phát chủ trì, Quân làm luồng ID 1 và ID 4 trên Node-RED | EMQX Cloud Serverless, flow Node-RED, Dashboard 2.0, `ntfy` và Gemini chạy đúng với dữ liệu giả lập. |
| GĐ 2a: Nguồn, ESP32 trần và test linh kiện rời | Tuần 1-2 (song song GĐ 1) | Quân chủ trì, Phát test Servo và LED | Adapter 5 V và cầu chia áp đạt chuẩn, ESP32 nối TLS EMQX thành công, chốt thông số từng module. |
| GĐ 2b: Ghép mạch breadboard và tích hợp firmware | Tuần 2-3 | Cả hai thành viên | Một dự án PlatformIO chung ghép đủ 7 chân GPIO và 8 chức năng trên breadboard MB-102. |
| GĐ 3: Tích hợp đầu cuối và chạy độc lập bằng Adapter 5 V | Tuần 3 | Cả hai thành viên | Hệ thống chạy không cần cáp USB, vượt qua đủ 8 chức năng và 4 kịch bản sự cố. |
| GĐ 4: Đóng gói hộp 3D và hiệu chỉnh trên mô hình thật | Tuần 3-4 | Cả hai thành viên | Mạch lắp gọn trong hộp đúng thiết kế 3D, hiệu chỉnh lại ngưỡng HC-SR04, LDR và góc Servo. |
| GĐ 5: Chạy bền, hoàn thiện báo cáo và chuẩn bị vấn đáp | Tuần 4 | Cả hai thành viên | Bản chạy ổn định 30-60 phút, mã nguồn sạch bí mật, báo cáo nộp Moodle và kịch bản vấn đáp. |

## Giai đoạn 1: Hạ tầng MQTT, Node-RED và kiểm thử bằng dữ liệu giả lập

Chạy song song với Chặng 2a. Toàn bộ dữ liệu giả lập gửi qua đúng broker EMQX Cloud Serverless để kiểm chứng cả cơ chế `retained` và `LWT` thay vì chỉ bơm dữ liệu nội bộ trong Node-RED.

### Đầu việc
- **Hạ tầng chung (Phát):** tạo deployment EMQX Cloud Serverless (TLS cổng `8883`), tạo tài khoản truy cập cho ESP32 và Node-RED, chia sẻ chứng chỉ CA và thông tin kết nối qua kênh nội bộ (không đưa vào mã nguồn).
- **Khung dự án Node-RED (Phát):** bật context store `localfilesystem` cho `daily_stats`, khai báo biến môi trường cho `EMQX`, `ntfy` và `Gemini API`, dựng khung giao diện Dashboard 2.0 theo wireframe trong [PROPOSAL.pdf](../../references/PROPOSAL.pdf).
- **Luồng nhận telemetry và thống kê (Quân):** cài đặt luồng đọc `smartparking/slot/state` (ID 1) cập nhật `parking_state` và `daily_stats` (đếm lượt khi `EMPTY` sang `OCCUPIED`, tính thời gian đỗ khi `OCCUPIED` sang `EMPTY`, bỏ qua nhiễu `UNKNOWN`, reset lúc `00:00` `UTC+7`) cùng luồng đọc `smartparking/light/state` (ID 4) xét ngưỡng thiếu sáng `< 30%`.
- **Luồng điều khiển, cảnh báo và chatbot (Phát):** cài đặt nút điều khiển kèm sinh `cmd_id` và nhận Ack cho thanh chắn (ID 2) cùng đèn chỉ dẫn (ID 5); xử lý `smartparking/device/status` và gửi `POST` JSON tới `ntfy` (ID 6) chỉ khi chuyển `ONLINE` sang `OFFLINE`; dựng luồng gọi Google Gemini API từng lượt kèm `snapshot` mới nhất (ID 7).
- **Kiểm thử giả lập (cả hai):** dùng MQTT client (ví dụ MQTTX) kết nối EMQX Cloud để gửi bản tin giả cho toàn bộ 7 topic theo [data-contract.md](../../contract/data-contract.md).

### Tiêu chí nghiệm thu
- Dashboard 2.0 hiển thị đúng trạng thái ô đỗ, khoảng cách, mức sáng, cảnh báo thiếu sáng, trạng thái thanh chắn, màu đèn và thẻ trạng thái kết nối ESP32.
- Tắt rồi bật lại Node-RED vẫn giữ nguyên `daily_stats` trên `localfilesystem` và không gửi trùng thông báo `ntfy` từ bản tin `retained` `OFFLINE`.
- Chatbot trả lời đúng số liệu từ `snapshot` hiện tại, không suy đoán khi giá trị là `null` hoặc `UNKNOWN` và từ chối yêu cầu điều khiển thanh chắn hay đèn.

## Giai đoạn 2: Kiểm thử phần cứng rời và xây dựng firmware ESP32

### Chặng 2a: Nguồn, ESP32 trần và test linh kiện rời (song song Giai đoạn 1)
- **Kiểm tra nguồn và cầu chia áp (Quân):** đo điện áp và cực tính jack DC của Adapter 5 V, 2 A trước khi cắm lên breadboard MB-102; lắp cầu chia áp 1 kΩ và 2 kΩ rồi đo nút giữa đạt xấp xỉ `3,3 V` khi cấp 5 V vào đầu `R1` (chưa nối vào `GPIO 35`).
- **Khởi tạo dự án PlatformIO chung (Quân):** tạo khung dự án ESP32 Arduino framework, khai báo các thư viện theo [tech-stack.md](../../architecture/tech-stack.md) và tạo tệp `include/pins.h` đúng theo [hardware-pinout.md](../../architecture/hardware-pinout.md).
- **Test ESP32 trần (Quân):** nạp chương trình tối thiểu khi ESP32 chưa gắn linh kiện để xác nhận driver CH340, kết nối Wi-Fi, kết nối MQTT qua TLS tới EMQX Cloud Serverless và `setBufferSize(512)` của `PubSubClient`.
- **Test rời nhóm cảm biến (Quân):**
  - HC-SR04 (`GPIO 32`, `GPIO 35`): đọc khoảng cách ổn định, kiểm tra trường hợp timeout trả `null`.
  - IR (`GPIO 33`) và Active Buzzer MKE-M03 (`GPIO 25`): xác nhận cực tính `HIGH`/`LOW` thực tế của từng module và kiểm tra còi ở nguồn `3,3 V`.
  - LDR MKE-S02 (`GPIO 34`, nguồn `3,3 V`): đọc giá trị ADC 12 bit (`0-4095`) lúc che tối và lúc sáng để chốt công thức quy đổi `0-100%` (kiểm chứng đọc ổn định khi Wi-Fi đang bật).
- **Test rời nhóm chấp hành (Phát):**
  - Servo SG90 (`GPIO 18`, cấp từ thanh `+5 V` của Adapter, rút dây `VIN` của ESP32 khi cắm USB và nối chung `GND`): xác định góc đóng và góc mở an toàn.
  - LED RGB WS2812B MKE-M22 (`GPIO 19`, thanh `+5 V`): kiểm tra đổi đúng 3 trạng thái `OFF`, `RED`, `GREEN`.

### Chặng 2b: Ghép mạch breadboard và tích hợp firmware hoàn chỉnh
- **Đấu nối đầy đủ (cả hai):** cắm toàn bộ 7 đường tín hiệu và hai thanh nguồn lên breadboard MB-102 đúng theo [hardware-pinout.md](../../architecture/hardware-pinout.md).
- **Tích hợp mã nguồn chung (cả hai):** ghép toàn bộ chức năng vào cùng một dự án PlatformIO theo phân công:
  - Quân tích hợp luồng ID 1 (HC-SR04), ID 3 (tác vụ FreeRTOS riêng cho IR và còi chạy độc lập với mạng), ID 4 (LDR) và ID 8 (`WiFiManager` Captive Portal tự mở khi mất Wi-Fi cũ).
  - Phát tích hợp luồng ID 2 (Servo SG90 kèm Ack `retained`), ID 5 (LED WS2812B kèm Ack `retained`) và ID 6 (Birth message `ONLINE`, LWT `OFFLINE`).

### Tiêu chí nghiệm thu
- Dự án PlatformIO biên dịch sạch, nạp được trên một board ESP32 duy nhất cho cả 8 chức năng.
- Mọi bản tin ESP32 gửi lên EMQX khớp chính xác tên topic, kiểu dữ liệu, enum và cấu trúc JSON tại [data-contract.md](../../contract/data-contract.md).
- Khi rút dây mạng router hoặc tắt Wi-Fi, đưa vật cản qua cảm biến IR thì còi vẫn kêu ngay lập tức.

## Giai đoạn 3: Tích hợp đầu cuối và chạy độc lập bằng Adapter 5 V

- **Chuyển sang chạy nguồn độc lập:** rút cáp USB khỏi ESP32, cắm dây nối từ thanh `+5 V` của Adapter 5 V, 2 A vào chân `VIN` (`5V`) của ESP32.
- **Kiểm thử đủ 8 chức năng đầu cuối:** chạy trọn vẹn từ cảm biến thật tới Dashboard 2.0 và từ nút bấm Dashboard 2.0 xuống thanh chắn, đèn LED thật.
- **Kiểm thử 4 kịch bản sự cố bắt buộc:**
  1. **Mất kết nối đột ngột:** tắt Wi-Fi hoặc rút nguồn ESP32, xác nhận Dashboard chuyển sang `OFFLINE`, `ntfy` gửi đúng 1 thông báo đẩy về điện thoại và luồng IR cùng còi tại cổng vẫn hoạt động khi ESP32 còn nguồn.
  2. **Khởi động lại Node-RED:** tắt rồi bật lại Node-RED khi ESP32 đang `ONLINE` và khi đang `OFFLINE`, xác nhận `parking_state` đồng bộ lại từ bản tin `retained`, `daily_stats` giữ nguyên và không bắn trùng `ntfy`.
  3. **Đổi mạng Wi-Fi mới:** tắt Wi-Fi cũ rồi khởi động lại ESP32, kết nối điện thoại vào điểm truy cập của `WiFiManager` để chọn điểm phát Wi-Fi khác (ví dụ hotspot điện thoại), xác nhận ESP32 tự nối lại EMQX mà không cần nạp lại code.
  4. **Chịu tải nguồn Servo:** bấm mở và đóng thanh chắn liên tục 10 lần trong lúc vẫn nhận telemetry HC-SR04 và LDR, xác nhận ESP32 không bị sụt áp hay tự khởi động lại.

### Tiêu chí nghiệm thu
- Đủ 8 chức năng và 4 kịch bản sự cố đạt trong chế độ chạy độc lập bằng Adapter 5 V, 2 A (không cắm cáp USB).

## Giai đoạn 4: Đóng gói hộp 3D và hiệu chỉnh trên mô hình thật

Giai đoạn này đáp ứng trực tiếp tiêu chí xét cộng tối đa 1 điểm sản phẩm thật (đóng gói gọn trong hộp gần tương đồng thiết kế 3D).

- **Lắp đặt vào mô hình (cả hai):** bố trí ESP32, breadboard MB-102, cầu chia áp, jack DC nguồn, HC-SR04, LDR, IR, còi, Servo thanh chắn và đèn RGB đúng vị trí trên thiết kế 3D trong [PROPOSAL.pdf](../../references/PROPOSAL.pdf).
- **Hiệu chỉnh lại thông số trên hộp thật:**
  - Quân đo lại khoảng cách trống và có xe mô hình thực tế để cập nhật ngưỡng `EMPTY`/`OCCUPIED` kèm vùng trễ chống nhiễu cho HC-SR04, đồng thời cập nhật lại mốc sáng tối cho LDR tại vị trí lắp cố định.
  - Phát tinh chỉnh lại góc đóng và góc mở của Servo SG90 để thanh chắn không va khung hộp và không kẹt bánh răng.
- **Rà soát cơ khí và dây dẫn:** cố định dây Dupont và dây đồng để không bung chân khi di chuyển mô hình tới phòng chấm.

### Tiêu chí nghiệm thu
- Mô hình đóng nắp gọn, chắc chắn, tương đồng thiết kế 3D và chạy lại đạt toàn bộ kiểm thử của Giai đoạn 3 sau khi lắp hoàn chỉnh.

## Giai đoạn 5: Chạy bền, hoàn thiện báo cáo và chuẩn bị vấn đáp

- **Chạy thử liên tục (soak test):** cho toàn hệ thống chạy liên tục 30-60 phút (có thử xe vào ra, đóng mở cổng, đổi màu đèn và hỏi chatbot xen kẽ) để kiểm tra rò rỉ bộ nhớ, hiện tượng mất kết nối không tự hồi phục hoặc nóng linh kiện.
- **Đóng băng mã nguồn và rà bảo mật:** tổng hợp mã nguồn firmware PlatformIO và tệp export flow Node-RED vào kho dự án chung; kiểm tra chắc chắn không còn mật khẩu EMQX, khóa Gemini API hay tên topic `ntfy` thật trong các tệp nộp.
- **Báo cáo cuối kỳ:** hoàn thiện nội dung, ảnh chụp sản phẩm thật và đại diện nhóm trưởng nộp đúng thời hạn lên Moodle.
- **Chuẩn bị vấn đáp:** diễn tập trình diễn đủ 8 chức năng (kể cả kịch bản đổi Wi-Fi bằng hotspot và ngắt mạng cho còi kêu) và thống nhất phần giải thích luồng dữ liệu, mạch điện, cấu trúc mã của từng thành viên (Quân: ID 1, 3, 4, 8; Phát: ID 2, 5, 6, 7).

## Rủi ro chính và cách phòng tránh

| Rủi ro | Ảnh hưởng | Cách xử lý sớm |
| --- | --- | --- |
| Lỗi xác thực chứng chỉ TLS hoặc tràn bộ đệm 256 byte của `PubSubClient` | ESP32 không kết nối hoặc không gửi được JSON tới EMQX Cloud | Kiểm tra ngay ở Chặng 2a trên ESP32 trần với CA cert đúng của EMQX Serverless và gọi `setBufferSize(512)`. |
| Sụt áp làm ESP32 tự khởi động lại khi Servo SG90 quay | Rớt kết nối MQTT và treo thao tác điều khiển cổng | Cấp Servo từ thanh `+5 V` của Adapter 5 V, 2 A ngay từ lúc test ở Chặng 2a, nối chung `GND` và kiểm tra 10 chu kỳ liên tiếp ở GĐ 3. |
| Thông số cảm biến và góc Servo lệch sau khi lắp vào hộp 3D | Đếm sai lượt xe, báo sai thiếu sáng hoặc kẹt thanh chắn | Tách toàn bộ ngưỡng và góc thành hằng số cấu hình, dành riêng bước hiệu chỉnh sau khi lắp hộp ở GĐ 4. |
| Hết hạn mức hoặc mạng phòng chấm chập chờn khi demo Gemini API và EMQX | Chatbot báo lỗi hoặc mất kết nối trong buổi chấm | Chuẩn bị sẵn hotspot 4G điện thoại dự phòng (đồng thời demo được ID 8 `WiFiManager`), hiển thị thông báo lỗi gọn trên Dashboard khi Gemini API không phản hồi. |
