# Kế hoạch thay tuổi ước lượng bằng nhóm tuổi dự kiến

Triển khai trực tiếp trong phiên hiện tại với kỹ năng executing-plans.
Thiết kế nằm tại `docs/superpowers/specs/2026-11-29-nhom-tuoi-du-kien-design.md`.

## Ràng buộc chung

C++17, Qt Widgets, các cấu trúc dữ liệu hiện có, tên nghiệp vụ tiếng Việt
không dấu. Người dùng đã yêu cầu commit và push. Theo yêu cầu mới nhất, thực hiện và bàn giao trên nhánh dev.

## Các bước

- [x] Thêm `NhomTuoi.h/.cpp` với enum và hàm chuyển tuổi, tên hiển thị, mã CSV.
- [x] Thay API tuổi ước lượng trong Patient bằng API nhóm tuổi dự kiến.
- [x] Thêm đánh giá theo nhóm trong Visit, giữ cách đọc đánh giá dạng tuổi cũ.
- [x] Patient CSV đọc cột cũ/mới, ghi `NhomTuoiDuKien`. Visit đọc v1/v2/v3,
  ghi v3 và bản ghi `DANHGIA_NHOM` khi đánh giá theo nhóm.
- [x] Qt chọn nhóm trong tiếp nhận và hồ sơ, xem nhóm trong lịch sử đánh giá.
- [x] Cập nhật các lời gọi và dữ liệu mẫu làm việc, tài liệu định dạng hiện tại.
- [x] Build, kiểm thử toàn bộ và rà soát độc lập.

Sau kiểm chứng, commit toàn bộ thay đổi của tính năng và push nhánh dev theo
yêu cầu của người dùng.

## Phạm vi kiểm tra

- Các biên 0/1/5/6/12/13/64/65/150 và nhóm không hợp lệ.
- Sinh hiệu của từng nhóm, biên 70/80 mmHg và ưu tiên tuổi thật khi có ngày sinh.
- Tuổi ước lượng 0 trong file cũ chuyển sang nhóm dưới 1 tuổi, ô rỗng giữ
  trạng thái chưa xác định. Dữ liệu nhóm không hợp lệ phải bị từ chối.
- Lịch sử tuổi cũ và nhóm mới cùng lưu/mở được, hàng chờ được khôi phục.
- Cập nhật nhóm của hồ sơ có lượt khám đang mở, kiểm tra CCCD trùng, ngày sinh
  sai, hủy chỉnh sửa và lưu lại. Cửa sổ hẹp không có cuộn ngang.

## Lệnh kiểm chứng

```sh
cmake -S . -B build-age -DCMAKE_BUILD_TYPE=Debug -DBUILD_TESTING=ON -DPBL2_BUILD_QT_DEMO=ON
cmake --build build-age --parallel 4
ctest --test-dir build-age --output-on-failure --no-tests=error
```

Môi trường này dùng bản CMake trong `.pbl2-tools` và Qt dev trong thư mục công
cụ người dùng. Cấu hình Qt qua `CMAKE_PREFIX_PATH`, không thêm phụ thuộc vào repo.

## Kết quả kiểm chứng

Build Debug với Qt5 đạt. CTest đạt 30/30, gồm thử hồ sơ vô danh bổ sung ngày
sinh, bảo toàn tên đã biết, chọn nhóm và lưu/mở lại lịch sử. Bộ dữ liệu mẫu
đọc/ghi lại giữ 16 Patient, 17 Visit và 8 lượt chờ. Rà soát độc lập đã được
thực hiện; các lỗi hồ sơ tìm được đã có kiểm thử tái hiện và được sửa.
