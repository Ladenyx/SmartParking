# Cảnh báo đẩy sự cố

## What

- Gửi thông báo đẩy về điện thoại kèm nội dung sự kiện và mốc thời gian cho bốn nhóm sự kiện quan trọng:
  - Thiết bị biên chuyển từ trực tuyến sang mất kết nối.
  - Kẹt thanh chắn tại cổng.
  - Cảm biến ô đỗ mất tín hiệu hoặc lỗi trạng thái chưa xác định (`UNKNOWN`) kéo dài.
  - Thông báo vận hành khẩn cấp do quản trị viên chủ động kích hoạt (như đóng bãi để bảo trì qua trợ lý vận hành).
- Chống gửi trùng lặp và không phát cảnh báo nhầm khi máy chủ khởi động lại gặp trạng thái mất kết nối đã lưu từ trước.

## Who

- Người quản lý bãi đỗ.

## Why

- Phát hiện kịp thời sự cố nghiêm trọng ngoài hiện trường và nắm bắt nhanh tình huống vận hành khẩn cấp mà không gây nhiễu bằng các báo cáo định kỳ.
