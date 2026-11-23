# Data contract SmartParking

Hợp đồng dữ liệu của SmartParking quy định cấu trúc bản tin MQTT, schema trạng thái và lưu trữ trên Node-RED cùng định dạng gọi dịch vụ ngoài, bám theo [tech-stack.md](../architecture/tech-stack.md) và [PROPOSAL.md](../references/PROPOSAL.md).

Hai luồng chạy cục bộ trên ESP32 nằm ngoài phạm vi hợp đồng này gồm cảnh báo vật cản bằng cảm biến hồng ngoại IR và còi (ID 3) cùng trang Captive Portal cấu hình Wi-Fi của `WiFiManager` (ID 8).

## Quy ước chung

- **Định dạng bản tin:** JSON mã hóa UTF-8. Tên trường dùng `snake_case`, giá trị enum dùng tiếng Anh viết HOA để khớp giao diện mẫu trong [PROPOSAL.pdf](../references/PROPOSAL.pdf).
- **Mốc thời gian:** ESP32 không đồng bộ NTP. Bản tin từ ESP32 gửi kèm `uptime_ms` (số nguyên không âm lấy từ `millis()`), còn Node-RED tự gắn mốc thời gian chuẩn ISO-8601 theo giờ Việt Nam (`UTC+7`, ví dụ `2026-11-24T08:15:30+07:00`) khi tiếp nhận hoặc ghi nhận sự kiện.
- **Ràng buộc `PubSubClient` trên ESP32:** thư viện `PubSubClient` chỉ hỗ trợ gửi (publish) ở QoS 0, hỗ trợ nhận (subscribe) và Last Will (LWT) ở QoS 1. Bộ đệm mặc định của thư viện là 256 byte nên firmware cần gọi `setBufferSize(512)` trước khi kết nối để tránh cắt gói JSON.
- **Tách bí mật và tham số hiệu chỉnh:** địa chỉ broker, thông tin đăng nhập, khóa API và ngưỡng phần cứng không nằm trong payload mà khai báo ở cấu hình riêng (xem mục cuối).

## Giao thức MQTT giữa ESP32 và Node-RED

Tất cả topic dùng chung tiền tố `smartparking/` và tách riêng theo từng chức năng để hai thành viên dễ phát triển, kiểm thử và tích hợp độc lập.

| Topic | Chiều truyền | Chức năng | QoS | Retain | Kích hoạt |
| --- | --- | --- | --- | --- | --- |
| `smartparking/slot/state` | ESP32 lên Node-RED | ID 1: ô đỗ xe | 0 | `true` | Khi trạng thái đổi và định kỳ mỗi 5 giây |
| `smartparking/light/state` | ESP32 lên Node-RED | ID 4: mức sáng | 0 | `true` | Khi mức sáng đổi và định kỳ mỗi 5 giây |
| `smartparking/gate/cmd` | Node-RED xuống ESP32 | ID 2: lệnh thanh chắn | 1 | `false` | Khi người vận hành bấm nút trên Dashboard 2.0 |
| `smartparking/gate/state` | ESP32 lên Node-RED | ID 2: trạng thái và Ack thanh chắn | 0 | `true` | Khi khởi động và sau mỗi lệnh xử lý |
| `smartparking/led/cmd` | Node-RED xuống ESP32 | ID 5: lệnh đèn chỉ dẫn | 1 | `false` | Khi người vận hành chọn màu trên Dashboard 2.0 |
| `smartparking/led/state` | ESP32 lên Node-RED | ID 5: trạng thái và Ack đèn chỉ dẫn | 0 | `true` | Khi khởi động và sau mỗi lệnh xử lý |
| `smartparking/device/status` | ESP32 và EMQX lên Node-RED | ID 6: trạng thái kết nối | 0 (Birth), 1 (LWT) | `true` | Khi vừa kết nối (Birth) hoặc mất kết nối (LWT) |

### Giám sát ô đỗ xe (`smartparking/slot/state`)

ESP32 đọc cảm biến HC-SR04, tự phân loại trạng thái ô đỗ theo ngưỡng hiệu chỉnh tại mô hình và gửi bản tin ngay khi `status` thay đổi; ngoài ra gửi lặp mỗi 5 giây để giữ số liệu khoảng cách cập nhật.

```json
{
  "distance_cm": 45.2,
  "status": "EMPTY",
  "uptime_ms": 124500
}
```

| Trường | Kiểu | Bắt buộc | Quy định |
| --- | --- | --- | --- |
| `distance_cm` | number hoặc `null` | Có | Khoảng cách đo được theo đơn vị `cm` (`>= 0`). Gửi `null` khi HC-SR04 timeout hoặc ngoài tầm đo. |
| `status` | string (enum) | Có | Một trong 3 giá trị: `EMPTY` (trống), `OCCUPIED` (có xe), `UNKNOWN` (lỗi đo hoặc chưa xác định). |
| `uptime_ms` | integer | Có | Thời gian hoạt động của ESP32 tính bằng mili giây (`>= 0`). |

Khi `status` là `UNKNOWN`, `distance_cm` phải là `null`.

### Giám sát ánh sáng (`smartparking/light/state`)

ESP32 đọc giá trị analog từ LDR MKE-S02, quy đổi sang phần trăm mức sáng tương đối và gửi khi giá trị thay đổi (theo bước lọc nhiễu của firmware) kèm chu kỳ mỗi 5 giây. Node-RED tự xét ngưỡng cảnh báo thiếu sáng `light_pct < 30`.

```json
{
  "light_pct": 72,
  "uptime_ms": 124510
}
```

| Trường | Kiểu | Bắt buộc | Quy định |
| --- | --- | --- | --- |
| `light_pct` | integer | Có | Mức sáng tương đối trong khoảng `0-100` (đơn vị `%`). |
| `uptime_ms` | integer | Có | Thời gian hoạt động của ESP32 tính bằng mili giây (`>= 0`). |

### Điều khiển thanh chắn (`smartparking/gate/cmd` và `smartparking/gate/state`)

Node-RED sinh một `cmd_id` duy nhất cho mỗi thao tác bấm nút (ví dụ `gate-20261124-081001`) rồi gửi xuống `smartparking/gate/cmd`:

```json
{
  "cmd_id": "gate-20261124-081001",
  "action": "OPEN"
}
```

| Trường | Kiểu | Bắt buộc | Quy định |
| --- | --- | --- | --- |
| `cmd_id` | string | Có | Mã định danh duy nhất của lệnh, không rỗng. |
| `action` | string (enum) | Có | `OPEN` (mở cổng) hoặc `CLOSE` (đóng cổng). |

Sau khi điều khiển servo SG90, ESP32 gửi phản hồi kèm trạng thái hiện tại lên `smartparking/gate/state` (đặt `retain: true`):

```json
{
  "cmd_id": "gate-20261124-081001",
  "state": "OPEN",
  "ok": true,
  "error": null,
  "uptime_ms": 125100
}
```

| Trường | Kiểu | Bắt buộc | Quy định |
| --- | --- | --- | --- |
| `cmd_id` | string hoặc `null` | Có | Khớp `cmd_id` của lệnh vừa nhận; `null` khi ESP32 gửi trạng thái mặc định lúc mới khởi động (thường là `CLOSED`). |
| `state` | string (enum) | Có | Trạng thái thực tế sau xử lý: `OPEN` (đang mở) hoặc `CLOSED` (đang đóng). |
| `ok` | boolean | Có | `true` nếu thực thi thành công, `false` nếu lệnh không hợp lệ hoặc lỗi. |
| `error` | string hoặc `null` | Có | `null` khi `ok` là `true`; mã lỗi ngắn (ví dụ `INVALID_ACTION`) khi `ok` là `false`. |
| `uptime_ms` | integer | Có | Thời gian hoạt động của ESP32 tính bằng mili giây (`>= 0`). |

Nếu lệnh yêu cầu trùng với trạng thái hiện tại của thanh chắn (ví dụ gửi `CLOSE` khi cổng đang `CLOSED`), ESP32 vẫn gửi bản tin phản hồi với `ok: true` và giữ đúng `cmd_id` để Dashboard 2.0 kết thúc trạng thái chờ.

### Điều khiển đèn chỉ dẫn (`smartparking/led/cmd` và `smartparking/led/state`)

Lệnh gửi từ Node-RED xuống `smartparking/led/cmd`:

```json
{
  "cmd_id": "led-20261124-081007",
  "color": "GREEN"
}
```

| Trường | Kiểu | Bắt buộc | Quy định |
| --- | --- | --- | --- |
| `cmd_id` | string | Có | Mã định danh duy nhất của lệnh, không rỗng. |
| `color` | string (enum) | Có | `OFF` (ngưng hoạt động), `RED` (hết chỗ) hoặc `GREEN` (mời vào). |

Phản hồi và trạng thái từ ESP32 gửi lên `smartparking/led/state` (đặt `retain: true`):

```json
{
  "cmd_id": "led-20261124-081007",
  "color": "GREEN",
  "ok": true,
  "error": null,
  "uptime_ms": 125600
}
```

| Trường | Kiểu | Bắt buộc | Quy định |
| --- | --- | --- | --- |
| `cmd_id` | string hoặc `null` | Có | Khớp `cmd_id` của lệnh vừa nhận; `null` khi ESP32 gửi trạng thái mặc định lúc mới khởi động (thường là `OFF`). |
| `color` | string (enum) | Có | Màu đèn thực tế đang bật: `OFF`, `RED` hoặc `GREEN`. |
| `ok` | boolean | Có | `true` nếu đổi màu thành công, `false` nếu lệnh không hợp lệ. |
| `error` | string hoặc `null` | Có | `null` khi `ok` là `true`; mã lỗi ngắn (ví dụ `INVALID_COLOR`) khi `ok` là `false`. |
| `uptime_ms` | integer | Có | Thời gian hoạt động của ESP32 tính bằng mili giây (`>= 0`). |

### Trạng thái kết nối thiết bị (`smartparking/device/status`)

- **Last Will (LWT):** khai báo ngay khi ESP32 gọi `connect()` với QoS 1, `retain: true` và payload cố định:

```json
{
  "status": "OFFLINE"
}
```

- **Birth message:** ngay sau khi kết nối MQTT thành công và đăng ký xong các topic lệnh, ESP32 gửi bản tin với QoS 0, `retain: true`:

```json
{
  "status": "ONLINE",
  "uptime_ms": 4200
}
```

| Trường | Kiểu | Bắt buộc | Quy định |
| --- | --- | --- | --- |
| `status` | string (enum) | Có | `ONLINE` hoặc `OFFLINE`. |
| `uptime_ms` | integer | Không | Có mặt trong bản tin `ONLINE`, bỏ qua trong bản tin LWT do broker tự phát. |

### Xử lý bản tin lỗi và không hợp lệ

- **Phía Node-RED:** kiểm tra JSON hợp lệ, đủ trường bắt buộc và đúng miền giá trị (`distance_cm >= 0` hoặc `null`, `light_pct` trong `0-100`, đúng tập enum). Node-RED bỏ qua và ghi log bản tin lỗi, không ghi đè trạng thái hợp lệ gần nhất.
- **Phía ESP32:** nếu JSON lệnh không phân tích được thì bỏ qua và ghi log Serial. Nếu phân tích được `cmd_id` nhưng giá trị `action` hoặc `color` sai tập enum, ESP32 giữ nguyên phần cứng và gửi bản tin trạng thái tương ứng với `ok: false` cùng mã lỗi.

## Trạng thái và lưu trữ trên Node-RED

Node-RED duy trì ba khối dữ liệu trong global context:

1. `parking_state` (lưu trong RAM): tổng hợp trạng thái mới nhất từ các topic MQTT để hiển thị lên Dashboard 2.0 và cấp dữ liệu cho chatbot; tự đồng bộ lại từ các bản tin `retained` khi Node-RED kết nối lại broker.
2. `daily_stats` (bắt buộc lưu trong store `localfilesystem`): lưu số liệu thống kê trong ngày xuống tệp cục bộ để không mất dữ liệu khi khởi động lại Node-RED.
3. `alert_state` (lưu trong RAM): theo dõi trạng thái kết nối trước đó nhằm lọc trùng cảnh báo gửi sang `ntfy`.

### Cấu trúc `parking_state`

```json
{
  "device": {
    "status": "ONLINE",
    "updated_at": "2026-11-24T08:15:00+07:00"
  },
  "slot": {
    "status": "EMPTY",
    "distance_cm": 45.2,
    "updated_at": "2026-11-24T08:15:25+07:00"
  },
  "light": {
    "light_pct": 72,
    "is_low_light": false,
    "updated_at": "2026-11-24T08:15:25+07:00"
  },
  "gate": {
    "state": "CLOSED",
    "last_cmd_id": "gate-20261124-081001",
    "ok": true,
    "error": null,
    "updated_at": "2026-11-24T08:10:02+07:00"
  },
  "led": {
    "color": "GREEN",
    "last_cmd_id": "led-20261124-081007",
    "ok": true,
    "error": null,
    "updated_at": "2026-11-24T08:10:08+07:00"
  }
}
```

Trước khi nhận bản tin đầu tiên của một thành phần, các trường giá trị tương ứng đặt là `null`; riêng `slot.status` khởi tạo là `UNKNOWN` và `device.status` khởi tạo là `OFFLINE`.

### Cấu trúc `daily_stats` (`localfilesystem`)

```json
{
  "date": "2026-11-24",
  "visit_count": 12,
  "active_session_start": null,
  "last_duration_min": 35,
  "updated_at": "2026-11-24T08:15:25+07:00"
}
```

| Trường | Kiểu | Quy định |
| --- | --- | --- |
| `date` | string (`YYYY-MM-DD`) | Ngày thống kê hiện tại theo múi giờ `UTC+7`. |
| `visit_count` | integer | Số lượt xe vào ô đỗ trong ngày (`>= 0`). |
| `active_session_start` | string (ISO-8601) hoặc `null` | Thời điểm xe bắt đầu vào ô đỗ nếu hiện đang `OCCUPIED`; `null` khi ô đang trống. |
| `last_duration_min` | integer hoặc `null` | Thời gian đỗ của lượt hoàn tất gần nhất tính theo phút (làm tròn nguyên, `>= 0`); `null` khi trong ngày chưa có lượt hoàn tất. |
| `updated_at` | string (ISO-8601) | Lần cập nhật gần nhất theo `UTC+7`. |

Quy tắc cập nhật `daily_stats` khi nhận bản tin `smartparking/slot/state`:

- **Đổi ngày (`00:00`, `UTC+7`):** chạy tác vụ định kỳ lúc `00:00` và kiểm tra lại mỗi khi nhận dữ liệu hoặc truy vấn. Nếu ngày hiện tại khác `daily_stats.date`, đặt `date` sang ngày mới, `visit_count = 0`, `last_duration_min = null`. Nếu lúc qua `00:00` ô vẫn đang có xe (`active_session_start != null`), giữ nguyên `active_session_start` để tính đúng thời gian đỗ khi xe rời.
- **Xe vào (`EMPTY` sang `OCCUPIED`):** tăng `visit_count` thêm 1 và gán `active_session_start` bằng thời điểm hiện tại (`UTC+7`).
- **Xe ra (`OCCUPIED` sang `EMPTY`):** nếu `active_session_start` khác `null`, tính `last_duration_min = Math.max(0, Math.round((Date.parse(now) - Date.parse(active_session_start)) / 60000))` rồi đặt `active_session_start = null`.
- **Nhiễu hoặc trạng thái `UNKNOWN`:** chuyển sang `UNKNOWN` không xóa `active_session_start` và không cộng lượt. Khi từ `UNKNOWN` về `OCCUPIED`, chỉ ghi nhận `active_session_start` nếu đang `null` và không tăng `visit_count` để tránh đếm trùng sau nhiễu cảm biến hoặc khi khởi động hệ thống lúc xe đang đậu sẵn.

### Cấu trúc `alert_state`

Khởi tạo khi bật Node-RED với `last_device_status: null`, `offline_notified: false`, `last_notified_at: null`:

```json
{
  "last_device_status": "ONLINE",
  "offline_notified": false,
  "last_notified_at": null
}
```

## Dịch vụ ngoài qua HTTPS

### Thông báo đẩy qua `ntfy` (ID 6)

- **Điều kiện gửi:** chỉ gửi khi `alert_state.last_device_status` đang là `ONLINE`, bản tin mới trên `smartparking/device/status` là `OFFLINE` và `offline_notified` là `false`. Sau khi gửi thành công, đặt `offline_notified = true` và cập nhật `last_notified_at`.
- **Chống báo nhầm:** không gửi thông báo nếu Node-RED vừa khởi động lại và chỉ nhận bản tin `retained` `OFFLINE` (khi `last_device_status` là `null` hoặc đã là `OFFLINE`). Khi nhận `ONLINE` trở lại, đặt `last_device_status = "ONLINE"` và `offline_notified = false` (không gửi thông báo khôi phục).
- **Yêu cầu HTTP:** dùng phương thức `POST` kèm JSON body tới gốc máy chủ `ntfy` (mặc định `https://ntfy.sh`) với `Content-Type: application/json` thay vì đặt tiêu đề tiếng Việt vào HTTP header để tránh lỗi ký tự ngoài ASCII trong Node.js.

```json
{
  "topic": "<NTFY_TOPIC>",
  "title": "SmartParking: ESP32 mất kết nối",
  "message": "Mạch ESP32 mất kết nối MQTT lúc 08:20:15 ngày 24/11/2026.",
  "priority": 4,
  "tags": ["warning"]
}
```

| Trường | Kiểu | Bắt buộc | Quy định |
| --- | --- | --- | --- |
| `topic` | string | Có | Tên topic bí mật đọc từ biến môi trường `<NTFY_TOPIC>`. |
| `title` | string | Có | Tiêu đề ngắn hiển thị trên thông báo điện thoại. |
| `message` | string | Có | Nội dung kèm thời điểm mất kết nối theo `UTC+7`. |
| `priority` | integer | Có | Mức ưu tiên `4` (high) theo thang `1-5` của `ntfy`. |
| `tags` | array of string | Không | Nhãn biểu tượng của `ntfy`, mặc định `["warning"]`. |

### Chatbot tra cứu qua Google Gemini API (ID 7)

Chatbot hoạt động theo mô hình hỏi đáp từng lượt (single-turn), không lưu lịch sử hội thoại. Mỗi lần người dùng gửi câu hỏi từ Dashboard 2.0, Node-RED tạo một bản chụp (`snapshot`) mới nhất từ `parking_state` và `daily_stats` rồi gọi endpoint:

`POST https://generativelanguage.googleapis.com/v1beta/models/<GEMINI_MODEL>:generateContent`

Khóa API truyền trong header `x-goog-api-key: <GEMINI_API_KEY>`, không đặt trong URL.

**Payload gửi Google Gemini API:**

```json
{
  "system_instruction": {
    "parts": [
      {
        "text": "Bạn là trợ lý tra cứu thông tin bãi đỗ xe SmartParking. Chỉ trả lời bằng tiếng Việt dựa trên dữ liệu JSON được cung cấp. Nếu trường dữ liệu là null hoặc UNKNOWN, nói rõ chưa có dữ liệu và không tự suy đoán. Bạn chỉ tra cứu thông tin, không điều khiển thanh chắn hay đèn chỉ dẫn; nếu người dùng yêu cầu điều khiển, từ chối và hướng dẫn thao tác trên bảng điều khiển."
      }
    ]
  },
  "contents": [
    {
      "role": "user",
      "parts": [
        {
          "text": "Dữ liệu bãi đỗ hiện tại (JSON):\n{\"generated_at\":\"2026-11-24T08:25:00+07:00\",\"device\":{\"status\":\"ONLINE\"},\"slot\":{\"status\":\"EMPTY\",\"distance_cm\":45.2},\"light\":{\"light_pct\":72,\"is_low_light\":false},\"gate\":{\"state\":\"CLOSED\"},\"led\":{\"color\":\"GREEN\"},\"daily_stats\":{\"date\":\"2026-11-24\",\"visit_count\":12,\"active_session_start\":null,\"last_duration_min\":35}}\n\nCâu hỏi người dùng: Hôm nay bãi xe có bao nhiêu lượt xe vào và hiện còn chỗ trống không?"
        }
      ]
    }
  ],
  "generationConfig": {
    "temperature": 0.2
  }
}
```

Các trường bắt buộc trong `snapshot` gửi kèm câu hỏi gồm: `generated_at`, `device.status`, `slot.status`, `slot.distance_cm`, `light.light_pct`, `light.is_low_light`, `gate.state`, `led.color`, `daily_stats.date`, `daily_stats.visit_count`, `daily_stats.active_session_start` và `daily_stats.last_duration_min`.

**Phản hồi chuẩn hóa từ Node-RED trả về Dashboard 2.0:**

```json
{
  "ok": true,
  "answer": "Hôm nay bãi xe đã có 12 lượt xe vào, thời gian đỗ gần nhất là 35 phút. Hiện ô đỗ số 1 đang trống (khoảng cách đo được 45,2 cm).",
  "answered_at": "2026-11-24T08:25:02+07:00"
}
```

Khi quá thời gian chờ, lỗi mạng hoặc hết hạn mức API, Node-RED trả về phản hồi lỗi thống nhất để giao diện hiển thị rõ thay vì treo:

```json
{
  "ok": false,
  "error": "GEMINI_UNAVAILABLE",
  "message": "Không thể kết nối dịch vụ chatbot lúc này, vui lòng thử lại sau.",
  "answered_at": "2026-11-24T08:25:10+07:00"
}
```

## Tham số cấu hình tách khỏi hợp đồng dữ liệu

Các giá trị sau khai báo trong tệp cấu hình cục bộ hoặc biến môi trường, không ghi cứng trong mã nguồn hay payload:

| Tham số | Nơi khai báo | Mục đích |
| --- | --- | --- |
| `MQTT_HOST`, `MQTT_PORT` (`8883`), `MQTT_USER`, `MQTT_PASS`, chứng chỉ CA | Firmware ESP32 và Node-RED | Kết nối TLS tới EMQX Cloud Serverless. |
| Ngưỡng khoảng cách `OCCUPIED` và `EMPTY`, độ trễ chống nhiễu | Firmware ESP32 | Hiệu chỉnh phân loại ô đỗ theo kích thước mô hình thực tế. |
| `LOW_LIGHT_THRESHOLD` (mặc định `30`) | Node-RED | Ngưỡng phần trăm ánh sáng kích hoạt cờ `is_low_light`. |
| `NTFY_BASE_URL`, `NTFY_TOPIC`, token (nếu bật xác thực) | Node-RED | Đích nhận thông báo đẩy trên điện thoại. |
| `GEMINI_API_KEY`, `GEMINI_MODEL` | Node-RED | Xác thực và chọn mô hình khi gọi Google Gemini API. |
