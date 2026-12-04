#include <QtGlobal>

#include "model/BacSi.h"
#include "model/DieuDuong.h"
#include "model/ShiftAssignment.h"
#include "ui/AdminPanel.h"
#include "ui/StaffPresenter.h"
#include "ui/DemoStyle.h"
#include "service/FatigueService.h"
#include "service/SchedulerService.h"
#include "repository/ScheduleRegistry.h"
#include "repository/StaffFileManager.h"
#include <QAction>
#include <QApplication>
#include <QInputDialog>
#include <QTimeZone>
#include "util/My_stdexcept.h"
#include <QCheckBox>
#include <QCloseEvent>
#include <QComboBox>
#include <QDateEdit>
#include <QDialogButtonBox>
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
#include <QListWidget>
#include <QMenu>
#include <QMessageBox>
#include <QPushButton>
#include <QSizePolicy>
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
#include <QPainter>
#include <QSet>
#include <QSignalBlocker>
#include <QStyle>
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
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
    void paintCell(QPainter* But, const QRect& O, QDate Ngay) const override {
#else
    void paintCell(QPainter* But, const QRect& O, const QDate& Ngay) const override {
#endif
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
        NgayCuoiTuan.setForeground(QColor("#28282B"));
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

class VeNhanVien : public QStyledItemDelegate {
public:
    using QStyledItemDelegate::QStyledItemDelegate;
    void paint(QPainter* But, const QStyleOptionViewItem& Kieu, const QModelIndex& O) const override {
        const auto Dong = O.data().toString().split('\n');
        if (Dong.size() != 2) {
            QStyledItemDelegate::paint(But, Kieu, O);
            return;
        }
        auto Nen = Kieu;
        initStyleOption(&Nen, O);
        Nen.text.clear();
        const auto* KieuVe = Nen.widget ? Nen.widget->style() : QApplication::style();
        KieuVe->drawControl(QStyle::CE_ItemViewItem, &Nen, But, Nen.widget);
        But->save();
        But->setClipRect(Kieu.rect);
        const bool DaChon = Kieu.state & QStyle::State_Selected;
        const int Le = Kieu.rect.left() + 9;
        auto Chu = Kieu.font;
        Chu.setBold(DaChon);
        But->setFont(Chu);
        But->setPen(QColor("#28282B"));
        But->drawText(QRect(Le, Kieu.rect.top() + 3, Kieu.rect.width() - 16, 19), Qt::AlignVCenter,
                      But->fontMetrics().elidedText(Dong[0], Qt::ElideRight, Kieu.rect.width() - 16));
        Chu.setPixelSize(11);
        Chu.setBold(false);
        But->setFont(Chu);
        But->setPen(QColor("#655E75"));
        But->drawText(QRect(Le, Kieu.rect.top() + 23, Kieu.rect.width() - 16, 15), Qt::AlignVCenter,
                      But->fontMetrics().elidedText(Dong[1], Qt::ElideRight, Kieu.rect.width() - 16));
        But->restore();
    }
};

QString NhomCa(const Shift& Ca) {
    if (Ca.LaCaDem()) return "Ca đêm";
    return Ca.LayPhutBatDau() % 1440 < 720 ? "Ca sáng" : "Ca chiều";
}

QString TrangThaiCa(const Schedule& Lich, const Shift& Ca) {
    int SoBS = 0, SoDD = 0;
    bool CoTruongCa = false, ChoXacNhan = false;
    for (int I = 0; I < Lich.PhanCong.KichThuoc(); ++I) {
        const auto& P = Lich.PhanCong[I];
        if (P.MaCa != Ca.LayMaCaTruc() || !P.DangHieuLuc()) continue;
        if (P.VaiTro == AssignmentRole::DieuDuong) ++SoDD;
        else ++SoBS;
        CoTruongCa |= P.VaiTro == AssignmentRole::TruongCa;
        ChoXacNhan |= P.LayTrangThai() == AssignmentStatus::DuKien;
    }
    if (SoBS == 0 && SoDD == 0) return "Chưa xếp người";
    if (SoBS < Ca.SoBacSi || SoDD < Ca.SoDieuDuong || (Ca.CanTruongCa && !CoTruongCa)) return "Thiếu người";
    if (ChoXacNhan) return "Chờ xác nhận";
    return "Đã xác nhận";
}

const QStringList TenTrangThaiPhanCong = {"Dự kiến", "Đã xác nhận", "Đã hủy"};

QString KhoangGioCa(const Shift& Ca) {
    const QTimeZone MuiGio(7 * 3600);
    const auto Dau = QDateTime::fromSecsSinceEpoch(Ca.LayBatDau(), MuiGio);
    const auto Cuoi = QDateTime::fromSecsSinceEpoch(Ca.LayKetThuc(), MuiGio);
    return Dau.toString("HH:mm") + "–" + Cuoi.toString("HH:mm") +
           (Dau.date() != Cuoi.date() ? " hôm sau" : "");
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
bool CoLichSu(const Schedule& L, const std::string& MaCa = {}) {
    for (int I = 0; I < L.PhanCong.KichThuoc(); ++I) {
        const auto& P = L.PhanCong[I];
        if ((MaCa.empty() || P.MaCa == MaCa) && P.LayTrangThai() != AssignmentStatus::DuKien)
            return true;
    }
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
    HangTieuDe = TieuDeTrang;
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
    NutThemNhanSu = Nut(TieuDeTrang, "Thêm nhân viên", "staffOpenAdd");
    NutThemNhanSu->setProperty("primary", true);
    NutDeXuatLich = Nut(TieuDeTrang, "Đề xuất lịch trực", "scheduleGenerate");
    NutDeXuatLich->setProperty("link", true);
    NutDeXuatLich->setToolTip("Đề xuất phân công cho cả tuần đang xem");
    NutDeXuatLich->hide();
    connect(NutDeXuatLich, &QPushButton::clicked, this, [this] { LapLich(); });

    ChonTuan = new QWidget;
    BoCucTuan = new QGridLayout(ChonTuan);
    BoCucTuan->setContentsMargins(0,0,0,0);
    NutTuanTruoc = DemoUi::Nut("‹  Tuần trước", "shiftWeekPrevious");
    Tuan = new ChonNgayTrongTuan;
    Tuan->setObjectName("adminWeek");
    Tuan->setMinimumHeight(40);
    Tuan->setMinimumWidth(185);
    Tuan->setDate(QDate::fromString(QString::fromStdString(DuLieu.TuanBatDau),Qt::ISODate));
    TuanDangXem = Tuan->date();
    NutTuanSau = DemoUi::Nut("Tuần sau  ›", "shiftWeekNext");
    NutTuanNay = DemoUi::Nut("Tuần này", "shiftWeekToday");
    DatBoCucTuan();
    Cot->addWidget(ChonTuan);
    connect(NutTuanTruoc, &QPushButton::clicked, this, [this] { Tuan->setDate(Tuan->date().addDays(-7)); });
    connect(NutTuanSau, &QPushButton::clicked, this, [this] { Tuan->setDate(Tuan->date().addDays(7)); });
    connect(NutTuanNay, &QPushButton::clicked, this, [this] {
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
    if (CacTab) connect(CacTab, &QTabWidget::currentChanged, this, [this](int Trang) {
        NutThemNhanSu->setVisible(Trang == 0);
        NutDeXuatLich->setVisible(Trang == 2);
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
    const bool CoBoTach = TrongTrangChinh && AdminFileManager::CoBoCsv(QFileInfo(DuongDan).absolutePath().toStdString());
    if ((CoBoTach || QFileInfo::exists(DuongDan)) && !NapTep(DuongDan)) {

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
    NutThemNhanSu->setVisible(ChiSo == 0);
    NutDeXuatLich->setVisible(ChiSo == 2);
    DatBoCucTuan();
}

void AdminPanel::DatMaQuanLy(const std::string& Ma) {
    MaQuanLyHienTai = DuLieu.TimQuanLy(Ma) ? Ma : std::string{};
}

void AdminPanel::TaoNhanSu() {
    auto* W = new QWidget;
    W->setObjectName("staffPage");
    W->setStyleSheet(QString::fromUtf8(R"(
QWidget#staffPage { background:#F6F5FA; }
QTabBar#staffGroups::tab, QTabBar#staffGroups::tab:last {
    min-width:124px; padding:9px 8px; border:1px solid #E7E1EF;
    border-radius:7px; margin-right:4px; background:#FDFCFE;
}
QTabBar#staffGroups::tab:selected { background:#EEE9FA; color:#593AB8; border:1px solid #E3D9F8; font-weight:600; }
QPushButton#staffHistory { background:#EEE9FA; border-color:#E3D9F8; color:#593AB8; font-weight:600; }
QPushButton#staffHistory:hover { background:#E6DDF7; }
QPushButton#staffMoreActions::menu-indicator { subcontrol-position:right center; right:13px; }
QTableWidget#staffTable { background:white; border:0; }
QTableWidget#staffTable::item { padding:5px 8px; }
)"));
    auto* Trang = new QVBoxLayout(W);
    Trang->setContentsMargins(0,0,0,0);
    Trang->setSpacing(8);
    Trang->setSizeConstraint(QLayout::SetMinimumSize);
    BoLocNhanSu = new QBoxLayout(QBoxLayout::LeftToRight);
    Trang->addLayout(BoLocNhanSu);
    NhomNhanSu = new QTabBar;
    NhomNhanSu->setObjectName("staffGroups");
    NhomNhanSu->setAccessibleName("Nhóm nhân sự");
    NhomNhanSu->setDrawBase(false);
    NhomNhanSu->setExpanding(false);
    NhomNhanSu->setElideMode(Qt::ElideNone);
    NhomNhanSu->addTab("Bác sĩ");
    NhomNhanSu->addTab("Điều dưỡng");
    BoLocNhanSu->addWidget(NhomNhanSu);
    TimNhanSu = new QLineEdit;
    TimNhanSu->setObjectName("staffSearchEmployee");
    TimNhanSu->setPlaceholderText("Tìm theo họ tên");
    TimNhanSu->setAccessibleName("Tìm nhân viên theo tên");
    TimNhanSu->setClearButtonEnabled(true);
    BoLocNhanSu->addWidget(TimNhanSu, 1);

    BoCucNhanSu = new QGridLayout;
    BoCucNhanSu->setSpacing(10);
    Trang->addLayout(BoCucNhanSu, 1);
    auto* KhungDanhSach = new QFrame;
    KhungDanhSach->setObjectName("card");
    auto* DanhSach = new QVBoxLayout(KhungDanhSach);
    DanhSach->setContentsMargins(12,10,12,10);
    BoCucNhanSu->addWidget(KhungDanhSach, 0, 0);
    NhanSuTrong = DemoUi::Nhan({}, "muted");
    NhanSuTrong->setWordWrap(true);
    DanhSach->addWidget(NhanSuTrong);
    NutNapMau = Nut(DanhSach, "Nạp mẫu nhân sự + ca", "adminSeed");
    connect(NutNapMau, &QPushButton::clicked, this, [this] { NapMau(); });
    BangNhanSu = Bang(DanhSach, {"Nhân viên", "Giờ đã xếp", "Mệt mỏi cao nhất", "Dự phòng"}, "staffTable");
    BangNhanSu->setAccessibleName("Danh sách nhân sự theo vai trò");
    BangNhanSu->horizontalHeaderItem(2)->setToolTip("Điểm cao nhất trong tuần theo lịch và thời gian nghỉ.");
    BangNhanSu->horizontalHeader()->setMinimumSectionSize(65);
    BangNhanSu->horizontalHeader()->setSectionResizeMode(0,QHeaderView::Stretch);
    BangNhanSu->horizontalHeader()->setDefaultAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    BangNhanSu->setItemDelegateForColumn(0, new VeNhanVien(BangNhanSu));
    BangNhanSu->verticalHeader()->setDefaultSectionSize(42);
    BangNhanSu->setShowGrid(false);
    BangNhanSu->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);

    auto* KhungBenPhai = new QWidget;
    auto* CotHoSo = new QVBoxLayout(KhungBenPhai);
    CotHoSo->setContentsMargins(0,0,0,0);
    BoCucNhanSu->addWidget(KhungBenPhai, 0, 1);
    BoCucNhanSu->setColumnStretch(0, 7);
    BoCucNhanSu->setColumnStretch(1, 4);
    QPushButton* Sua = nullptr;
    QAction* Xoa = nullptr;
    TaoHoSoNhanSu(CotHoSo, Sua, Xoa);

    KhungNhapNhanSu = new QFrame;
    KhungNhapNhanSu->setObjectName("card");
    auto* BieuMau = new QVBoxLayout(KhungNhapNhanSu);
    BieuMau->setContentsMargins(14,12,14,12);
    CotHoSo->addWidget(KhungNhapNhanSu);
    TieuDeBieuMauNhanSu = DemoUi::Nhan({}, "section");
    BieuMau->addWidget(TieuDeBieuMauNhanSu);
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
            for (int I = 2; I <= static_cast<int>(CapBac::TruongKhoa); ++I)
                CapNV->addItem(StaffPresenter::TenCapBac(static_cast<CapBac>(I)), I);
        } else {
            for (int I = 0; I < 2; ++I) CapNV->addItem(StaffPresenter::TenCapBac(static_cast<CapBac>(I)), I);
        }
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
    Sua->setToolTip("Mở biểu mẫu của nhân viên đã chọn.");
    auto* CapNhat = Nut(ThaoTacBieuMau,"Cập nhật theo mã","staffUpdate");
    CapNhat->setProperty("primary",true);
    CapNhat->setToolTip("Cập nhật nhân viên có thể cần xếp lại lịch.");
    auto* Huy = Nut(ThaoTacBieuMau,"Hủy","staffCancel");
    connect(Huy,&QPushButton::clicked,this,[this] { ChonBieuMauNhanSu(false); });
    connect(NutThemNhanSu,&QPushButton::clicked,this,[this, Them, CapNhat] {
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
        ChonBieuMauNhanSu(true);
        MaNV->setFocus();
    });
    BieuMau->addStretch();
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
        ChonBieuMauNhanSu(true, true);
        TenNV->setFocus();
    });
    connect(Xoa,&QAction::triggered,this,[this] {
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
    connect(TimNhanSu, &QLineEdit::textChanged, this, &AdminPanel::LamMoiNhanSu);
    connect(NhomNhanSu, &QTabBar::currentChanged, this, [this] {
        ChonBieuMauNhanSu(false);
        LamMoiNhanSu();
    });
    connect(BangNhanSu, &QTableWidget::itemSelectionChanged, this, &AdminPanel::HienHoSoNhanSu);
    const auto CuonDenHoSo = [this] {
        if (NhanVienDangChon() && KhungHoSoNhanSu->isVisible()) CuonDenNhanSu(KhungHoSoNhanSu);
    };
    connect(BangNhanSu, &QTableWidget::cellClicked, this, CuonDenHoSo);
    connect(BangNhanSu, &QTableWidget::cellActivated, this, CuonDenHoSo);
    ChonBieuMauNhanSu(false);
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
    NhanMaCa = new QLabel;
    NhanMaCa->setObjectName("shiftId");
    F->addRow("Mã ca (tự động)", NhanMaCa);
    NgayCa = new QComboBox; NgayCa->setObjectName("shiftDay");
    NgayCa->addItems({"Thứ Hai","Thứ Ba","Thứ Tư","Thứ Năm","Thứ Sáu","Thứ Bảy","Chủ nhật"});
    F->addRow("Ngày bắt đầu",NgayCa);
    GioDau = new QTimeEdit(QTime(7,0));
    GioDau->setObjectName("shiftStartTime");
    GioDau->setDisplayFormat("HH:mm");
    F->addRow("Giờ bắt đầu",GioDau);
    ThoiLuongCa = new QComboBox;
    ThoiLuongCa->setObjectName("shiftDuration");
    for (int SoGio : {8, 12, 16, 24}) ThoiLuongCa->addItem(QString("%1 giờ").arg(SoGio), SoGio);
    F->addRow("Thời lượng ca",ThoiLuongCa);
    GioCuoi = new QLabel;
    GioCuoi->setObjectName("shiftEndTime");
    F->addRow("Giờ kết thúc",GioCuoi);
    connect(GioDau,&QTimeEdit::timeChanged,this,&AdminPanel::HienGioKetThucCa);
    connect(ThoiLuongCa,qOverload<int>(&QComboBox::currentIndexChanged),this,&AdminPanel::HienGioKetThucCa);
    HienGioKetThucCa();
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
            NgayCa->setFocus();
            return;
        }
        NhanMaCa->setText(QString::fromStdString(AdminFileManager::TaoMaCa(DuLieu.Lich)));
        NgayCa->setCurrentIndex(0);
        GioDau->setTime(QTime(7,0));
        ThoiLuongCa->setCurrentIndex(0);
        SoBS->setValue(1);
        SoDD->setValue(1);
        TruongCa->setChecked(true);
        KhungNhapCa->show();
        NgayCa->setFocus();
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
    auto* CacNutCa = new QVBoxLayout;
    NutXemPhanCong = Nut(CacNutCa,"Xem phân công","shiftViewAssignments");
    NutPhanCongThuCong = Nut(CacNutCa,"Phân công thủ công…","shiftManualAssign");
    ChiTiet->addLayout(CacNutCa);
    DanhSach->addLayout(ChiTiet);
    auto* ThaoTac = new QHBoxLayout;
    ThaoTac->addStretch();
    NutXoaCa = Nut(ThaoTac,"Xóa ca đã chọn…","shiftDelete");
    DanhSach->addLayout(ThaoTac);
    DanhSach->addStretch();
    connect(BangCa, &QTableWidget::currentItemChanged, this, [this] { HienChiTietCa(); });
    connect(NutXoaCa, &QPushButton::clicked, this, [this] { XoaCa(); });
    connect(NutXemPhanCong, &QPushButton::clicked, this, [this] { XemPhanCong(); });
    connect(NutPhanCongThuCong, &QPushButton::clicked, this, &AdminPanel::PhanCongThuCong);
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
    const bool CoTheThem = LichTuan.CacCa.KichThuoc() < 32;
    NutThemCa->setEnabled(CoTheThem);
    NutThemCa->setToolTip(CoTheThem ? QString() : "Tuần này đã đủ 32 ca.");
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
            O->setForeground(QColor(ThieuNguoi ? "#963B18" : TrangThai == "Chờ xác nhận" ? "#82520C" : "#505860"));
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
    const bool CoLichSuCa = Ca && CoLichSu(LichTuan, Ca->LayMaCaTruc());
    NutXoaCa->setVisible(Ca != nullptr);
    NutXoaCa->setEnabled(Ca && !CoLichSuCa);
    NutXoaCa->setToolTip(CoLichSuCa ? "Ca này có phân công đã xác nhận hoặc đã hủy." : QString());
    const bool ThieuNguoi = Ca && CanXepNguoi(TrangThaiCa(LichTuan,*Ca));
    NutXemPhanCong->setText(ThieuNguoi ? "Mở đề xuất lịch" : "Xem phân công");
    NutXemPhanCong->setToolTip(ThieuNguoi ? "Mở Đề xuất lịch trực để bổ sung người cho tuần đang xem." : QString());
    NutXemPhanCong->setEnabled(Ca != nullptr);
    const bool ConViTri = Ca && !SchedulerService::TimVaiTroConTrong(*Ca, LichTuan).Rong();
    NutPhanCongThuCong->setVisible(ConViTri);
    NutPhanCongThuCong->setEnabled(ConViTri);
    if (!Ca) {
        ChiTietCa->setText("Chọn ca để xem thời gian và nhu cầu nhân sự.");
        return;
    }
    ChiTietCa->setText(QString("%1 · %2 · %3\n%4 → %5 · %6 giờ\nCần %7 bác sĩ, %8 điều dưỡng%9")
        .arg(TenNgay[NgayCaTruc(*Ca).dayOfWeek() - 1], NhomCa(*Ca),
             QString::fromStdString(Ca->LayMaCaTruc()), ThoiDiem(Ca->LayBatDau()), ThoiDiem(Ca->LayKetThuc()))
        .arg(Ca->TinhSoGio()).arg(Ca->SoBacSi).arg(Ca->SoDieuDuong).arg(Ca->CanTruongCa ? " · cần trưởng ca" : ""));
}

void AdminPanel::PhanCongThuCong() {
    const auto* DangChon = CaDangChon();
    if (!DangChon) return;
    const auto Ca = *DangChon;
    const auto VaiTroTrong = SchedulerService::TimVaiTroConTrong(Ca, LichTuan);
    if (VaiTroTrong.Rong()) return;

    QDialog Hop(this);
    Hop.setWindowTitle("Phân công thủ công");
    auto* Cot = new QVBoxLayout(&Hop);
    auto* ChiTiet = DemoUi::Nhan(QString("%1 · %2 → %3").arg(
        DemoUi::Chu(Ca.LayMaCaTruc()), ThoiDiem(Ca.LayBatDau()), ThoiDiem(Ca.LayKetThuc())));
    ChiTiet->setWordWrap(true);
    Cot->addWidget(ChiTiet);
    auto* BieuMau = new QFormLayout;
    Cot->addLayout(BieuMau);
    auto* ViTri = new QComboBox;
    ViTri->setObjectName("manualAssignmentRole");
    for (int I = 0; I < VaiTroTrong.KichThuoc(); ++I)
        ViTri->addItem(VaiTro(VaiTroTrong[I]), static_cast<int>(VaiTroTrong[I]));
    BieuMau->addRow("Vai trò", ViTri);
    auto* Nguoi = new QComboBox;
    Nguoi->setObjectName("manualAssignmentStaff");
    Nguoi->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
    Nguoi->setMinimumContentsLength(26);
    BieuMau->addRow("Nhân viên", Nguoi);

    auto* ThaoTac = new QDialogButtonBox;
    auto* Them = ThaoTac->addButton("Thêm dự kiến", QDialogButtonBox::AcceptRole);
    Them->setObjectName("manualAssignmentAdd");
    ThaoTac->addButton("Hủy", QDialogButtonBox::RejectRole);
    Cot->addWidget(ThaoTac);
    connect(ThaoTac, &QDialogButtonBox::accepted, &Hop, &QDialog::accept);
    connect(ThaoTac, &QDialogButtonBox::rejected, &Hop, &QDialog::reject);
    connect(Nguoi, qOverload<int>(&QComboBox::currentIndexChanged), &Hop, [Them](int I) { Them->setEnabled(I > 0); });

    const auto CapNhatUngVien = [this, ViTri, Nguoi, Ca] {
        Nguoi->clear();
        Nguoi->addItem("Chọn nhân viên");
        const auto Vai = static_cast<AssignmentRole>(ViTri->currentData().toInt());
        for (int I = 0; I < DuLieu.NhanSu->KichThuoc(); ++I) {
            const auto& NV = DuLieu.NhanSu->Lay(I);
            if (SchedulerService::CoThePhanCong(NV, Ca, Vai, LichTuan, {}, &LichLanCan))
                Nguoi->addItem(DemoUi::Chu(NV.LayHoTen()) + " · " + DemoUi::Chu(NV.LayMaDinhDanh()),
                               DemoUi::Chu(NV.LayMaDinhDanh()));
        }
        if (Nguoi->count() == 1) Nguoi->setItemText(0, "Không có người đủ điều kiện");
        Nguoi->setEnabled(Nguoi->count() > 1);
    };
    connect(ViTri, qOverload<int>(&QComboBox::currentIndexChanged), &Hop, CapNhatUngVien);

    try {
        CapNhatUngVien();
        if (Hop.exec() != QDialog::Accepted || Nguoi->currentIndex() <= 0) return;
        ThemPhanCongThuCong(Ca.LayMaCaTruc(), Nguoi->currentData().toString().toStdString(),
                           static_cast<AssignmentRole>(ViTri->currentData().toInt()));
    } catch (const My_stdexcept& E) { BaoLoi(E.LayThongBao()); }
      catch (const std::exception& E) { BaoLoi(E.what()); }
}

void AdminPanel::ThemPhanCongThuCong(const std::string& MaCa, const std::string& MaNhanVien, AssignmentRole Vai) {
    const auto* Ca = TimCa(LichTuan, MaCa);
    const auto* NhanVien = DuLieu.NhanSu->Tim(MaNhanVien);
    if (!Ca || !NhanVien) { BaoLoi("Không tìm thấy ca hoặc nhân viên."); return; }
    const auto VaiTroTrong = SchedulerService::TimVaiTroConTrong(*Ca, LichTuan);
    bool ConCho = false;
    for (int I = 0; I < VaiTroTrong.KichThuoc(); ++I) ConCho |= VaiTroTrong[I] == Vai;
    if (!ConCho || !SchedulerService::CoThePhanCong(*NhanVien, *Ca, Vai, LichTuan, {}, &LichLanCan)) {
        BaoLoi("Vị trí đã đủ người hoặc nhân viên không còn đủ điều kiện.");
        return;
    }
    auto R = TaoRegistry(LichTuan, *DuLieu.NhanSu);
    const ShiftAssignment Moi(MaNhanVien, MaCa, Vai);
    const auto& MaGoc = Moi.LayMaPhanCong();
    auto Ma = MaGoc;
    for (int HauTo = 1; R->TimPhanCong(Ma); ++HauTo) Ma = MaGoc + "-" + std::to_string(HauTo);
    R->ThemPhanCong(ShiftAssignment(Ma, MaNhanVien, MaCa, Vai), *DuLieu.NhanSu);
    GhiLichTuan(ChupLich(*R));
    DaSua = true;
    LamMoi();
    ThongBao->setText("Đã thêm phân công dự kiến. Mở Lịch và thay ca để xác nhận.");
}

void AdminPanel::XemPhanCong() {
    const auto* Ca = CaDangChon();
    if (!Ca) return;
    const auto Ma = Ca->LayMaCaTruc();
    const bool ThieuNguoi = CanXepNguoi(TrangThaiCa(LichTuan,*Ca));
    NgayPhanCong = NgayCaTruc(*Ca);
    const QSignalBlocker ChanLoc(LocPhanCong);
    LocPhanCong->setCurrentIndex(0);
    CapNhatNgayPhanCong();
    CapNhatBangPhanCong();
    if (MoTrangLich) MoTrangLich();
    else if (CacTab) CacTab->setCurrentIndex(2);
    else ChonTrang(2, "Lịch và thay ca");
    if (ThieuNguoi) {
        // Bỏ dòng ca cũ và đưa nút đề xuất của tuần hiện tại vào tầm nhìn.
        BangLich->setCurrentItem(nullptr);
        HienChiTietPhanCong();
        NutDeXuatLich->setFocus();
        return;
    }
    for (int I = 0; I < LichTuan.PhanCong.KichThuoc(); ++I) {
        const auto& PhanCong = LichTuan.PhanCong[I];
        if (PhanCong.MaCa != Ma || !PhanCong.DangHieuLuc()) continue;
        ChonDongPhanCong(DemoUi::Chu(PhanCong.LayMaPhanCong()));
        CuonDenChiTietPhanCong();
        break;
    }
}

void AdminPanel::XoaCa() {
    const auto* Ca = CaDangChon();
    if (!Ca) return;
    const auto MaCa = Ca->LayMaCaTruc();
    if (CoLichSu(LichTuan, MaCa)) return;
    const auto CauHoi = QString("Xóa ca %1? Các phân công dự kiến của ca này (nếu có) cũng sẽ bị xóa.")
                            .arg(DemoUi::Chu(MaCa));
    if (QMessageBox::question(this, "Xóa ca", CauHoi,
                              QMessageBox::Yes | QMessageBox::No, QMessageBox::No) != QMessageBox::Yes) return;
    try {
        Schedule ConLai;
        // Giữ lại các ca khác cùng toàn bộ phân công của chúng.
        for (int I = 0; I < LichTuan.CacCa.KichThuoc(); ++I)
            if (LichTuan.CacCa[I].LayMaCaTruc() != MaCa) ConLai.CacCa.ThemCuoi(LichTuan.CacCa[I]);
        for (int I = 0; I < LichTuan.PhanCong.KichThuoc(); ++I)
            if (LichTuan.PhanCong[I].MaCa != MaCa) ConLai.PhanCong.ThemCuoi(LichTuan.PhanCong[I]);
        GhiLichTuan(ConLai);
        DaSua = true;
        LamMoi();
        ThongBao->setText(QString("Đã xóa ca %1.").arg(DemoUi::Chu(MaCa)));
    } catch (const My_stdexcept& E) { BaoLoi(E.LayThongBao()); }
      catch (const std::exception& E) { BaoLoi(E.what()); }
}

void AdminPanel::TaoLich() {
    auto* W = new QWidget;
    W->setObjectName("schedulePage");
    W->setStyleSheet(QString::fromUtf8(R"(
QWidget#schedulePage { background:#F6F5FA; }
QPushButton[ngayLich="true"] { text-align:left; padding:6px 9px; font-size:12px; }
QPushButton[ngayLich="true"]:checked { color:#5532B7; background:#F0E9FF; border-color:#BFA7EF; font-weight:600; }
QWidget#scheduleShiftGroup { background:#F1EEF7; }
QTableWidget#scheduleTable { background:white; border:0; }
QTableWidget#scheduleTable::item { padding:4px 8px; }
QHeaderView::section { background:#F7F5FA; }
QListWidget#replacementCandidates { background:white; border:1px solid #E5DFEE; border-radius:7px; }
QListWidget#replacementCandidates::item { padding:4px 8px; }
QListWidget#replacementCandidates::item:selected { color:#443177; background:#EEE7FB; }
)"));
    auto* Cot = new QVBoxLayout(W);
    Cot->setContentsMargins(0, 0, 0, 0);
    Cot->setSpacing(8);

    DaiNgay = new QGridLayout;
    DaiNgay->setSpacing(5);
    Cot->addLayout(DaiNgay);
    for (int I = 0; I < static_cast<int>(NutNgay.size()); ++I) {
        auto* Nut = DemoUi::Nut({}, qPrintable(QString("scheduleDay%1").arg(I)));
        NutNgay[I] = Nut;
        Nut->setCheckable(true);
        Nut->setAutoExclusive(true);
        Nut->setProperty("ngayLich", true);
        Nut->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Fixed);
        Nut->setMinimumHeight(54);
        connect(Nut, &QPushButton::clicked, this, [this, I] {
            const auto Ngay = Tuan->date().addDays(I);
            if (Ngay == NgayPhanCong) return;
            NgayPhanCong = Ngay;
            ThongBao->clear();
            CapNhatBangPhanCong();
        });
    }

    BoCucLich = new QBoxLayout(QBoxLayout::LeftToRight);
    BoCucLich->setSpacing(12);
    Cot->addLayout(BoCucLich, 1);
    auto* KhungDanhSach = new QFrame;
    KhungDanhSach->setObjectName("card");
    auto* DanhSach = new QVBoxLayout(KhungDanhSach);
    DanhSach->setContentsMargins(14, 10, 14, 8);
    auto* TieuDeDanhSach = new QHBoxLayout;
    TieuDeDanhSach->addWidget(DemoUi::Nhan("Phân công", "section"), 1);
    LocPhanCong = new QComboBox;
    LocPhanCong->setObjectName("scheduleStatusFilter");
    LocPhanCong->setAccessibleName("Lọc phân công theo trạng thái");
    LocPhanCong->addItem("Tất cả trạng thái", -1);
    for (int I = 0; I < TenTrangThaiPhanCong.size(); ++I)
        LocPhanCong->addItem(TenTrangThaiPhanCong[I], I);
    TieuDeDanhSach->addWidget(LocPhanCong);
    DanhSach->addLayout(TieuDeDanhSach);
    LichNgayTrong = DemoUi::Nhan({}, "muted");
    LichNgayTrong->setWordWrap(true);
    DanhSach->addWidget(LichNgayTrong);
    BangLich = Bang(DanhSach, {"Nhân viên", "Vai trò", "Trạng thái"}, "scheduleTable");
    BangLich->setAccessibleName("Danh sách phân công theo ngày và theo ca");
    BangLich->setShowGrid(false);
    BangLich->verticalHeader()->setDefaultSectionSize(32);
    BangLich->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    BangLich->horizontalHeader()->setDefaultAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    BangLich->horizontalHeader()->setMinimumSectionSize(75);
    BangLich->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    BangLich->setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
    BangLich->setMinimumHeight(174);
    BoCucLich->addWidget(KhungDanhSach, 7);

    TaoChiTietPhanCong();
    BoCucLich->addWidget(KhungPhanCong, 4);
    connect(LocPhanCong, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, [this] { CapNhatBangPhanCong(); });
    connect(BangLich, &QTableWidget::itemSelectionChanged, this, [this] { HienChiTietPhanCong(); });
    connect(BangLich, &QTableWidget::cellClicked, this, &AdminPanel::CuonDenChiTietPhanCong);
    connect(BangLich, &QTableWidget::cellActivated, this, &AdminPanel::CuonDenChiTietPhanCong);
    DatBoCucLich();
    ThemTrang(W, "Lịch và thay ca");
}

void AdminPanel::TaoChiTietPhanCong() {
    KhungPhanCong = new QStackedWidget;
    auto* ChiTiet = new QFrame;
    ChiTiet->setObjectName("card");
    auto* Cot = new QVBoxLayout(ChiTiet);
    Cot->setContentsMargins(14, 12, 14, 12);
    Cot->addWidget(DemoUi::Nhan("Chi tiết phân công", "section"));
    TenNguoiPhanCong = DemoUi::Nhan({}, "section");
    TenNguoiPhanCong->setWordWrap(true);
    Cot->addWidget(TenNguoiPhanCong);
    VaiTroVaTrangThai = DemoUi::Nhan({}, "muted");
    VaiTroVaTrangThai->setWordWrap(true);
    Cot->addWidget(VaiTroVaTrangThai);
    ChiTietPhanCong = DemoUi::Nhan({});
    ChiTietPhanCong->setObjectName("adminAssignmentDetail");
    ChiTietPhanCong->setProperty("adminDetail", true);
    ChiTietPhanCong->setWordWrap(true);
    Cot->addWidget(ChiTietPhanCong);
    NutXacNhan = Nut(Cot, "Xác nhận phân công", "assignmentConfirm");
    NutXacNhan->setProperty("primary", true);
    NutTimThay = Nut(Cot, "Tìm người thay", "replacementFind");
    NutThaoTac = Nut(Cot, "Thao tác khác", "assignmentMore");
    Cot->addStretch();
    auto* Menu = new QMenu(NutThaoTac);
    MucHuy = Menu->addAction("Hủy phân công…");
    MucHuy->setObjectName("assignmentCancel");
    auto* TangCuong = Menu->addAction("Đề xuất tăng cường…");
    TangCuong->setObjectName("scheduleReinforce");
    NutThaoTac->setMenu(Menu);
    connect(NutXacNhan, &QPushButton::clicked, this, [this] { ThaoTacPhanCong(0); });
    connect(NutTimThay, &QPushButton::clicked, this, &AdminPanel::TimThay);
    connect(MucHuy, &QAction::triggered, this, [this] { ThaoTacPhanCong(1); });
    connect(TangCuong, &QAction::triggered, this, [this] { ThaoTacPhanCong(2); });
    KhungPhanCong->addWidget(ChiTiet);

    auto* ThayCa = new QFrame;
    ThayCa->setObjectName("card");
    auto* NoiDung = new QVBoxLayout(ThayCa);
    NoiDung->setContentsMargins(14, 12, 14, 12);
    auto* HangDau = new QHBoxLayout;
    HangDau->addWidget(DemoUi::Nhan("Thay ca", "section"), 1);
    auto* QuayLai = Nut(HangDau, "Quay lại", "replacementBack");
    NoiDung->addLayout(HangDau);
    CaCanThay = DemoUi::Nhan({});
    CaCanThay->setWordWrap(true);
    NoiDung->addWidget(CaCanThay);
    SoNguoiThay = DemoUi::Nhan({}, "muted");
    SoNguoiThay->setWordWrap(true);
    NoiDung->addWidget(SoNguoiThay);
    ChonNguoiThay = new QListWidget;
    ChonNguoiThay->setObjectName("replacementCandidates");
    ChonNguoiThay->setAccessibleName("Người thay ca đủ điều kiện");
    ChonNguoiThay->setSelectionMode(QAbstractItemView::SingleSelection);
    ChonNguoiThay->setFixedHeight(98);
    ChonNguoiThay->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    NoiDung->addWidget(ChonNguoiThay);
    NutXacNhanThay = Nut(NoiDung, "Xác nhận thay ca", "replacementApply");
    NutXacNhanThay->setProperty("primary", true);
    auto* LichSu = DemoUi::Nhan("Phân công cũ sẽ được lưu trong lịch sử.", "muted");
    LichSu->setWordWrap(true);
    NoiDung->addWidget(LichSu);
    NoiDung->addStretch();
    connect(QuayLai, &QPushButton::clicked, this, [this] {
        HienChiTietPhanCong();
        NutTimThay->setFocus();
    });
    connect(ChonNguoiThay, &QListWidget::itemSelectionChanged, this, [this] {
        NutXacNhanThay->setEnabled(!ChonNguoiThay->selectedItems().isEmpty());
    });
    connect(NutXacNhanThay, &QPushButton::clicked, this, &AdminPanel::ThayNguoi);
    KhungPhanCong->addWidget(ThayCa);
}

void AdminPanel::CuonDenChiTietPhanCong() {
    if (BoCucLich->direction() != QBoxLayout::TopToBottom || !PhanCongDangChon()) return;
    auto* Trang = CacTrang ? CacTrang->currentWidget() : CacTab->currentWidget();
    if (auto* Cuon = qobject_cast<QScrollArea*>(Trang)) Cuon->ensureWidgetVisible(KhungPhanCong, 0, 8);
}

void AdminPanel::DatBoCucTuan() {
    if (!BoCucTuan || !NutTuanNay) return;
    auto* Cot = static_cast<QVBoxLayout*>(layout());
    const bool CungHangTieuDe = CacTrang && CacTrang->currentIndex() == 0 && width() >= 850;
    // Dùng chung thanh tuần. Trên trang Nhân sự rộng, đặt cạnh tiêu đề để dành chỗ cho hồ sơ.
    if (CungHangTieuDe && HangTieuDe->indexOf(ChonTuan) < 0) {
        Cot->removeWidget(ChonTuan);
        HangTieuDe->insertWidget(1, ChonTuan);
    } else if (!CungHangTieuDe && HangTieuDe->indexOf(ChonTuan) >= 0) {
        HangTieuDe->removeWidget(ChonTuan);
        Cot->insertWidget(2, ChonTuan);
    }
    const int SoCot = width() < 580 ? 2 : 4;
    if (SoCotTuan == SoCot) return;
    SoCotTuan = SoCot;
    QWidget* CacNut[] = {NutTuanTruoc, Tuan, NutTuanSau, NutTuanNay};
    for (auto* Nut : CacNut) BoCucTuan->removeWidget(Nut);
    for (int I = 0; I < 4; ++I) BoCucTuan->addWidget(CacNut[I], I / SoCot, I % SoCot);
    BoCucTuan->setColumnStretch(4, SoCot == 4 ? 1 : 0);
    BoCucTuan->setColumnStretch(1, SoCot == 2 ? 1 : 0);
    // Giữ đủ chỗ cho hai hàng kể cả khi thanh tuần vừa hiện sau khi đổi trang.
    const auto CaoNut = [](const QWidget* Nut) { return std::max(Nut->minimumHeight(), Nut->sizeHint().height()); };
    const int CaoDau = std::max(CaoNut(NutTuanTruoc), CaoNut(Tuan));
    const int CaoCuoi = std::max(CaoNut(NutTuanSau), CaoNut(NutTuanNay));
    ChonTuan->setMinimumHeight(SoCot == 2 ? CaoDau + BoCucTuan->verticalSpacing() + CaoCuoi
                                         : std::max(CaoDau, CaoCuoi));
}

void AdminPanel::DatBoCucLich() {
    if (!BoCucLich) return;
    BoCucLich->setDirection(width() < 850 ? QBoxLayout::TopToBottom : QBoxLayout::LeftToRight);
    const int SoCot = width() < 610 ? 3 : width() < 850 ? 4 : 7;
    if (SoCot == SoCotNgay) return;
    SoCotNgay = SoCot;
    for (auto* Nut : NutNgay) DaiNgay->removeWidget(Nut);
    for (int I = 0; I < static_cast<int>(NutNgay.size()); ++I) {
        DaiNgay->setColumnStretch(I, I < SoCot ? 1 : 0);
        DaiNgay->addWidget(NutNgay[I], I / SoCot, I % SoCot);
    }
}

void AdminPanel::CapNhatNgayPhanCong() {
    const QDate Dau = Tuan->date();
    if (!(NgayPhanCong >= Dau && NgayPhanCong <= Dau.addDays(6))) NgayPhanCong = Dau;
    std::array<int, 7> SoPhanCongTheoNgay{};
    for (int I = 0; I < LichTuan.PhanCong.KichThuoc(); ++I) {
        const auto* Ca = TimCa(LichTuan, LichTuan.PhanCong[I].MaCa);
        if (Ca) ++SoPhanCongTheoNgay[NgayCaTruc(*Ca).dayOfWeek() - 1];
    }
    for (int I = 0; I < static_cast<int>(NutNgay.size()); ++I) {
        const auto Ngay = Dau.addDays(I);
        const auto So = SoPhanCongTheoNgay[I];
        NutNgay[I]->setText(QString("%1 · %2\n%3").arg(TenNgay[I], Ngay.toString("dd/MM"),
            So ? QString("%1 phân công").arg(So) : QString("Chưa phân công")));
        NutNgay[I]->setChecked(Ngay == NgayPhanCong);
    }
}

const ShiftAssignment* AdminPanel::PhanCongDangChon() const {
    const auto CacO = BangLich->selectedItems();
    if (CacO.isEmpty()) return nullptr;
    const auto Ma = BangLich->item(CacO.front()->row(), 0)->data(Qt::UserRole).toString();
    if (Ma.isEmpty()) return nullptr;
    for (int I = 0; I < LichTuan.PhanCong.KichThuoc(); ++I)
        if (DemoUi::Chu(LichTuan.PhanCong[I].LayMaPhanCong()) == Ma) return &LichTuan.PhanCong[I];
    return nullptr;
}

void AdminPanel::ChonDongPhanCong(const QString& Ma) {
    for (int I = 0; I < BangLich->rowCount(); ++I) {
        auto* O = BangLich->item(I, 0);
        if (O->data(Qt::UserRole).toString() != Ma) continue;
        BangLich->setCurrentCell(I, 0);
        BangLich->scrollToItem(O);
        return;
    }
}

void AdminPanel::CapNhatBangPhanCong() {
    const auto* ODangChon = BangLich->item(BangLich->currentRow(), 0);
    const auto MaDaChon = ODangChon ? ODangChon->data(Qt::UserRole).toString() : QString();
    const QSignalBlocker Chan(BangLich);
    BangLich->clearSpans();
    BangLich->setRowCount(0);

    std::vector<const Shift*> CaTrongNgay;
    for (int I = 0; I < LichTuan.CacCa.KichThuoc(); ++I) {
        const auto& Ca = LichTuan.CacCa[I];
        if (NgayCaTruc(Ca) == NgayPhanCong) CaTrongNgay.push_back(&Ca);
    }
    std::stable_sort(CaTrongNgay.begin(), CaTrongNgay.end(), [](const Shift* A, const Shift* B) {
        return A->LayBatDau() < B->LayBatDau();
    });
    const int TrangThaiLoc = LocPhanCong->currentData().toInt();
    const QColor MauTrangThai[] = {QColor("#82520C"), QColor("#23634E"), QColor("#655E75")};
    for (const auto* Ca : CaTrongNgay) {
        std::vector<const ShiftAssignment*> CacPhanCong;
        for (int I = 0; I < LichTuan.PhanCong.KichThuoc(); ++I) {
            const auto& P = LichTuan.PhanCong[I];
            if (P.MaCa == Ca->LayMaCaTruc() &&
                (TrangThaiLoc < 0 || TrangThaiLoc == static_cast<int>(P.LayTrangThai())))
                CacPhanCong.push_back(&P);
        }
        if (CacPhanCong.empty()) continue;

        int Dong = BangLich->rowCount();
        BangLich->insertRow(Dong);
        BangLich->setSpan(Dong, 0, 1, BangLich->columnCount());
        auto* Nhom = new QTableWidgetItem(NhomCa(*Ca) + "   " + KhoangGioCa(*Ca));
        Nhom->setToolTip(DemoUi::Chu(Ca->LayMaCaTruc()));
        Nhom->setFlags(Qt::ItemIsEnabled);
        BangLich->setItem(Dong, 0, Nhom);
        auto* TieuDeCa = new QWidget;
        TieuDeCa->setObjectName("scheduleShiftGroup");
        TieuDeCa->setAttribute(Qt::WA_TransparentForMouseEvents);
        auto* Hang = new QHBoxLayout(TieuDeCa);
        Hang->setContentsMargins(10, 0, 10, 0);
        auto* TenCa = DemoUi::Nhan(Nhom->text());
        auto Chu = TenCa->font();
        Chu.setBold(true);
        TenCa->setFont(Chu);
        Hang->addWidget(TenCa, 1);
        Hang->addWidget(DemoUi::Nhan(QString("%1 phân công").arg(CacPhanCong.size()), "muted"));
        BangLich->setCellWidget(Dong++, 0, TieuDeCa);
        for (const auto* P : CacPhanCong) {
            BangLich->insertRow(Dong);
            const auto* NV = DuLieu.NhanSu->Tim(P->MaNhanVien);
            const int TrangThai = static_cast<int>(P->LayTrangThai());
            O(BangLich, Dong, 0, NV ? DemoUi::Chu(NV->LayHoTen()) : DemoUi::Chu(P->MaNhanVien));
            BangLich->item(Dong, 0)->setData(Qt::UserRole, DemoUi::Chu(P->LayMaPhanCong()));
            BangLich->item(Dong, 0)->setToolTip(BangLich->item(Dong, 0)->text() + " · " + DemoUi::Chu(P->MaNhanVien));
            O(BangLich, Dong, 1, VaiTro(P->VaiTro));
            O(BangLich, Dong, 2, TenTrangThaiPhanCong[TrangThai]);
            BangLich->item(Dong, 2)->setForeground(MauTrangThai[TrangThai]);
            BangLich->item(Dong, 2)->setToolTip(DemoUi::Chu(P->LayLyDoHuy()));
            ++Dong;
        }
    }
    LichNgayTrong->setText(TrangThaiLoc < 0 ? "Chưa có phân công trong ngày này." :
                            "Không có phân công khớp với trạng thái đã chọn.");
    LichNgayTrong->setVisible(BangLich->rowCount() == 0);
    if (!MaDaChon.isEmpty()) ChonDongPhanCong(MaDaChon);
    HienChiTietPhanCong();
}

void AdminPanel::HienChiTietPhanCong() {
    KhungPhanCong->setCurrentIndex(0);
    ChonNguoiThay->clear();
    NutXacNhanThay->setEnabled(false);
    const auto* P = PhanCongDangChon();
    const auto TrangThai = P ? P->LayTrangThai() : AssignmentStatus::DaHuy;
    const bool CoTheThay = P && P->DangHieuLuc();
    NutXacNhan->setVisible(P && TrangThai == AssignmentStatus::DuKien);
    NutTimThay->setVisible(CoTheThay);
    NutThaoTac->setVisible(P != nullptr);
    MucHuy->setEnabled(CoTheThay);
    TenNguoiPhanCong->setVisible(P != nullptr);
    VaiTroVaTrangThai->setVisible(P != nullptr);
    if (!P) {
        ChiTietPhanCong->setText("Chọn một người trong danh sách để xem phân công.");
        return;
    }

    const auto* NV = DuLieu.NhanSu->Tim(P->MaNhanVien);
    const auto* Ca = TimCa(LichTuan, P->MaCa);
    TenNguoiPhanCong->setText(NV ? DemoUi::Chu(NV->LayHoTen()) : DemoUi::Chu(P->MaNhanVien));
    VaiTroVaTrangThai->setText(QString("%1 · %2 · %3").arg(DemoUi::Chu(P->MaNhanVien), VaiTro(P->VaiTro),
        TenTrangThaiPhanCong[static_cast<int>(TrangThai)]));
    QString ChiTiet = Ca ? QString("%1 · %2 · %3\n").arg(TenNgay[NgayCaTruc(*Ca).dayOfWeek() - 1],
        NgayCaTruc(*Ca).toString("dd/MM/yyyy"), KhoangGioCa(*Ca)) : QString();
    ChiTiet += QString("Mã ca: %1\nMã phân công: %2\nNgười xác nhận: %3")
        .arg(DemoUi::Chu(P->MaCa), DemoUi::Chu(P->LayMaPhanCong()),
             TrangThai == AssignmentStatus::DuKien ? QString("Chưa xác nhận") : NguoiXacNhan(*P));
    if (TrangThai == AssignmentStatus::DaHuy) ChiTiet += "\nLý do hủy: " + DemoUi::Chu(P->LayLyDoHuy());
    ChiTietPhanCong->setText(ChiTiet);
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

    CapNhatNgayPhanCong();
    CapNhatBangPhanCong();

    NutLuu->setEnabled(DaSua && !LoiTepLienKet);
    ChonTuan->setEnabled(!LoiTepLienKet);
    NutTuanTruoc->setEnabled(Tuan->date() > TuanSomNhat);
    NutTuanSau->setEnabled(Tuan->date() < TuanMuonNhat);
    if (CacTrang) CacTrang->setEnabled(!LoiTepLienKet);
    else CacTab->setEnabled(!LoiTepLienKet);
    NutNapMau->setEnabled(!LoiTepLienKet);
    NutThemNhanSu->setEnabled(!LoiTepLienKet);
    NutDeXuatLich->setEnabled(!LoiTepLienKet && !LichTuan.CacCa.Rong());
    TrangThaiTep->setText(LoiTepLienKet ? "Không tải được dữ liệu đã lưu" : DaSua ? "Có thay đổi chưa lưu" :
                         DaCoBanLuu ? "Đã lưu thay đổi" : "Chưa có thay đổi");
}
const NhanVienYTe* AdminPanel::NhanVienDangChon() const {
    const auto CacO = BangNhanSu->selectedItems();
    if (CacO.isEmpty()) return nullptr;
    const auto* OMa = BangNhanSu->item(CacO.front()->row(), 0);
    return OMa ? DuLieu.NhanSu->Tim(OMa->data(Qt::UserRole).toString().toStdString()) : nullptr;
}

void AdminPanel::LamMoiNhanSu() {
    const QSignalBlocker ChanBang(BangNhanSu);
    const auto Loai = NhomNhanSu->currentIndex() == 0 ? StaffType::BacSi : StaffType::DieuDuong;
    const auto TuKhoa = DemoUi::ChuanHoa(TimNhanSu->text().trimmed());
    const auto* NhanVien = NhanVienDangChon();
    const std::string MaDangChon = NhanVien ? NhanVien->LayMaDinhDanh() : "";
    const QTimeZone MuiGio(7 * 3600);
    const auto DauTuan = QDateTime(Tuan->date(), QTime(0, 0), MuiGio).toSecsSinceEpoch();
    const auto CuoiTuan = QDateTime(Tuan->date().addDays(7), QTime(0, 0), MuiGio).toSecsSinceEpoch();
    int DongDangChon = -1;
    std::array<int, 2> SoNhanVien{};
    BangNhanSu->setRowCount(0);
    for (int I = 0; I < DuLieu.NhanSu->KichThuoc(); ++I) {
        const auto& N = DuLieu.NhanSu->Lay(I);
        ++SoNhanVien[N.LayLoaiNhanVien() == StaffType::BacSi ? 0 : 1];
        if (N.LayLoaiNhanVien() != Loai) continue;
        const auto HoTen = DemoUi::Chu(N.LayHoTen());
        if (!DemoUi::ChuanHoa(HoTen).contains(TuKhoa)) continue;
        const int Dong = BangNhanSu->rowCount();
        BangNhanSu->insertRow(Dong);
        if (N.LayMaDinhDanh() == MaDangChon) DongDangChon = Dong;
        const auto Ma = DemoUi::Chu(N.LayMaDinhDanh());
        O(BangNhanSu, Dong, 0, HoTen + "\n" + Ma);
        BangNhanSu->item(Dong, 0)->setData(Qt::UserRole, Ma);
        O(BangNhanSu, Dong, 1, QString("%1 giờ").arg(FatigueService::TinhGio(N.LayMaDinhDanh(), LichTuan)));
        const auto DuBao = FatigueService::DuBaoTrongKhoang(N, DuLieu.Lich, DauTuan, CuoiTuan);
        const auto Muc = DuBao.CaoNhat < 30 ? "Mức thấp" : DuBao.CaoNhat < 60 ? "Cần lưu ý" : "Mức cao";
        const auto Mau = DuBao.CaoNhat < 30 ? "#166534" : DuBao.CaoNhat < 60 ? "#8A500A" : "#B42318";
        O(BangNhanSu, Dong, 2, QString("%1 · %2").arg(DuBao.CaoNhat, 0, 'g', 10).arg(Muc));
        auto* ODuBao = BangNhanSu->item(Dong, 2);
        ODuBao->setForeground(QColor(Mau));
        ODuBao->setData(Qt::UserRole, QString::number(DuBao.CuoiKhoang, 'g', 10));
        O(BangNhanSu, Dong, 3, DuLieu.DuPhong.Co(N.LayMaDinhDanh()) ? "Có" : "Không");
    }
    NhomNhanSu->setTabText(0, QString("Bác sĩ · %1").arg(SoNhanVien[0]));
    NhomNhanSu->setTabText(1, QString("Điều dưỡng · %1").arg(SoNhanVien[1]));
    NhanSuTrong->setText(TuKhoa.isEmpty() ? "Chưa có nhân viên trong nhóm này." : "Không tìm thấy nhân viên.");
    NhanSuTrong->setVisible(BangNhanSu->rowCount() == 0);
    NutNapMau->setVisible(DuLieu.NhanSu->KichThuoc() == 0 && DuLieu.Lich.CacCa.Rong());
    if (DongDangChon >= 0) BangNhanSu->selectRow(DongDangChon);
    HienHoSoNhanSu();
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
        ChonBieuMauNhanSu(false);
        NhomNhanSu->setCurrentIndex(LoaiNV->currentIndex());
        DaSua = true; LamMoi();
        ThongBao->setText(CapNhat ? "Đã cập nhật nhân viên." : "Đã thêm nhân viên.");
    } catch (const My_stdexcept& E) { BaoLoi(E.LayThongBao()); }
      catch (const std::exception& E) { BaoLoi(E.what()); }
}
void AdminPanel::HienGioKetThucCa() {
    const QTime BatDau = GioDau->time();
    const int SoGio = ThoiLuongCa->currentData().toInt();
    const bool SangNgaySau = BatDau.hour() + SoGio >= 24;
    GioCuoi->setText(BatDau.addSecs(SoGio * 3600).toString("HH:mm") +
                     (SangNgaySau ? QString(" (hôm sau)") : QString()));
}

void AdminPanel::ThemCa() {
    try {
        if (LichTuan.CacCa.KichThuoc() >= 32) { BaoLoi("Tuần này đã đủ 32 ca."); return; }
        const int Dau = NgayCa->currentIndex() * 1440 + GioDau->time().hour() * 60 + GioDau->time().minute();
        // Cộng thời lượng vào mốc phút trong tuần để giữ ngày kết thúc của ca qua đêm.
        const int Cuoi = Dau + ThoiLuongCa->currentData().toInt() * 60;
        Shift C{AdminFileManager::TaoMaCa(DuLieu.Lich),Dau,Cuoi,SoBS->value(),SoDD->value(),TruongCa->isChecked()};
        if (!C.HopLe()) { BaoLoi("Ca khong hop le"); return; }
        for (int I=0;I<DuLieu.Lich.CacCa.KichThuoc();++I) if (DuLieu.Lich.CacCa[I].LayMaCaTruc()==C.LayMaCaTruc()) { BaoLoi("Trung ma ca"); return; }
        // Ca mới chưa có người, các phân công hiện có vẫn được giữ để tiếp tục xếp lịch.
        Schedule Moi = LichTuan;
        Moi.CacCa.ThemCuoi(GanNgay(C, Tuan->date()));
        GhiLichTuan(Moi);
        KhungNhapCa->hide();
        DaSua = true;
        LamMoi();
        ThongBao->setText("Đã thêm ca mới, đang chờ xếp người.");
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
    DuLieu.Lich.CacCa.ThemCuoi({"CA-001",420,900,1,1,true});
    DuLieu.Lich.CacCa.ThemCuoi({"CA-002",1320,1800,1,1,true});
    for (int I=0; I<DuLieu.Lich.CacCa.KichThuoc(); ++I) DuLieu.Lich.CacCa[I]=GanNgay(DuLieu.Lich.CacCa[I], Tuan->date());
    DuLieu.TuanBatDau = Tuan->date().toString(Qt::ISODate).toStdString();
    DaSua = true; LamMoi(); ThongBao->setText("Đã nạp 4 nhân viên, 2 ca. Mở Lịch và thay ca để xếp lịch.");
}
void AdminPanel::TimThay() {
    try {
        ChonNguoiThay->clear();
        const auto* PhanCong = PhanCongDangChon();
        if (!PhanCong) { BaoLoi("Hãy chọn một phân công."); return; }
        const auto* Ca = TimCa(LichTuan, PhanCong->MaCa);
        const auto* NguoiCu = DuLieu.NhanSu->Tim(PhanCong->MaNhanVien);
        const auto R=TaoRegistry(LichTuan, *DuLieu.NhanSu);
        const auto DS=SchedulerService(*DuLieu.NhanSu,*R,&LichLanCan).TimNguoiThayCa(PhanCong->LayMaPhanCong(),&DuLieu.DuPhong);
        for (int J = 0; J < DS.KichThuoc(); ++J) {
            const auto& N = *DS[J];
            auto* O = new QListWidgetItem(QString("%1\n%2 · %3")
                .arg(DemoUi::Chu(N.LayHoTen()), DemoUi::Chu(N.LayMaDinhDanh()), StaffPresenter::TenCapBac(N.LayCapBac())),
                                          ChonNguoiThay);
            O->setData(Qt::UserRole, DemoUi::Chu(N.LayMaDinhDanh()));
            O->setSizeHint(QSize(0, 46));
        }
        CaCanThay->setText(QString("%1 · %2 · %3\nMã ca: %4\nNgười đang được phân công: %5 (%6)")
            .arg(NhomCa(*Ca), NgayCaTruc(*Ca).toString("dd/MM"), KhoangGioCa(*Ca),
                 DemoUi::Chu(Ca->LayMaCaTruc()), NguoiCu ? DemoUi::Chu(NguoiCu->LayHoTen()) : QString("Không tìm thấy"),
                 DemoUi::Chu(PhanCong->MaNhanVien)));
        SoNguoiThay->setText(DS.Rong() ? "Không có người đủ điều kiện." :
                            QString("Chọn người thay · %1 người đủ điều kiện").arg(DS.KichThuoc()));
        ChonNguoiThay->setVisible(!DS.Rong());
        ChonNguoiThay->setFixedHeight(std::min(DS.KichThuoc(), 4) * 46 + 2);
        NutXacNhanThay->setEnabled(false);
        ThongBao->clear();
        KhungPhanCong->setCurrentIndex(1);
        if (!DS.Rong()) ChonNguoiThay->setFocus();
        CuonDenChiTietPhanCong();
    } catch (const My_stdexcept& E) { BaoLoi(E.LayThongBao()); }
}
void AdminPanel::ThayNguoi() {
    const auto* PhanCong = PhanCongDangChon();
    const auto* UngVien = ChonNguoiThay->currentItem();
    if (!PhanCong || !UngVien || !UngVien->isSelected()) { BaoLoi("Hãy chọn người thay ca."); return; }
    if (!DuLieu.TimQuanLy(MaQuanLyHienTai)) { BaoLoi("Hãy chọn mã quản lý trước khi xác nhận thay ca."); return; }
    try {
        auto R=TaoRegistry(LichTuan, *DuLieu.NhanSu);
        const auto Cu = *PhanCong;
        const auto DS=SchedulerService(*DuLieu.NhanSu,*R,&LichLanCan).TimNguoiThayCa(Cu.LayMaPhanCong(),&DuLieu.DuPhong);
        const auto Ma=UngVien->data(Qt::UserRole).toString().toStdString(); bool Co=false;
        for (int J=0; J<DS.KichThuoc(); ++J) if (DS[J]->LayMaDinhDanh()==Ma) Co=true;
        if (!Co) { BaoLoi("Nguoi thay khong con du dieu kien"); return; }
        R->HuyPhanCong(Cu.LayMaPhanCong(),"Thay boi "+Ma);
        std::string M=Cu.LayMaPhanCong()+"-thay";
        while (R->TimPhanCong(M)) M+="-1";
        R->ThemPhanCong(ShiftAssignment(M,Ma,Cu.MaCa,Cu.VaiTro),*DuLieu.NhanSu);
        R->XacNhanPhanCong(M,*DuLieu.NhanSu,MaQuanLyHienTai);
        GhiLichTuan(ChupLich(*R)); DaSua=true; LamMoi();
        ChonDongPhanCong(DemoUi::Chu(M));
        ThongBao->setText("Đã xác nhận người thay; giữ bản cũ cùng lý do hủy.");
    } catch (const My_stdexcept& E) { BaoLoi(E.LayThongBao()); }

}
bool AdminPanel::LuuTep(const QString& Tep) {
    try {
        if (LoiTepLienKet) { BaoLoi("Không thể lưu khi dữ liệu đã liên kết chưa được đọc thành công."); return false; }
        const auto ThuMuc = QFileInfo(Tep).absolutePath();
        if (Tep.isEmpty() || !QDir().mkpath(ThuMuc)) {
            BaoLoi("Không tạo được thư mục lưu. Các thay đổi chưa được lưu."); return false;
        }
        if (TrongTrangChinh) AdminFileManager::LuuBoCsv(ThuMuc.toStdString(), DuLieu);
        else AdminFileManager::Luu(Tep.toStdString(), DuLieu);
        DuongDan = Tep; DaSua = false; DaCoBanLuu = true; LamMoi();
        ThongBao->setText("Đã lưu thay đổi nhân sự và lịch trực."); return true;
    } catch (const My_stdexcept& E) { BaoLoi(E.LayThongBao()); }
      catch (const std::exception& E) { BaoLoi(E.what()); }
    return false;
}
bool AdminPanel::NapTep(const QString& Tep) {
    try {
        const auto ThuMuc = QFileInfo(Tep).absolutePath().toStdString();
        const bool CoBoTach = TrongTrangChinh && AdminFileManager::CoBoCsv(ThuMuc);
        AdminData Moi = CoBoTach ? AdminFileManager::DocBoCsv(ThuMuc) : AdminFileManager::Doc(Tep.toStdString());
        const bool DaChuyenMa = !CoBoTach && AdminFileManager::ChuyenMaCaCu(Moi.Lich);
        if (TrongTrangChinh && !CoBoTach) AdminFileManager::LuuBoCsv(ThuMuc, Moi);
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
        DaSua = DaChuyenMa && !TrongTrangChinh;
        DaCoBanLuu = true;
        LoiTepLienKet = false;
        LamMoi();
        if (TrongTrangChinh && !CoBoTach) ThongBao->setText("Đã chuyển dữ liệu nhân sự và lịch trực sang bộ ba CSV.");
        else if (DaChuyenMa) ThongBao->setText("Đã chuyển mã ca cũ. Hãy bấm Lưu thay đổi.");
        else ThongBao->clear();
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
    DatBoCucTuan();
    if (BoCucNhanSu && (Huong == QBoxLayout::TopToBottom) != NhanSuXepDoc) {
        auto* Phai = BoCucNhanSu->itemAtPosition(NhanSuXepDoc ? 1 : 0, NhanSuXepDoc ? 0 : 1)->widget();
        NhanSuXepDoc = Huong == QBoxLayout::TopToBottom;
        BoCucNhanSu->removeWidget(Phai);
        BoCucNhanSu->addWidget(Phai, NhanSuXepDoc ? 1 : 0, NhanSuXepDoc ? 0 : 1);
        BoCucNhanSu->setColumnStretch(1, NhanSuXepDoc ? 0 : 4);
        BoCucNhanSu->setRowStretch(0, NhanSuXepDoc ? 1 : 0);
        BoCucNhanSu->setRowStretch(1, NhanSuXepDoc ? 1 : 0);
    }
    if (BangNhanSu && (width() < 590) != BangNhanSuGon) {
        BangNhanSuGon = width() < 590;
        BangNhanSu->horizontalHeaderItem(1)->setText(BangNhanSuGon ? "Giờ xếp" : "Giờ đã xếp");
        BangNhanSu->horizontalHeaderItem(2)->setText(BangNhanSuGon ? "Mệt mỏi" : "Mệt mỏi cao nhất");
        const auto KieuCot = BangNhanSuGon ? QHeaderView::Fixed : QHeaderView::ResizeToContents;
        for (int Cot = 1; Cot < 4; ++Cot) BangNhanSu->horizontalHeader()->setSectionResizeMode(Cot, KieuCot);
        if (BangNhanSuGon) {
            BangNhanSu->setColumnWidth(1, 79);
            BangNhanSu->setColumnWidth(2, 123);
            BangNhanSu->setColumnWidth(3, 80);
        }
    }
    if (BoLocNhanSu) BoLocNhanSu->setDirection(width() < 590 ? QBoxLayout::TopToBottom : QBoxLayout::LeftToRight);
    DatBoCucLich();
    const auto Kieu = !TrongTrangChinh && width() < 700 ? QFormLayout::WrapAllRows : QFormLayout::WrapLongRows;
    if (BieuMauNhanSu) BieuMauNhanSu->setRowWrapPolicy(Kieu);
    if (BieuMauCa) BieuMauCa->setRowWrapPolicy(Kieu);
}
void AdminPanel::closeEvent(QCloseEvent* E) { if (ChoPhepBoThayDoi()) E->accept(); else E->ignore(); }
void AdminPanel::reject() {
    if (TrongTrangChinh) return;
    if (ChoPhepBoThayDoi()) QDialog::reject();
}

void AdminPanel::ThaoTacPhanCong(int Lenh) {
    const auto* PhanCong = PhanCongDangChon();
    if (!PhanCong) { BaoLoi("Hãy chọn một phân công."); return; }
    if (Lenh==0 && !DuLieu.TimQuanLy(MaQuanLyHienTai)) { BaoLoi("Hãy chọn mã quản lý trước khi xác nhận phân công."); return; }
    try {
        auto R=TaoRegistry(LichTuan, *DuLieu.NhanSu); const auto P = *PhanCong;
        if (Lenh==0) R->XacNhanPhanCong(P.LayMaPhanCong(),*DuLieu.NhanSu,MaQuanLyHienTai);
        else if (Lenh==1) {
            bool OK=false; const auto LyDo=QInputDialog::getText(this,"Hủy phân công","Lý do:",QLineEdit::Normal,{},&OK);
            if (!OK) return;
            R->HuyPhanCong(P.LayMaPhanCong(),LyDo.trimmed().toStdString());
        } else {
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
