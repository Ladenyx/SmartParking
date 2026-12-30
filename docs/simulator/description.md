# Giả lập tại tầng đọc cảm biến

## What

- Tạo thế giới bãi đỗ ảo khép kín (chu kỳ ngày đêm, hai cổng `IN` và `OUT`, hàng đợi nhiều xe theo mật độ, hai nhóm xe cư dân và vãng lai kèm xác suất quay đầu khi bãi đầy hoặc chờ lâu) để cấp dữ liệu ở tầng đọc cảm biến và nhận ngược phản hồi điều khiển từ chính logic firmware thật.
- Tách bạch hoàn toàn giữa chế độ chạy phần cứng thật 100% và chế độ mô phỏng 100%, không trộn lẫn cảm biến thật với giả.
- Hỗ trợ ba chế độ điều khiển (bot tự vận hành, bắn sự cố chủ đích và ép giá trị từng cảm biến) cùng khả năng tái hiện chính xác cùng một phiên kiểm thử.

## Where

- Chạy như một dịch vụ độc lập trên máy tính, tách hoàn toàn khỏi vi điều khiển; firmware sản xuất trên thiết bị thật không chứa mã giả lập.

## Who

- Người phát triển và người trình diễn kiểm thử toàn bộ hệ thống khi chưa lắp đủ phần cứng.

## Why

- Kiểm chứng nguyên vẹn logic lọc nhiễu, chống kẹp và giao tiếp của firmware thật trong vòng lặp sống động mà không làm phình mã nguồn thiết bị biên.
