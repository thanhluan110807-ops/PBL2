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
#include <QCalendarWidget>
#include <QColor>
#include <QDateTime>
#include <QDoubleSpinBox>
#include <QFileInfo>
#include <QDir>
#include <QStandardPaths>
#include <QKeySequence>
#include <QFormLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QSpinBox>
#include <QScrollArea>
#include <QScrollBar>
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
#include <QPalette>
#include <QPainter>
#include <QSet>
#include <QSignalBlocker>
#include <QStyledItemDelegate>
#include <QStringList>
#include <QTextCharFormat>
#include <algorithm>
#include <array>
#include <vector>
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

const QDate TuanSomNhat(1970, 1, 5);
const QDate TuanMuonNhat(2099, 12, 28);
const QStringList TenNgay = {"Thứ Hai","Thứ Ba","Thứ Tư","Thứ Năm","Thứ Sáu","Thứ Bảy","Chủ nhật"};

QDate ThuHai(QDate Ngay) { return Ngay.addDays(1 - Ngay.dayOfWeek()); }
QDate NgayCaTruc(const Shift& Ca) {
    return QDateTime::fromSecsSinceEpoch(Ca.LayBatDau(), QTimeZone(7 * 3600)).date();
}
QDate TuanCaTruc(const Shift& Ca) { return ThuHai(NgayCaTruc(Ca)); }

class LichChonTuan : public QCalendarWidget {
protected:
    void paintCell(QPainter* But, const QRect& O, const QDate& Ngay) const override {
        QCalendarWidget::paintCell(But, O, Ngay);
        if (Ngay != selectedDate() || !dateTextFormat(Ngay).hasProperty(QTextFormat::BackgroundBrush)) return;

        // Ô đang chọn có nền riêng của Qt. Chấm xanh giữ dấu phân công trên ô này.
        But->save();
        But->setPen(Qt::white);
        But->setBrush(QColor("#36A269"));
        But->drawEllipse(QPoint(O.right() - 6, O.top() + 6), 3, 3);
        But->restore();
    }
};

void DanhDauNgayCoPhanCong(QCalendarWidget& Lich, const Schedule& DuLieu) {
    QSet<QString> CacMaCa;
    for (int I = 0; I < DuLieu.PhanCong.KichThuoc(); ++I) {
        const auto& PhanCong = DuLieu.PhanCong[I];
        if (PhanCong.DangHieuLuc()) CacMaCa.insert(DemoUi::Chu(PhanCong.MaCa));
    }
    QSet<QDate> CacNgay;
    for (int I = 0; I < DuLieu.CacCa.KichThuoc(); ++I) {
        const auto& Ca = DuLieu.CacCa[I];
        if (CacMaCa.contains(DemoUi::Chu(Ca.LayMaCaTruc()))) CacNgay.insert(NgayCaTruc(Ca));
    }

    const auto DinhDangCu = Lich.dateTextFormat();
    for (auto O = DinhDangCu.cbegin(); O != DinhDangCu.cend(); ++O)
        if (!CacNgay.contains(O.key()) && !O.value().isEmpty()) Lich.setDateTextFormat(O.key(), {});

    QTextCharFormat Xanh;
    Xanh.setForeground(QColor("#166534"));
    Xanh.setBackground(QColor("#DCF5E5"));
    Xanh.setFontWeight(QFont::DemiBold);
    for (const auto& Ngay : CacNgay)
        if (DinhDangCu.value(Ngay) != Xanh) Lich.setDateTextFormat(Ngay, Xanh);
}

class ChonNgayTrongTuan : public QDateEdit {
public:
    ChonNgayTrongTuan() {
        setCalendarPopup(true);
        auto* Lich = new LichChonTuan;
        setCalendarWidget(Lich);
        Lich->setFirstDayOfWeek(Qt::Monday);
        Lich->setVerticalHeaderFormat(QCalendarWidget::NoVerticalHeader);
        QTextCharFormat NgayCuoiTuan;
        NgayCuoiTuan.setForeground(Lich->palette().brush(QPalette::Text));
        Lich->setWeekdayTextFormat(Qt::Saturday, NgayCuoiTuan);
        Lich->setWeekdayTextFormat(Qt::Sunday, NgayCuoiTuan);
        setDateRange(TuanSomNhat, TuanMuonNhat.addDays(6));
        setDisplayFormat("dd/MM/yyyy");
        lineEdit()->setReadOnly(true);
        setAccessibleName("Chọn tuần");
        setToolTip("Chọn một ngày trong tuần muốn xem. Màu xanh đánh dấu ngày có phân công.");
    }
protected:
    QString textFromDateTime(const QDateTime& Luc) const override {
        const auto Dau = ThuHai(Luc.date());
        const auto Cuoi = Dau.addDays(6);
        const auto DinhDangDau = Dau.year() != Cuoi.year() ? "dd/MM/yyyy" :
                                 Dau.month() != Cuoi.month() ? "dd/MM" : "dd";
        return Dau.toString(DinhDangDau) + "–" + Cuoi.toString("dd/MM/yyyy");
    }
};

class VeOCaTruc : public QStyledItemDelegate {
public:
    using QStyledItemDelegate::QStyledItemDelegate;
    void paint(QPainter* But, const QStyleOptionViewItem& Kieu, const QModelIndex& O) const override {
        const auto Dong = O.data().toString().split('\n');
        if (Dong.size() != 4) {
            QStyledItemDelegate::paint(But, Kieu, O);
            return;
        }
        But->save();
        But->setClipRect(Kieu.rect);
        if (Kieu.state & QStyle::State_Selected) {
            But->fillRect(Kieu.rect, QColor("#F5EFFD"));
            But->fillRect(QRect(Kieu.rect.topLeft(), QSize(3, Kieu.rect.height())), QColor("#7958CA"));
        }
        const QColor MauTrangThai = O.data(Qt::ForegroundRole).value<QBrush>().color();
        const QColor Mau[] = {QColor("#60586E"), QColor("#231F31"), QColor("#60586E"), MauTrangThai};
        for (int I = 0; I < Dong.size(); ++I) {
            auto Chu = Kieu.font;
            Chu.setPixelSize(I == 1 ? 15 : 12);
            Chu.setBold(I < 2);
            But->setFont(Chu);
            But->setPen(Mau[I]);
            QRect Hang = Kieu.rect.adjusted(10, 8 + I * 22, -8, 0);
            Hang.setHeight(22);
            But->drawText(Hang, Qt::AlignLeft | Qt::AlignVCenter,
                          But->fontMetrics().elidedText(Dong[I], Qt::ElideRight, Hang.width()));
        }
        But->restore();
    }
};

QString NhomCa(const Shift& Ca) {
    if (Ca.LaCaDem()) return "Ca đêm";
    return Ca.LayPhutBatDau() % 1440 < 720 ? "Ca sáng" : "Ca chiều";
}

QString TrangThaiCa(const Schedule& Lich, const Shift& Ca) {
    int SoBS = 0, SoDD = 0;
    bool CoTruongCa = false, ChoXacNhan = false, DangTruc = false;
    for (int I = 0; I < Lich.PhanCong.KichThuoc(); ++I) {
        const auto& P = Lich.PhanCong[I];
        if (P.MaCa != Ca.LayMaCaTruc() || !P.DangHieuLuc()) continue;
        if (P.VaiTro == AssignmentRole::DieuDuong) ++SoDD;
        else ++SoBS;
        CoTruongCa |= P.VaiTro == AssignmentRole::TruongCa;
        ChoXacNhan |= P.LayTrangThai() == AssignmentStatus::DuKien;
        DangTruc |= P.LayTrangThai() == AssignmentStatus::DangTruc;
    }
    if (SoBS == 0 && SoDD == 0) return "Chưa xếp người";
    if (SoBS < Ca.SoBacSi || SoDD < Ca.SoDieuDuong || (Ca.CanTruongCa && !CoTruongCa)) return "Thiếu người";
    if (ChoXacNhan) return "Chờ xác nhận";
    return DangTruc ? "Đang trực" : "Đã xác nhận";
}

bool CanXepNguoi(const QString& TrangThai) {
    return TrangThai == "Chưa xếp người" || TrangThai == "Thiếu người";
}

std::unique_ptr<ScheduleRegistry> TaoRegistry(const Schedule& Lich, const StaffRegistry& NhanSu) {
    auto R=std::make_unique<ScheduleRegistry>();
    for (int I=0; I<Lich.CacCa.KichThuoc(); ++I) R->ThemCaTruc(Lich.CacCa[I]);
    for (int I=0; I<Lich.PhanCong.KichThuoc(); ++I) R->ThemPhanCong(Lich.PhanCong[I],NhanSu);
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
Shift GanNgay(const Shift& C, QDate Ngay) {
    const auto Moc=QDateTime(Ngay,QTime(0,0),QTimeZone(7*3600)).toSecsSinceEpoch();
    return Shift::TuThoiDiem(C.LayMaCaTruc(),Moc+C.LayPhutBatDau()*60,Moc+C.LayPhutKetThuc()*60,C.SoBacSi,C.SoDieuDuong,C.CanTruongCa);
}
QPushButton* Nut(QLayout* Cot, const QString& Ten, const char* Ma) {
    auto* N = DemoUi::Nut(Ten, Ma);
    N->setMinimumHeight(40);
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
                       std::function<void(const NhanVienYTe&)> MoLichSu, std::function<void()> MoTrangLich)
    : QDialog(Cha), TrongTrangChinh(TrongTrangChinh), DuongDan(TepMacDinh), MoLichSu(std::move(MoLichSu)), MoTrangLich(std::move(MoTrangLich)) {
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
    NutNapMau = Nut(TieuDeTrang,"Nạp mẫu nhân sự + ca","adminSeed");
    connect(NutNapMau,&QPushButton::clicked,this,[this] { NapMau(); });

    ChonTuan = new QWidget;
    BoCucTuan = new QBoxLayout(QBoxLayout::LeftToRight, ChonTuan);
    BoCucTuan->setContentsMargins(0,0,0,0);
    NutTuanTruoc = Nut(BoCucTuan, "‹  Tuần trước", "shiftWeekPrevious");
    Tuan = new ChonNgayTrongTuan;
    Tuan->setObjectName("adminWeek");
    Tuan->setMinimumHeight(40);
    Tuan->setMinimumWidth(185);
    Tuan->setDate(QDate::fromString(QString::fromStdString(DuLieu.TuanBatDau),Qt::ISODate));
    TuanDangXem = Tuan->date();
    BoCucTuan->addWidget(Tuan);
    NutTuanSau = Nut(BoCucTuan, "Tuần sau  ›", "shiftWeekNext");
    auto* TuanNay = Nut(BoCucTuan, "Tuần này", "shiftWeekToday");
    BoCucTuan->addStretch();
    Cot->addWidget(ChonTuan);
    connect(NutTuanTruoc, &QPushButton::clicked, this, [this] { Tuan->setDate(Tuan->date().addDays(-7)); });
    connect(NutTuanSau, &QPushButton::clicked, this, [this] { Tuan->setDate(Tuan->date().addDays(7)); });
    connect(TuanNay, &QPushButton::clicked, this, [this] {
        Tuan->setDate(QDateTime::currentDateTimeUtc().addSecs(7 * 3600).date());
    });
    connect(Tuan,&QDateEdit::dateChanged,this,[this](QDate Ngay) {
        auto TuanMoi = ThuHai(Ngay);
        if (TuanMoi != TuanDangXem && KhungNhapCa->isVisible()) {
            const auto TraLoi = QMessageBox::question(this, "Đổi tuần",
                "Đóng biểu mẫu thêm ca đang mở và chuyển tuần?", QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
            if (TraLoi == QMessageBox::Yes) KhungNhapCa->hide();
            else TuanMoi = TuanDangXem;
        }
        if (Ngay != TuanMoi) {
            const QSignalBlocker Chan(Tuan);
            Tuan->setDate(TuanMoi);
        }
        if (TuanMoi == TuanDangXem) return;
        TuanDangXem = TuanMoi;
        ThongBao->clear();
        LamMoi();
    });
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
    ChonTuan->hide();
    if (CacTab) connect(CacTab, &QTabWidget::currentChanged, this, [this](int Trang) {
        ChonTuan->setVisible(Trang != 0);
        NutNapMau->setVisible(Trang == 0);
    });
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
    DanhSach->addWidget(NhomNhanSu);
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
    CapNhat->setToolTip("Cập nhật nhân viên có thể cần xếp lại lịch.");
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
        CapNV->setCurrentIndex(0);
        KinhNghiem->setValue(0);
        ChuyenKhoa->clear();
        DiemNen->setValue(0);
        GioMongDau->setValue(7);
        GioMongCuoi->setValue(15);
        MongCuoiTuan->setChecked(false);
        DangKyDuPhong->setChecked(true);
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
        DangKyDuPhong->setChecked(DuLieu.DuPhong.Co(N.LayMaDinhDanh()));
        MaNV->setText(QString::fromStdString(N.LayMaDinhDanh()));
        MaNV->setReadOnly(true);
        TenNV->setText(QString::fromStdString(N.LayHoTen()));
        LoaiNV->setCurrentIndex(N.LayLoaiNhanVien()==StaffType::BacSi ? 0 : 1);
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
        if (QMessageBox::question(this,"Xóa nhân viên", "Xóa " + QString::fromStdString(Ma) +
            " và các phân công dự kiến của nhân viên này?",QMessageBox::Yes|QMessageBox::No,QMessageBox::No)!=QMessageBox::Yes) return;
        Vector<ShiftAssignment> ConLai;
        for (int I = 0; I < DuLieu.Lich.PhanCong.KichThuoc(); ++I)
            if (DuLieu.Lich.PhanCong[I].MaNhanVien != Ma) ConLai.ThemCuoi(DuLieu.Lich.PhanCong[I]);
        DuLieu.NhanSu->Xoa(Ma);
        DuLieu.DuPhong.Xoa(Ma);
        DuLieu.Lich.PhanCong = std::move(ConLai);
        DaSua=true; LamMoi();
        ThongBao->setText("Đã xóa nhân viên.");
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
    connect(BangNhanSu,&QTableWidget::currentCellChanged,this,[this, NutLichSu] {
        const auto* NhanVien = NhanVienDangChon();
        NutLichSu->setEnabled(NhanVien != nullptr);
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
    W->setObjectName("shiftPage");
    W->setStyleSheet("QWidget#shiftPage { background:#F6F5FA; }"
                     "QLabel#adminShiftDetail { background:white; border:1px solid #E1DDEA; }");
    auto* DanhSach = new QVBoxLayout(W);
    auto* Dau = new QHBoxLayout;
    TomTatCa = new QLabel;
    TomTatCa->setProperty("role","section");
    Dau->addWidget(TomTatCa);
    Dau->addStretch();
    CaChuaXep = new QLabel;
    CaChuaXep->setStyleSheet("color:#963B18; font-weight:600;");
    Dau->addWidget(CaChuaXep);
    NutThemCa = Nut(Dau,"Thêm ca","shiftOpenAdd");
    NutThemCa->setProperty("primary",true);
    DanhSach->addLayout(Dau);

    KhungNhapCa = new QWidget;
    DanhSach->addWidget(KhungNhapCa);
    auto* BieuMau = new QVBoxLayout(KhungNhapCa);
    BieuMau->setContentsMargins(0,0,0,0);
    auto* F = new QFormLayout; BieuMauCa=F; BieuMau->addLayout(F);
    auto* MoTaCa=new QLabel("Tạo ca theo nhu cầu của bệnh viện. Nếu giờ kết thúc sớm hơn giờ bắt đầu, ca kéo dài sang ngày hôm sau.");
    MoTaCa->setWordWrap(true); BieuMau->insertWidget(0,MoTaCa);
    MaCa = new QLineEdit; MaCa->setObjectName("shiftId"); F->addRow("Mã ca",MaCa);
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
    connect(NutThemCa,&QPushButton::clicked,this,[this] {
        if (KhungNhapCa->isVisible()) {
            MaCa->setFocus();
            return;
        }
        MaCa->clear();
        NgayCa->setCurrentIndex(0);
        GioDau->setTime(QTime(7,0));
        GioCuoi->setTime(QTime(15,0));
        SoBS->setValue(1);
        SoDD->setValue(1);
        TruongCa->setChecked(true);
        KhungNhapCa->show();
        MaCa->setFocus();
    });
    BangCa = Bang(DanhSach, TenNgay, "shiftTable");
    BangCa->setAccessibleName("Lịch ca trực theo tuần");
    BangCa->setItemDelegate(new VeOCaTruc(BangCa));
    BangCa->setSelectionBehavior(QAbstractItemView::SelectItems);
    BangCa->setStyleSheet("QTableWidget { background:white; gridline-color:#E1E0E9; border:1px solid #E1E0E9; }"
                          "QHeaderView::section { background:#F7F7FA; border-right:1px solid #E1E0E9; }");
    BangCa->horizontalHeader()->setMinimumSectionSize(132);
    BangCa->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    BangCa->verticalHeader()->setDefaultSectionSize(104);
    BangCa->setMinimumHeight(240);

    LichTuanTrong = new QLabel("Chưa có ca trực trong tuần đã chọn.");
    LichTuanTrong->setAlignment(Qt::AlignCenter);
    LichTuanTrong->setMinimumHeight(120);
    LichTuanTrong->setStyleSheet("background:white; border:1px solid #E1E0E9;");
    DanhSach->addWidget(LichTuanTrong);
    ChuThichCaDem = new QLabel("+1 · Kết thúc vào ngày hôm sau");
    ChuThichCaDem->setProperty("role","muted");
    DanhSach->addWidget(ChuThichCaDem);

    auto* ChiTiet = new QHBoxLayout;
    ChiTietCa = new QLabel;
    ChiTietCa->setObjectName("adminShiftDetail");
    ChiTietCa->setProperty("adminDetail",true);
    ChiTietCa->setWordWrap(true);
    ChiTietCa->setTextFormat(Qt::PlainText);
    ChiTiet->addWidget(ChiTietCa,1);
    NutXemPhanCong = Nut(ChiTiet,"Xem phân công","shiftViewAssignments");
    DanhSach->addLayout(ChiTiet);
    auto* ThaoTac = new QHBoxLayout;
    ThaoTac->addStretch();
    NutXoaCa = Nut(ThaoTac,"Xóa ca đã chọn…","shiftDelete");
    DanhSach->addLayout(ThaoTac);
    DanhSach->addStretch();
    connect(BangCa, &QTableWidget::currentItemChanged, this, [this] { HienChiTietCa(); });
    connect(NutXoaCa, &QPushButton::clicked, this, [this] { XoaCa(); });
    connect(NutXemPhanCong, &QPushButton::clicked, this, [this] { XemPhanCong(); });
    KhungNhapCa->hide();
    ThemTrang(W,"Ca trực");
}
void AdminPanel::LamMoiLichTuan() {
    LichTuan.CacCa.XoaHet();
    LichTuan.PhanCong.XoaHet();
    LichLanCan.CacCa.XoaHet();
    LichLanCan.PhanCong.XoaHet();
    for (int I = 0; I < DuLieu.Lich.CacCa.KichThuoc(); ++I) {
        const auto& Ca = DuLieu.Lich.CacCa[I];
        const auto CachTuan = Tuan->date().daysTo(TuanCaTruc(Ca));
        if (CachTuan == 0) LichTuan.CacCa.ThemCuoi(Ca);
        else if (CachTuan == -7 || CachTuan == 7) LichLanCan.CacCa.ThemCuoi(Ca);
    }
    // Chỉ dùng lịch tuần lân cận để kiểm tra giờ nghỉ, không cộng giờ vào tuần này.
    for (int I = 0; I < DuLieu.Lich.PhanCong.KichThuoc(); ++I) {
        const auto& P = DuLieu.Lich.PhanCong[I];
        if (TimCa(LichTuan, P.MaCa)) LichTuan.PhanCong.ThemCuoi(P);
        else if (TimCa(LichLanCan, P.MaCa)) LichLanCan.PhanCong.ThemCuoi(P);
    }
}

void AdminPanel::GhiLichTuan(const Schedule& LichMoi) {
    // Thay riêng tuần đang xem và kiểm tra toàn bộ lịch trước khi cập nhật.
    Schedule Moi;
    for (int I = 0; I < DuLieu.Lich.CacCa.KichThuoc(); ++I) {
        const auto& Ca = DuLieu.Lich.CacCa[I];
        if (TuanCaTruc(Ca) != Tuan->date()) Moi.CacCa.ThemCuoi(Ca);
    }
    for (int I = 0; I < DuLieu.Lich.PhanCong.KichThuoc(); ++I) {
        const auto& P = DuLieu.Lich.PhanCong[I];
        if (TimCa(Moi, P.MaCa)) Moi.PhanCong.ThemCuoi(P);
    }
    for (int I = 0; I < LichMoi.CacCa.KichThuoc(); ++I) Moi.CacCa.ThemCuoi(LichMoi.CacCa[I]);
    for (int I = 0; I < LichMoi.PhanCong.KichThuoc(); ++I) Moi.PhanCong.ThemCuoi(LichMoi.PhanCong[I]);
    AdminFileManager::KiemTraLich(Moi, *DuLieu.NhanSu);
    if (DuLieu.Lich.CacCa.Rong() && !Moi.CacCa.Rong())
        DuLieu.TuanBatDau = Tuan->date().toString(Qt::ISODate).toStdString();
    DuLieu.Lich = std::move(Moi);
}

const Shift* AdminPanel::CaDangChon() const {
    const auto* O = BangCa->currentItem();
    return O ? TimCa(LichTuan, O->data(Qt::UserRole).toString().toStdString()) : nullptr;
}

void AdminPanel::CapNhatLichCa() {
    const QSignalBlocker Chan(BangCa);
    const auto* DangChon = BangCa->currentItem();
    const auto Ma = DangChon ? DangChon->data(Qt::UserRole).toString() : QString();
    BangCa->clearContents();
    BangCa->setCurrentItem(nullptr);
    std::array<std::vector<const Shift*>, 7> CacNgay;
    int SoHang = 0;
    for (int I = 0; I < LichTuan.CacCa.KichThuoc(); ++I) {
        const auto& Ca = LichTuan.CacCa[I];
        auto& Ngay = CacNgay[NgayCaTruc(Ca).dayOfWeek() - 1];
        Ngay.push_back(&Ca);
        SoHang = std::max(SoHang, static_cast<int>(Ngay.size()));
    }
    BangCa->setRowCount(SoHang);
    const bool Trong = SoHang == 0;

    LichTuanTrong->setVisible(Trong);
    const bool CoTheThem = !CoLichSu(LichTuan) && LichTuan.CacCa.KichThuoc() < 32;
    NutThemCa->setEnabled(CoTheThem);
    NutThemCa->setToolTip(CoTheThem ? QString() : "Tuần đã có lịch sử phân công hoặc đã đủ 32 ca.");
    if (!CoTheThem) KhungNhapCa->hide();

    QStringList TieuDeNgay;
    int SoCaThieuNguoi = 0;
    bool CoCaQuaDem = false;
    for (int Cot = 0; Cot < 7; ++Cot) {
        TieuDeNgay.append(TenNgay[Cot] + "\n" + Tuan->date().addDays(Cot).toString("dd/MM"));
        auto& Ngay = CacNgay[Cot];
        std::stable_sort(Ngay.begin(), Ngay.end(), [](const Shift* Trai, const Shift* Phai) {
            return Trai->LayBatDau() < Phai->LayBatDau();
        });
        for (int Hang = 0; Hang < static_cast<int>(Ngay.size()); ++Hang) {
            const auto& Ca = *Ngay[Hang];
            const QTimeZone MuiGio(7 * 3600);
            const auto Dau = QDateTime::fromSecsSinceEpoch(Ca.LayBatDau(), MuiGio);
            const auto Cuoi = QDateTime::fromSecsSinceEpoch(Ca.LayKetThuc(), MuiGio);
            const bool QuaDem = Cuoi.date() != Dau.date();
            CoCaQuaDem |= QuaDem;
            const auto TrangThai = TrangThaiCa(LichTuan, Ca);
            const bool ThieuNguoi = CanXepNguoi(TrangThai);
            if (ThieuNguoi) ++SoCaThieuNguoi;
            auto* O = new QTableWidgetItem(QString("%1\n%2–%3%4\n%5 BS · %6 ĐD\n%7")
                .arg(NhomCa(Ca), Dau.toString("HH:mm"), Cuoi.toString("HH:mm"), QuaDem ? " +1" : "")
                .arg(Ca.SoBacSi).arg(Ca.SoDieuDuong).arg(TrangThai));
            const auto MaCaHienThi = QString::fromStdString(Ca.LayMaCaTruc());
            O->setData(Qt::UserRole, MaCaHienThi);
            O->setToolTip(MaCaHienThi + "\n" + O->text());
            O->setForeground(QColor(ThieuNguoi ? "#963B18" : TrangThai == "Chờ xác nhận" ? "#82520C" :
                                  TrangThai == "Đang trực" ? "#275A99" : "#505860"));
            BangCa->setItem(Hang, Cot, O);
            if (MaCaHienThi == Ma) BangCa->setCurrentItem(O);
        }
    }
    BangCa->setHorizontalHeaderLabels(TieuDeNgay);
    const int CaoTieuDe = BangCa->horizontalHeader()->sizeHint().height();
    const int CaoBang = CaoTieuDe + std::min(SoHang, 3) * BangCa->verticalHeader()->defaultSectionSize() +
                       BangCa->horizontalScrollBar()->sizeHint().height() + BangCa->frameWidth() * 2;
    BangCa->setFixedHeight(CaoBang);
    TomTatCa->setText(QString("%1 ca trong tuần").arg(LichTuan.CacCa.KichThuoc()));
    CaChuaXep->setText(QString("%1 ca cần xếp người").arg(SoCaThieuNguoi));
    CaChuaXep->setVisible(SoCaThieuNguoi > 0);
    ChuThichCaDem->setVisible(CoCaQuaDem);
    HienChiTietCa();
}

void AdminPanel::HienChiTietCa() {
    const auto* Ca = CaDangChon();
    NutXoaCa->setVisible(Ca && !CoLichSu(LichTuan));
    const bool ThieuNguoi = Ca && CanXepNguoi(TrangThaiCa(LichTuan,*Ca));
    NutXemPhanCong->setText(ThieuNguoi ? "Mở đề xuất lịch" : "Xem phân công");
    NutXemPhanCong->setToolTip(ThieuNguoi ? "Mở Đề xuất lịch trực để bổ sung người cho tuần đang xem." : QString());
    NutXemPhanCong->setEnabled(Ca != nullptr);
    if (!Ca) {
        ChiTietCa->setText("Chọn ca để xem thời gian và nhu cầu nhân sự.");
        return;
    }
    ChiTietCa->setText(QString("%1 · %2 · %3\n%4 → %5\nCần %6 bác sĩ, %7 điều dưỡng%8")
        .arg(TenNgay[NgayCaTruc(*Ca).dayOfWeek() - 1], NhomCa(*Ca),
             QString::fromStdString(Ca->LayMaCaTruc()), ThoiDiem(Ca->LayBatDau()), ThoiDiem(Ca->LayKetThuc()))
        .arg(Ca->SoBacSi).arg(Ca->SoDieuDuong).arg(Ca->CanTruongCa ? " · cần trưởng ca" : ""));
}

void AdminPanel::XemPhanCong() {
    const auto* Ca = CaDangChon();
    if (!Ca) return;
    const auto Ma = Ca->LayMaCaTruc();
    const bool ThieuNguoi = CanXepNguoi(TrangThaiCa(LichTuan,*Ca));
    if (MoTrangLich) MoTrangLich();
    else if (CacTab) CacTab->setCurrentIndex(2);
    else ChonTrang(2, "Lịch và thay ca");
    if (ThieuNguoi) {
        // Bỏ dòng ca cũ và đưa nút đề xuất của tuần hiện tại vào tầm nhìn.
        BangLich->setCurrentItem(nullptr);
        auto* TrangLich = CacTrang ? CacTrang->currentWidget() : CacTab->currentWidget();
        if (auto* Cuon = qobject_cast<QScrollArea*>(TrangLich)) Cuon->ensureWidgetVisible(NutDeXuatLich);
        NutDeXuatLich->setFocus();
        return;
    }
    for (int I = 0; I < LichTuan.PhanCong.KichThuoc(); ++I) {
        const auto& PhanCong = LichTuan.PhanCong[I];
        if (PhanCong.MaCa != Ma || !PhanCong.DangHieuLuc()) continue;
        BangLich->selectRow(I);
        BangLich->scrollToItem(BangLich->item(I, 0));
        break;
    }
}

void AdminPanel::XoaCa() {
    const auto* Ca = CaDangChon();
    if (!Ca || CoLichSu(LichTuan)) return;
    if (QMessageBox::question(this, "Xóa ca", "Xóa ca đã chọn và các phân công dự kiến của tuần này?",
                              QMessageBox::Yes | QMessageBox::No, QMessageBox::No) != QMessageBox::Yes) return;
    try {
        Schedule ConLai;
        for (int I = 0; I < LichTuan.CacCa.KichThuoc(); ++I)
            if (Ca != &LichTuan.CacCa[I]) ConLai.CacCa.ThemCuoi(LichTuan.CacCa[I]);
        GhiLichTuan(ConLai);
        DaSua = true;
        LamMoi();
    } catch (const My_stdexcept& E) { BaoLoi(E.LayThongBao()); }
      catch (const std::exception& E) { BaoLoi(E.what()); }
}

void AdminPanel::TaoLich() {
    auto* W = new QWidget; auto* Cot = new QVBoxLayout(W);
    if (TrongTrangChinh) Cot->setContentsMargins(0,0,0,0);
    NutDeXuatLich = Nut(Cot,"Đề xuất lịch trực","scheduleGenerate");
    NutDeXuatLich->setProperty("primary",true);
    connect(NutDeXuatLich,&QPushButton::clicked,this,[this] { LapLich(); });
    BangLich = Bang(Cot,{"Ca","Thời gian ca","Nhân viên","Họ tên","Vai trò","Trạng thái","Mã phân công","Người xác nhận"},"scheduleTable");
    ChiTietPhanCong = new QLabel("Chọn phân công để xem ca, vai trò và trạng thái.");
    ChiTietPhanCong->setObjectName("adminAssignmentDetail"); ChiTietPhanCong->setProperty("adminDetail",true);
    ChiTietPhanCong->setWordWrap(true); Cot->addWidget(ChiTietPhanCong);
    connect(BangLich,&QTableWidget::itemSelectionChanged,this,[this] {
        const int I=BangLich->currentRow();
        if (I>=0 && I<LichTuan.PhanCong.KichThuoc() && BangLich->item(I,3) && BangLich->item(I,5)) {
            const auto& P=LichTuan.PhanCong[I]; const auto* C=TimCa(LichTuan,P.MaCa);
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
    DanhDauNgayCoPhanCong(*Tuan->calendarWidget(), DuLieu.Lich);
    LamMoiLichTuan();
    SoNhanSu->setText(QString::number(DuLieu.NhanSu->KichThuoc()));
    SoCa->setText(QString::number(LichTuan.CacCa.KichThuoc()));
    int ChoXacNhan = 0;
    for (int I = 0; I < LichTuan.PhanCong.KichThuoc(); ++I)
        if (LichTuan.PhanCong[I].LayTrangThai() == AssignmentStatus::DuKien) ++ChoXacNhan;
    SoPhanCong->setText(QString::number(ChoXacNhan));
    if (DuLieu.NhanSu->KichThuoc() == 0)
        BuocTiep->setText("Bước tiếp theo: thêm hoặc nạp nhân sự.");
    else if (LichTuan.CacCa.Rong())
        BuocTiep->setText("Bước tiếp theo: tạo ca trực theo nhu cầu từng ngày.");
    else if (LichTuan.PhanCong.Rong())
        BuocTiep->setText("Bước tiếp theo: đề xuất lịch rồi kiểm tra từng phân công.");
    else if (ChoXacNhan > 0)
        BuocTiep->setText("Kiểm tra phân công dự kiến, xác nhận và lưu lịch khi phù hợp.");
    else
        BuocTiep->setText("Không còn phân công chờ xác nhận. Kiểm tra lịch và lưu thay đổi khi cần.");
    LamMoiNhanSu();
    CapNhatLichCa();

    const QSignalBlocker ChanBangLich(BangLich);
    BangLich->clearSelection();
    BangLich->setCurrentItem(nullptr);
    BangLich->setRowCount(LichTuan.PhanCong.KichThuoc());
    for (int I = 0; I < LichTuan.PhanCong.KichThuoc(); ++I) {
        const auto& P = LichTuan.PhanCong[I]; const auto* N = DuLieu.NhanSu->Tim(P.MaNhanVien);
        const auto* C=TimCa(LichTuan,P.MaCa);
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
    ChiTietPhanCong->setText("Chọn phân công để xem ca, vai trò và trạng thái.");
    NutLuu->setEnabled(DaSua && !LoiTepLienKet);
    ChonTuan->setEnabled(!LoiTepLienKet);
    NutTuanTruoc->setEnabled(Tuan->date() > TuanSomNhat);
    NutTuanSau->setEnabled(Tuan->date() < TuanMuonNhat);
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
        O(BangNhanSu,Dong,2,QString::number(FatigueService::TinhGio(N.LayMaDinhDanh(),LichTuan)));
        O(BangNhanSu,Dong,3,QString::number(FatigueService::TinhDiem(N,LichTuan)));
        O(BangNhanSu,Dong,4,DuLieu.DuPhong.Co(N.LayMaDinhDanh()) ? "Có" : "Không");
    }
    if (DongDangChon >= 0) BangNhanSu->selectRow(DongDangChon);
}

void AdminPanel::ThemNhanSu(bool CapNhat) {
    try {
        if (CapNhat && CoLichSu(DuLieu.Lich)) { BaoLoi("Khong sua nhan su lam mat lich su phan cong"); return; }
        if (!CapNhat && DuLieu.NhanSu->KichThuoc() >= 100) { BaoLoi("Toi da 100 nhan vien"); return; }
        const auto Ma = MaNV->text().trimmed().toStdString(), Ten = TenNV->text().trimmed().toStdString();
        const auto Cap = static_cast<CapBac>(CapNV->currentData().toInt());
        const auto GhiNhanVien = [this, CapNhat](const NhanVienYTe& NV) {
            if (!CapNhat) {
                DuLieu.NhanSu->Them(NV);
                return;
            }
            // Kiểm tra với hồ sơ mới trước khi cập nhật nhân viên đang được phân công.
            StaffRegistry NhanSuMoi;
            for (int I = 0; I < DuLieu.NhanSu->KichThuoc(); ++I) {
                const auto& Cu = DuLieu.NhanSu->Lay(I);
                NhanSuMoi.Them(Cu.LayMaDinhDanh() == NV.LayMaDinhDanh() ? NV : Cu);
            }
            AdminFileManager::KiemTraLich(DuLieu.Lich, NhanSuMoi);
            DuLieu.NhanSu->CapNhat(NV);
        };
        const CaTrucMongMuon MongMuon{GioMongDau->value(),GioMongCuoi->value(),MongCuoiTuan->isChecked()};
        const auto* Cu = CapNhat ? DuLieu.NhanSu->Tim(Ma) : nullptr;
        if (LoaiNV->currentIndex() == 0) {
            const bool NoiTru = Cu && Cu->LayLoaiNhanVien()==StaffType::BacSi && static_cast<const BacSi*>(Cu)->LaBacSiNoiTru();
            BacSi N(Ma,Ten,Cap,KinhNghiem->value(),ChuyenKhoa->text().trimmed().toStdString(),NoiTru,DiemNen->value(),MongMuon);
            GiuTrangThai(Cu,N);
            GhiNhanVien(N);
        } else {
            DieuDuong N(Ma,Ten,Cap,KinhNghiem->value(),DiemNen->value(),MongMuon);
            GiuTrangThai(Cu,N);
            GhiNhanVien(N);
        }
        if (DangKyDuPhong->isChecked()) DuLieu.DuPhong.Them(Ma); else DuLieu.DuPhong.Xoa(Ma);
        KhungNhapNhanSu->hide();
        NhomNhanSu->setCurrentIndex(LoaiNV->currentIndex());
        DaSua = true; LamMoi();
        ThongBao->setText(CapNhat ? "Đã cập nhật nhân viên." : "Đã thêm nhân viên.");
    } catch (const My_stdexcept& E) { BaoLoi(E.LayThongBao()); }
      catch (const std::exception& E) { BaoLoi(E.what()); }
}
void AdminPanel::ThemCa() {
    try {
        if (CoLichSu(LichTuan)) { BaoLoi("Khong thay doi ca khi da co lich su phan cong"); return; }
        if (LichTuan.CacCa.KichThuoc() >= 32) { BaoLoi("Toi da 32 ca"); return; }
        const int Dau = GioDau->time().hour()*60 + GioDau->time().minute();
        int Cuoi = GioCuoi->time().hour()*60 + GioCuoi->time().minute();
        if (Cuoi == Dau) { BaoLoi("Gio dau va cuoi phai khac nhau"); return; }
        if (Cuoi < Dau) Cuoi += 1440;
        Shift C{MaCa->text().trimmed().toStdString(),NgayCa->currentIndex()*1440+Dau,NgayCa->currentIndex()*1440+Cuoi,SoBS->value(),SoDD->value(),TruongCa->isChecked()};
        if (!C.HopLe()) { BaoLoi("Ca khong hop le"); return; }
        for (int I=0;I<DuLieu.Lich.CacCa.KichThuoc();++I) if (DuLieu.Lich.CacCa[I].LayMaCaTruc()==C.LayMaCaTruc()) { BaoLoi("Trung ma ca"); return; }
        if (!LichTuan.PhanCong.Rong() && QMessageBox::question(this,"Xếp lại lịch","Thêm ca sẽ xóa các phân công dự kiến của tuần này. Tiếp tục?",QMessageBox::Yes|QMessageBox::No,QMessageBox::No)!=QMessageBox::Yes) return;
        Schedule Moi;
        Moi.CacCa = LichTuan.CacCa;
        Moi.CacCa.ThemCuoi(GanNgay(C, Tuan->date()));
        GhiLichTuan(Moi);
        KhungNhapCa->hide();
        DaSua = true; LamMoi(); ThongBao->setText("Đã thêm ca. Hãy xếp lịch trước khi lưu.");
    } catch (const My_stdexcept& E) { BaoLoi(E.LayThongBao()); }
      catch (const std::exception& E) { BaoLoi(E.what()); }
}
void AdminPanel::LapLich() {
    try {
        auto R=TaoRegistry(LichTuan, *DuLieu.NhanSu);
        const auto DS=SchedulerService(*DuLieu.NhanSu,*R,&LichLanCan).LapLichDuKien(20000);
        for (int I=0; I<DS.KichThuoc(); ++I) R->ThemPhanCong(DS[I],*DuLieu.NhanSu);
        GhiLichTuan(ChupLich(*R)); DaSua=true; LamMoi();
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
    DuLieu.Lich.CacCa.ThemCuoi({"T2-SANG",420,900,1,1,true});
    DuLieu.Lich.CacCa.ThemCuoi({"T2-DEM",1320,1800,1,1,true});
    for (int I=0; I<DuLieu.Lich.CacCa.KichThuoc(); ++I) DuLieu.Lich.CacCa[I]=GanNgay(DuLieu.Lich.CacCa[I], Tuan->date());
    DuLieu.TuanBatDau = Tuan->date().toString(Qt::ISODate).toStdString();
    DaSua = true; LamMoi(); ThongBao->setText("Đã nạp 4 nhân viên, 2 ca. Mở Lịch và thay ca để xếp lịch.");
}
void AdminPanel::TimThay() {
    try {
        ChonNguoiThay->clear();
        const int I = BangLich->currentRow();
        if (I < 0) { BaoLoi("Hay chon mot dong phan cong"); return; }
        const auto R=TaoRegistry(LichTuan, *DuLieu.NhanSu);
        const auto DS=SchedulerService(*DuLieu.NhanSu,*R,&LichLanCan).TimNguoiThayCa(LichTuan.PhanCong[I].LayMaPhanCong(),&DuLieu.DuPhong);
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
        auto R=TaoRegistry(LichTuan, *DuLieu.NhanSu);
        const auto Cu=LichTuan.PhanCong[I];
        const auto DS=SchedulerService(*DuLieu.NhanSu,*R,&LichLanCan).TimNguoiThayCa(Cu.LayMaPhanCong(),&DuLieu.DuPhong);
        const auto Ma=ChonNguoiThay->currentData().toString().toStdString(); bool Co=false;
        for (int J=0; J<DS.KichThuoc(); ++J) if (DS[J]->LayMaDinhDanh()==Ma) Co=true;
        if (!Co) { BaoLoi("Nguoi thay khong con du dieu kien"); return; }
        R->HuyPhanCong(Cu.LayMaPhanCong(),"Thay boi "+Ma);
        std::string M=Cu.LayMaPhanCong()+"-thay";
        while (R->TimPhanCong(M)) M+="-1";
        R->ThemPhanCong(ShiftAssignment(M,Ma,Cu.MaCa,Cu.VaiTro),*DuLieu.NhanSu);
        R->XacNhanPhanCong(M,*DuLieu.NhanSu,MaQuanLyHienTai);
        GhiLichTuan(ChupLich(*R)); DaSua=true; LamMoi(); ThongBao->setText("Đã xác nhận người thay; giữ bản cũ cùng lý do hủy.");
    } catch (const My_stdexcept& E) { BaoLoi(E.LayThongBao()); }

}
bool AdminPanel::LuuTep(const QString& Tep) {
    try {
        if (LoiTepLienKet) { BaoLoi("Không thể lưu khi dữ liệu đã liên kết chưa được đọc thành công."); return false; }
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
        const QSignalBlocker Chan(Tuan);
        auto Ngay = QDate::fromString(QString::fromStdString(DuLieu.TuanBatDau), Qt::ISODate);
        bool CoCaTrongTuan = false;
        for (int I = 0; I < DuLieu.Lich.CacCa.KichThuoc(); ++I)
            CoCaTrongTuan |= TuanCaTruc(DuLieu.Lich.CacCa[I]) == Ngay;
        if (!CoCaTrongTuan && !DuLieu.Lich.CacCa.Rong()) Ngay = TuanCaTruc(DuLieu.Lich.CacCa[0]);
        Tuan->setDate(Ngay);
        TuanDangXem = Tuan->date();
        KhungNhapCa->hide();
        DaSua = false;
        LoiTepLienKet = false;
        LamMoi();
        ThongBao->clear();
        return true;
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
    if (BoCucTuan)
        BoCucTuan->setDirection(width() < 580 ? QBoxLayout::TopToBottom : QBoxLayout::LeftToRight);
    if (TrongTrangChinh && BoCucNhanSu) BoCucNhanSu->setDirection(Huong);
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
        auto R=TaoRegistry(LichTuan, *DuLieu.NhanSu); const auto P=LichTuan.PhanCong[I];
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
            const auto DS=SchedulerService(*DuLieu.NhanSu,*R,&LichLanCan).DeXuatTangCuong(P.MaCa,BS,DD,20000);
            for (int J=0; J<DS.KichThuoc(); ++J) R->ThemPhanCong(DS[J],*DuLieu.NhanSu);
        }
        GhiLichTuan(ChupLich(*R)); DaSua=true; LamMoi(); ThongBao->setText("Đã cập nhật phân công. Hãy lưu file để giữ thay đổi.");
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

        AdminFileManager::KiemTraLich(DuLieu.Lich,*Moi);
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
