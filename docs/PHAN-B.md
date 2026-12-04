# Bản đồ file phần B

Giữ nguyên tên class và cấu trúc dự án; chú thích đầu file ghi **Phần B — Chức năng chính** để nhận diện. File `.h` khai báo cách sử dụng; `.cpp` cài đặt cách xử lý.

| Thư mục | Chức năng chính |
|---|---|
| `include/model/`, `src/model/` | Mô hình nhân viên, ca, phân công; chi tiết xem README của thư mục |
| `include/repository/`, `src/repository/` | Registry trong RAM và FileManager đọc/ghi dữ liệu |
| `include/service/`, `src/service/` | Xếp lịch, tìm người thay và tính mệt mỏi |
| `include/dsa/` | DSA tự viết dùng chung; B phụ trách HashTable/LinkedList |
| `demo/qt-triage/ui/AdminPanel.*` | GUI nhân sự/lịch, tự nạp dữ liệu liên kết và nút lưu chung |
| `demo/qt-triage/ui/StaffPresenter.*` | Định dạng thông tin nhân sự trên GUI |
| `tests/service/test_file_io.cpp` | Kiểm tra định dạng file, lỗi và bảo toàn file cũ |
| `tests/service/test_schedule_uml.cpp`, `test_admin.cpp` | Kiểm tra lịch, phân công và snapshot |
| `tests/model/test_staff*.cpp` | Kiểm tra mô hình nhân viên và đối chiếu UML |
| `tests/dsa/test_admin_containers.cpp` | Kiểm tra DSA phục vụ nhân sự |
| `demo/qt-triage/tests/test_admin_widgets.cpp` | Kiểm tra thao tác nhân sự/lịch/file qua Qt |
| `docs/PHAN-B.md` | Hướng dẫn học, đối chiếu UML và giới hạn triển khai |

## Riêng phần file theo UML

| Module | Chức năng chính | Dữ liệu |
|---|---|---|
| `StaffFileManager` | Đọc/lưu nhân viên ↔ `StaffRegistry` | `PBL2_STAFF 3`, đọc được bản 1/2/3 |
| `ScheduleFileManager` | Đọc/lưu lịch ↔ `ScheduleRegistry` | `PBL2_SCHEDULE 2`, đọc được bản 1/2 |
| `AdminFileManager` | Lưu/nạp đồng bộ cho GUI, bổ trợ tích hợp | Ba CSV bản 1. API file gộp hỗ trợ `PBL2_ADMIN` bản 1 đến 6. |

`PatientFileManager` thuộc điểm phối hợp hồ sơ bệnh nhân, không được tự nhận là đã hoàn thành trong phần B. Không khôi phục `staff.h`, `Staff.cpp`, `DocFile.h`, `DocFile.cpp` cũ.

## Lưu và nạp dữ liệu trên giao diện

Khi mở, chương trình ưu tiên ba CSV cạnh Patient. Nếu chỉ có
`nhan-su-lich.csv` cũ hoặc dữ liệu cũ trong thư mục ứng dụng, chương trình tự
tách tại chỗ. Nút **Lưu thay đổi** lưu đồng bộ ba file đã liên kết. Nút được
bật khi dữ liệu thay đổi. Ghi lỗi giữ thay đổi trong RAM để lưu lại. Nếu bộ
đã liên kết không đọc được, ứng dụng báo lỗi và chặn chỉnh sửa/lưu đè. Đóng
ứng dụng khi có thay đổi chưa lưu vẫn có cảnh báo.

Các nút **Lưu/Mở file**, **Xuất/Mở file nhân viên** và **Xuất/Mở file lịch riêng** đã được bỏ khỏi giao diện. Các API của `StaffFileManager`, `ScheduleFileManager`, `AdminPanel::LuuNhanSu/NapNhanSu` vẫn phục vụ code và kiểm thử. Khi nạp nhân viên qua API, chương trình kiểm tra liên kết giữa nhân viên, ca và phân công trước khi thay dữ liệu. Nếu có lỗi, dữ liệu hiện tại được giữ nguyên. Xuất riêng nhân viên không được coi là đã lưu toàn bộ snapshot.

## Vì sao đọc vào dữ liệu tạm?

Nếu đọc thẳng vào registry đang dùng, lỗi ở dòng cuối có thể để lại dữ liệu nửa cũ, nửa mới. Quy trình là **mở → kiểm tra header/version → đọc từng dòng → kiểm tra liên kết → thay registry sau khi thành công**. `unique_ptr` tự thu hồi dữ liệu tạm khi lỗi; `std::quoted` giữ được tên có khoảng trắng/dấu nháy. Đây là RAII và an toàn ngoại lệ, không phải backtracking.

Lỗi parse được ghi số dòng vật lý (header là dòng 1) và đường dẫn file. Lỗi liên kết PC trong file lịch ghi dòng PC gốc dù kiểm tra sau khi đọc hết file. Lỗi kiểm tra toàn snapshot có thể báo vị trí cuối file. File trắng giữa các bản ghi được bỏ qua; dòng khác trắng sau END bị từ chối. Lưu ra file tạm cùng thư mục rồi thay thế sau khi ghi/đóng thành công để bảo toàn file cũ khi ghi lỗi.

Mỗi API đọc file cần đúng loại header tương ứng. Các file nhân viên/lịch riêng vẫn dùng định dạng văn bản cũ; snapshot chung `AdminFileManager` hỗ trợ thêm CSV bên dưới. Không bỏ qua bản ghi lỗi. Tệp dùng UTF-8; ca dùng thời điểm Unix, giờ Việt Nam UTC+7. Các module tương ứng hai lớp StaffFileManager và ScheduleFileManager trong UML.

## Dự báo mệt mỏi theo lịch

Ở **Nhân sự**, chọn tuần để xem điểm cao nhất của bác sĩ và điều dưỡng trong
tuần đó. Màu xanh dành cho điểm dưới 30, vàng từ 30 đến dưới 60, đỏ từ 60.
Chọn một nhân viên để xem thêm điểm dự báo cuối tuần.

Mục **Mệt mỏi hiện tại** trong hồ sơ tính đến giờ hệ thống và tự cập nhật mỗi
phút. Điểm này dùng các ca đã xác nhận, cộng điểm tại giờ kết thúc trên lịch
và giảm 0,5 điểm cho mỗi giờ nghỉ sau đó, xuống tối thiểu 0.

Dự báo bắt đầu với điểm nhân viên đang lưu. Mỗi ca theo thứ tự thời gian cộng
điểm khi kết thúc. Từ sau ca đầu tiên trong dữ liệu, mỗi giờ trống theo lịch
giảm 0,5 điểm, tối thiểu bằng 0. Ca dự kiến và ca đã xác nhận được tính, kể cả
ca tuần trước. Phân công đã hủy được bỏ qua. Điểm dự báo dùng để theo dõi lịch
và các ngưỡng màu dùng để cảnh báo.

## CSV nhân sự và lịch trực

`AdminFileManager::DocBoCsv` và `LuuBoCsv` dùng ba CSV UTF-8 cùng thư mục.
Mỗi file có dòng tiêu đề kèm phiên bản `1` và kết thúc bằng `END`.

| File | Tiêu đề | Bản ghi |
|---|---|---|
| `nhan-su.csv` | `PBL2_NHAN_SU` | `QL` gồm mã quản lý và tên. `NV` gồm loại nhân viên, mã, tên, cấp bậc, kinh nghiệm, điểm nền, chuyên khoa, giờ mong muốn đầu/cuối, mong cuối tuần, nội trú, giới tính, cờ có ngày sinh, ngày/tháng/năm sinh. |
| `trang-thai-nhan-su.csv` | `PBL2_TRANG_THAI_NHAN_SU` | `TT` gồm mã nhân viên, điểm đã lưu, giờ làm tuần, số ca đêm và cuối tuần trong tháng, cờ vừa trực đêm, cờ sàng lọc, giờ sàng lọc, cờ dùng đồng hồ, giờ bắt đầu và mốc đồng hồ. |
| `lich-truc.csv` | `PBL2_LICH_TRUC` | Tiêu đề có thêm ngày thứ Hai của tuần mở đầu. Dữ liệu gồm `CA` và `PC` với các cột như định dạng gộp bên dưới. |

Mỗi `NV` phải có một `TT` cùng mã. Khi mở, ứng dụng ưu tiên bộ ba CSV. Bộ
còn thiếu file sẽ báo lỗi. Nếu chỉ có file cũ, ứng dụng tự chuyển sang ba CSV
và giữ file cũ. Điểm hiện tại hiển thị được tính từ giờ trên lịch và đồng hồ.

Khi lưu, ứng dụng ghi ba bản mới vào thư mục `.pbl2-nhan-su-lich`, sau đó
ghi `pending.csv` rồi lần lượt thay các file chính. Nếu bị dừng giữa chừng,
lần mở sau kiểm tra và ghi lại đủ ba file từ bản đã chuẩn bị.

### Định dạng gộp cũ

`AdminFileManager` đọc/ghi đường dẫn có đuôi `.csv` bằng CSV UTF-8; các đường dẫn
`.pbl2`/`.txt` dùng định dạng văn bản. Dòng đầu của CSV mới là
`PBL2_ADMIN_CSV,2,YYYY-MM-DD`, ngày phải là thứ Hai. Mỗi dòng có loại và các
cột riêng, dùng quy tắc ngoặc kép như CSV Patient/Visit, không gói dòng văn bản
cũ vào một ô. Dòng `END` kết thúc file; dữ liệu sau đó bị từ chối.

| Loại | Các cột sau loại |
|---|---|
| `QL` | mã quản lý, họ tên |
| `NV` | loại nhân viên, mã, họ tên, cấp bậc, kinh nghiệm, điểm nền, chuyên khoa, giờ mong muốn đầu/cuối, mong cuối tuần, điểm hiện tại, giờ làm tuần, số ca đêm/cuối tuần tháng, vừa trực đêm, nội trú, đang sàng lọc, giờ sàng lọc liên tục, giới tính, có ngày sinh, ngày/tháng/năm sinh, theo đồng hồ, bắt đầu sàng lọc, mốc đồng hồ |
| `CA` | mã ca, bắt đầu/kết thúc Unix giây, số bác sĩ, số điều dưỡng, cần trưởng ca |
| `PC` | mã phân công, mã nhân viên, mã ca, vai trò, trạng thái, cột giờ bắt đầu cũ (ghi `0`), lý do hủy, mã quản lý xác nhận |

Trạng thái phân công gồm `0` (Dự kiến), `1` (Đã xác nhận) và `3` (Đã hủy).
Khi đọc dữ liệu cũ, chương trình chuyển trạng thái `2` (Đang trực) thành `1`.

Ứng dụng bỏ qua các dòng dự phòng `DP` khi mở dữ liệu cũ và bỏ các dòng này khỏi file khi lưu lại.

Snapshot có ca của nhiều tuần dùng `PBL2_ADMIN_CSV,3,YYYY-MM-DD` hoặc
`PBL2_ADMIN 6 YYYY-MM-DD` với cùng các cột. Tuần của ca được xác định theo
ngày bắt đầu (UTC+7). Mốc thứ Hai trong tiêu đề là tuần mở ban đầu. Giới hạn
32 ca và 512 bản ghi phân công tính riêng cho từng tuần.

CSV v1 và snapshot văn bản cũ vẫn đọc được. Khi mở dữ liệu cũ, ứng dụng cung
cấp quản lý mẫu `QL01` để chọn vai trò. Mã người xác nhận của phân công cũ vẫn
để trống. Nếu cần thêm quản lý vào CSV v2, có thể thêm dòng `QL,QL02,Tên quản lý`
với mã riêng trước `END` khi ứng dụng đã đóng. Lần lưu tiếp theo ghi theo định
dạng mới, nên cần bản ứng dụng hỗ trợ định dạng này để đọc lại.

Các enum/cờ lưu bằng số như snapshot v4; bộ đọc kiểm tra giới hạn,
liên kết, giờ nghỉ, mệt mỏi và tính hợp lệ của phân công. CSV thiếu cột, có giá
trị sai hoặc bị cắt ngang sẽ báo lỗi, không thay dữ liệu đang dùng. Lưu CSV
vẫn ghi file tạm rồi thay file đích sau khi ghi/đóng thành công.

Kiểm thử Linux sau bổ sung: **17/17** khi bật Qt; **14/14** core với ASan/UBSan. Chưa kiểm thử Windows.
