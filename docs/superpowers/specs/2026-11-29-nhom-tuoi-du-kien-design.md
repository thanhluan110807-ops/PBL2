# Nhóm tuổi dự kiến

Người dùng yêu cầu thay tuổi ước lượng bằng nhóm tuổi dự kiến cho bệnh nhân
chưa biết ngày sinh, đồng thời yêu cầu kiểm tra, commit và push. Người dùng
đã duyệt quy tắc lấy mức khẩn cấp cao nhất trong nhóm 1–5 tuổi.

## Hành vi đã chốt

- Chọn một trong năm nhóm dưới 1, 1–5, 6–12, 13–64 và từ 65 tuổi.
- Tiếp nhận cho phép chưa xác định nhóm. Đánh giá cần ngày sinh hoặc nhóm.
- Có ngày sinh thì tính tuổi thật tại thời điểm đánh giá theo ngày UTC+7.
- Chỉ biết nhóm thì dùng ngưỡng của nhóm. Nhóm 1–5 lấy mức khẩn cấp cao nhất
  trong nhóm, tương đương ngưỡng HA tâm thu 80 mmHg theo luật hiện tại.
- Mỗi đánh giá lưu nhóm hoặc tuổi thật đã sử dụng, để lịch sử giải thích được
  kết quả khi hồ sơ được bổ sung hoặc cập nhật về sau.

## Lựa chọn triển khai

Dùng enum nhóm tuổi trong Patient và constructor riêng cho đánh giá theo nhóm.
Giao diện Qt Widgets chọn nhóm tại tiếp nhận và cập nhật hồ sơ. Lưu nhóm trực
tiếp giúp mô hình thể hiện đúng thông tin đã biết. Một số trẻ 1–5 tuổi có thể
được xếp khẩn cấp cao hơn so với khi biết tuổi thật.

Đọc Patient CSV cũ và chuyển tuổi số thành nhóm tương ứng là quyết định tương
thích của người triển khai. File ghi mới dùng cột `NhomTuoiDuKien`. Visit ghi
v3 với `DANHGIA_NHOM`, đọc v1/v2/v3. Đánh giá dạng tuổi trong file cũ giữ tuổi,
nguồn tuổi và kết quả. Dữ liệu mẫu làm việc tại `data/` dùng định dạng mới.

C++17, nghiệp vụ độc lập Qt, DSA và cơ chế lưu phiên hiện có được sử dụng cho
thay đổi này. Quy tắc phục vụ mô hình mô phỏng của đồ án.
