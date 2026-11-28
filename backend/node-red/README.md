# Node-RED Backend (SmartParking)

Thư mục này chứa mã cấu hình và flow Node-RED (Dashboard 2.0) của SmartParking.

## 1. Cấu trúc tệp

- **Các tệp theo dõi trên Git:**
  - `flows.json`: toàn bộ flow và giao diện Dashboard 2.0.
  - `settings.js`: cấu hình Node-RED (đã bật `contextStorage` với `localfilesystem` cho `daily_stats`).
  - `package.json`, `package-lock.json`: danh sách gói phụ thuộc (`@flowfuse/node-red-dashboard`).
  - `.env.example`, `.gitignore`: mẫu biến môi trường và quy tắc loại trừ tệp nhạy cảm/runtime.
- **Các tệp cục bộ (được bỏ qua trong `.gitignore`, không commit):**
  - `.env`, `flows_cred.json`, `.flows_cred.json.backup`, `*.crt`, `*.pem` (bí mật và chứng chỉ TLS).
  - `.config.*.json*`, `.flows.json.backup`, `context/`, `lib/`, `node_modules/` (trạng thái runtime, cache và thư viện cài cục bộ).

## 2. Cài đặt lần đầu trên máy mới

```bash
cd backend/node-red
npm install
cp .env.example .env
```

Sau đó mở `.env` điền đầy đủ thông tin EMQX, `ntfy`, khóa `GEMINI_API_KEY` và chép chứng chỉ CA (`emqxsl-ca.crt`) vào đường dẫn khớp với `MQTT_CA_FILE`.

## 3. Khởi chạy cục bộ

Nạp biến môi trường từ `.env` và chạy Node-RED trỏ vào thư mục hiện tại:

```bash
cd backend/node-red
set -a && source .env && set +a
node-red -u .
```

- Editor Node-RED: `http://localhost:1880`
- Dashboard 2.0: `http://localhost:1880/dashboard/overview`

## 4. Lưu ý khi đồng bộ và commit

- **Máy mới clone lần đầu:** vì `flows_cred.json` không đưa lên Git, hãy mở node broker `EMQX SmartParking` → tab **Security** và điền lại `${MQTT_USER}` và `${MQTT_PASS}` (để Node-RED đọc từ biến môi trường trong `.env`), rồi bấm **Deploy**.
- **Trước khi commit:** luôn chạy `git status` để chắc chắn `.env`, `flows_cred.json`, `*.crt` và các tệp runtime không bị theo dõi.
