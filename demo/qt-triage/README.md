# An Tâm — giao diện Qt nối code lõi

Ba mục **Nhân sự**, **Ca trực** và **Lịch và thay ca** trong phiên **Quản lý**
dùng chung dữ liệu nhân sự và lịch trực. Trong **Nhân sự**, chọn nhóm
**Bác sĩ** hoặc **Điều dưỡng**, rồi chọn một dòng để xem các lần khám đã tham
gia hoặc các lần đánh giá sinh hiệu có ghi mã điều dưỡng đó. Màn hình lịch sử
mở được chi tiết lần khám ở chế độ chỉ đọc. Vùng chi tiết hiển thị thông tin
người, ca hoặc phân công được chọn. Khi tìm người thay, hệ thống xét toàn bộ
nhân sự, lọc theo cấp bậc, chuyên môn và điều kiện của ca. Danh sách hiện tên
kèm mã nhân viên. Phần này tự nạp ba CSV nhân sự và lịch
trực cạnh Patient CSV. Khi mở nguồn gộp cũ, ứng dụng tự chuyển và giữ lại file
gốc. Nút **Lưu thay đổi** màu xanh lưu đồng bộ cả bộ. Nút lưu được bật khi có thay đổi; ghi lỗi
giữ dữ liệu để lưu lại, còn nguồn có sẵn bị lỗi đọc sẽ chặn lưu đè.
Phần này lưu khi bấm nút, còn Patient/Visit tự lưu sau mỗi thay đổi.
Trạng thái lưu hồ sơ được tóm tắt ở thanh đầu;
không hiển thị đường dẫn file và ghi chú kỹ thuật ở cuối trang.

Demo Qt Widgets/QSS dùng trực tiếp `PatientRegistry`, `TriageService`,
`VisitSearchService`, `PatientFileManager`, `VisitFileManager` và `SessionFileManager`. Nghiệp vụ và DSA vẫn độc lập Qt.

## Build và chạy

Cần CMake >= 3.20, compiler C++17 và Qt Widgets development kit (Qt 5 hoặc 6).
Dùng kit phù hợp compiler trên Windows (MSVC hoặc MinGW).

```bash
cmake -S . -B build-qt-demo -DPBL2_BUILD_QT_DEMO=ON -DBUILD_TESTING=ON -DCMAKE_BUILD_TYPE=Debug
cmake --build build-qt-demo --parallel 2
ctest --test-dir build-qt-demo --output-on-failure --no-tests=error
./build-qt-demo/demo/qt-triage/pbl2_qt_demo
```

Nếu CMake chưa tìm thấy Qt, thêm `-DCMAKE_PREFIX_PATH=<thu-muc-kit-Qt>` khi
configure. Python chỉ cần khi `BUILD_TESTING=ON`. Để chạy test không có desktop,
CTest đã đặt `QT_QPA_PLATFORM=offscreen` cho các test widget.

## Demo với dữ liệu có sẵn

Lần mở đầu tiên sẽ tự tìm bộ CSV mẫu. Nếu đang liên kết một bộ khác, có thể
chuyển sang bộ mẫu bằng lệnh sau trong WSL:

```bash
./build-qt-wsl/demo/qt-triage/pbl2_qt_demo --du-lieu-mau
```

Tự mở 16 hồ sơ, 17 lượt khám (8 đang chờ), 12 bác sĩ, 12 điều dưỡng và 23 ca
qua ba tuần. Lần sau mở chương trình bình thường sẽ dùng lại bộ đã liên kết
và giữ các thay đổi đã lưu. Xem
[bộ CSV trong data/ và kịch bản trình diễn](../../data/README.md) để biết chi tiết.

## Chọn vai trò

Khi mở An Tâm, chọn **Điều dưỡng**, **Bác sĩ** hoặc **Quản lý**. Điều dưỡng và
bác sĩ nhập mã nhân viên hoặc chọn từ danh sách của vai trò đó. Quản lý nhập
mã quản lý, ví dụ `QL01` trên bộ dữ liệu cũ hoặc bộ rỗng. Nếu bộ dữ liệu chưa
có nhân sự, vào **Quản lý → Nhân sự** để thêm hoặc nạp mẫu rồi lưu. Nút **Đổi vai trò**
ở thanh đầu chuyển vai trò ngay trong cùng phiên. Nếu quản lý còn thay đổi,
ứng dụng yêu cầu lưu hoặc hủy chuyển vai trò.

- **Điều dưỡng:** Tiếp nhận, Hàng chờ (chỉ xem), Lượt khám, Hồ sơ bệnh nhân và Lịch trực.
- **Bác sĩ:** Hàng chờ, Khám, Lượt khám, Hồ sơ bệnh nhân và Lịch trực.
- **Quản lý:** Lượt khám và Hồ sơ bệnh nhân (chỉ xem), Nhân sự, Ca trực, Lịch và thay ca.

**Lịch trực** của bác sĩ và điều dưỡng chỉ hiển thị phân công còn hiệu lực của
nhân viên đang chọn trong tuần lưu cùng bộ dữ liệu. Đây là chế độ mô phỏng
bằng cách chọn vai trò và mã người dùng. Khi xác nhận phân công hoặc thay ca,
ứng dụng ghi mã quản lý vào cột **Người xác nhận**. Bấm **Lưu thay đổi** để
giữ mã đó cùng lịch trực khi mở lại.

Ứng dụng tự tìm `nhan-su.csv`, `trang-thai-nhan-su.csv` và `lich-truc.csv`
cạnh Patient. Bộ cũ tự được chuyển ở lần mở đầu. Các tình huống minh họa
về ca 12/16/24 giờ, thiếu người và mệt mỏi nằm trong
[bộ dữ liệu mẫu](../../data/README.md).

## Luồng dùng thử

1. Khởi động: tự dùng bộ file đã nhớ, hoặc bộ CSV mẫu nếu chưa có cấu hình.
   Chạy `--chon-du-lieu` để chọn CSV khác hoặc bấm **Bắt đầu rỗng**. Có file hư cấu
   [patients.csv](data/patients.csv) đúng lược đồ v1. CSV lỗi sẽ báo lỗi và giữ
   hộp thoại để chọn lại; đóng hộp thoại thì thoát. Có thể chọn thêm Visit CSV để khôi phục lần khám/hàng chờ. Nếu chưa có Visit, tạo visit.csv cạnh Patient. Lần sau tự mở lại bộ đã chọn. Không nạp lại CSV giữa phiên.
2. Tiếp nhận: hệ thống tự cấp mã Patient mới dạng BN001 và mã Visit dạng LK001; hoặc tìm tên/CCCD/mã rồi chọn
   hồ sơ cũ. Chỉ khi chọn **Chọn hồ sơ đã có** mới hiện tìm kiếm và danh sách
   bệnh nhân. Chọn người sẽ điền thông tin đã có vào ô xám chỉ đọc; ô trắng
   cho phép bổ sung mục còn thiếu. Phần bổ sung được lưu vào cùng hồ sơ khi
   tiếp nhận, không thay mã hay ghi đè dữ liệu đã có. Mã lượt khám và triệu
   chứng nhập riêng cho lần mới. Chữ nội dung 18px, tiêu đề 24px.
   Hồ sơ cùng tên không tự gộp. Mã hoặc CCCD trùng bị từ chối; mỗi Patient chỉ
   có một Visit đang mở. Patient mới có thể chưa rõ tên/tuổi.
3. Điều dưỡng mở chi tiết lượt ở **Tiếp nhận**, nhập sinh hiệu, đối chiếu gợi ý và bấm **Xác nhận mức**. Chỉ bắt buộc ghi lý do khi chọn khác mức gợi ý của hệ thống. Nếu chưa có mức gợi ý chung, điều dưỡng tự chọn mức. Hai nhóm dự kiến hiển thị hai kết quả riêng. Có thể đánh dấu yêu cầu xem lại khi cần. Dấu hiệu nguy cấp chung hiển thị cảnh báo xử trí ngay.
4. Gọi khám: chọn vai trò **Bác sĩ**, vào **Hàng chờ** và bấm **Gọi lượt tiếp theo**.
   Tab **Khám** hiện bệnh nhân vừa gọi. Xử lý lượt đang khám trước khi gọi lượt
   khác. Bộ lọc chỉ ảnh hưởng hiển thị. Mức cao hơn luôn đi trước; khi hai đầu
   hàng cùng mức, luân phiên quay lại/lần đầu, lần hòa đầu tiên ưu tiên quay lại.
5. Chi tiết: bác sĩ phụ trách có thể chỉ định cận lâm sàng, ghi kết quả và
   đưa Visit vào hàng quay lại. Khi bác sĩ xác nhận kết thúc lượt đang khám,
   **Chi tiết lần khám** hiển thị giờ kết thúc theo UTC+7. Lượt cũ thiếu mốc
   này hiển thị **Chưa ghi nhận**.
   Điều dưỡng có thể đánh giá lại và hủy lượt đang chờ từ trang **Lượt khám**. Lịch sử đánh giá, bác sĩ
   tham gia và cận lâm sàng đọc từ Visit thật. Thông tin được xếp thành từng
   dòng nhãn/giá trị từ trên xuống; nội dung dài cuộn trong hộp thoại.
6. Tra cứu trong tab **Lượt khám**: ô tìm trong danh sách hỗ trợ tên/mã/CCCD
   không phân biệt hoa/thường và dấu. Có thể nhập một phần mã lần khám, ví dụ
   `023` để tìm `LK023`. Kết quả cập nhật khi gõ và kết hợp với từ khóa,
   ngày tiếp nhận UTC+7 và trạng thái. Patient chưa khám nằm trong **Hồ sơ bệnh nhân**.
7. Hồ sơ: mặc định xem từng dòng **Họ tên: …**, **CCCD: …**, ngày sinh, giới
   tính, nhóm máu, dị ứng, tiền sử và các Visit liên kết. Giá trị chưa biết để
   trống. Điều dưỡng bấm **Bổ sung / cập nhật thông tin** để nhập tên, giới tính,
   ngày sinh, CCCD. **Hủy chỉnh sửa** trở lại phần xem; **Lưu thay đổi** cập
   nhật qua Registry, giữ nguyên mã, dữ liệu y tế và lịch sử. Lưu thành công
   trở lại phần xem thông tin mới. Hồ sơ và chi tiết lần khám dùng chữ nội
   dung 18px, tiêu đề 24px (tăng khoảng 30% so với trước).

## Bộ dữ liệu kiểm tra mở rộng

Dùng [patient.csv](data/patient.csv) gồm 30 hồ sơ hư cấu và làm theo
[kịch bản kiểm tra](data/README.md) để thử tra cứu, 5 mức triage, luân phiên
hai hàng, cận lâm sàng, bổ sung danh tính và các tình huống bị từ chối.

## Giới hạn hiện tại

- Tự ghi vào đúng file Patient/Visit đã chọn sau mỗi thay đổi. Không cần nút
  lưu riêng. Có bản gốc và các bản dự phòng trong `<patient-path>.pbl2/`.
- Mở lại tự dùng bộ file gần nhất; nếu bị dừng giữa hai lần ghi, tự hoàn tất
  từ bản chụp đầy đủ. Ghi lỗi giữ RAM, tạm chặn thay đổi, tự thử lại mỗi 3 giây;
  không đóng cửa sổ khi chưa ghi được. [Chi tiết](../../docs/repository/visit-files.md).
- Chưa tính áp lực hàng đợi.
- Chưa có cảnh báo chờ quá giờ, đồng hồ mô phỏng, mẫu 3:1.
  Thời gian là giờ hệ thống; màn hình hiển thị UTC+7. Cột **Tiếp nhận** không
  phải thời gian vào hàng (API chưa trả thời điểm vào hàng).
- Khi tiếp nhận lại, có thể điền thông tin còn thiếu, gồm dị ứng, tiền sử và
  nhóm tuổi dự kiến. Các mục đã có giữ nguyên; chưa có chức năng sửa tự do dữ
  liệu y tế đã ghi. Màn hình hồ sơ vẫn cho cập nhật danh tính qua Registry.
- `model/DemoTriageService.*`, `model/DemoSeed.cpp`, `tests/test_demo_state.cpp`
  và `tests/check_rule_parity.py` được giữ làm tham khảo lịch sử, không thuộc
  target demo hoặc bộ kiểm thử hiện tại.

## Nhóm tuổi dự kiến

Có thể bỏ trống tuổi, chọn một nhóm, hoặc ghi hai nhóm liền kề khi chưa rõ. Ngày sinh luôn được ưu tiên. Nếu gợi ý khác nhau, lượt đã xác nhận vẫn vào hàng, có cờ đánh giá lại. Khi hai gợi ý xung đột có mức 1, hoặc mức xác nhận thấp khẩn cấp hơn gợi ý mức 1, cờ yêu cầu đánh giá lại ngay. Đây là quy tắc hiển thị của mô phỏng.

Đầu trang **Hàng chờ** có danh sách lượt cần chú ý trên toàn hàng, kể cả khi đang lọc. Chọn một lượt để mở chi tiết. Điều dưỡng dùng **Lượt khám** để ghi đánh giá mới khi còn chờ. Nút **Xác nhận mức phân loại** chỉ hiện khi lượt có cờ cần đánh giá lại. Với lượt đang khám, bác sĩ phụ trách thực hiện thao tác này. Bác sĩ xem sinh hiệu đã ghi và các gợi ý lúc đo, chọn mức rồi bấm **Xác nhận mức**. Ghi chú tùy chọn. Quyết định của bác sĩ giải quyết cờ do hai nhóm tuổi khác mức. Mức 1 vẫn hiện cảnh báo xử trí ngay. Lượt chờ giữ luồng và thứ tự khi cùng mức. Lịch sử hiển thị riêng thời điểm đo và thời điểm xác nhận.

Nhóm 1–5 tuổi lấy mức khẩn cấp cao nhất theo các tuổi trong nhóm, tương đương
ngưỡng HA tâm thu 80 mmHg với công thức hiện tại. Các nhóm còn lại dùng bộ
ngưỡng hiện có. Tuổi ước lượng trong Patient CSV cũ được đổi sang nhóm khi
đọc; đánh giá lịch sử cũ giữ tuổi số và kết quả. File mới ghi Patient có cột
`NhomTuoiDuKien`, `NhomTuoiThuHai` và Visit v8. Xem định dạng trong `docs/repository/visit-files.md`.

Khi đánh giá sinh hiệu, điều dưỡng ghi tâm thu và có thể bổ sung tâm trương nếu đã đo được. Bác sĩ thấy cả hai chỉ số trong hộp xác nhận mức và lịch sử. Lần đo thiếu tâm trương hiển thị **Chưa ghi nhận**. Tiêu chí huyết áp dùng để gợi ý mức là tâm thu.

## Mã nguồn và kiểm thử

- `ui/DemoWindow.h/.cpp`: bố cục, điều hướng, bảng/thẻ, lọc và gọi tiếp.
- `ui/DemoRoles.cpp`: chọn/đổi vai trò, lịch cá nhân và bệnh nhân đang khám.
- `ui/DemoDialogs.cpp`: tiếp nhận, đánh giá, chi tiết, danh tính, cận lâm sàng.
- `ui/DemoStartup.h/.cpp`: chọn Patient/Visit CSV hoặc Registry rỗng trước khi tạo service.
- `ui/DemoStyle.h/.cpp`: QSS, icon, nhãn trạng thái và thời gian.
- `main.cpp`: sở hữu Registry bằng con trỏ, tạo service/cửa sổ sau Registry
  và hủy chúng trước khi delete Registry.
- `tests/test_demo_widgets.cpp`: thao tác Qt thật kết hợp kiểm tra Registry;
  lưu ảnh rộng/hẹp tại thư mục chạy test.
- `tests/test_demo_startup.cpp`: chọn rỗng, CSV hợp lệ/lỗi, hủy chọn file/thoát.
- `tests/test_patient_detail_widgets.cpp`: xem/sửa/hủy hồ sơ, dữ liệu trống,
  ngày sai/CCCD trùng, lưu và đọc lại, bố cục/cỡ chữ rộng-hẹp và lịch sử khám.
- `tests/test_reception_widgets.cpp`: tạo mới/chọn hồ sơ cũ, tự điền/khóa ô,
  bổ sung phần thiếu, kiểm tra trùng/đang khám, hủy và lưu/đọc lại đúng hồ sơ.
- `tests/test_demo_persistence.cpp`: tự ghi sau thao tác GUI, đọc lại, ghi lỗi,
  tự thử lại và chặn đóng khi chưa ghi được.

Bộ dev Qt cục bộ dùng trong workspace không thuộc repository. Hướng dẫn build
trên áp dụng với Qt development kit đã cài của người chạy.

Muốn chọn bộ dữ liệu khác lúc khởi động, chạy:

```bash
./build-qt-demo/demo/qt-triage/pbl2_qt_demo --chon-du-lieu
```

Khi bắt đầu rỗng, chọn nơi đặt hai file một lần. Chương trình cập nhật trực tiếp
hai file đó về sau; các file mẫu đã chọn cũng sẽ được cập nhật, bản gốc được
sao lưu trước. Muốn giữ file mẫu trong Git sạch, sao chép mẫu ra thư mục thử rồi
chọn bản sao. Không sửa CSV bên ngoài khi ứng dụng đang chạy.

Sau khi hợp nhất dev/work, Visit ghi CSV v2 để giữ thời điểm/vai trò bác sĩ, vẫn đọc được v1. Xem [định dạng Visit](../../docs/repository/visit-files.md).

## Tự động cấp mã khi tiếp nhận

Hồ sơ mới nhận mã BN001, BN002...; mỗi lần khám mới nhận LK001, LK002...
Hồ sơ cũ giữ nguyên mã. Hai ô mã chỉ đọc; mã được cấp lúc bấm tiếp nhận.
Registry tìm số lớn nhất trong từng dãy hiện có, kể cả Visit đã đóng/hủy;
sau khi nạp CSV hoặc mở lại ứng dụng, tiếp tục từ dữ liệu đó. API nhập mã
trực tiếp vẫn dùng cho nạp file và các tích hợp cũ. Mã khác định dạng được giữ nguyên.
Mã chỉ duy nhất trong bộ dữ liệu hiện tại: phục hồi bản sao cũ hoặc xóa lịch sử
có thể khiến mã từng cấp trong phần dữ liệu đã mất được dùng lại. Không có bộ đếm ngoài file.
