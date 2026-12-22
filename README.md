# PBL2 — An Tâm

Đồ án C++17 mô phỏng hoạt động khoa cấp cứu. Ứng dụng Qt Widgets hỗ trợ tiếp nhận bệnh nhân, phân loại cấp cứu theo 5 mức, quản lý hàng chờ và tra cứu lượt khám. Phần quản lý nhân sự hỗ trợ lập lịch trực, thay ca và theo dõi điểm mệt mỏi.

## Biên dịch và chạy

Cần trình biên dịch hỗ trợ C++17, CMake 3.20 trở lên và Qt 5 hoặc Qt 6 có thành phần Widgets. Chạy các lệnh sau từ thư mục gốc trên Linux hoặc WSL có hỗ trợ giao diện đồ họa.

```sh
cmake -S . -B build
cmake --build build --parallel
./build/demo/qt-triage/pbl2_qt_demo --du-lieu-mau
```

Khi chạy lần đầu, chọn điều dưỡng **DD01** để tiếp nhận và phân loại, bác sĩ **BS01** để gọi lượt khám, hoặc quản lý **QL01** để xem và xếp lịch. Thư mục `data/` có các CSV hư cấu để trình diễn. Ứng dụng tự lưu hồ sơ bệnh nhân và lượt khám sau thao tác. Với nhân sự và lịch trực, bấm **Lưu thay đổi** để ghi dữ liệu. Dùng `--chon-du-lieu` để chọn bộ CSV khác.

Nếu chỉ cần biên dịch thư viện nghiệp vụ, cấu hình CMake với `-DPBL2_BUILD_QT_DEMO=OFF`.

## Mã nguồn

- `include/` và `src/` chứa cấu trúc dữ liệu, mô hình, nghiệp vụ và phần đọc ghi CSV.
- `demo/qt-triage/` chứa điểm chạy và giao diện Qt Widgets.
