# Tài khoản nội bộ, xác thực và phân quyền

## What

- Quản lý tài khoản nội bộ do quản trị viên cấp, khóa hoặc thu hồi quyền (không cho phép tự đăng ký công khai).
- Phân tách hai vai trò: quản trị viên (toàn quyền cấu hình, tài khoản, bản đồ 2D, thẻ `RFID`, kiểm toán và điều khiển) và nhân viên vận hành (giám sát, điều khiển cổng và đèn, xem lịch sử và hỏi trợ lý).
- Bảo vệ toàn bộ chức năng quản trị và dữ liệu thời gian thực sau đăng nhập (ngoại trừ màn hình công khai chỉ đọc); cho phép thu hồi phiên truy cập ngay khi đăng xuất hoặc khóa tài khoản (không cho phép quản trị viên tự khóa hoặc tự thu hồi phiên đang dùng của chính mình); gắn danh tính người thao tác vào nhật ký lệnh.

## Who

- Quản trị viên, nhân viên vận hành và người xem công khai tại màn hình chỉ đọc.

## Why

- Ngăn truy cập trái phép vào các lệnh tác động trực tiếp xuống phần cứng thật và thu hồi kịp thời quyền truy cập khi thay đổi nhân sự.
