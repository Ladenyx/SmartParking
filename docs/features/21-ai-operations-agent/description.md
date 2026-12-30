# Trợ lý vận hành AI (Operations Agent)

## What

- Nhóm đọc (điều tra và chẩn đoán tự chạy theo quyền tài khoản):
  - Điều tra sự cố đa nguồn theo câu hỏi tiếng Việt (đối chiếu lịch sử ô đỗ, hai cổng `IN`/`OUT`, phiên thẻ `RFID`, nhật ký lệnh và tình trạng kết nối thiết bị).
  - Giám sát sức khỏe cảm biến và phần cứng (như phát hiện ô đỗ có cảm biến chập chờn).
  - Đối soát bất thường nghiệp vụ (như phiên gửi xe treo kéo dài).
  - Tổng hợp báo cáo và giao ca theo câu hỏi tự do.
- Nhóm ghi (thao tác hàng loạt và chuỗi nghiệp vụ nhiều bước; bắt buộc trả bản xem trước liệt kê rõ các bản ghi sẽ thay đổi và chờ người dùng xác nhận trước khi chạy):
  - Ô đỗ và bản đồ 2D: đặt hoặc gỡ chế độ bảo trì hàng loạt cho nhiều ô theo danh sách hoặc khu vực; thêm hàng loạt ô mới kèm tự động sắp xếp lại bố cục khu vực để xem trước bản đồ.
  - Thẻ `RFID` và phiên gửi xe: xử lý mất thẻ (khóa thẻ, đóng phiên đang mở và đồng bộ danh sách thẻ xuống thiết bị biên); dọn dẹp phiên treo hàng loạt; nhập hoặc khóa thẻ hàng loạt.
  - Điều khiển vận hành ngoài nhóm an toàn vật lý và quản trị khẩn cấp: chuyển chế độ đèn chiếu sáng hoặc đèn báo cổng kèm gửi thông báo đẩy (như khi đóng bãi bảo trì); thu hồi khẩn cấp quyền truy cập tài khoản (chỉ quản trị viên, không tự thu hồi phiên đang dùng của chính mình).
- Ràng buộc an toàn và phân quyền: không cho phép thao tác ảnh hưởng trực tiếp an toàn vật lý như đóng thanh chắn; kế thừa chặt phân quyền của tài khoản đang đăng nhập (không vượt quyền nhân viên vận hành để chạy tác vụ quản trị); ghi nhận dấu vết hành động có nguồn trợ lý vào nhật ký kiểm toán; báo lỗi rõ ràng khi dịch vụ AI tạm thời không sẵn sàng.

## Who

- Quản trị viên và nhân viên vận hành.

## Why

- Giải quyết ba nhóm việc mà màn hình giám sát tĩnh xử lý chậm (điều tra dữ liệu đa nguồn, thao tác hàng loạt và chuỗi nghiệp vụ nhiều bước), đồng thời giữ chặt phân quyền, xác nhận của con người và an toàn phần cứng.
