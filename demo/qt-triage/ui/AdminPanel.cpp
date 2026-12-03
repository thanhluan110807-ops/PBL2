#include <QtGlobal>

#include "model/BacSi.h"
#include "model/DieuDuong.h"
#include "model/ShiftAssignment.h"
#include "ui/AdminPanel.h"
#include "ui/StaffPresenter.h"
#include "ui/DemoStyle.h"
#include "service/SchedulerService.h"
#include "repository/ScheduleRegistry.h"
#include "repository/StaffFileManager.h"
#include <QInputDialog>
#include <QTimeZone>
#include "util/My_stdexcept.h"
#include <QCheckBox>
#include <QCloseEvent>
#include <QComboBox>
#include <QDateEdit>
#include <QDateTime>
#include <QDoubleSpinBox>
#include <QFileInfo>
#include <QDir>
#include <QStandardPaths>
#include <QStringList>
#include <QKeySequence>
#include <QFormLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QSpinBox>
#include <QScrollArea>
#include <QTableWidget>
#include <QStackedWidget>
#include <QTabWidget>
#include <QTabBar>
#include <QTimeEdit>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFrame>
#include <QGridLayout>
#include <QResizeEvent>
#include <exception>
#include <string>
#include <functional>
#include <utility>

namespace {
const Shift* TimCa(const Schedule& Lich, const std::string& Ma) {
    for (int I=0; I<Lich.CacCa.KichThuoc(); ++I)
        if (Lich.CacCa[I].LayMaCaTruc()==Ma) return &Lich.CacCa[I];
    return nullptr;
}

// Mã dùng để liên kết phân công; bỏ qua các mã đã có trong dữ liệu cũ.
QString TaoMaCa(const Schedule& Lich) {
    for (int So = 1; ; ++So) {
        const QString Ma = QString("CA-%1").arg(So, 3, 10, QLatin1Char('0'));
        if (!TimCa(Lich, Ma.toStdString())) return Ma;
    }
}

std::unique_ptr<ScheduleRegistry> TaoRegistry(const AdminData& D) {
    auto R=std::make_unique<ScheduleRegistry>();
    for (int I=0; I<D.Lich.CacCa.KichThuoc(); ++I) R->ThemCaTruc(D.Lich.CacCa[I]);
    for (int I=0; I<D.Lich.PhanCong.KichThuoc(); ++I) R->ThemPhanCong(D.Lich.PhanCong[I],*D.NhanSu);
    return R;
}
Schedule ChupLich(const ScheduleRegistry& R) {
    Schedule L;
    for (int I=0; I<R.SoCa(); ++I) L.CacCa.ThemCuoi(R.LayCa(I));
    for (int I=0; I<R.SoPhanCong(); ++I) L.PhanCong.ThemCuoi(R.LayPhanCong(I));
    return L;
}
bool CoLichSu(const Schedule& L) {
    for (int I=0; I<L.PhanCong.KichThuoc(); ++I)
        if (L.PhanCong[I].LayTrangThai()!=AssignmentStatus::DuKien) return true;
    return false;
}
Shift GanNgay(const Shift& C, const std::string& Tuan) {
    const auto Ngay=QDate::fromString(QString::fromStdString(Tuan),Qt::ISODate);
    const auto Moc=QDateTime(Ngay,QTime(0,0),QTimeZone(7*3600)).toSecsSinceEpoch();
    return Shift::TuThoiDiem(C.LayMaCaTruc(),Moc+C.LayPhutBatDau()*60,Moc+C.LayPhutKetThuc()*60,C.SoBacSi,C.SoDieuDuong,C.CanTruongCa);
}
QPushButton* Nut(QLayout* Cot, const QString& Ten, const char* Ma) {
    auto* N = new QPushButton(Ten); N->setObjectName(Ma);
    N->setCursor(Qt::PointingHandCursor); N->setMinimumHeight(40);
    Cot->addWidget(N); return N;
}
QTableWidget* Bang(QVBoxLayout* Cot, const QStringList& CotTen, const char* Ma) {
    auto* B = new QTableWidget(0, CotTen.size()); B->setObjectName(Ma);
    B->setHorizontalHeaderLabels(CotTen);
    B->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
    B->horizontalHeader()->setMinimumSectionSize(80);
    B->verticalHeader()->hide();
    B->setHorizontalScrollMode(QAbstractItemView::ScrollPerPixel);
    B->setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    B->setSelectionBehavior(QAbstractItemView::SelectRows); B->setSelectionMode(QAbstractItemView::SingleSelection);
    B->setEditTriggers(QAbstractItemView::NoEditTriggers);
    B->setMinimumHeight(120); Cot->addWidget(B,1); return B;
}
void O(QTableWidget* B, int Hang, int Cot, const QString& S) { B->setItem(Hang,Cot,new QTableWidgetItem(S)); }
QString ThoiDiem(std::time_t T) {
    return QDateTime::fromSecsSinceEpoch(T,QTimeZone(7*3600)).toString("dd/MM/yyyy HH:mm");
}
QString VaiTro(AssignmentRole V) {
    return V == AssignmentRole::TruongCa ? "Trưởng ca" : V == AssignmentRole::BacSi ? "Bác sĩ" : "Điều dưỡng";
}
QString NguoiXacNhan(const ShiftAssignment& PhanCong) {
    if (PhanCong.LayTrangThai() == AssignmentStatus::DuKien) return "—";
    const auto& Ma = PhanCong.LayMaQuanLyXacNhan();
    return Ma.empty() ? QString("Chưa ghi nhận") : QString::fromStdString(Ma);
}

void GiuTrangThai(const NhanVienYTe* Cu, NhanVienYTe& Moi) {
    if (!Cu) return;
    Moi.KhoiPhucTrangThai({Cu->LayDiemMetMoi(),Cu->LayGioLamTuan(),Cu->LaySoCaDemThang(),Cu->LaySoCaCuoiTuanThang(),Cu->DaVuaTrucDem()});
    if (Cu->CoNgaySinh()) Moi.CapNhatThongTinCaNhan(Moi.LayHoTen(),Cu->LayGioiTinh(),Cu->LayNgaySinh());
    else Moi.CapNhatThongTinCaNhan(Moi.LayHoTen(),Cu->LayGioiTinh());
    if (Cu->LayLoaiNhanVien()==StaffType::DieuDuong && Moi.LayLoaiNhanVien()==StaffType::DieuDuong) {
        const auto& DD=static_cast<const DieuDuong&>(*Cu);
        auto& MoiDD=static_cast<DieuDuong&>(Moi);
        MoiDD.KhoiPhucSangLoc(DD.DangSangLoc(),DD.LayGioSangLocLienTuc(),DD.DangTheoDongHo(),DD.LayBatDauSangLoc(),DD.LayMocDongHo());
    }
}

}
AdminPanel::AdminPanel(QWidget* Cha, const QString& TepMacDinh, bool TrongTrangChinh,
                       std::function<void(const NhanVienYTe&)> MoLichSu)
    : QDialog(Cha), TrongTrangChinh(TrongTrangChinh), DuongDan(TepMacDinh), MoLichSu(std::move(MoLichSu)) {
    if (DuongDan.isEmpty())
        DuongDan=QDir(QStandardPaths::writableLocation(QStandardPaths::AppDataLocation)).filePath("nhan-su-lich.pbl2");
    if (TrongTrangChinh) setWindowFlags(Qt::Widget);
    setWindowTitle("Nhân sự và lịch trực · Phần B"); setObjectName("adminPanel"); resize(1050,760);
    setStyleSheet(DemoUi::Qss() + QString::fromUtf8(R"(
QDialog#adminPanel { background:#F6F5FA; }
QLabel[adminCount="true"] { font-size:25px; font-weight:700; color:#593AB8; }
QLabel[adminDetail="true"] { background:#F5F4F8; border-radius:9px; padding:12px; }
QLabel#adminNextStep { color:#514B61; background:#EEE9FD; border-radius:9px; padding:10px; }
QLabel#adminMessage { color:#514B61; padding:6px; }
QLabel#adminFileStatus { color:#514B61; padding:6px; }
QPushButton#adminSave { color:white; background:#15803D; border:2px solid #15803D; font-weight:600; min-width:150px; }
QPushButton#adminSave:hover { background:#166534; border-color:#166534; }
QPushButton#adminSave:pressed { background:#14532D; border-color:#14532D; }
QPushButton#adminSave:focus { border-color:#052E16; }
QPushButton#adminSave:disabled { color:#686571; background:#ECEBF0; border-color:#ECEBF0; }
QTabWidget::pane { border:1px solid #ECEBF0; border-radius:10px; background:#FDFCFE; }
QTabBar::tab { padding:10px 14px; min-width:105px; margin-right:3px; color:#514B61; background:#F7F5FA; border:1px solid #ECEBF0; border-top-left-radius:7px; border-top-right-radius:7px; }
QTabBar::tab:last { min-width:170px; }
QTabBar::tab:selected { color:#593AB8; background:#FDFCFE; border-bottom:3px solid #6A47EB; font-weight:600; }
QDateEdit:focus, QTimeEdit:focus, QSpinBox:focus, QDoubleSpinBox:focus, QCheckBox:focus, QTableWidget:focus { border:2px solid #7050F2; }
)") );
    auto* Cot = new QVBoxLayout(this);
    Cot->setSpacing(12); Cot->setContentsMargins(20,18,20,16);
    auto* TieuDeTrang = new QBoxLayout(QBoxLayout::LeftToRight);
    BoCucTieuDe = TieuDeTrang;
    Cot->addLayout(TieuDeTrang);
    TieuDe = new QLabel("Nhân sự và lịch trực"); TieuDe->setObjectName("adminTitle"); TieuDe->setProperty("role","title");
    TieuDeTrang->addWidget(TieuDe);
    TieuDeTrang->addStretch();
    auto* TongQuanChung = new QWidget;
    auto* CotTongQuan = new QVBoxLayout(TongQuanChung);
    CotTongQuan->setContentsMargins(0,0,0,0);
    Cot->addWidget(TongQuanChung);
    auto* MoTa = new QLabel("Lập lịch theo tuần · nghỉ giữa ca 12 giờ, sau ca đêm 24 giờ · tối đa 48 giờ/tuần.\n"
                           "Điểm mệt mỏi là mô phỏng. Bấm Lưu thay đổi sau khi cập nhật nhân sự hoặc lịch trực.");
    MoTa->setWordWrap(true); CotTongQuan->addWidget(MoTa);
    auto* TongQuan = new QHBoxLayout; CotTongQuan->addLayout(TongQuan);
    auto ThemSo = [TongQuan](const char* Ma, const QString& Ten) {
        auto* Khung = new QFrame; Khung->setObjectName("card");
        auto* NoiDung = new QVBoxLayout(Khung); NoiDung->setContentsMargins(14,10,14,10);
        auto* So = new QLabel("0"); So->setObjectName(Ma); So->setProperty("adminCount",true);
        NoiDung->addWidget(So); NoiDung->addWidget(new QLabel(Ten)); TongQuan->addWidget(Khung,1);
        return So;
    };
    SoNhanSu=ThemSo("adminStaffCount","Nhân viên");
    SoCa=ThemSo("adminShiftCount","Ca trực");
    SoPhanCong=ThemSo("adminAssignmentCount","Chờ xác nhận");
    BuocTiep = new QLabel; BuocTiep->setObjectName("adminNextStep"); BuocTiep->setWordWrap(true); CotTongQuan->addWidget(BuocTiep);
    QBoxLayout* CongCu = TrongTrangChinh ? TieuDeTrang : new QHBoxLayout;
    if (!TrongTrangChinh) Cot->addLayout(CongCu);
    ChonTuan = new QWidget;
    auto* Hang = new QHBoxLayout(ChonTuan);
    Hang->setContentsMargins(0,0,0,0);
    Hang->addWidget(new QLabel("Tuần bắt đầu (thứ Hai)"));
    CongCu->addWidget(ChonTuan);
    Tuan = new QDateEdit; Tuan->setObjectName("adminWeek"); Tuan->setCalendarPopup(true);
    Tuan->setDate(QDate::fromString(QString::fromStdString(DuLieu.TuanBatDau),Qt::ISODate));
    Hang->addWidget(Tuan);
    connect(Tuan,&QDateEdit::dateChanged,this,[this](QDate Ngay) {
        if (Ngay.dayOfWeek() != 1) { BaoLoi("Hay chon ngay thu Hai"); return; }
        if (CoLichSu(DuLieu.Lich)) {
            BaoLoi("Khong doi tuan khi da co lich su phan cong");
            Tuan->blockSignals(true); Tuan->setDate(QDate::fromString(QString::fromStdString(DuLieu.TuanBatDau),Qt::ISODate)); Tuan->blockSignals(false); return;
        }
        for (int I=0; I<DuLieu.Lich.CacCa.KichThuoc(); ++I)
            DuLieu.Lich.CacCa[I]=GanNgay(DuLieu.Lich.CacCa[I],Ngay.toString(Qt::ISODate).toStdString());
        DuLieu.TuanBatDau = Ngay.toString(Qt::ISODate).toStdString(); DaSua = true; LamMoi();
    });
    NutNapMau = Nut(CongCu,"Nạp mẫu nhân sự + ca","adminSeed");
    connect(NutNapMau,&QPushButton::clicked,this,[this] { NapMau(); });
    if (!TrongTrangChinh) CongCu->addStretch();
    if (TrongTrangChinh) {
        TongQuanChung->hide();
        CacTrang = new QStackedWidget;
        CacTrang->setObjectName("adminPages");
        Cot->addWidget(CacTrang,1);
    } else {
        CacTab = new QTabWidget;
        CacTab->setObjectName("adminTabs");
        Cot->addWidget(CacTab,1);
    }
    TaoNhanSu(); TaoCa(); TaoLich();
    ThongBao = new QLabel; ThongBao->setObjectName("adminMessage"); ThongBao->setWordWrap(true); Cot->addWidget(ThongBao);
    auto* Tep = new QHBoxLayout; Cot->addLayout(Tep);
    TrangThaiTep = new QLabel; TrangThaiTep->setObjectName("adminFileStatus"); TrangThaiTep->setWordWrap(true);
    Tep->addWidget(TrangThaiTep,1);
    NutLuu = Nut(Tep,"Lưu thay đổi","adminSave");
    NutLuu->setShortcut(QKeySequence::Save);
    NutLuu->setToolTip("Lưu thay đổi nhân sự và lịch trực (Ctrl+S)");
    auto* Dong = Nut(Tep,"Đóng","adminClose");
    if (TrongTrangChinh) Dong->hide();
    connect(NutLuu,&QPushButton::clicked,this,[this] { LuuTep(DuongDan); });
    connect(Dong,&QPushButton::clicked,this,&AdminPanel::close);
    LamMoi();
    if (QFileInfo::exists(DuongDan) && !NapTep(DuongDan)) {

        LoiTepLienKet=true; LamMoi();
        ThongBao->setText("Không tải được dữ liệu đã liên kết. Kiểm tra file dữ liệu rồi mở lại ứng dụng.\n" + ThongBao->text());
    }
}
void AdminPanel::ThemTrang(QWidget* NoiDung, const QString& Ten) {

    auto* Cuon = new QScrollArea;
    Cuon->setWidgetResizable(true);
    Cuon->setWidget(NoiDung);
    Cuon->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    if (CacTrang) CacTrang->addWidget(Cuon);
    else CacTab->addTab(Cuon,Ten);
}

void AdminPanel::ChonTrang(int ChiSo, const QString& Ten) {
    CacTrang->setCurrentIndex(ChiSo);
    TieuDe->setText(Ten);
    ChonTuan->setVisible(ChiSo != 0);
    NutNapMau->setVisible(ChiSo == 0);
}

void AdminPanel::DatMaQuanLy(const std::string& Ma) {
    MaQuanLyHienTai = DuLieu.TimQuanLy(Ma) ? Ma : std::string{};
}

void AdminPanel::TaoNhanSu() {
    auto* W = new QWidget;
    BoCucNhanSu = new QBoxLayout(QBoxLayout::TopToBottom,W);
    KhungNhapNhanSu = new QWidget;
    auto* BieuMau = new QVBoxLayout(KhungNhapNhanSu);
    BieuMau->setContentsMargins(0,0,0,0);
    auto* DanhSach = new QVBoxLayout;
    BoCucNhanSu->addWidget(KhungNhapNhanSu,2);
    BoCucNhanSu->addLayout(DanhSach,3);
    NhomNhanSu = new QTabBar;
    NhomNhanSu->setObjectName("staffGroups");
    NhomNhanSu->setAccessibleName("Nhóm nhân sự");
    NhomNhanSu->setExpanding(false);
    NhomNhanSu->addTab("Bác sĩ");
    NhomNhanSu->addTab("Điều dưỡng");
    auto* HangNhomNhanSu = new QHBoxLayout;
    HangNhomNhanSu->addWidget(NhomNhanSu,1);
    auto* DoiDuPhong = Nut(HangNhomNhanSu,"Đổi dự phòng","staffToggleStandby");
    DoiDuPhong->setMinimumHeight(0);
    DoiDuPhong->setStyleSheet("QPushButton { min-height:20px; padding:4px 10px; }");
    DoiDuPhong->setToolTip("Thêm hoặc bỏ nhân viên đã chọn khỏi danh sách dự phòng.");
    DoiDuPhong->setEnabled(false);
    connect(DoiDuPhong,&QPushButton::clicked,this,&AdminPanel::DoiTrangThaiDuPhong);
    DanhSach->addLayout(HangNhomNhanSu);
    TimNhanSu = new QLineEdit;
    TimNhanSu->setObjectName("staffSearchEmployee");
    TimNhanSu->setPlaceholderText("Tìm nhân viên theo tên (có dấu hoặc không dấu)");
    TimNhanSu->setAccessibleName("Tìm nhân viên theo tên");
    auto* HangTimNhanSu = new QHBoxLayout;
    HangTimNhanSu->addWidget(TimNhanSu,1);
    DanhSach->addLayout(HangTimNhanSu);
    auto* TruongNhap = new QWidget;
    auto* F = new QFormLayout(TruongNhap); BieuMauNhanSu=F;
    F->setFieldGrowthPolicy(QFormLayout::AllNonFixedFieldsGrow);
    if (TrongTrangChinh) {
        F->setVerticalSpacing(4);
        TruongNhap->setStyleSheet("QLineEdit, QComboBox { min-height: 20px; padding: 4px 8px; }");
    }
    F->setRowWrapPolicy(QFormLayout::WrapLongRows);
    BieuMau->addWidget(TruongNhap);
    auto ThemMuc=[F](const QString& Ten) {
        auto* NhanMuc=new QLabel(Ten); NhanMuc->setProperty("role","section"); F->addRow(NhanMuc);
    };
    if (!TrongTrangChinh) ThemMuc("Thông tin cơ bản");
    MaNV = new QLineEdit; MaNV->setObjectName("staffId"); F->addRow("Mã nhân viên",MaNV);
    TenNV = new QLineEdit; TenNV->setObjectName("staffName"); F->addRow("Họ tên",TenNV);
    if (!TrongTrangChinh) ThemMuc("Chuyên môn và sức tải");
    LoaiNV = new QComboBox; LoaiNV->addItems({"Bác sĩ","Điều dưỡng"}); LoaiNV->setObjectName("staffType"); F->addRow("Loại",LoaiNV);
    CapNV = new QComboBox; CapNV->setObjectName("staffRank"); F->addRow("Cấp bậc",CapNV);
    auto CapNhatCap = [this] {
        CapNV->clear();
        if (LoaiNV->currentIndex() == 0) {
            CapNV->addItem("Bác sĩ nội trú",2); CapNV->addItem("Bác sĩ chính",3); CapNV->addItem("Trưởng khoa",4);
        } else { CapNV->addItem("Điều dưỡng trẻ",0); CapNV->addItem("Điều dưỡng chính",1); }
        ChuyenKhoa->setEnabled(LoaiNV->currentIndex() == 0);
    };
    KinhNghiem = new QSpinBox; KinhNghiem->setRange(0,80); F->addRow("Năm kinh nghiệm",KinhNghiem);
    ChuyenKhoa = new QLineEdit; ChuyenKhoa->setObjectName("staffSpecialty"); F->addRow("Chuyên khoa",ChuyenKhoa);
    DiemNen = new QDoubleSpinBox; DiemNen->setRange(0,10000); F->addRow("Điểm mệt mỏi nền",DiemNen);
    connect(LoaiNV,qOverload<int>(&QComboBox::currentIndexChanged),this,[CapNhatCap](int) { CapNhatCap(); }); CapNhatCap();
    if (!TrongTrangChinh) ThemMuc("Nguyện vọng và dự phòng");
    GioMongDau = new QSpinBox; GioMongDau->setRange(0,23); GioMongDau->setValue(7);
    GioMongCuoi = new QSpinBox; GioMongCuoi->setRange(0,23); GioMongCuoi->setValue(15);
    MongCuoiTuan = new QCheckBox("Ưu tiên ca cuối tuần");
    auto* GioMongMuon = new QHBoxLayout;
    GioMongMuon->addWidget(GioMongDau);
    GioMongMuon->addWidget(new QLabel("đến"));
    GioMongMuon->addWidget(GioMongCuoi);
    F->addRow("Giờ trực mong muốn",GioMongMuon);
    F->addRow(MongCuoiTuan);
    DangKyDuPhong = new QCheckBox("Đăng ký vào danh sách dự phòng"); DangKyDuPhong->setChecked(true); F->addRow(DangKyDuPhong);
    auto* ThaoTacBieuMau = new QHBoxLayout; BieuMau->addLayout(ThaoTacBieuMau);
    auto* Them = Nut(ThaoTacBieuMau,"Thêm vào danh sách","staffAdd");
    Them->setProperty("primary",true);
    connect(Them,&QPushButton::clicked,this,[this] { ThemNhanSu(); });
    auto* ThaoTacDanhSach = new QHBoxLayout; DanhSach->addLayout(ThaoTacDanhSach);
    auto* MoThem = Nut(ThaoTacDanhSach,"Thêm nhân viên","staffOpenAdd");
    MoThem->setProperty("primary",true);
    auto* Sua = Nut(ThaoTacDanhSach,"Sửa nhân viên","staffEditSelect");
    Sua->setToolTip("Mở biểu mẫu của nhân viên đã chọn.");
    auto* CapNhat = Nut(ThaoTacBieuMau,"Cập nhật theo mã","staffUpdate");
    CapNhat->setProperty("primary",true);
    auto* Huy = Nut(ThaoTacBieuMau,"Hủy","staffCancel");
    connect(Huy,&QPushButton::clicked,this,[this] { KhungNhapNhanSu->hide(); });
    connect(MoThem,&QPushButton::clicked,this,[this, Them, CapNhat] {
        if (Them->isVisible()) {
            MaNV->setFocus();
            return;
        }

        MaNV->clear();
        MaNV->setReadOnly(false);
        TenNV->clear();
        LoaiNV->setCurrentIndex(NhomNhanSu->currentIndex());
        LoaiNV->setEnabled(true);
        CapNV->setCurrentIndex(0);
        KinhNghiem->setValue(0);
        ChuyenKhoa->clear();
        DiemNen->setValue(0);
        GioMongDau->setValue(7);
        GioMongCuoi->setValue(15);
        MongCuoiTuan->setChecked(false);
        DangKyDuPhong->setChecked(true);
        DangKyDuPhong->show();
        Them->show();
        CapNhat->hide();
        KhungNhapNhanSu->show();
        MaNV->setFocus();
    });
    BieuMau->addStretch();
    auto* Xoa = Nut(ThaoTacDanhSach,"Xóa nhân viên","staffDelete");
    Xoa->setToolTip("Xóa nhân viên có thể cần xếp lại lịch.");
    connect(CapNhat,&QPushButton::clicked,this,[this] { ThemNhanSu(true); });
    connect(Sua,&QPushButton::clicked,this,[this, Them, CapNhat] {
        const auto* NhanVien = NhanVienDangChon();
        if (!NhanVien) { BaoLoi("Hay chon nhan vien"); return; }
        const auto& N = *NhanVien;
        DangKyDuPhong->hide();
        MaNV->setText(QString::fromStdString(N.LayMaDinhDanh()));
        MaNV->setReadOnly(true);
        TenNV->setText(QString::fromStdString(N.LayHoTen()));
        LoaiNV->setCurrentIndex(N.LayLoaiNhanVien()==StaffType::BacSi ? 0 : 1);
        LoaiNV->setEnabled(false);
        CapNV->setCurrentIndex(CapNV->findData(static_cast<int>(N.LayCapBac())));
        GioMongDau->setValue(N.LayCaMongMuon().GioBatDau);
        GioMongCuoi->setValue(N.LayCaMongMuon().GioKetThuc);
        MongCuoiTuan->setChecked(N.LayCaMongMuon().MongMuonCuoiTuan);
        KinhNghiem->setValue(N.LaySoNamKinhNghiem()); DiemNen->setValue(N.LayDiemMetMoiNen());
        ChuyenKhoa->setText(N.LayLoaiNhanVien()==StaffType::BacSi ? QString::fromStdString(static_cast<const BacSi&>(N).LayChuyenKhoa()) : "");
        Them->hide();
        CapNhat->show();
        KhungNhapNhanSu->show();
        TenNV->setFocus();
    });
    connect(Xoa,&QPushButton::clicked,this,[this] {
        const auto* NhanVien = NhanVienDangChon();
        if (!NhanVien) { BaoLoi("Hay chon nhan vien"); return; }
        if (CoLichSu(DuLieu.Lich)) { BaoLoi("Khong xoa nhan su khi da co lich su phan cong"); return; }
        const auto Ma = NhanVien->LayMaDinhDanh();
        if (QMessageBox::question(this,"Xóa nhân viên", "Xóa " + QString::fromStdString(Ma) + " và xóa phân công hiện tại?",QMessageBox::Yes|QMessageBox::No,QMessageBox::No)!=QMessageBox::Yes) return;
        DuLieu.NhanSu->Xoa(Ma); DuLieu.DuPhong.Xoa(Ma); DuLieu.Lich.PhanCong.XoaHet(); DaSua=true; LamMoi();
        ThongBao->setText("Đã xóa nhân viên. Hãy xếp lại lịch.");
    });
    BangNhanSu = Bang(DanhSach,{"Mã","Họ tên","Giờ đã xếp","Điểm dự kiến","Dự phòng"},"staffTable");
    BangNhanSu->horizontalHeader()->setSectionResizeMode(1,QHeaderView::Stretch);
    auto* NutLichSu = Nut(HangTimNhanSu,"Lần khám đã tham gia","staffHistory");
    NutLichSu->setVisible(static_cast<bool>(MoLichSu));
    NutLichSu->setEnabled(false);
    if (MoLichSu) {
        connect(NutLichSu,&QPushButton::clicked,this,[this] {
            if (const auto* NhanVien = NhanVienDangChon()) MoLichSu(*NhanVien);
        });
    }
    ChiTietNhanSu = new QLabel("Chọn nhân viên để xem thông tin và nguyện vọng.");
    ChiTietNhanSu->setObjectName("adminStaffDetail"); ChiTietNhanSu->setProperty("adminDetail",true);
    ChiTietNhanSu->setWordWrap(true); DanhSach->addWidget(ChiTietNhanSu);
    connect(BangNhanSu,&QTableWidget::currentCellChanged,this,[this, NutLichSu, DoiDuPhong] {
        const auto* NhanVien = NhanVienDangChon();
        NutLichSu->setEnabled(NhanVien != nullptr);
        DoiDuPhong->setEnabled(NhanVien != nullptr);
        if (NhanVien) {
            const auto& N = *NhanVien;
            const auto& M = N.LayCaMongMuon();
            ChiTietNhanSu->setText(StaffPresenter::MoTa(N) + QString("\nNguyện vọng: %1:00–%2:00 · %3 (ưu tiên mềm)")
                .arg(M.GioBatDau,2,10,QChar('0')).arg(M.GioKetThuc,2,10,QChar('0'))
                .arg(M.MongMuonCuoiTuan?"ưu tiên cuối tuần":"ưu tiên ngày thường"));
        } else ChiTietNhanSu->setText("Chọn nhân viên để xem thông tin và nguyện vọng.");
    });
    auto* KhungSangLoc = new QWidget;
    auto* HangSL = new QHBoxLayout(KhungSangLoc);
    HangSL->setContentsMargins(0,0,0,0);
    DanhSach->addWidget(KhungSangLoc);
    KhungSangLoc->hide();
    connect(TimNhanSu,&QLineEdit::textChanged,this,&AdminPanel::LamMoiNhanSu);
    connect(NhomNhanSu,&QTabBar::currentChanged,this,[this, NutLichSu, KhungSangLoc](int Nhom) {
        KhungNhapNhanSu->hide();
        KhungSangLoc->setVisible(Nhom == 1);
        NutLichSu->setText(Nhom == 1 ? "Lịch sử đánh giá sinh hiệu" : "Lần khám đã tham gia");
        LamMoiNhanSu();
    });
    auto* BatDau=Nut(HangSL,"Bắt đầu sàng lọc","staffTriageStart");
    auto* CapGio=Nut(HangSL,"Cập nhật giờ","staffTriageRefresh");
    CapGio->setToolTip("Cập nhật thời gian sàng lọc và cảnh báo.");
    auto* KetThuc=Nut(HangSL,"Kết thúc sàng lọc","staffTriageEnd");
    connect(BatDau,&QPushButton::clicked,this,[this] { CapNhatSangLoc(0); });
    connect(CapGio,&QPushButton::clicked,this,[this] { CapNhatSangLoc(1); });
    connect(KetThuc,&QPushButton::clicked,this,[this] { CapNhatSangLoc(2); });
    KhungNhapNhanSu->hide();
    ThemTrang(W,"Nhân sự");
}
void AdminPanel::TaoCa() {
    auto* W = new QWidget;
    BoCucCa = new QBoxLayout(QBoxLayout::TopToBottom,W);
    KhungNhapCa = new QWidget;
    auto* BieuMau = new QVBoxLayout(KhungNhapCa);
    BieuMau->setContentsMargins(0,0,0,0);
    auto* DanhSach = new QVBoxLayout;
    BoCucCa->addWidget(KhungNhapCa,1);
    BoCucCa->addLayout(DanhSach,2);
    auto* F = new QFormLayout; BieuMauCa=F; BieuMau->addLayout(F);
    auto* MoTaCa=new QLabel("Tạo ca theo nhu cầu của bệnh viện. Nếu giờ kết thúc sớm hơn giờ bắt đầu, ca kéo dài sang ngày hôm sau.");
    MoTaCa->setWordWrap(true); BieuMau->insertWidget(0,MoTaCa);
    MaCa = new QLineEdit; MaCa->setObjectName("shiftId"); MaCa->setReadOnly(true);
    MaCa->setToolTip("Mã ca được tạo tự động và không trùng với ca đã có.");
    F->addRow("Mã ca (tự động)",MaCa);
    NgayCa = new QComboBox; NgayCa->setObjectName("shiftDay");
    NgayCa->addItems({"Thứ Hai","Thứ Ba","Thứ Tư","Thứ Năm","Thứ Sáu","Thứ Bảy","Chủ nhật"});
    F->addRow("Ngày bắt đầu",NgayCa);
    GioDau = new QTimeEdit(QTime(7,0)); GioCuoi = new QTimeEdit(QTime(15,0));
    F->addRow("Giờ bắt đầu",GioDau); F->addRow("Giờ kết thúc",GioCuoi);
    SoBS = new QSpinBox; SoBS->setRange(0,10); SoBS->setValue(1); F->addRow("Số bác sĩ",SoBS);
    SoDD = new QSpinBox; SoDD->setRange(0,10); SoDD->setValue(1); F->addRow("Số điều dưỡng",SoDD);
    TruongCa = new QCheckBox("Cần một bác sĩ chính/trưởng khoa làm trưởng ca"); TruongCa->setChecked(true); F->addRow(TruongCa);
    auto* ThaoTacBieuMau = new QHBoxLayout; BieuMau->addLayout(ThaoTacBieuMau);
    auto* Them = Nut(ThaoTacBieuMau,"Thêm vào danh sách","shiftAdd");
    Them->setProperty("primary",true);
    Them->setToolTip("Thêm ca có thể cần xếp lại lịch.");
    connect(Them,&QPushButton::clicked,this,[this] { ThemCa(); });
    auto* Huy = Nut(ThaoTacBieuMau,"Hủy","shiftCancel");
    connect(Huy,&QPushButton::clicked,this,[this] { KhungNhapCa->hide(); });
    BieuMau->addStretch();
    auto* MoThem = Nut(DanhSach,"Thêm ca","shiftOpenAdd");
    MoThem->setProperty("primary",true);
    connect(MoThem,&QPushButton::clicked,this,[this] {
        if (KhungNhapCa->isVisible()) {
            NgayCa->setFocus();
            return;
        }
        MaCa->setText(TaoMaCa(DuLieu.Lich));
        NgayCa->setCurrentIndex(0);
        GioDau->setTime(QTime(7,0));
        GioCuoi->setTime(QTime(15,0));
        SoBS->setValue(1);
        SoDD->setValue(1);
        TruongCa->setChecked(true);
        KhungNhapCa->show();
        NgayCa->setFocus();
    });
    BangCa = Bang(DanhSach,{"Mã ca","Bắt đầu","Kết thúc","Bác sĩ","Điều dưỡng","Trưởng ca"},"shiftTable");
    ChiTietCa = new QLabel("Chọn ca để xem thời gian và nhu cầu nhân sự.");
    ChiTietCa->setObjectName("adminShiftDetail"); ChiTietCa->setProperty("adminDetail",true);
    ChiTietCa->setWordWrap(true); DanhSach->addWidget(ChiTietCa);
    connect(BangCa,&QTableWidget::itemSelectionChanged,this,[this] {
        const int I=BangCa->currentRow();
        if (I>=0 && I<DuLieu.Lich.CacCa.KichThuoc()) {
            const auto& C=DuLieu.Lich.CacCa[I];
            ChiTietCa->setText(QString("%1 · %2 → %3\nCần %4 bác sĩ, %5 điều dưỡng%6")
                .arg(QString::fromStdString(C.LayMaCaTruc()),ThoiDiem(C.LayBatDau()),ThoiDiem(C.LayKetThuc()))
                .arg(C.SoBacSi).arg(C.SoDieuDuong).arg(C.CanTruongCa?" · cần trưởng ca":""));
        } else ChiTietCa->setText("Chọn ca để xem thời gian và nhu cầu nhân sự.");
    });
    auto* Xoa = Nut(DanhSach,"Xóa ca đã chọn (cần xếp lại lịch)","shiftDelete");
    connect(Xoa,&QPushButton::clicked,this,[this] {
        const int I=BangCa->currentRow();
        if (I<0) { BaoLoi("Hay chon ca"); return; }
        if (CoLichSu(DuLieu.Lich)) { BaoLoi("Khong xoa ca da co lich su"); return; }
        if (QMessageBox::question(this,"Xóa ca","Xóa ca đã chọn và phân công hiện tại?",QMessageBox::Yes|QMessageBox::No,QMessageBox::No)!=QMessageBox::Yes) return;
        Vector<Shift> ConLai;
        for(int J=0;J<DuLieu.Lich.CacCa.KichThuoc();++J) if(J!=I) ConLai.ThemCuoi(DuLieu.Lich.CacCa[J]);
        DuLieu.Lich.CacCa=std::move(ConLai); DuLieu.Lich.PhanCong.XoaHet(); DaSua=true; LamMoi();
    });
    KhungNhapCa->hide();
    ThemTrang(W,"Ca trực");
}
void AdminPanel::TaoLich() {
    auto* W = new QWidget; auto* Cot = new QVBoxLayout(W);
    auto* Giai = Nut(Cot,"Đề xuất lịch trực","scheduleGenerate"); Giai->setProperty("primary",true);
    connect(Giai,&QPushButton::clicked,this,[this] { LapLich(); });
    BangLich = Bang(Cot,{"Ca","Thời gian ca","Nhân viên","Họ tên","Vai trò","Trạng thái","Mã phân công","Người xác nhận"},"scheduleTable");
    ChiTietPhanCong = new QLabel("Chọn phân công để xem ca, vai trò và trạng thái.");
    ChiTietPhanCong->setObjectName("adminAssignmentDetail"); ChiTietPhanCong->setProperty("adminDetail",true);
    ChiTietPhanCong->setWordWrap(true); Cot->addWidget(ChiTietPhanCong);
    connect(BangLich,&QTableWidget::itemSelectionChanged,this,[this] {
        const int I=BangLich->currentRow();
        if (I>=0 && I<DuLieu.Lich.PhanCong.KichThuoc() && BangLich->item(I,3) && BangLich->item(I,5)) {
            const auto& P=DuLieu.Lich.PhanCong[I]; const auto* C=TimCa(DuLieu.Lich,P.MaCa);
            ChiTietPhanCong->setText(QString("%1 · %2 (%3)\n%4 · %5")
                .arg(QString::fromStdString(P.MaCa),BangLich->item(I,3)->text(),QString::fromStdString(P.MaNhanVien),
                     VaiTro(P.VaiTro),BangLich->item(I,5)->text())+
                (C?QString(" · %1 → %2").arg(ThoiDiem(C->LayBatDau()),ThoiDiem(C->LayKetThuc())):QString())+
                "\nNgười xác nhận: " + NguoiXacNhan(P));
        } else ChiTietPhanCong->setText("Chọn phân công để xem ca, vai trò và trạng thái.");
    });
    auto* Hang = new QGridLayout; Cot->addLayout(Hang);
    auto* Tim = new QPushButton("Tìm người thay"); Tim->setObjectName("replacementFind");
    Tim->setCursor(Qt::PointingHandCursor); Tim->setMinimumHeight(40); Hang->addWidget(Tim,0,0);
    ChonNguoiThay = new QComboBox; ChonNguoiThay->setObjectName("replacementCandidates");
    ChonNguoiThay->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
    ChonNguoiThay->setAccessibleName("Người thay ca"); Hang->addWidget(ChonNguoiThay,0,1);
    auto* Thay = new QPushButton("Xác nhận thay"); Thay->setObjectName("replacementApply");
    Thay->setCursor(Qt::PointingHandCursor); Thay->setMinimumHeight(40); Hang->addWidget(Thay,0,2);
    Hang->setColumnStretch(1,1);
    connect(Tim,&QPushButton::clicked,this,[this] { TimThay(); });
    connect(Thay,&QPushButton::clicked,this,[this] { ThayNguoi(); });
    connect(BangLich,&QTableWidget::itemSelectionChanged,this,[this] { ChonNguoiThay->clear(); });

    auto* TrangThai = new QGridLayout; Cot->addLayout(TrangThai);
    const QString TenNut[]={"Xác nhận phân công","Hủy phân công…","Ghi nhận bắt đầu","Đề xuất tăng cường…"};
    const char* MaNut[]={"assignmentConfirm","assignmentCancel","assignmentStart","scheduleReinforce"};
    for (int I=0; I<4; ++I) {
        auto* N=new QPushButton(TenNut[I]); N->setObjectName(MaNut[I]);
        N->setCursor(Qt::PointingHandCursor); N->setMinimumHeight(40);
        TrangThai->addWidget(N,I/2,I%2);
        connect(N,&QPushButton::clicked,this,[this,I] { ThaoTacPhanCong(I); });
    }
    if (!TrongTrangChinh) W->setMinimumHeight(610);
    ThemTrang(W,"Lịch và thay ca");
}
void AdminPanel::BaoLoi(const char* Loi) { ThongBao->setText("Lỗi: " + QString::fromUtf8(Loi)); }
void AdminPanel::LamMoi() {
    if (!TrangThaiTep) return;
    SoNhanSu->setText(QString::number(DuLieu.NhanSu->KichThuoc()));
    SoCa->setText(QString::number(DuLieu.Lich.CacCa.KichThuoc()));
    int ChoXacNhan=0;
    for (int I=0; I<DuLieu.Lich.PhanCong.KichThuoc(); ++I)
        if (DuLieu.Lich.PhanCong[I].LayTrangThai()==AssignmentStatus::DuKien) ++ChoXacNhan;
    SoPhanCong->setText(QString::number(ChoXacNhan));
    if (DuLieu.NhanSu->KichThuoc()==0)
        BuocTiep->setText("Bước tiếp theo: thêm hoặc nạp nhân sự.");
    else if (DuLieu.Lich.CacCa.Rong())
        BuocTiep->setText("Bước tiếp theo: tạo ca trực theo nhu cầu từng ngày.");
    else if (DuLieu.Lich.PhanCong.Rong())
        BuocTiep->setText("Bước tiếp theo: đề xuất lịch rồi kiểm tra từng phân công.");
    else if (ChoXacNhan>0) BuocTiep->setText("Kiểm tra phân công dự kiến, xác nhận và lưu lịch khi phù hợp.");
    else BuocTiep->setText("Không còn phân công chờ xác nhận. Kiểm tra lịch và lưu thay đổi khi cần.");
    LamMoiNhanSu();
    BangCa->setRowCount(DuLieu.Lich.CacCa.KichThuoc());
    for (int I = 0; I < DuLieu.Lich.CacCa.KichThuoc(); ++I) {
        const auto& C = DuLieu.Lich.CacCa[I];
        O(BangCa,I,0,QString::fromStdString(C.LayMaCaTruc())); O(BangCa,I,1,ThoiDiem(C.LayBatDau())); O(BangCa,I,2,ThoiDiem(C.LayKetThuc()));
        O(BangCa,I,3,QString::number(C.SoBacSi)); O(BangCa,I,4,QString::number(C.SoDieuDuong));
        O(BangCa,I,5,C.CanTruongCa ? "Có" : "Không");
    }
    BangLich->setRowCount(DuLieu.Lich.PhanCong.KichThuoc());
    for (int I = 0; I < DuLieu.Lich.PhanCong.KichThuoc(); ++I) {
        const auto& P = DuLieu.Lich.PhanCong[I]; const auto* N = DuLieu.NhanSu->Tim(P.MaNhanVien);
        const auto* C=TimCa(DuLieu.Lich,P.MaCa);
        O(BangLich,I,0,QString::fromStdString(P.MaCa));
        O(BangLich,I,1,C ? ThoiDiem(C->LayBatDau()) + " → " + ThoiDiem(C->LayKetThuc()) : "Không tìm thấy ca");
        O(BangLich,I,2,QString::fromStdString(P.MaNhanVien));
        const QString TrangThai[]={"Dự kiến","Đã xác nhận","Đang trực","Đã hủy"};
        O(BangLich,I,5,TrangThai[static_cast<int>(P.LayTrangThai())]);
        O(BangLich,I,6,QString::fromStdString(P.LayMaPhanCong()));
        O(BangLich,I,7,NguoiXacNhan(P));
        BangLich->item(I,5)->setToolTip(QString::fromStdString(P.LayLyDoHuy()));
        O(BangLich,I,3,N ? QString::fromStdString(N->LayHoTen()) : "Không tìm thấy"); O(BangLich,I,4,VaiTro(P.VaiTro));
    }
    ChonNguoiThay->clear();
    ChiTietCa->setText("Chọn ca để xem thời gian và nhu cầu nhân sự.");
    ChiTietPhanCong->setText("Chọn phân công để xem ca, vai trò và trạng thái.");
    NutLuu->setEnabled(DaSua && !LoiTepLienKet);
    Tuan->setEnabled(!LoiTepLienKet);
    if (CacTrang) CacTrang->setEnabled(!LoiTepLienKet);
    else CacTab->setEnabled(!LoiTepLienKet);
    NutNapMau->setEnabled(!LoiTepLienKet);
    TrangThaiTep->setText(LoiTepLienKet ? "Không tải được dữ liệu đã lưu" : DaSua ? "Có thay đổi chưa lưu" :
                         QFileInfo::exists(DuongDan) ? "Đã lưu thay đổi" : "Chưa có thay đổi");
}
const NhanVienYTe* AdminPanel::NhanVienDangChon() const {

    const auto* Ma = BangNhanSu->item(BangNhanSu->currentRow(),0);
    return Ma ? DuLieu.NhanSu->Tim(Ma->text().toStdString()) : nullptr;
}

void AdminPanel::LamMoiNhanSu() {
    const auto Loai = NhomNhanSu->currentIndex() == 0 ? StaffType::BacSi : StaffType::DieuDuong;
    const auto TuKhoa = DemoUi::ChuanHoa(TimNhanSu->text().trimmed());
    const auto* NhanVien = NhanVienDangChon();
    const std::string MaDangChon = NhanVien ? NhanVien->LayMaDinhDanh() : "";
    int DongDangChon = -1;
    BangNhanSu->setRowCount(0);
    for (int I = 0; I < DuLieu.NhanSu->KichThuoc(); ++I) {
        const auto& N = DuLieu.NhanSu->Lay(I);
        if (N.LayLoaiNhanVien() != Loai) continue;
        const auto HoTen = DemoUi::Chu(N.LayHoTen());
        if (!DemoUi::ChuanHoa(HoTen).contains(TuKhoa)) continue;
        const int Dong = BangNhanSu->rowCount();
        BangNhanSu->insertRow(Dong);
        if (N.LayMaDinhDanh() == MaDangChon) DongDangChon = Dong;
        O(BangNhanSu,Dong,0,DemoUi::Chu(N.LayMaDinhDanh()));
        O(BangNhanSu,Dong,1,HoTen);
        BangNhanSu->item(Dong,1)->setToolTip(StaffPresenter::MoTa(N));
        O(BangNhanSu,Dong,2,QString::number(FatigueService::TinhGio(N.LayMaDinhDanh(),DuLieu.Lich)));
        O(BangNhanSu,Dong,3,QString::number(FatigueService::TinhDiem(N,DuLieu.Lich)));
        O(BangNhanSu,Dong,4,DuLieu.DuPhong.Co(N.LayMaDinhDanh()) ? "Có" : "Không");
    }
    if (DongDangChon >= 0) BangNhanSu->selectRow(DongDangChon);
}

void AdminPanel::DoiTrangThaiDuPhong() {
    const auto* NhanVien = NhanVienDangChon();
    if (!NhanVien) { BaoLoi("Hãy chọn nhân viên."); return; }
    try {
        const auto& Ma = NhanVien->LayMaDinhDanh();
        const bool DaDuPhong = DuLieu.DuPhong.Co(Ma);
        if (DaDuPhong) DuLieu.DuPhong.Xoa(Ma);
        else DuLieu.DuPhong.Them(Ma);
        DaSua = true;
        LamMoi();
        ThongBao->setText(DaDuPhong ? "Đã đưa nhân viên ra khỏi dự phòng." : "Đã thêm nhân viên vào dự phòng.");
    } catch (const std::exception& E) { BaoLoi(E.what()); }
}

bool AdminPanel::CapNhatHoSo(const NhanVienYTe& NhanVien) {
    const auto CacCa = SchedulerService::TimCaXungDotHoSo(NhanVien,DuLieu.Lich);
    if (!CacCa.Rong()) {
        QStringList CacMa;
        for (int I=0; I<CacCa.KichThuoc(); ++I) CacMa << QString::fromStdString(CacCa[I]);
        ThongBao->setText(QString("Lỗi: Hồ sơ mới không đủ điều kiện cho ca %1. Hãy xử lý các phân công này rồi cập nhật lại.")
                             .arg(CacMa.join(", ")));
        return false;
    }
    DuLieu.NhanSu->CapNhat(NhanVien);
    return true;
}

void AdminPanel::ThemNhanSu(bool CapNhat) {
    try {
        if (!CapNhat && DuLieu.NhanSu->KichThuoc() >= 100) { BaoLoi("Toi da 100 nhan vien"); return; }
        const auto Ma = MaNV->text().trimmed().toStdString(), Ten = TenNV->text().trimmed().toStdString();
        const auto Cap = static_cast<CapBac>(CapNV->currentData().toInt());
        const CaTrucMongMuon MongMuon{GioMongDau->value(),GioMongCuoi->value(),MongCuoiTuan->isChecked()};
        const auto* Cu = CapNhat ? DuLieu.NhanSu->Tim(Ma) : nullptr;
        if (LoaiNV->currentIndex() == 0) {
            // Cấp bậc mới quyết định trạng thái nội trú nếu hồ sơ cũ mang cấp bậc nội trú.
            const bool NoiTru = Cu && Cu->LayLoaiNhanVien()==StaffType::BacSi &&
                Cu->LayCapBac()!=CapBac::BacSiNoiTru && static_cast<const BacSi*>(Cu)->LaBacSiNoiTru();
            BacSi N(Ma,Ten,Cap,KinhNghiem->value(),ChuyenKhoa->text().trimmed().toStdString(),NoiTru,DiemNen->value(),MongMuon);
            GiuTrangThai(Cu,N);
            if (CapNhat) { if (!CapNhatHoSo(N)) return; }
            else DuLieu.NhanSu->Them(N);
        } else {
            DieuDuong N(Ma,Ten,Cap,KinhNghiem->value(),DiemNen->value(),MongMuon);
            GiuTrangThai(Cu,N);
            if (CapNhat) { if (!CapNhatHoSo(N)) return; }
            else DuLieu.NhanSu->Them(N);
        }
        if (!CapNhat && DangKyDuPhong->isChecked()) DuLieu.DuPhong.Them(Ma);
        KhungNhapNhanSu->hide();
        NhomNhanSu->setCurrentIndex(LoaiNV->currentIndex());
        DaSua = true; LamMoi();
        ThongBao->setText(CapNhat ? "Đã cập nhật nhân viên." : "Đã thêm nhân viên.");
    } catch (const My_stdexcept& E) { BaoLoi(E.LayThongBao()); }
      catch (const std::exception& E) { BaoLoi(E.what()); }
}
void AdminPanel::ThemCa() {
    try {
        if (CoLichSu(DuLieu.Lich)) { BaoLoi("Khong thay doi ca khi da co lich su phan cong"); return; }
        if (DuLieu.Lich.CacCa.KichThuoc() >= 32) { BaoLoi("Toi da 32 ca"); return; }
        const int Dau = GioDau->time().hour()*60 + GioDau->time().minute();
        int Cuoi = GioCuoi->time().hour()*60 + GioCuoi->time().minute();
        if (Cuoi == Dau) { BaoLoi("Gio dau va cuoi phai khac nhau"); return; }
        if (Cuoi < Dau) Cuoi += 1440;
        // Kiểm tra lại mã khi thêm để tránh dùng mã đã có nếu dữ liệu thay đổi.
        Shift C{TaoMaCa(DuLieu.Lich).toStdString(),NgayCa->currentIndex()*1440+Dau,NgayCa->currentIndex()*1440+Cuoi,SoBS->value(),SoDD->value(),TruongCa->isChecked()};
        if (!C.HopLe()) { BaoLoi("Ca khong hop le"); return; }
        for (int I=0;I<DuLieu.Lich.CacCa.KichThuoc();++I) if (DuLieu.Lich.CacCa[I].LayMaCaTruc()==C.LayMaCaTruc()) { BaoLoi("Trung ma ca"); return; }
        if (!DuLieu.Lich.PhanCong.Rong() && QMessageBox::question(this,"Xếp lại lịch","Thêm ca sẽ xóa phân công hiện tại để xếp lại. Tiếp tục?",QMessageBox::Yes|QMessageBox::No,QMessageBox::No)!=QMessageBox::Yes) return;
        C=GanNgay(C,DuLieu.TuanBatDau);
        DuLieu.Lich.CacCa.ThemCuoi(C); DuLieu.Lich.PhanCong.XoaHet();
        KhungNhapCa->hide();
        DaSua = true; LamMoi(); ThongBao->setText("Đã thêm ca. Hãy xếp lịch trước khi lưu.");
    } catch (const My_stdexcept& E) { BaoLoi(E.LayThongBao()); }
      catch (const std::exception& E) { BaoLoi(E.what()); }
}
void AdminPanel::LapLich() {
    try {
        auto R=TaoRegistry(DuLieu);
        const auto DS=SchedulerService(*DuLieu.NhanSu,*R).LapLichDuKien(20000);
        for (int I=0; I<DS.KichThuoc(); ++I) R->ThemPhanCong(DS[I],*DuLieu.NhanSu);
        DuLieu.Lich=ChupLich(*R); DaSua=true; LamMoi();
        ThongBao->setText(QString("Đã bổ sung %1 phân công dự kiến; giữ lại các bản cũ. Chọn dòng để xác nhận.").arg(DS.KichThuoc()));
    } catch (const My_stdexcept& E) { BaoLoi(E.LayThongBao()); }
      catch (const std::exception& E) { BaoLoi(E.what()); }
}
void AdminPanel::NapMau() {
    if (DuLieu.NhanSu->KichThuoc() || !DuLieu.Lich.CacCa.Rong()) { BaoLoi("Chỉ nạp mẫu khi chưa có nhân sự và ca trực."); return; }
    DuLieu.NhanSu->Them(BacSi("BS01","Nguyễn An",CapBac::BacSiChinh,8,"Cấp cứu"));
    DuLieu.NhanSu->Them(BacSi("BS02","Trần Bình",CapBac::BacSiChinh,6,"Cấp cứu"));
    DuLieu.NhanSu->Them(DieuDuong("DD01","Lê Lan",CapBac::DieuDuongChinh,5));
    DuLieu.NhanSu->Them(DieuDuong("DD02","Phạm Mai",CapBac::DieuDuongTre,1));
    for (int I=0;I<DuLieu.NhanSu->KichThuoc();++I) DuLieu.DuPhong.Them(DuLieu.NhanSu->Lay(I).LayMaDinhDanh());
    DuLieu.Lich.CacCa.ThemCuoi({"CA-001",420,900,1,1,true});
    DuLieu.Lich.CacCa.ThemCuoi({"CA-002",1320,1800,1,1,true});
    for (int I=0; I<DuLieu.Lich.CacCa.KichThuoc(); ++I) DuLieu.Lich.CacCa[I]=GanNgay(DuLieu.Lich.CacCa[I],DuLieu.TuanBatDau);
    DaSua = true; LamMoi(); ThongBao->setText("Đã nạp 4 nhân viên, 2 ca. Mở Lịch và thay ca để xếp lịch.");
}
void AdminPanel::TimThay() {
    try {
        ChonNguoiThay->clear();
        const int I = BangLich->currentRow();
        if (I < 0) { BaoLoi("Hay chon mot dong phan cong"); return; }
        const auto R=TaoRegistry(DuLieu);
        const auto DS=SchedulerService(*DuLieu.NhanSu,*R).TimNguoiThayCa(DuLieu.Lich.PhanCong[I].LayMaPhanCong(),&DuLieu.DuPhong);
        for (int J=0;J<DS.KichThuoc();++J)
            ChonNguoiThay->addItem(QString::fromStdString(DS[J]->LayMaDinhDanh()+" · "+DS[J]->LayHoTen()),
                                  QString::fromStdString(DS[J]->LayMaDinhDanh()));
        ThongBao->setText(QString("Có %1 người cùng cấp bậc/chuyên khoa và đủ điều kiện.").arg(DS.KichThuoc()));
    } catch (const My_stdexcept& E) { BaoLoi(E.LayThongBao()); }
}
void AdminPanel::ThayNguoi() {
    const int I = BangLich->currentRow();
    if (I < 0 || ChonNguoiThay->currentIndex() < 0) { BaoLoi("Chon dong va tim nguoi thay truoc"); return; }
    if (!DuLieu.TimQuanLy(MaQuanLyHienTai)) { BaoLoi("Hãy chọn mã quản lý trước khi xác nhận thay ca."); return; }
    try {
        auto R=TaoRegistry(DuLieu);
        const auto Cu=DuLieu.Lich.PhanCong[I];
        const auto DS=SchedulerService(*DuLieu.NhanSu,*R).TimNguoiThayCa(Cu.LayMaPhanCong(),&DuLieu.DuPhong);
        const auto Ma=ChonNguoiThay->currentData().toString().toStdString(); bool Co=false;
        for (int J=0; J<DS.KichThuoc(); ++J) if (DS[J]->LayMaDinhDanh()==Ma) Co=true;
        if (!Co) { BaoLoi("Nguoi thay khong con du dieu kien"); return; }
        R->HuyPhanCong(Cu.LayMaPhanCong(),"Thay boi "+Ma);
        std::string M=Cu.LayMaPhanCong()+"-thay";
        while (R->TimPhanCong(M)) M+="-1";
        R->ThemPhanCong(ShiftAssignment(M,Ma,Cu.MaCa,Cu.VaiTro),*DuLieu.NhanSu);
        R->XacNhanPhanCong(M,*DuLieu.NhanSu,MaQuanLyHienTai);
        DuLieu.Lich=ChupLich(*R); DaSua=true; LamMoi(); ThongBao->setText("Đã xác nhận người thay; giữ bản cũ cùng lý do hủy.");
    } catch (const My_stdexcept& E) { BaoLoi(E.LayThongBao()); }

}
bool AdminPanel::LuuTep(const QString& Tep) {
    try {
        if (LoiTepLienKet) { BaoLoi("Không thể lưu khi dữ liệu đã liên kết chưa được đọc thành công."); return false; }
        if (Tuan->date().dayOfWeek()!=1) { BaoLoi("Ngay bat dau phai la thu Hai"); return false; }
        if (Tep.isEmpty() || !QDir().mkpath(QFileInfo(Tep).absolutePath())) {
            BaoLoi("Không tạo được thư mục lưu. Các thay đổi chưa được lưu."); return false;
        }
        AdminFileManager::Luu(Tep.toStdString(),DuLieu); DuongDan = Tep; DaSua = false; LamMoi();
        ThongBao->setText("Đã lưu thay đổi nhân sự và lịch trực."); return true;
    } catch (const My_stdexcept& E) { BaoLoi(E.LayThongBao()); }
      catch (const std::exception& E) { BaoLoi(E.what()); }
    return false;
}
bool AdminPanel::NapTep(const QString& Tep) {
    try {
        AdminData Moi = AdminFileManager::Doc(Tep.toStdString());
        DuLieu = std::move(Moi); DuongDan = Tep;
        if (!DuLieu.TimQuanLy(MaQuanLyHienTai)) MaQuanLyHienTai.clear();
        Tuan->blockSignals(true); Tuan->setDate(QDate::fromString(QString::fromStdString(DuLieu.TuanBatDau),Qt::ISODate)); Tuan->blockSignals(false);
        DaSua = false; LoiTepLienKet=false; LamMoi(); ThongBao->setText("Đã nạp dữ liệu nhân sự và lịch trực."); return true;
    } catch (const My_stdexcept& E) { BaoLoi(E.LayThongBao()); }
      catch (const std::exception& E) { BaoLoi(E.what()); }
    return false;
}
bool AdminPanel::ChoPhepBoThayDoi() {
    return !DaSua || QMessageBox::question(this,"Dữ liệu chưa lưu","Bỏ các thay đổi chưa lưu? Chọn Không để quay lại bấm Lưu thay đổi.",QMessageBox::Yes|QMessageBox::No,QMessageBox::No)==QMessageBox::Yes;
}
bool AdminPanel::ChoPhepDong() { return ChoPhepBoThayDoi(); }
bool AdminPanel::LuuTruocKhiDoiVaiTro() {
    if (!DaSua) return true;
    const auto LuaChon = QMessageBox::question(this, "Dữ liệu chưa lưu",
        "Lưu thay đổi nhân sự và lịch trực trước khi đổi vai trò?",
        QMessageBox::Save | QMessageBox::Cancel, QMessageBox::Cancel);
    if (LuaChon != QMessageBox::Save) return false;
    if (LuuTep(DuongDan)) return true;
    QMessageBox::warning(this, "Chưa đổi vai trò", ThongBao->text());
    return false;
}
void AdminPanel::resizeEvent(QResizeEvent* E) {
    QDialog::resizeEvent(E);

    const auto Huong = width() < 850 ? QBoxLayout::TopToBottom : QBoxLayout::LeftToRight;
    if (TrongTrangChinh && BoCucTieuDe)
        BoCucTieuDe->setDirection(width() < 600 ? QBoxLayout::TopToBottom : QBoxLayout::LeftToRight);
    if (TrongTrangChinh && BoCucNhanSu) BoCucNhanSu->setDirection(Huong);
    if (TrongTrangChinh && BoCucCa) BoCucCa->setDirection(Huong);
    const auto Kieu = !TrongTrangChinh && width() < 700 ? QFormLayout::WrapAllRows : QFormLayout::WrapLongRows;
    if (BieuMauNhanSu) BieuMauNhanSu->setRowWrapPolicy(Kieu);
    if (BieuMauCa) BieuMauCa->setRowWrapPolicy(Kieu);
}
void AdminPanel::closeEvent(QCloseEvent* E) { if (ChoPhepBoThayDoi()) E->accept(); else E->ignore(); }
void AdminPanel::reject() {
    if (TrongTrangChinh) return;
    if (ChoPhepBoThayDoi()) QDialog::reject();
}

void AdminPanel::CapNhatSangLoc(int Lenh) {
    try {
        const auto* NhanVien = NhanVienDangChon();
        if (!NhanVien || NhanVien->LayLoaiNhanVien()!=StaffType::DieuDuong) {
            BaoLoi("Chon dieu duong truoc"); return;
        }
        DieuDuong Moi(static_cast<const DieuDuong&>(*NhanVien));
        const auto BayGio=static_cast<std::time_t>(QDateTime::currentSecsSinceEpoch());
        if (Lenh==0) Moi.BatDauTrucSangLoc(BayGio);
        else if (Lenh==1) Moi.CapNhatThoiGianSangLoc(BayGio);
        else Moi.KetThucTrucSangLoc(BayGio);
        const bool CanXoay=Moi.CanXoayTuaSangLoc();
        const double Gio=Moi.LayGioSangLocLienTuc();
        DuLieu.NhanSu->CapNhat(Moi); DaSua=true; LamMoi();
        ThongBao->setText(Lenh==2 ? "Đã kết thúc sàng lọc." :
            QString("Sàng lọc liên tục %1 giờ. %2").arg(Gio,0,'f',2).arg(CanXoay ? "Cần tìm người xoay tua (đã đạt 4 giờ)." : "Chưa đạt mốc 4 giờ."));
    } catch (const My_stdexcept& E) { BaoLoi(E.LayThongBao()); }
      catch (const std::exception& E) { BaoLoi(E.what()); }
}

void AdminPanel::ThaoTacPhanCong(int Lenh) {
    const int I=BangLich->currentRow();
    if (I<0) { BaoLoi("Chon mot dong phan cong truoc"); return; }
    if (Lenh==0 && !DuLieu.TimQuanLy(MaQuanLyHienTai)) { BaoLoi("Hãy chọn mã quản lý trước khi xác nhận phân công."); return; }
    try {
        auto R=TaoRegistry(DuLieu); const auto P=DuLieu.Lich.PhanCong[I];
        if (Lenh==0) R->XacNhanPhanCong(P.LayMaPhanCong(),*DuLieu.NhanSu,MaQuanLyHienTai);
        else if (Lenh==1) {
            bool OK=false; const auto LyDo=QInputDialog::getText(this,"Hủy phân công","Lý do:",QLineEdit::Normal,{},&OK);
            if (!OK) return;
            R->HuyPhanCong(P.LayMaPhanCong(),LyDo.trimmed().toStdString());
        } else if (Lenh==2) R->GhiNhanBatDau(P.LayMaPhanCong(),QDateTime::currentSecsSinceEpoch());
        else {
            bool OK=false;
            const int BS=QInputDialog::getInt(this,"Tăng cường","Số bác sĩ bổ sung:",0,0,10,1,&OK); if (!OK) return;
            const int DD=QInputDialog::getInt(this,"Tăng cường","Số điều dưỡng bổ sung:",0,0,10,1,&OK); if (!OK) return;
            const auto DS=SchedulerService(*DuLieu.NhanSu,*R).DeXuatTangCuong(P.MaCa,BS,DD,20000);
            for (int J=0; J<DS.KichThuoc(); ++J) R->ThemPhanCong(DS[J],*DuLieu.NhanSu);
        }
        DuLieu.Lich=ChupLich(*R); DaSua=true; LamMoi(); ThongBao->setText("Đã cập nhật phân công. Hãy lưu file để giữ thay đổi.");
    } catch (const My_stdexcept& E) { BaoLoi(E.LayThongBao()); }
      catch (const std::exception& E) { BaoLoi(E.what()); }
}

bool AdminPanel::LuuNhanSu(const QString& Tep) {
    try {
        StaffFileManager::LuuNhanVien(Tep.toStdString(),*DuLieu.NhanSu);

        ThongBao->setText("Đã xuất file nhân viên. Lưu file chung để giữ cả lịch và danh sách dự phòng.");
        return true;
    } catch (const My_stdexcept& E) { BaoLoi(E.LayThongBao()); }
      catch (const std::exception& E) { BaoLoi(E.what()); }
    return false;
}
bool AdminPanel::NapNhanSu(const QString& Tep) {
    try {
        auto Moi=StaffFileManager::DocNhanVien(Tep.toStdString());

        ScheduleRegistry KiemTra;
        for (int I=0; I<DuLieu.Lich.CacCa.KichThuoc(); ++I) KiemTra.ThemCaTruc(DuLieu.Lich.CacCa[I]);
        for (int I=0; I<DuLieu.Lich.PhanCong.KichThuoc(); ++I) KiemTra.ThemPhanCong(DuLieu.Lich.PhanCong[I],*Moi);
        DuLieu.DuPhong.Duyet([&](const std::string& Ma) {
            if (!Moi->Tim(Ma)) throw My_stdexcept(My_stdexcept::LoaiLoi::DoiSoKhongHopLe,"File nhan vien thieu ma trong danh sach du phong");
        });
        DuLieu.NhanSu=std::move(Moi); DaSua=true; LamMoi();
        ThongBao->setText("Đã nạp nhân viên và kiểm tra liên kết lịch/dự phòng. Hãy lưu file chung.");
        return true;
    } catch (const My_stdexcept& E) { BaoLoi(E.LayThongBao()); }
      catch (const std::exception& E) { BaoLoi(E.what()); }
    return false;
}
