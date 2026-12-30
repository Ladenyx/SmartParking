# Nền tảng máy chủ và cầu nối dữ liệu

## What

- Tiếp nhận dữ liệu cảm biến, sự kiện `RFID` và trạng thái sống từ thiết bị biên, đồng thời chuyển lệnh điều khiển từ giao diện quản trị xuống thiết bị kèm theo dõi kết quả phản hồi.
- Kiểm tra tính hợp lệ của dữ liệu đầu vào và bỏ qua bản tin lỗi không ghi đè trạng thái đúng gần nhất.
- Lưu trữ bền vững danh mục ô đỗ, lịch sử sự kiện, nhật ký lệnh, thẻ `RFID`, phiên gửi xe và tài khoản người dùng.
- Tự đồng bộ lại trạng thái thiết bị sau khi khởi động lại; cung cấp giao diện dữ liệu và kênh cập nhật tức thời cho ứng dụng web.

## Where

- Trên máy chủ trung tâm kết nối giữa thiết bị biên, cơ sở dữ liệu và giao diện web.
