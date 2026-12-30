# Kiến trúc nền tảng web SmartParking (TypeScript và PostgreSQL)

## Bối cảnh và mục tiêu

Phiên bản đồ án học phần (`v1.0.0`) đã hoàn thành với bảng điều khiển Node-RED lưu trữ tại [backend/node-red/](../../backend/node-red/) và firmware ESP32 đã tái cấu trúc theo kiến trúc 5 tầng (đã gộp tới PR #8 trên nhánh `master`).

Giai đoạn tiếp theo thay thế Node-RED bằng nền tảng web tự viết bằng TypeScript và PostgreSQL, đồng thời giữ nguyên firmware ESP32 và broker EMQX Cloud Serverless (MQTT qua TLS cổng `8883`). Dự án hướng tới hai mục tiêu song song: học TypeScript, PostgreSQL và quy trình triển khai thực tế qua một hệ thống có phần cứng thật, đồng thời mở rộng bài toán từ 1 ô đỗ mẫu lên nhiều ô đỗ có sơ đồ trực quan và phân quyền nội bộ.

## Công nghệ dự kiến

Các lựa chọn có phương án dự phòng sẽ chốt cụ thể khi bắt đầu từng chặng triển khai.

| Thành phần | Công nghệ đề xuất | Vai trò |
| --- | --- | --- |
| Backend | Node.js, TypeScript (`strict: true`), Express | Cầu nối MQTT tới EMQX, REST API, đẩy dữ liệu thời gian thực, xác thực phiên và gọi dịch vụ ngoài. |
| Cơ sở dữ liệu | PostgreSQL (chạy cục bộ bằng Docker Compose) | Lưu cấu hình ô đỗ, trạng thái hiện tại, lịch sử sự kiện, nhật ký lệnh, tài khoản và phiên đăng nhập. |
| Truy cập dữ liệu | Thư viện `pg` kèm tệp SQL migration (hoặc Drizzle ORM) | Khai báo lược đồ rõ ràng và luyện viết truy vấn SQL thực tế. |
| Giao tiếp MQTT | Thư viện `mqtt` (TLS cổng `8883`) | Nhận telemetry, theo dõi Birth/LWT và gửi lệnh điều khiển tới ESP32 qua EMQX Cloud. |
| Thời gian thực | WebSocket (hoặc Server-Sent Events cho luồng một chiều) | Đẩy thay đổi ô đỗ, mức sáng, trạng thái thiết bị và Ack lệnh xuống trình duyệt ngay lập tức. |
| Frontend | React, TypeScript, Vite | Hiển thị sơ đồ bãi đỗ trực quan, bảng điều khiển, lịch sử và trình chỉnh sửa bản đồ 2D. |
| Kiểm thử tự động | Vitest | Chạy kiểm thử đơn vị nhanh cho logic thuần và kiểm thử tầng ứng dụng bằng fake. |
| Dịch vụ ngoài | `ntfy` và Google Gemini API | Giữ nguyên hai tích hợp cảnh báo mất kết nối và trợ lý tra cứu dữ liệu từ phiên bản học phần. |

## Kiến trúc tổng thể và hướng phụ thuộc

Luồng dữ liệu giữa thiết bị, máy chủ và trình duyệt đi qua hai kênh tách biệt: MQTT/TLS cho tầng phần cứng và HTTP kèm WebSocket/SSE cho tầng người dùng.

```text
ESP32 <--(MQTT/TLS 8883)--> EMQX Cloud Serverless <--(MQTT/TLS 8883)--> Backend (TypeScript)
                                                                            |     |      |
                                                                            |     |      +--> ntfy / Gemini API (HTTPS)
                                                                            |     +---------> PostgreSQL
                                                                            +<-(REST + WS/SSE)-> Frontend (React/TS)
```

Mã nguồn Backend áp dụng Clean Architecture cùng nguyên tắc với firmware ESP32: phụ thuộc một chiều từ ngoài vào trong, không import chéo giữa các module cùng tầng và chỉ nạp cấu hình ở tầng cao nhất.

- `domain/`: chứa kiểu dữ liệu cốt lõi (`SlotStatus`, `GateState`, `LedColor`, `UserRole`), luật xác thực bản tin theo hợp đồng, luật đếm lượt xe và tính thời gian đỗ, hàm thuần `autoLayout` và luật phân quyền. Tầng này không phụ thuộc HTTP, MQTT hay PostgreSQL.
- `application/`: chứa các luồng nghiệp vụ như xử lý telemetry, gửi lệnh điều khiển kèm `cmd_id`, cập nhật bố cục bản đồ, xác thực phiên và chuẩn bị bản chụp dữ liệu cho chatbot. Tầng này định nghĩa các interface (port) như `ISlotRepository`, `ICommandLogRepository`, `IMqttGateway`, `IRealtimeBroadcaster` để đảo chiều phụ thuộc.
- `infrastructure/`: triển khai cụ thể cho các port gồm adapter PostgreSQL, MQTT client nối EMQX, HTTP routes, WebSocket/SSE server, adapter `ntfy`, adapter Gemini API và bộ băm mật khẩu Argon2id.
- `main.ts` (Composition Root): nơi duy nhất đọc biến môi trường, kiểm tra tính hợp lệ của cấu hình, khởi tạo kết nối và truyền đối tượng cấu hình đã định kiểu xuống các tầng dưới.

### Tương thích hợp đồng MQTT và mở rộng nhiều ô đỗ

Backend giữ tương thích với toàn bộ 7 topic trong [data-contract.md](../contract/data-contract.md), bao gồm topic ô mẫu `smartparking/slot/state`. Khi gắn thêm cảm biến thật hoặc giả lập nhiều ô bằng MQTTX, hợp đồng dự kiến mở rộng sang cấu trúc topic theo mã ô (ví dụ `smartparking/slots/<slot_code>/state`) để khớp với lớp `SlotTelemetry` đa ô đã sẵn sàng trên firmware ESP32.

## Lược đồ PostgreSQL khởi điểm

Lược đồ dưới đây là khung thiết kế ban đầu, sẽ cụ thể hóa bằng các tệp SQL migration khi vào Chặng 1 và Chặng 3.

| Bảng | Các cột chính | Mục đích |
| --- | --- | --- |
| `slots` | `id`, `code` (duy nhất, ví dụ `A-01`), `zone`, `mqtt_topic`, `sort_order`, `status`, `distance_cm`, `pos_x`, `pos_y`, `rotation_deg`, `updated_at` | Lưu danh mục ô đỗ, trạng thái hiện tại và tọa độ trên sơ đồ 2D. |
| `slot_events` | `id`, `slot_id`, `prev_status`, `next_status`, `distance_cm`, `recorded_at` | Ghi lịch sử đổi trạng thái ô đỗ để thống kê lượt xe và thời gian đỗ. |
| `light_readings` | `id`, `light_pct`, `is_low_light`, `recorded_at` | Lưu lịch sử mức sáng và mốc kích hoạt cảnh báo thiếu sáng (`light_pct < 30`). |
| `device_events` | `id`, `device_id`, `status`, `uptime_ms`, `recorded_at` | Ghi lịch sử `ONLINE` và `OFFLINE` từ Birth/LWT để lọc trùng `ntfy` và tra cứu thời gian gián đoạn. |
| `command_logs` | `id`, `cmd_id`, `target` (`GATE` hoặc `LED`), `payload_json`, `user_id` (để trống trước Chặng 3), `ok`, `error`, `created_at`, `acked_at` | Lưu nhật ký mọi lệnh gửi xuống ESP32 cùng kết quả phản hồi Ack. |
| `users` (Chặng 3) | `id`, `username`, `password_hash`, `role` (`ADMIN` hoặc `OPERATOR`), `is_active`, `created_at` | Quản lý danh sách tài khoản nội bộ. |
| `sessions` (Chặng 3) | `id`, `user_id`, `expires_at`, `revoked_at`, `created_at` | Lưu phiên đăng nhập trên server để kiểm soát hết hạn và thu hồi tức thì. |

## Thiết kế sơ đồ ô đỗ trực quan

Phần sơ đồ bãi đỗ tách làm hai bước để giữ phạm vi vừa sức ở giai đoạn đầu.

### Bước A: hiển thị động theo cơ sở dữ liệu

Frontend đọc danh sách `slots` từ PostgreSQL, nhóm theo `zone` và vẽ từng ô dạng vị trí đỗ xe với mã màu rõ ràng: xanh lá cho `EMPTY`, đỏ kèm biểu tượng xe cho `OCCUPIED`, xám cho `UNKNOWN`, hiển thị thêm mã ô và khoảng cách đo. Khi thêm bản ghi mới trong bảng `slots`, giao diện tự vẽ thêm ô mà không cần sửa mã Frontend.

### Bước B: trình chỉnh sửa bản đồ 2D và tự sắp xếp

Giao diện tách chế độ Xem (`View Mode`) và chế độ Sửa (`Edit Mode`, chỉ mở cho `ADMIN`). Sơ đồ dùng hệ tọa độ lưới cố định (ví dụ `20x12`) với các thuộc tính `pos_x`, `pos_y` và `rotation_deg` (`0` hoặc `90` độ). Người dùng có thể kéo thả bám lưới và xoay ô bằng SVG hoặc HTML/CSS Pointer Events, rồi lưu hàng loạt qua `PATCH /api/slots/layout`.

Thuật toán `autoLayout(slots, gridConfig)` được viết thành hàm TypeScript thuần trong tầng `domain` để kiểm thử đơn vị bằng Vitest. Các ràng buộc kiểm chứng gồm: không có hai ô trùng tọa độ, mọi ô nằm trong giới hạn lưới, các ô cùng `zone` gom thành từng cụm và chừa khoảng trống lối đi giữa các hàng.

## Bảo mật, tài khoản nội bộ và phân quyền

Vì ứng dụng web gửi lệnh điều khiển trực tiếp xuống phần cứng thật (thanh chắn và đèn chỉ dẫn), hệ thống áp dụng mô hình tài khoản nội bộ do quản trị viên cấp thay vì cho phép tự đăng ký công khai. Phần xác thực dời sang Chặng 3 để hai chặng đầu tập trung hoàn thiện luồng MQTT, PostgreSQL và giao diện thời gian thực.

- **`ADMIN`:** quản lý tài khoản nội bộ, thêm hoặc xóa ô đỗ, chỉnh sửa bố cục bản đồ 2D, cấu hình hệ thống, xem nhật ký và điều khiển thiết bị.
- **`OPERATOR`:** theo dõi trạng thái thời gian thực, điều khiển thanh chắn và đèn, xem thống kê lịch sử và hỏi trợ lý tra cứu.
- **Tuyến `/display` (tùy chọn):** màn hình chỉ đọc không cần đăng nhập, chỉ hiển thị số chỗ trống và sơ đồ công khai tương tự bảng điện tử trước cổng bãi xe, không kèm nút điều khiển hay dữ liệu nội bộ.

Cơ chế kỹ thuật dự kiến cho lớp bảo mật:

- Băm mật khẩu bằng `Argon2id` (hoặc `bcrypt`).
- Dùng Session lưu trong PostgreSQL kết hợp cookie gắn cờ `HttpOnly`, `SameSite=Lax` và `Secure` (trên HTTPS). Cách này tránh rủi ro lộ token qua XSS so với lưu JWT trong `localStorage` và cho phép thu hồi quyền truy cập ngay khi khóa tài khoản nhân viên.
- Kiểm tra phiên hợp lệ cho cả HTTP API lẫn bước nâng cấp kết nối WebSocket/SSE.
- Lưu `user_id` vào `command_logs` cho mọi lệnh điều khiển để đối soát ai đã mở cổng hoặc đổi màu đèn vào thời điểm nào.

## Mô hình truy cập thực tế và ràng buộc triển khai

Trong thực tế vận hành bãi đỗ xe, ứng dụng quản trị thường rơi vào một trong ba mô hình sau:

1. **Cloud SaaS qua Internet:** máy chủ web đặt trên đám mây, nhân viên đăng nhập qua tên miền HTTPS. Mô hình này khớp trực tiếp với hạ tầng EMQX Cloud Serverless hiện tại của SmartParking.
2. **Mạng nội bộ LAN kèm VPN:** máy chủ chạy tại phòng bảo vệ trong mạng LAN; người quản lý cần xem từ xa sẽ nối qua WireGuard hoặc Tailscale VPN thay vì mở cổng web ra Internet.
3. **Kết hợp Edge và Cloud:** xử lý an toàn cổng tại chỗ ngay cả khi mất mạng Internet (giống tác vụ IR và còi trên Core 0 của ESP32), còn dữ liệu giám sát và báo cáo đồng bộ lên Cloud.

Ràng buộc kỹ thuật quan trọng khi chọn hạ tầng triển khai cho SmartParking: Backend phải duy trì kết nối MQTT thường trực 24/7 tới EMQX Cloud để nhận đầy đủ sự kiện đổi trạng thái ô đỗ và bản tin LWT. Vì vậy, Backend cần chạy trên môi trường container thường trực (ví dụ VPS chạy Docker Compose kèm Caddy tự cấp chứng chỉ HTTPS, hoặc nền tảng container như Fly.io, Railway) và không chạy trên Serverless Functions ngắn hạn (như Vercel Functions). Frontend sau khi biên dịch tĩnh có thể phục vụ chung qua Caddy/Nginx hoặc đặt trên Vercel, Cloudflare Pages.

Trong giai đoạn học và dựng chức năng cốt lõi (Chặng 1 đến Chặng 3), toàn bộ hệ thống chạy cục bộ qua Docker Compose. Việc đóng gói và triển khai công khai thực hiện ở Chặng 4 sau khi luồng dữ liệu và bảo mật đã được kiểm thử ổn định.
