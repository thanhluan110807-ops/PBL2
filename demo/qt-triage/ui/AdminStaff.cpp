#include "ui/AdminPanel.h"
#include "ui/DemoStyle.h"
#include "ui/StaffPresenter.h"
#include "model/BacSi.h"
#include "model/DieuDuong.h"
#include <QAction>
#include <QCoreApplication>
#include <QEvent>
#include <QTimer>
#include <QFrame>
#include <QGridLayout>
#include <QLabel>
#include <QMenu>
#include <QPushButton>
#include <QScrollArea>
#include <QStackedWidget>
#include <QTabWidget>
#include <QTableWidget>
#include <QTime>
#include <QVBoxLayout>

namespace {
QLabel* TruongHoSo(QGridLayout* Luoi, int Hang, int Cot, const QString& Ten, QLabel** Nhan = nullptr) {
    auto* Khung = new QWidget;
    auto* BoCuc = new QVBoxLayout(Khung);
    BoCuc->setContentsMargins(0,0,0,0);
    BoCuc->setSpacing(2);
    auto* TieuDe = DemoUi::Nhan(Ten, "muted");
    auto* GiaTri = DemoUi::Nhan({});
    GiaTri->setWordWrap(true);
    BoCuc->addWidget(TieuDe);
    BoCuc->addWidget(GiaTri);
    Luoi->addWidget(Khung, Hang, Cot, Qt::AlignTop);
    if (Nhan) *Nhan = TieuDe;
    return GiaTri;
}
}

void AdminPanel::TaoHoSoNhanSu(QVBoxLayout* CotHoSo, QPushButton*& Sua, QAction*& Xoa) {
    auto* Khung = new QFrame;
    Khung->setObjectName("card");
    KhungHoSoNhanSu = Khung;
    CotHoSo->addWidget(Khung, 1);
    auto* Cot = new QVBoxLayout(Khung);
    Cot->setContentsMargins(14,12,14,12);
    Cot->setSpacing(8);

    HoSoTrong = DemoUi::Nhan("Chọn một nhân viên để xem hồ sơ.", "muted");
    HoSoTrong->setWordWrap(true);
    Cot->addWidget(HoSoTrong);

    NoiDungHoSoNhanSu = new QWidget;
    Cot->addWidget(NoiDungHoSoNhanSu, 0, Qt::AlignTop);
    Cot->addStretch();
    auto* NoiDung = new QVBoxLayout(NoiDungHoSoNhanSu);
    NoiDung->setContentsMargins(0,0,0,0);
    NoiDung->setSpacing(10);
    auto* TieuDe = new QHBoxLayout;
    auto* DanhTinh = new QVBoxLayout;
    DanhTinh->setSpacing(3);
    ChiTietNhanSu = DemoUi::Nhan({}, "section");
    ChiTietNhanSu->setObjectName("adminStaffDetail");
    ChiTietNhanSu->setWordWrap(true);
    MaVaCapBac = DemoUi::Nhan({}, "muted");
    MaVaCapBac->setWordWrap(true);
    DanhTinh->addWidget(ChiTietNhanSu);
    DanhTinh->addWidget(MaVaCapBac);
    TieuDe->addLayout(DanhTinh, 1);
    Sua = DemoUi::Nut("Sửa hồ sơ", "staffEditSelect");
    TieuDe->addWidget(Sua, 0, Qt::AlignTop);
    NoiDung->addLayout(TieuDe);

    auto* ChuyenNganh = new QGridLayout;
    ChuyenNganh->setColumnStretch(0, 1);
    ChuyenNganh->setColumnStretch(1, 1);
    ChuyenMon = TruongHoSo(ChuyenNganh, 0, 0, "Chuyên khoa", &NhanChuyenMon);
    KinhNghiemHoSo = TruongHoSo(ChuyenNganh, 0, 1, "Kinh nghiệm");
    NoiDung->addLayout(ChuyenNganh);

    ThongTinBacSi = new QWidget;
    auto* BacSi = new QGridLayout(ThongTinBacSi);
    BacSi->setContentsMargins(0,0,0,0);
    BacSi->setColumnStretch(0, 1);
    BacSi->setColumnStretch(1, 1);
    NoiTru = TruongHoSo(BacSi, 0, 0, "Nội trú");
    TruongCaHoSo = TruongHoSo(BacSi, 0, 1, "Có thể làm trưởng ca");
    NoiDung->addWidget(ThongTinBacSi);

    auto* KhungChiSo = new QFrame;
    KhungChiSo->setObjectName("subtle");
    auto* ChiSo = new QGridLayout(KhungChiSo);
    ChiSo->setContentsMargins(10,8,10,8);
    ChiSo->setColumnStretch(0, 1);
    ChiSo->setColumnStretch(1, 1);
    GioGhiNhan = TruongHoSo(ChiSo, 0, 0, "Giờ đã ghi nhận");
    DiemHienTai = TruongHoSo(ChiSo, 0, 1, "Mệt mỏi hiện tại");
    DemVaCuoiTuan = DemoUi::Nhan({}, "muted");
    DemVaCuoiTuan->setWordWrap(true);
    ChiSo->addWidget(DemVaCuoiTuan, 1, 0, 1, 2);
    DuBaoCuoiTuan = DemoUi::Nhan({}, "muted");
    DuBaoCuoiTuan->setObjectName("staffFatigueForecast");
    DuBaoCuoiTuan->setWordWrap(true);
    ChiSo->addWidget(DuBaoCuoiTuan, 2, 0, 1, 2);
    NoiDung->addWidget(KhungChiSo);

    auto* UuTien = new QVBoxLayout;
    UuTien->setSpacing(3);
    UuTien->addWidget(DemoUi::Nhan("Nguyện vọng ca trực", "muted"));
    NguyenVong = DemoUi::Nhan({});
    NguyenVong->setWordWrap(true);
    UuTien->addWidget(NguyenVong);
    NoiDung->addLayout(UuTien);

    auto* SangLoc = new QFrame;
    SangLoc->setObjectName("subtle");
    KhungSangLoc = SangLoc;
    auto* CotSangLoc = new QVBoxLayout(SangLoc);
    CotSangLoc->setContentsMargins(10,8,10,8);
    CotSangLoc->setSpacing(4);
    CotSangLoc->addWidget(DemoUi::Nhan("Sàng lọc", "muted"));
    TrangThaiSangLoc = DemoUi::Nhan({});
    TrangThaiSangLoc->setWordWrap(true);
    CotSangLoc->addWidget(TrangThaiSangLoc);
    NutBatDauSangLoc = DemoUi::Nut("Bắt đầu sàng lọc", "staffTriageStart");
    CotSangLoc->addWidget(NutBatDauSangLoc, 0, Qt::AlignLeft);
    HangSangLoc = new QWidget;
    auto* CacNutSangLoc = new QHBoxLayout(HangSangLoc);
    CacNutSangLoc->setContentsMargins(0,0,0,0);
    NutCapGioSangLoc = DemoUi::Nut("Cập nhật giờ", "staffTriageRefresh");
    NutKetThucSangLoc = DemoUi::Nut("Kết thúc", "staffTriageEnd");
    CacNutSangLoc->addWidget(NutCapGioSangLoc);
    CacNutSangLoc->addWidget(NutKetThucSangLoc);
    CotSangLoc->addWidget(HangSangLoc);
    connect(NutBatDauSangLoc, &QPushButton::clicked, this, [this] { CapNhatSangLoc(0); });
    connect(NutCapGioSangLoc, &QPushButton::clicked, this, [this] { CapNhatSangLoc(1); });
    connect(NutKetThucSangLoc, &QPushButton::clicked, this, [this] { CapNhatSangLoc(2); });
    NoiDung->addWidget(SangLoc);

    auto* ThaoTac = new QVBoxLayout;
    NutLichSuNhanSu = DemoUi::Nut({}, "staffHistory");
    ThaoTac->addWidget(NutLichSuNhanSu);
    connect(NutLichSuNhanSu, &QPushButton::clicked, this, [this] {
        const auto* NhanVien = NhanVienDangChon();
        if (NhanVien && MoLichSu) MoLichSu(*NhanVien);
    });
    auto* NutKhac = DemoUi::Nut("Thao tác khác", "staffMoreActions");
    auto* Menu = new QMenu(NutKhac);
    Xoa = Menu->addAction("Xóa nhân viên…");
    Xoa->setObjectName("staffDelete");
    NutKhac->setMenu(Menu);
    ThaoTac->addWidget(NutKhac);
    NoiDung->addLayout(ThaoTac);
}

void AdminPanel::HienHoSoNhanSu() {
    const auto* N = NhanVienDangChon();
    HoSoTrong->setVisible(!N);
    NoiDungHoSoNhanSu->setVisible(N != nullptr);
    if (!N) { CapKichThuocTrangNhanSu(); return; }

    const bool LaBacSi = N->LayLoaiNhanVien() == StaffType::BacSi;
    ChiTietNhanSu->setText(DemoUi::Chu(N->LayHoTen()));
    MaVaCapBac->setText(QString("%1 · %2").arg(DemoUi::Chu(N->LayMaDinhDanh()),
                                              StaffPresenter::TenCapBac(N->LayCapBac())));
    KinhNghiemHoSo->setText(QString("%1 năm").arg(N->LaySoNamKinhNghiem()));
    ThongTinBacSi->setVisible(LaBacSi);
    NhanChuyenMon->setText(LaBacSi ? "Chuyên khoa" : "Dự phòng");
    KhungSangLoc->setVisible(!LaBacSi);
    if (LaBacSi) {
        const auto& BS = static_cast<const BacSi&>(*N);
        ChuyenMon->setText(BS.LayChuyenKhoa().empty() ? "Chưa ghi nhận" : DemoUi::Chu(BS.LayChuyenKhoa()));
        NoiTru->setText(BS.LaBacSiNoiTru() ? "Có" : "Không");
        TruongCaHoSo->setText(BS.CoTheLamTruongCa() ? "Có" : "Không");
    } else {
        ChuyenMon->setText(DuLieu.DuPhong.Co(N->LayMaDinhDanh()) ? "Có" : "Không");
        const auto& DD = static_cast<const DieuDuong&>(*N);
        const bool DangSangLoc = DD.DangSangLoc();
        const bool CanXoay = DD.CanXoayTuaSangLoc();
        TrangThaiSangLoc->setText(DangSangLoc ?
            QString("Đang sàng lọc · %1 giờ đã ghi nhận%2").arg(DD.LayGioSangLocLienTuc(), 0, 'g', 4)
                .arg(CanXoay ? " · Cần xoay tua" : "") : "Chưa bắt đầu");
        NutBatDauSangLoc->setVisible(!DangSangLoc);
        HangSangLoc->setVisible(DangSangLoc);
    }
    GioGhiNhan->setText(QString("%1 giờ").arg(N->LayGioLamTuan()));
    DiemHienTai->setText(QString("%1 điểm").arg(N->LayDiemMetMoi(), 0, 'g', 10));
    DemVaCuoiTuan->setText(QString("Ca đêm trong tháng %1  ·  Ca cuối tuần %2")
                               .arg(N->LaySoCaDemThang()).arg(N->LaySoCaCuoiTuanThang()));
    const int Dong = BangNhanSu->selectedItems().front()->row();
    DuBaoCuoiTuan->setText(QString("Dự báo cuối tuần: %1 điểm").arg(BangNhanSu->item(Dong, 2)->data(Qt::UserRole).toString()));
    const auto& Ca = N->LayCaMongMuon();
    NguyenVong->setText(QString("%1–%2 · Ưu tiên %3")
                            .arg(QTime(Ca.GioBatDau, 0).toString("HH:mm"), QTime(Ca.GioKetThuc, 0).toString("HH:mm"),
                                 Ca.MongMuonCuoiTuan ? "cuối tuần" : "ngày thường"));
    NutLichSuNhanSu->setText(LaBacSi ? "Lần khám đã tham gia" : "Lịch sử đánh giá sinh hiệu");
    NutLichSuNhanSu->setVisible(static_cast<bool>(MoLichSu));
    CapKichThuocTrangNhanSu();
}

void AdminPanel::ChonBieuMauNhanSu(bool Mo, bool Sua) {
    KhungHoSoNhanSu->setVisible(!Mo);
    KhungNhapNhanSu->setVisible(Mo);
    CapKichThuocTrangNhanSu();
    if (Mo) {
        TieuDeBieuMauNhanSu->setText(Sua ? "Sửa hồ sơ" : "Thêm nhân viên");
        CuonDenNhanSu(KhungNhapNhanSu);
    }
}

void AdminPanel::CuonDenNhanSu(QWidget* Dich) {
    if (!Dich->isVisible() || !NhanSuXepDoc) return;
    auto* Trang = CacTrang ? CacTrang->currentWidget() : CacTab->currentWidget();
    if (auto* Cuon = qobject_cast<QScrollArea*>(Trang)) {
        QTimer::singleShot(0, Dich, [Cuon, Dich] {
            if (Dich->isVisible()) Cuon->ensureWidgetVisible(Dich, 0, 8);
        });
    }
}

void AdminPanel::CapKichThuocTrangNhanSu() {
    auto* Trang = CacTrang ? CacTrang->widget(0) : CacTab->widget(0);
    // Hồ sơ đổi chiều cao khi chọn người hoặc mở biểu mẫu.
    if (Trang) QCoreApplication::postEvent(Trang, new QEvent(QEvent::LayoutRequest));
}
