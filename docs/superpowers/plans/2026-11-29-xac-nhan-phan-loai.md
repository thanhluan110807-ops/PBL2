# Triển khai xác nhận phân loại

1. Kiểm thử nhận bệnh nhân thiếu tuổi, lưu hai nhóm liền kề, so sánh hai kết quả và từ chối xác nhận sai mà vẫn giữ nguyên hàng chờ.
2. Bổ sung kết quả từng nhóm và quyết định của nhân viên vào lịch sử Visit; dùng chung quy tắc cho gợi ý trên màn hình và lúc lưu.
3. Mở rộng CSV Patient và Visit, kiểm thử đọc dữ liệu cũ và khôi phục đúng mức, cờ, lý do, người đánh giá và FIFO.
4. Bổ sung nhập nhóm thứ hai, xác nhận, cảnh báo và tái đánh giá vào luồng Qt hiện có. Kiểm tra vai trò và chạy toàn bộ CTest Qt.
