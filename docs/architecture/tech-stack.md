# Tech stack SmartParking

MQTT là giao thức môn học yêu cầu cho kết nối giữa board ESP và web backend. Phần cứng và dịch vụ bám theo đề xuất của nhóm; các công cụ và thư viện triển khai do nhóm thống nhất bổ sung. [Quy định đồ án, mục C.1](../references/TCTA_QUY%20ĐỊNH%20ĐỒ%20ÁN%20CUỐI%20KỲ.pdf#page=1) · [Đề xuất, Bảng 1 và mục 3.1](../references/PROPOSAL.md)

## Nền tảng và dịch vụ

| Thành phần | Công nghệ | Vai trò trong SmartParking |
| --- | --- | --- |
| Firmware | Arduino framework cho ESP32 | Đọc cảm biến, phân loại trạng thái ô đỗ, quy đổi mức sáng, điều khiển thanh chắn, đèn chỉ dẫn và gửi phản hồi lệnh. Tự xử lý cảnh báo vật cản tại chỗ kể cả khi mất Wi-Fi hoặc MQTT. |
| Truyền thông | MQTT qua TLS trên EMQX Cloud Serverless | Truyền số đo, lệnh và phản hồi giữa ESP32 và Node-RED; phát bản tin mất kết nối qua MQTT Last Will (LWT). Broker chạy trên Internet nên ESP32 vẫn kết nối lại được khi đổi mạng Wi-Fi. [Tài liệu EMQX Cloud](https://docs.emqx.com/en/cloud/latest/deployments/port_guide_serverless.html) |
| Web backend | Node-RED trên Node.js | Tổng hợp trạng thái bãi đỗ, thống kê lượt xe và thời gian đỗ, gửi lệnh điều khiển, lọc trùng cảnh báo và gọi dịch vụ ngoài qua HTTPS. |
| Lưu thống kê | Node-RED context (`localfilesystem`) | Lưu số liệu thống kê trong ngày vào tệp cục bộ trên máy chạy Node-RED. [Tài liệu Node-RED](https://nodered.org/docs/user-guide/context#saving-context-data-to-the-file-system) |
| Web frontend | Dashboard 2.0 (`@flowfuse/node-red-dashboard`) | Hiển thị trạng thái bãi đỗ, mức sáng và thống kê trong ngày; nhận thao tác điều khiển và câu hỏi chatbot trên giao diện chạy cùng Node-RED. [Tài liệu Dashboard 2.0](https://dashboard.flowfuse.com/getting-started) |
| Thông báo đẩy | ntfy | Gửi thông báo đẩy về điện thoại người quản lý khi Node-RED báo ESP32 mất kết nối. [Tài liệu ntfy](https://docs.ntfy.sh/publish/) |
| Chatbot tra cứu | Google Gemini API | Sinh câu trả lời tự nhiên từ câu hỏi người dùng và dữ liệu bãi đỗ Node-RED gửi sang; chỉ tra cứu, không điều khiển thiết bị. [Tài liệu Gemini API](https://ai.google.dev/gemini-api/docs/text-generation) |

## Công cụ và thư viện firmware

| Công nghệ | Vai trò |
| --- | --- |
| PlatformIO | Quản lý thư viện, biên dịch và nạp firmware. |
| `WiFiManager` | Mở trang Captive Portal mặc định để chọn mạng Wi-Fi và lưu thông tin kết nối mà không cần nạp lại firmware. [Tài liệu WiFiManager](https://github.com/tzapu/WiFiManager) |
| `PubSubClient` và `WiFiClientSecure` | Gửi và nhận bản tin MQTT qua kết nối TLS. [Tài liệu PubSubClient](https://github.com/knolleary/pubsubclient) |
| `ArduinoJson` | Đóng gói bản tin JSON cho số đo và phản hồi. |
| `ESP32Servo` | Tạo xung điều khiển góc quay servo SG90. |
| `Adafruit_NeoPixel` | Điều khiển màu đèn LED RGB WS2812B. |
| FreeRTOS (tích hợp trong Arduino-ESP32) | Tách tác vụ đọc cảm biến IR và bật tắt còi chạy độc lập với phần kết nối mạng. |

## Phần cứng

| Linh kiện | Vai trò |
| --- | --- |
| ESP32 NodeMCU-32S (CH340) | Mạch điều khiển trung tâm, đọc cảm biến, điều khiển thiết bị đầu ra và kết nối Wi-Fi. |
| Cảm biến siêu âm HC-SR04 | Đo khoảng cách tại ô đỗ. |
| Cảm biến hồng ngoại IR | Phát hiện vật cản ở lối vào cổng. |
| Cảm biến quang trở LDR MKE-S02 | Đo cường độ ánh sáng môi trường qua tín hiệu analog. |
| Servo SG90 | Nâng và hạ thanh chắn. |
| Còi Active Buzzer MKE-M03 | Phát cảnh báo vật cản tại chỗ. |
| LED RGB WS2812B MKE-M22 | Hiển thị màu đèn chỉ dẫn (Tắt, Đỏ, Xanh) để điều tiết xe. |
| Adapter 5 V, 2 A | Cấp nguồn chung cho mạch và các linh kiện. |
