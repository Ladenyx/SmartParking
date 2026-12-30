# Danh mục chức năng SmartParking

Thư mục này chỉ chứa các chức năng sản phẩm. Mỗi chức năng nằm trong một thư mục có tiền tố số theo dải chức năng, chứa `description.md`, bổ sung `contract.md` khi có giao thức riêng và `design.md` khi có logic phức tạp; quy ước dùng chung nằm tại [00-conventions.md](./00-conventions.md).

## Dải đánh số

- `00`: quy ước dùng chung, bảng tổng hợp giao thức ([00-conventions.md](./00-conventions.md)) và ghi chú kỹ thuật tạm giữ phần How ([00-tech-notes.md](./00-tech-notes.md)).
- `01-09`: chức năng biên và phần cứng bãi đỗ xe.
- `10-19`: ứng dụng web và nghiệp vụ quản trị.
- `20-29`: tích hợp dịch vụ ngoài và AI.

## Danh mục chức năng

| Mã | Chức năng | Tài liệu |
| --- | --- | --- |
| `01` | Giám sát ô đỗ xe | [description.md](./01-parking-slot-monitoring/description.md) |
| `02` | Điều khiển thanh chắn và an toàn chống kẹp | [description.md](./02-gate-control-and-safety/description.md) |
| `03` | Xác thực ra vào bằng thẻ RFID | [description.md](./03-rfid-access-control/description.md) |
| `04` | Điều khiển chiếu sáng khu vực bãi đỗ | [description.md](./04-area-lighting-control/description.md) |
| `05` | Hiển thị tại chỗ trên màn hình OLED | [description.md](./05-oled-local-display/description.md) |
| `06` | Đèn báo trạng thái bãi xe tại cổng | [description.md](./06-parking-status-indicator/description.md) |
| `10` | Bảng điều khiển thời gian thực và điều khiển từ xa | [description.md](./10-realtime-dashboard-and-control/description.md) |
| `11` | Sơ đồ bãi đỗ trực quan và chỉnh sửa bản đồ 2D | [description.md](./11-interactive-parking-map/description.md) |
| `12` | Quản lý thẻ RFID và phiên gửi xe | [description.md](./12-rfid-card-and-session-management/description.md) |
| `13` | Thống kê, lịch sử sự kiện và nhật ký kiểm toán | [description.md](./13-analytics-history-and-audit-logs/description.md) |
| `14` | Tài khoản nội bộ, xác thực và phân quyền | [description.md](./14-auth-and-rbac/description.md) |
| `20` | Cảnh báo đẩy sự cố | [description.md](./20-push-notifications-ntfy/description.md) |
| `21` | Trợ lý vận hành AI (Operations Agent) | [description.md](./21-ai-operations-agent/description.md) |

## Tài liệu ngoài phạm vi chức năng

- Kiến trúc nền tảng và vận hành (`docs/architecture/`): [edge-runtime.md](../architecture/edge-runtime.md), [backend-core.md](../architecture/backend-core.md), [deployment-and-ci.md](../architecture/deployment-and-ci.md).
- Dịch vụ mô phỏng độc lập (`docs/simulator/`): [description.md](../simulator/description.md).
