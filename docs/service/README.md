# TriageService

`TriageService` điều phối lượt khám trong bộ nhớ trên `PatientRegistry`. Registry
sở hữu Patient và Visit, phải tồn tại lâu hơn service; các con trỏ và tham chiếu
trả ra chỉ được mượn, hết hiệu lực khi Registry bị hủy. Không tạo hai service
cùng quản lý các Visit của một Registry. Mọi thay đổi Visit đã vào hàng phải đi
qua service; sửa trực tiếp qua con trỏ mượn từ Registry có thể làm lệch hàng.
Service kiểm tra mức/trạng thái đã thay đổi trước khi chọn hoặc xem hàng và báo
lỗi khi phát hiện lệch; chưa có chức năng tự phục hồi sau thao tác ngoài service.

## Cách dùng

1. Tạo hoặc tìm Patient qua Registry, sau đó gọi `TiepNhan` với mã Visit, mã
   Patient, thời điểm tiếp nhận và triệu chứng. Registry kiểm tra mã và Visit mở.
2. Điều dưỡng dùng `XacNhanDanhGia` với số đo, mã nhân viên, mức xác nhận và yêu cầu đánh giá lại nếu cần. Lý do chỉ bắt buộc khi có mức gợi ý và mức xác nhận khác mức đó. Lượt đầu vào hàng ngay khi xác nhận. Đánh giá lại giữ thời điểm và thứ tự ban đầu. API tự động `DanhGia` dành cho đầu vào có ngày sinh hoặc duy nhất một nhóm.
3. `LayDanhSachCho` trả danh sách Visit chỉ đọc theo thứ tự dự kiến; xem bao
   nhiêu lần cũng không tiêu thụ lượt ưu tiên. `GoiTiep` nhận mã bác sĩ, chuyển
   Visit được chọn sang đang khám và trả tham chiếu chỉ đọc.
4. `ChuyenCanLamSang`, `QuayLai` (gồm kết quả và thời điểm vào hàng mới),
   `KetThuc`, `Huy` điều phối trạng thái; lỗi được báo bằng `My_stdexcept`.

Mức 1 được gọi trước mức 2, v.v. Trong một hàng và một mức, lượt vào sớm hơn
được gọi trước; cùng thời điểm dùng thứ tự thêm. Khi hai đầu hàng cùng mức,
bắt đầu chọn quay lại rồi luân phiên lần đầu/quay lại ở lần trùng tiếp theo.
Lượt luân phiên dùng chung cho tất cả mức. Lần gọi vì mức khác nhau hoặc chỉ có
một hàng không đổi lượt này; gọi thất bại cũng không đổi.

Thời điểm truyền bằng `std::time_t` theo đơn vị của hệ thống; thông thường là
giây Unix. Đánh giá không được trước tiếp nhận, đánh giá gần nhất hoặc lần vào
hàng hiện tại; quay lại không được trước tiếp nhận hoặc đánh giá gần nhất.
Model chưa lưu thời điểm chuyển cận lâm sàng nên chưa thể kiểm tra toàn bộ thứ
tự thời gian của quá trình khám. Các mốc chờ tối đa vẫn chưa được chốt.

Với nhóm tuổi dự kiến, model lưu nhóm đã dùng vào mỗi đánh giá. Riêng nhóm
1–5 tuổi chọn mức khẩn cấp cao nhất trong nhóm, tương đương ngưỡng HA tâm thu
80 mmHg. Khi có ngày sinh, model dùng tuổi thật tại ngày đánh giá UTC+7.

## Giới hạn hiện tại

- `BacSiXacNhanMuc` dùng lần đo gần nhất để lưu quyết định của bác sĩ khi lượt đang chờ hoặc đang khám có cờ cần đánh giá lại. Ở lượt đang khám, chỉ bác sĩ phụ trách được xác nhận. Với lượt chờ, service cập nhật mức trên hàng hiện tại, giữ thời điểm vào hàng, số thứ tự và danh sách bác sĩ tham gia khám. Lịch sử lưu cả gợi ý và mức xác nhận, lý do, vai trò, thời điểm và mã nhân viên. Thiếu ngày sinh không bắt buộc chờ bác sĩ.
- Hàng chờ phục hồi qua `KhoiPhucHangCho` với mức gần nhất và thứ tự đã lưu. Các ngưỡng trong mô hình phục vụ đồ án mô phỏng.
- Không tính áp lực, xếp lịch hay ghi file. `LayDanhSachCho` tạo bản sao heap để
  dự tính thứ tự; danh sách dài sẽ cần thêm bộ nhớ và thời gian xử lý.

Build theo README gốc; chạy riêng bằng `ctest --test-dir build -R
'^test_triage_(service|allocation)$' --output-on-failure --no-tests=error`.
