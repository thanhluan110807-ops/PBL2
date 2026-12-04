# Bộ demo có sẵn hồ sơ, hàng chờ và lịch trực

Toàn bộ họ tên, CCCD, sinh hiệu, kết quả và phân công là **dữ liệu hư cấu**.
Lịch trực dùng giờ UTC+7 và có ba tuần mẫu:

- **Tuần trước:** 23–29/11/2026.
- **Tuần này (mở mặc định):** 30/11–06/12/2026.
- **Tuần sau:** 07–13/12/2026.

Các mốc lịch mẫu cố định theo tuần trình diễn ngày 04/12/2026. Lượt khám có
lịch sử riêng, với mốc minh họa chính là **12/11/2026**.
Sinh hiệu chỉ phục vụ luật phân loại mô phỏng trong đồ án.
Các file trong **data/** là bộ làm việc riêng. Bộ gốc ở
`demo/qt-triage/data/demo-day-du/` vẫn được giữ lại, không di chuyển hoặc xóa.

## Mở chương trình và liên kết CSV cố định

Chạy trực tiếp chương trình C++ đã build, không dùng script Python. Trong WSL,
nếu thư mục build của bạn là `build-qt-wsl`, chạy từ gốc repository:

```bash
cmake -S . -B build-qt-wsl -DPBL2_BUILD_QT_DEMO=ON
cmake --build build-qt-wsl --target pbl2_qt_demo --parallel 2
./build-qt-wsl/demo/qt-triage/pbl2_qt_demo --du-lieu-mau
```

`--du-lieu-mau` dùng để chuyển liên kết từ bộ cũ sang các CSV ở ngay
thư mục này. Chương trình nhớ đường dẫn; những lần sau chỉ mở bình thường:

```bash
./build-qt-wsl/demo/qt-triage/pbl2_qt_demo
```

Lần đầu chưa có cấu hình, chương trình tự dùng bộ CSV này. Nếu cấu hình cũ
còn trỏ tới bộ mẫu `demo/qt-triage/data/demo-day-du/` trong cùng checkout,
ứng dụng tự mở mẫu mới khi nâng cấp và giữ nguyên các file cũ. Bạn vẫn có thể
mở lại bộ cũ bằng `--chon-du-lieu`. Các bộ dữ liệu ở vị trí khác tiếp tục
được dùng theo đường dẫn đã lưu.

Patient/Visit tự lưu sau thao tác. Ba file nhân sự và lịch trực được ghi cùng
nhau khi bấm **Lưu thay đổi**. Đóng và mở lại vẫn giữ các thay đổi đã lưu.
Chạy lại `--du-lieu-mau` đọc dữ liệu hiện tại trong thư mục này.
Không chạy đồng thời nhiều chương trình cùng sửa một bộ file.

## Các file

| File | Nội dung |
|---|---|
| [patient.csv](patient.csv) | 16 bệnh nhân, có danh tính đầy đủ và hồ sơ vô danh có nhóm tuổi dự kiến |
| [visit.csv](visit.csv) | 17 lượt khám, lịch sử đánh giá, bác sĩ khám, cận lâm sàng và trạng thái hai hàng chờ |
| [nhan-su.csv](nhan-su.csv) | 12 bác sĩ, 12 điều dưỡng, 2 quản lý và nguyện vọng ca trực |
| [trang-thai-nhan-su.csv](trang-thai-nhan-su.csv) | Điểm đã lưu, các bộ đếm và 4 nhân viên dự phòng |
| [lich-truc.csv](lich-truc.csv) | 23 ca, 67 phân công trong ba tuần |

Ba CSV nhân sự và lịch trực được tự tìm cạnh Patient. File
`nhan-su-lich.csv` trong thư mục này là nguồn cũ được giữ lại để tương thích.
Xem [định dạng và cách khôi phục](../docs/PHAN-B.md#csv-nhân-sự-và-lịch-trực).

## Kịch bản trình diễn gợi ý

1. **Tiếp nhận:** chọn **Điều dưỡng**, ví dụ **DD01**. Có 2 lượt chưa đánh giá, 5 chờ khám lần đầu, 3 chờ quay lại
   và 2 đang khám. LK009 có đủ tuổi; LK010 chưa rõ tên, có hai nhóm dự kiến 13–64 và từ 65 tuổi. Với bộ số đo mô phỏng mạch 80, HA tâm thu 85, nhịp thở 18, SpO₂ 99 và GCS 15, màn hình hiện hai gợi ý 2 và 1. Xác nhận mức 2 với lý do để xem cờ đánh giá lại ngay.
2. **Hàng chờ:** có đủ mức 1–5, hai hàng lần đầu/quay lại. Khi chưa thay đổi
   dữ liệu, thứ tự gọi là **LK001 → LK006 → LK002 → LK003 → LK007 → LK004 →
   LK008 → LK005**. Chọn **Bác sĩ BS01**, bấm **Gọi lượt tiếp theo** và mở
   **Khám** để xử lý lượt trước khi gọi tiếp. Mức 1 đi trước; khi bằng mức thì
   hai hàng luân phiên theo quy tắc hiện có.
3. **Chi tiết:** LK011/LK012 đang khám bởi BS04/BS08; LK013 đang chờ siêu âm
   do BS04 chỉ định. Đổi sang **BS04** để nhập kết quả LK013 và đưa lượt trở lại hàng chờ.
   LK006–LK008 đã có kết quả mô phỏng và đang chờ bác sĩ xem lại.
4. **Hồ sơ/lượt khám:** BN001 có lần trước LK016 và lượt hiện tại LK001;
   BN011 có LK017 đã kết thúc và LK011 đang khám. Tổng cộng có 3 lượt đã kết
   thúc, 1 đã hủy; BN016 chưa có lượt, có thể dùng để demo tiếp nhận hồ sơ cũ.
   Mã tiếp theo lúc chưa thao tác là **BN017** và **LK018**. Khi lọc ngày dùng
   **12/11/2026**; lịch sử trước đó ở 11/11 và 05/11, không tự đổi theo ngày máy.
5. **Nhân sự/ca trực:** chọn **Quản lý → QL01** để xem BS01–BS12 và DD01–DD12, cấp bậc, chuyên khoa,
   điểm mệt mỏi và giờ đã xếp. Có ca sáng **07:00–15:00** và đêm
   **22:00–06:00 hôm sau**, mỗi ca cần 2 bác sĩ, 2 điều dưỡng, 1 trưởng ca.
   Đây là hai khung ca minh họa, không phải lịch phủ đủ 24 giờ mỗi ngày.
6. **Đề xuất lịch:** bấm **Tuần trước** để xem 23–29/11. Đã có 48 phân công
   hiệu lực cho 12 ca thứ Hai–thứ Bảy.
   Hai ca Chủ nhật còn trống. Bấm **Đề xuất lịch trực** để bổ sung **8 phân
   công dự kiến** mà vẫn giữ lịch cũ, rồi chọn dòng và xác nhận. Bộ lập lịch
   kiểm tra giờ nghỉ, ca đêm, giới hạn giờ và mệt mỏi như bình thường.
7. **Thay ca/lưu:** trong tuần **23–29/11**, chọn **PC002** (BS05, CA-001), bấm tìm người thay;
   BS09/BS10 là bác sĩ dự phòng cùng cấp bậc/chuyên khoa, có thể xác nhận thay.
   Mẫu đã có PC-HUY-001 để xem lịch sử hủy. Bấm nút xanh **Lưu thay đổi**.
8. **Ca dài và thiếu người:** mở tuần **30/11–06/12**. CA-015 là ca **12 giờ** đã xác nhận,
   CA-016 là ca **16 giờ** chờ xác nhận, CA-017 là ca **24 giờ** thiếu một
   điều dưỡng, CA-018 là ca đêm chưa xếp người. CA-020 chạy qua ranh giới tuần.
   Sang tuần **07–13/12**, khi xếp CA-021 sáng thứ Hai, BS04 và DD07 chưa đủ
   giờ nghỉ sau CA-020.
9. **Màu mệt mỏi:** trong **Nhân sự**, xem tuần **30/11–06/12**. Bộ mẫu bắt
   đầu ở 0 điểm và tính điểm từ các ca trên lịch. BS09 có **20 giờ đã xếp,
   cao nhất 12 điểm** (xanh). BS11/DD11 có một ca 24 giờ **04–05/12**, đạt
   **38 điểm** (vàng). BS12/DD12 có hai ca 24 giờ **02–03/12** và **04–05/12**,
   nghỉ đủ **24 giờ** ở giữa, đạt **62 điểm** (đỏ) khi ca thứ hai kết thúc.
   Trước mốc đó, cột **Mệt mỏi cao nhất** vẫn hiển thị đỉnh dự báo của tuần,
   còn **Mệt mỏi hiện tại** phản ánh các ca đã kết thúc và thời gian nghỉ
   tính đến lúc xem.

Tuần **23–29/11** có 49 bản ghi phân công gồm **8 dự kiến, 40 đã xác nhận, 1 đã hủy**.
Nhân viên dự phòng là BS09, BS10, DD09, DD10.
Các số lượng và thứ tự trên mô tả dữ liệu ban đầu, sẽ đổi khi bạn thao tác.
