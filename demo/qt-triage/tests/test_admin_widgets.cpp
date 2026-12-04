#include "ui/AdminPanel.h"
#include "model/DieuDuong.h"
#include "model/BacSi.h"
#include "model/QuanLy.h"
#include "repository/AdminFileManager.h"
#include "repository/StaffFileManager.h"
#include <QCalendarWidget>
#include <QColor>
#include <QDateEdit>
#include <QDateTime>
#include <QTimeEdit>
#include <QTextCharFormat>
#include "service/SchedulerService.h"
#include <QAction>
#include <QApplication>
#include <QPushButton>
#include <QTableWidget>
#include <QKeyEvent>
#include <QLineEdit>
#include <QListWidget>
#include <QTimeZone>
#include <QMessageBox>
#include <QTimer>
#include <QComboBox>
#include <QLabel>
#include <QTemporaryDir>
#include <QFile>
#include <QDir>
#include <QTabWidget>
#include <QTabBar>
#include <QScrollArea>
#include <QScrollBar>
#include <cassert>
#include <string>
static int TimUngVien(const QListWidget& DanhSach, const QString& Ma) {
    for (int I = 0; I < DanhSach.count(); ++I)
        if (DanhSach.item(I)->data(Qt::UserRole).toString() == Ma) return I;
    return -1;
}

static void KiemTraPhanCongThuCong(const QString& Tep) {
    AdminData DuLieu;
    DuLieu.TuanBatDau = "2026-11-16";
    DuLieu.NhanSu->Them(BacSi("A", "An", CapBac::BacSiChinh, 5, "Cấp cứu"));
    DuLieu.NhanSu->Them(BacSi("B", "Bình", CapBac::BacSiChinh, 5, "Cấp cứu"));
    DuLieu.NhanSu->Them(BacSi("C", "Chi", CapBac::BacSiNoiTru, 1, "Cấp cứu"));
    DuLieu.NhanSu->Them(DieuDuong("D", "Lan", CapBac::DieuDuongChinh, 4));
    DuLieu.Lich.CacCa.ThemCuoi(Shift::TuThoiDiem("CA-001", 1794754800, 1794783600, 1, 0, true));
    DuLieu.Lich.CacCa.ThemCuoi(Shift::TuThoiDiem("CA-002", 1794787200, 1794816000, 1, 1, true));
    DuLieu.Lich.PhanCong.ThemCuoi(ShiftAssignment("PC-CN", "A", "CA-001", AssignmentRole::TruongCa));
    AdminFileManager::Luu(Tep.toStdString(), DuLieu);

    AdminPanel W(nullptr, Tep);
    auto* CacTab = W.findChild<QTabWidget*>("adminTabs");
    CacTab->setCurrentIndex(1);
    W.findChild<QTableWidget*>("shiftTable")->setCurrentCell(0,0);
    auto* PhanCong = W.findChild<QPushButton*>("shiftManualAssign");
    assert(PhanCong && PhanCong->isEnabled());
    QTimer::singleShot(0, &W, [] {
        auto* Hop = qobject_cast<QDialog*>(QApplication::activeModalWidget());
        assert(Hop);
        auto* VaiTro = Hop->findChild<QComboBox*>("manualAssignmentRole");
        auto* NhanVien = Hop->findChild<QComboBox*>("manualAssignmentStaff");
        auto* Them = Hop->findChild<QPushButton*>("manualAssignmentAdd");
        assert(VaiTro && NhanVien && Them);
        assert(VaiTro->findData(static_cast<int>(AssignmentRole::BacSi)) == -1);
        VaiTro->setCurrentIndex(VaiTro->findData(static_cast<int>(AssignmentRole::TruongCa)));
        assert(!Them->isEnabled());
        assert(NhanVien->findData("A") == -1 && NhanVien->findData("C") == -1);
        const int Binh = NhanVien->findData("B");
        assert(Binh >= 0);
        NhanVien->setCurrentIndex(Binh);
        assert(Them->isEnabled());
        Them->click();
    });
    PhanCong->click();
    assert(W.LayDuLieu().Lich.PhanCong.KichThuoc() == 2);
    const auto PhanCongMoi = W.LayDuLieu().Lich.PhanCong[1];
    assert(PhanCongMoi.MaCa == "CA-002" && PhanCongMoi.MaNhanVien == "B");
    assert(PhanCongMoi.VaiTro == AssignmentRole::TruongCa && PhanCongMoi.LayTrangThai() == AssignmentStatus::DuKien);

    CacTab->setCurrentIndex(2);
    W.findChild<QPushButton*>("scheduleGenerate")->click();
    assert(W.LayDuLieu().Lich.PhanCong.KichThuoc() == 3);
    assert(W.LayDuLieu().Lich.PhanCong[1].LayMaPhanCong() == PhanCongMoi.LayMaPhanCong());
    assert(W.LayDuLieu().Lich.PhanCong[2].MaNhanVien == "D");
    assert(!PhanCong->isEnabled());
    assert(W.LuuTep(Tep));
    const auto Doc = AdminFileManager::Doc(Tep.toStdString());
    assert(Doc.Lich.PhanCong[1].LayMaPhanCong() == PhanCongMoi.LayMaPhanCong());
}

static void KiemTraCanhBaoMetMoi(const QString& Tep) {
    AdminData DuLieu;
    DuLieu.TuanBatDau = "2026-11-09";
    DuLieu.NhanSu->Them(BacSi("B1", "An", CapBac::BacSiChinh, 5, "Cấp cứu", 29.5));
    DuLieu.NhanSu->Them(BacSi("B2", "Bình", CapBac::BacSiChinh, 5, "Cấp cứu", 30.0));
    DuLieu.NhanSu->Them(BacSi("B3", "Châu", CapBac::BacSiChinh, 5, "Cấp cứu", 60.0));
    DieuDuong DD("D1", "Lan", CapBac::DieuDuongChinh, 4);
    DD.BatDauTrucSangLoc(QDateTime::currentSecsSinceEpoch() + 3600);
    DuLieu.NhanSu->Them(DD);
    const auto DauCa = QDateTime(QDate(2026, 11, 16), QTime(7, 0), QTimeZone(7 * 3600)).toSecsSinceEpoch();
    DuLieu.Lich.CacCa.ThemCuoi(Shift::TuThoiDiem("CA-001", DauCa, DauCa + 8 * 3600, 1, 0, true));
    DuLieu.Lich.PhanCong.ThemCuoi(ShiftAssignment("PC001", "B1", "CA-001", AssignmentRole::TruongCa));
    AdminFileManager::Luu(Tep.toStdString(), DuLieu);
    AdminPanel W(nullptr, Tep);
    auto* TuanLich = W.findChild<QDateEdit*>("adminWeek");
    auto* TuanTruoc = W.findChild<QPushButton*>("shiftWeekPrevious");
    auto* TuanSau = W.findChild<QPushButton*>("shiftWeekNext");
    auto* TuanNay = W.findChild<QPushButton*>("shiftWeekToday");
    assert(!TuanLich->parentWidget()->isHidden());
    TuanLich->setDate(QDate(2026, 11, 9));
    auto* Bang = W.findChild<QTableWidget*>("staffTable");
    assert(Bang->rowCount() == 3);
    assert(Bang->columnCount() == 4);
    assert(Bang->item(0, 0)->text() == "An\nB1" && Bang->item(0, 0)->toolTip().isEmpty());
    assert(Bang->item(0, 2)->text() == "29.5 · Mức thấp");
    assert(Bang->item(1, 2)->text() == "30 · Cần lưu ý");
    assert(Bang->item(2, 2)->text() == "60 · Mức cao");
    assert(Bang->item(0, 2)->foreground().color() == QColor("#166534"));
    assert(Bang->item(1, 2)->foreground().color() == QColor("#8A500A"));
    assert(Bang->item(2, 2)->foreground().color() == QColor("#B42318"));
    TuanLich->setDate(QDate(2026, 11, 12));
    assert(TuanLich->date() == QDate(2026, 11, 9));
    assert(TuanLich->calendarWidget()->dateTextFormat(QDate(2026, 11, 16))
               .hasProperty(QTextFormat::BackgroundBrush));
    auto* CuoiTuan = W.findChild<QLabel*>("staffFatigueForecast");
    Bang->setCurrentCell(0, 0);
    assert(Bang->item(0, 1)->text() == "0 giờ");
    assert(CuoiTuan->text() == "Dự báo cuối tuần: 29.5 điểm");
    TuanSau->click();
    assert(TuanLich->date() == QDate(2026, 11, 16));
    assert(Bang->item(0, 1)->text() == "8 giờ");
    assert(Bang->item(0, 2)->text() == "37.5 · Cần lưu ý");
    assert(CuoiTuan->text() == "Dự báo cuối tuần: 0 điểm");
    Bang->setCurrentCell(1, 0);
    assert(CuoiTuan->text() == "Dự báo cuối tuần: 30 điểm");
    W.findChild<QTabBar*>("staffGroups")->setCurrentIndex(1);
    Bang->selectRow(0);
    assert(W.findChild<QLabel*>("adminStaffDetail")->text() == "Lan");
    auto* CacTab = W.findChild<QTabWidget*>("adminTabs");
    CacTab->setCurrentIndex(1);
    assert(TuanLich->date() == QDate(2026, 11, 16));
    CacTab->setCurrentIndex(0);
    TuanTruoc->click();
    assert(TuanLich->date() == QDate(2026, 11, 9));
    TuanNay->click();
    const auto HomNay = QDateTime::currentDateTimeUtc().addSecs(7 * 3600).date();
    assert(TuanLich->date() == HomNay.addDays(1 - HomNay.dayOfWeek()));
}

static void KiemTraDiemMetMoiHienTai(const QString& Tep) {
    AdminData DuLieu;
    DuLieu.NhanSu->Them(BacSi("B1", "An", CapBac::BacSiChinh, 5, "Cấp cứu", 10.0));
    const auto BayGio = QDateTime::currentSecsSinceEpoch();
    const auto BatDau = BayGio - BayGio % 60 - 200 * 3600;
    DuLieu.Lich.CacCa.ThemCuoi(Shift::TuThoiDiem("CA-001", BatDau, BatDau + 8 * 3600, 1, 0, true));
    ShiftAssignment PhanCong("PC001", "B1", "CA-001", AssignmentRole::TruongCa);
    PhanCong.XacNhan("QL01");
    DuLieu.Lich.PhanCong.ThemCuoi(PhanCong);
    AdminFileManager::Luu(Tep.toStdString(), DuLieu);

    AdminPanel W(nullptr, Tep);
    W.findChild<QTableWidget*>("staffTable")->selectRow(0);
    auto* Diem = W.findChild<QLabel*>("staffCurrentFatigue");
    assert(Diem && Diem->text() == "0.00 điểm");

    auto* DongHo = Diem->findChild<QTimer*>();
    assert(DongHo && DongHo->isActive() && DongHo->interval() == 60'000);
    Diem->setText("Điểm cũ");
    assert(QMetaObject::invokeMethod(DongHo, "timeout", Qt::DirectConnection));
    assert(Diem->text() == "0.00 điểm");
    assert(W.LayDuLieu().NhanSu->Tim("B1")->LayDiemMetMoi() == 10.0);
}

static void KiemTraMauCa(const QString& Tep) {
    AdminPanel W(nullptr, Tep);
    auto* Tuan = W.findChild<QDateEdit*>("adminWeek");
    Tuan->setDate(QDate(2026, 11, 9));
    W.findChild<QTabWidget*>()->setCurrentIndex(1);
    auto* MoThem = W.findChild<QPushButton*>("shiftOpenAdd");
    auto* Them = W.findChild<QPushButton*>("shiftAdd");
    auto* Ngay = W.findChild<QComboBox*>("shiftDay");
    auto* ThoiLuong = W.findChild<QComboBox*>("shiftDuration");
    auto* Dau = W.findChild<QTimeEdit*>("shiftStartTime");
    auto* Cuoi = W.findChild<QLabel*>("shiftEndTime");
    auto* MaCa = W.findChild<QLabel*>("shiftId");
    assert(ThoiLuong && Dau && Cuoi && ThoiLuong->count() == 4);

    const int SoGio[] = {8, 12, 16, 24};
    const QTime GioBatDau[] = {QTime(7,0), QTime(19,30), QTime(15,0), QTime(7,0)};
    const char* HienThiKetThuc[] = {"15:00", "07:30 (hôm sau)", "07:00 (hôm sau)", "07:00 (hôm sau)"};
    for (int I = 0; I < 4; ++I) {
        MoThem->click();
        assert(!W.findChild<QLineEdit*>("shiftId"));
        const auto MaDuKien = QString("CA-00%1").arg(I + 1);
        assert(MaCa && MaCa->text() == MaDuKien);
        assert(ThoiLuong->currentData().toInt() == 8 && Cuoi->text() == "15:00");
        Ngay->setCurrentIndex(I * 2);
        Dau->setTime(GioBatDau[I]);
        const int Mau = ThoiLuong->findData(SoGio[I]);
        assert(Mau >= 0);
        ThoiLuong->setCurrentIndex(Mau);
        assert(Cuoi->text() == QString::fromUtf8(HienThiKetThuc[I]));
        Them->click();
        assert(W.LayDuLieu().Lich.CacCa.KichThuoc() == I + 1);
        assert(W.LayDuLieu().Lich.CacCa[I].LayMaCaTruc() == MaDuKien.toStdString());
        assert(W.LayDuLieu().Lich.CacCa[I].TinhSoGio() == SoGio[I]);
    }
    assert(W.LuuTep(Tep));
    AdminPanel Doc(nullptr, Tep);
    assert(Doc.LayDuLieu().Lich.CacCa.KichThuoc() == 4);
    const auto& Ca24 = Doc.LayDuLieu().Lich.CacCa[3];
    const QTimeZone MuiGio(7 * 3600);
    assert(QDateTime::fromSecsSinceEpoch(Ca24.LayBatDau(), MuiGio) ==
           QDateTime(QDate(2026, 11, 15), QTime(7,0), MuiGio));
    assert(QDateTime::fromSecsSinceEpoch(Ca24.LayKetThuc(), MuiGio) ==
           QDateTime(QDate(2026, 11, 16), QTime(7,0), MuiGio));
}

static void KiemTraThemXoaCaDocLap(const QString& Tep) {
    AdminData DuLieu;
    const QDate ThuHai(2026, 11, 16);
    DuLieu.TuanBatDau = ThuHai.toString(Qt::ISODate).toStdString();
    DuLieu.NhanSu->Them(BacSi("B", "Bình", CapBac::BacSiChinh, 5, "Cấp cứu"));
    for (int I = 0; I < 4; ++I) {
        const auto Dau = QDateTime(ThuHai.addDays(I), QTime(7, 0), QTimeZone(7 * 3600)).toSecsSinceEpoch();
        DuLieu.Lich.CacCa.ThemCuoi(Shift::TuThoiDiem("CA-00" + std::to_string(I + 1), Dau, Dau + 8 * 3600, 1, 0, true));
    }
    ShiftAssignment DaXacNhan("PC-001", "B", "CA-001", AssignmentRole::TruongCa);
    DaXacNhan.XacNhan("QL01");
    ShiftAssignment DaHuy("PC-004", "B", "CA-004", AssignmentRole::TruongCa);
    DaHuy.Huy("Đã hủy phân công mẫu");
    DuLieu.Lich.PhanCong.ThemCuoi(DaXacNhan);
    DuLieu.Lich.PhanCong.ThemCuoi(ShiftAssignment("PC-002", "B", "CA-002", AssignmentRole::TruongCa));
    DuLieu.Lich.PhanCong.ThemCuoi(ShiftAssignment("PC-003", "B", "CA-003", AssignmentRole::TruongCa));
    DuLieu.Lich.PhanCong.ThemCuoi(DaHuy);
    AdminFileManager::Luu(Tep.toStdString(), DuLieu);

    AdminPanel W(nullptr, Tep);
    W.findChild<QTabWidget*>("adminTabs")->setCurrentIndex(1);
    auto* MoThem = W.findChild<QPushButton*>("shiftOpenAdd");
    assert(MoThem->isEnabled());
    MoThem->click();
    W.findChild<QComboBox*>("shiftDay")->setCurrentIndex(4);
    W.findChild<QPushButton*>("shiftAdd")->click();
    const auto& Lich = W.LayDuLieu().Lich;
    assert(Lich.CacCa.KichThuoc() == 5 && Lich.CacCa[4].LayMaCaTruc() == "CA-005");
    assert(Lich.PhanCong.KichThuoc() == 4);
    for (int I = 0; I < 4; ++I) {
        assert(Lich.PhanCong[I].LayMaPhanCong() == DuLieu.Lich.PhanCong[I].LayMaPhanCong());
        assert(Lich.PhanCong[I].LayTrangThai() == DuLieu.Lich.PhanCong[I].LayTrangThai());
    }

    auto* BangCa = W.findChild<QTableWidget*>("shiftTable");
    auto* Xoa = W.findChild<QPushButton*>("shiftDelete");
    BangCa->setCurrentCell(0, 0);
    assert(!Xoa->isEnabled() && MoThem->isEnabled());
    BangCa->setCurrentCell(0, 3);
    assert(!Xoa->isEnabled() && MoThem->isEnabled());
    BangCa->setCurrentCell(0, 1);
    assert(Xoa->isEnabled());
    QTimer::singleShot(0, &W, [] {
        auto* Hop = qobject_cast<QMessageBox*>(QApplication::activeModalWidget());
        assert(Hop && Hop->button(QMessageBox::Yes));
        Hop->button(QMessageBox::Yes)->click();
    });
    Xoa->click();
    assert(W.LuuTep(Tep));
    const auto DaLuu = AdminFileManager::Doc(Tep.toStdString());
    assert(DaLuu.Lich.CacCa.KichThuoc() == 4);
    assert(DaLuu.Lich.CacCa[1].LayMaCaTruc() == "CA-003" && DaLuu.Lich.CacCa[3].LayMaCaTruc() == "CA-005");
    assert(DaLuu.Lich.PhanCong.KichThuoc() == 3);
    const auto& PhanCong = DaLuu.Lich.PhanCong;
    assert(PhanCong[0].LayMaPhanCong() == "PC-001" && PhanCong[0].LayMaQuanLyXacNhan() == "QL01");
    assert(PhanCong[1].LayMaPhanCong() == "PC-003" && PhanCong[1].LayTrangThai() == AssignmentStatus::DuKien);
    assert(PhanCong[2].LayMaPhanCong() == "PC-004" && PhanCong[2].LayLyDoHuy() == DaHuy.LayLyDoHuy());
}

static void KiemTraPhanCongGiapTuan(const QString& Tep) {
    AdminData DuLieu;
    DuLieu.TuanBatDau = "2026-11-09";
    for (const auto* Ma : {"A", "B", "C"})
        DuLieu.NhanSu->Them(BacSi(Ma, Ma, CapBac::BacSiChinh, 5, "Cấp cứu"));
    DuLieu.DuPhong.Them("A");
    DuLieu.DuPhong.Them("C");
    DuLieu.Lich.CacCa.ThemCuoi(Shift::TuThoiDiem("CN-DEM", 1794754800, 1794783600, 1, 0, true));
    DuLieu.Lich.CacCa.ThemCuoi(Shift::TuThoiDiem("T2-SANG", 1794787200, 1794816000, 1, 0, true));
    DuLieu.Lich.PhanCong.ThemCuoi(ShiftAssignment("PC-CN", "A", "CN-DEM", AssignmentRole::TruongCa));
    AdminFileManager::Luu(Tep.toStdString(), DuLieu);

    AdminPanel W(nullptr, Tep);
    auto* Lich = W.findChild<QDateEdit*>("adminWeek")->calendarWidget();
    const QDate ChuNhat(2026, 11, 15), ThuHaiSau(2026, 11, 16);
    const auto CoDanhDau = [Lich](QDate Ngay) { return Lich->dateTextFormat(Ngay).hasProperty(QTextFormat::BackgroundBrush); };
    const QColor MauNgayThuong("#28282B");
    assert(Lich->weekdayTextFormat(Qt::Saturday).foreground().color() == MauNgayThuong);
    assert(Lich->weekdayTextFormat(Qt::Sunday).foreground().color() == MauNgayThuong);
    assert(CoDanhDau(ChuNhat));
    assert(!CoDanhDau(ThuHaiSau));
    auto* NutChuNhat = W.findChild<QPushButton*>("scheduleDay6");
    assert(NutChuNhat);
    NutChuNhat->click();
    auto* DanhSachNgay = W.findChild<QTableWidget*>("scheduleTable");
    assert(DanhSachNgay->columnCount() == 3 && DanhSachNgay->rowCount() == 2);
    assert(DanhSachNgay->item(0,0)->text().contains("22:00–06:00"));
    assert(!DanhSachNgay->item(0,0)->flags().testFlag(Qt::ItemIsSelectable));
    assert(DanhSachNgay->item(1,0)->text() == "A");
    W.findChild<QPushButton*>("scheduleDay0")->click();
    assert(DanhSachNgay->rowCount() == 0);
    auto Bam = [&](const char* Ma) {
        auto* Nut = W.findChild<QPushButton*>(Ma);
        assert(Nut);
        Nut->click();
    };
    Bam("shiftWeekNext");
    W.findChild<QTabWidget*>()->setCurrentIndex(1);
    W.findChild<QTableWidget*>("shiftTable")->setCurrentCell(0,0);
    Bam("shiftViewAssignments");
    assert(W.findChild<QTabWidget*>()->currentIndex()==2);
    assert(W.findChild<QDateEdit*>("adminWeek")->date()==ThuHaiSau);
    Bam("scheduleGenerate");
    assert(CoDanhDau(ThuHaiSau) && CoDanhDau(ChuNhat));
    auto* BangLich = W.findChild<QTableWidget*>("scheduleTable");
    assert(BangLich->rowCount() == 2 && BangLich->item(1,0)->text() == "B");
    auto* Loc = W.findChild<QComboBox*>("scheduleStatusFilter");
    Loc->setCurrentIndex(Loc->findData(static_cast<int>(AssignmentStatus::DaXacNhan)));
    assert(BangLich->rowCount() == 0);
    Loc->setCurrentIndex(0);
    BangLich->selectRow(1);
    Bam("replacementFind");
    auto* UngVien = W.findChild<QListWidget*>("replacementCandidates");
    assert(TimUngVien(*UngVien, "A") == -1 && TimUngVien(*UngVien, "C") >= 0);
    auto* NutThay = W.findChild<QPushButton*>("replacementApply");
    assert(!NutThay->isEnabled());
    UngVien->setCurrentRow(TimUngVien(*UngVien, "C"));
    assert(NutThay->isEnabled());
    Loc->setCurrentIndex(Loc->findData(static_cast<int>(AssignmentStatus::DaXacNhan)));
    assert(UngVien->count() == 0 && !NutThay->isEnabled());
    Loc->setCurrentIndex(0);
    BangLich->selectRow(1);
    Bam("replacementFind");
    Bam("replacementBack");
    assert(UngVien->count() == 0 && BangLich->currentRow() == 1);

    auto* BangNhanSu = W.findChild<QTableWidget*>("staffTable");
    BangNhanSu->selectRow(2);
    Bam("staffEditSelect");
    W.findChild<QLineEdit*>("staffName")->setText("Tên mới");
    QTimer::singleShot(0, &W, [] {
        auto* XacNhan = qobject_cast<QMessageBox*>(QApplication::activeModalWidget());
        if (XacNhan && XacNhan->button(QMessageBox::Yes)) XacNhan->button(QMessageBox::Yes)->click();
    });
    Bam("staffUpdate");
    assert(W.LayDuLieu().NhanSu->Tim("C")->LayHoTen() == "Tên mới");
    assert(W.LayDuLieu().Lich.PhanCong.KichThuoc() == 2);

    DuLieu.Lich.CacCa.ThemCuoi(Shift::TuThoiDiem("T7", 1794614400, 1794643200, 1, 0, true));
    ShiftAssignment DaHuy("PC-T7", "C", "T7", AssignmentRole::TruongCa);
    DaHuy.Huy("Đã hủy ca mẫu");
    DuLieu.Lich.PhanCong.ThemCuoi(DaHuy);
    AdminFileManager::Luu(Tep.toStdString(), DuLieu);
    assert(W.NapTep(Tep));
    assert(!CoDanhDau(QDate(2026, 11, 14)));
    assert(!CoDanhDau(ThuHaiSau) && CoDanhDau(ChuNhat));
}

int main(int argc, char** argv) {
    QApplication App(argc,argv);
    QTemporaryDir Tmp;
    assert(Tmp.isValid());
    KiemTraPhanCongThuCong(Tmp.filePath("phan-cong-thu-cong.csv"));
    KiemTraCanhBaoMetMoi(Tmp.filePath("canh-bao-met-moi.csv"));
    KiemTraDiemMetMoiHienTai(Tmp.filePath("met-moi-hien-tai.csv"));
    KiemTraMauCa(Tmp.filePath("mau-ca.csv"));
    KiemTraThemXoaCaDocLap(Tmp.filePath("them-xoa-ca.csv"));
    KiemTraPhanCongGiapTuan(Tmp.filePath("lich-giap-tuan.csv"));
    qputenv("XDG_DATA_HOME",Tmp.path().toUtf8());
    const QString Tep = Tmp.path()+"/du-lieu/nhan-su-lich.csv";
    AdminPanel W(nullptr,Tep);
    W.show(); App.processEvents();
    auto* NutLuu=W.findChild<QPushButton*>("adminSave");
    assert(NutLuu && !NutLuu->isEnabled());
    for (const auto* Ma : {"adminLoad","staffImport","staffExport","scheduleImport","scheduleExport"})
        assert(!W.findChild<QPushButton*>(Ma));

    assert(W.findChild<QLabel*>("adminStaffCount")->text()=="0");
    assert(W.findChild<QLabel*>("adminShiftCount")->text()=="0");
    assert(W.findChild<QLabel*>("adminAssignmentCount")->text()=="0");
    assert(W.findChild<QLabel*>("adminNextStep")->text().contains("nhân sự"));
    auto Click = [&](const char* Id) { auto* N = W.findChild<QPushButton*>(Id); assert(N); N->click(); App.processEvents(); };
    Click("staffOpenAdd");
    auto* TenNhap = W.findChild<QLineEdit*>("staffName");
    assert(TenNhap && TenNhap->isVisible());
    TenNhap->setText("Đang nhập");
    TenNhap->setFocus();
    QKeyEvent Enter(QEvent::KeyPress, Qt::Key_Return, Qt::NoModifier);
    QApplication::sendEvent(TenNhap, &Enter);
    assert(TenNhap->isVisible() && TenNhap->text() == "Đang nhập");
    assert(W.LayDuLieu().NhanSu->KichThuoc() == 0);
    Click("staffCancel");
    Click("adminSeed");
    assert(W.findChild<QLabel*>("adminStaffCount")->text()=="4");
    assert(W.findChild<QLabel*>("adminShiftCount")->text()=="2");
    assert(W.findChild<QTableWidget*>("staffTable")->rowCount()==2);
    assert(W.findChild<QTableWidget*>("shiftTable")->rowCount()==2);
    assert(W.findChild<QTableWidget*>("shiftTable")->columnCount()==7);
    Click("scheduleGenerate");
    assert(W.findChild<QLabel*>("adminAssignmentCount")->text()=="4");
    assert(W.findChild<QTableWidget*>("scheduleTable")->item(0,0)->text().contains("07:00–15:00"));
    W.findChild<QTableWidget*>("staffTable")->selectRow(0);
    assert(W.findChild<QLabel*>("adminStaffDetail")->text().contains("Nguyễn An"));
    W.findChild<QTableWidget*>("shiftTable")->setCurrentCell(0,0);
    assert(W.findChild<QLabel*>("adminShiftDetail")->text().contains("CA-001"));
    assert(W.findChild<QLabel*>("adminShiftDetail")->text().contains("cần trưởng ca"));
    W.findChild<QTableWidget*>("scheduleTable")->selectRow(1);
    assert(W.findChild<QLabel*>("adminAssignmentDetail")->text().contains("CA-001"));
    assert(W.findChild<QTableWidget*>("scheduleTable")->rowCount()==6);
    assert(SchedulerService::LichHopLe(*W.LayDuLieu().NhanSu,W.LayDuLieu().Lich));
    W.DatMaQuanLy("QL01");
    Click("assignmentConfirm");
    assert(W.LayDuLieu().Lich.PhanCong[0].LayMaQuanLyXacNhan()=="QL01");
    assert(NutLuu->isEnabled() && !QFile::exists(Tep));
    Click("adminSave");
    assert(!QApplication::activeModalWidget());
    assert(QFile::exists(Tep) && !NutLuu->isEnabled());
    AdminPanel Doc(nullptr,Tep);
    assert(Doc.findChild<QTableWidget*>("scheduleTable")->rowCount()==6);
    assert(Doc.findChild<QLabel*>("adminMessage")->text().isEmpty());
    const auto MocCaCu = W.LayDuLieu().Lich.CacCa[0].LayBatDau();
    auto* Tuan = W.findChild<QDateEdit*>("adminWeek");
    const auto NgayCu = Tuan->date();
    Click("shiftWeekNext");
    assert(Tuan->date() == NgayCu.addDays(7));
    assert(W.findChild<QTableWidget*>("shiftTable")->rowCount() == 0);
    assert(W.findChild<QTableWidget*>("scheduleTable")->rowCount() == 0);
    assert(W.LayDuLieu().Lich.CacCa[0].LayBatDau() == MocCaCu);
    assert(!NutLuu->isEnabled());

    const QString TepHaiTuan = Tmp.path() + "/lich-hai-tuan.csv";
    Click("shiftOpenAdd");
    assert(W.findChild<QLabel*>("shiftId")->text() == "CA-003");
    Click("shiftAdd");
    assert(NutLuu->isEnabled());
    assert(W.findChild<QTableWidget*>("shiftTable")->item(0,0)->data(Qt::UserRole).toString() == "CA-003");
    assert(W.LuuTep(TepHaiTuan));
    assert(W.NapTep(TepHaiTuan));
    Click("shiftWeekNext");
    assert(W.findChild<QTableWidget*>("shiftTable")->item(0,0)->data(Qt::UserRole).toString() == "CA-003");
    Click("shiftWeekPrevious");
    assert(Tuan->date() == NgayCu);
    assert(W.findChild<QTableWidget*>("scheduleTable")->rowCount() == 6);
    assert(W.LayDuLieu().Lich.CacCa[0].LayBatDau() == MocCaCu);
    assert(!NutLuu->isEnabled());
    W.findChild<QTabWidget*>()->setCurrentIndex(1);
    Tuan->setDate(NgayCu.addDays(10));
    assert(Tuan->date() == NgayCu.addDays(7));
    Click("shiftOpenAdd");
    auto* NhanMaCa = W.findChild<QLabel*>("shiftId");
    auto* NgayCa = W.findChild<QComboBox*>("shiftDay");
    NgayCa->setCurrentIndex(2);
    auto* ThoiLuongNhapCa = W.findChild<QComboBox*>("shiftDuration");
    ThoiLuongNhapCa->setCurrentIndex(ThoiLuongNhapCa->findData(16));
    const auto HenTraLoi = [&](QMessageBox::StandardButton TraLoi) {
        QTimer::singleShot(0, &W, [TraLoi] {
            auto* XacNhan = qobject_cast<QMessageBox*>(QApplication::activeModalWidget());
            assert(XacNhan && XacNhan->button(TraLoi));
            XacNhan->button(TraLoi)->click();
        });
    };
    HenTraLoi(QMessageBox::No);
    Click("shiftWeekPrevious");
    assert(Tuan->date() == NgayCu.addDays(7) && NhanMaCa->isVisible() && NgayCa->currentIndex() == 2);
    assert(ThoiLuongNhapCa->currentData().toInt() == 16);
    HenTraLoi(QMessageBox::Yes);
    Click("shiftWeekPrevious");
    assert(Tuan->date() == NgayCu && !NhanMaCa->isVisible() && !NutLuu->isEnabled());
    W.findChild<QTabWidget*>()->setCurrentIndex(0);
    auto DuLieuHaiQuanLy = AdminFileManager::Doc(Tep.toStdString());
    DuLieuHaiQuanLy.DanhSachQuanLy.ThemCuoi(QuanLy("QL02", "Quản lý thay ca"));
    AdminFileManager::Luu(Tep.toStdString(), DuLieuHaiQuanLy);
    assert(W.NapTep(Tep));
    W.DatMaQuanLy("QL02");
    Click("staffOpenAdd");
    W.findChild<QLineEdit*>("staffId")->setText("BS01");
    W.findChild<QLineEdit*>("staffName")->setText("Trung ma");
    W.findChild<QLineEdit*>("staffSpecialty")->setText("Noi");
    Click("staffAdd");
    assert(W.LayDuLieu().NhanSu->KichThuoc()==4);
    assert(W.findChild<QLabel*>("adminMessage")->text().contains("Trung ma"));
    assert(W.findChild<QLineEdit*>("staffId")->isVisible());
    const QString Hong=Tmp.path()+"/hong.pbl2";
    { QFile F(Hong); assert(F.open(QIODevice::WriteOnly)); F.write("khong hop le"); }
    assert(!W.NapTep(Hong));
    assert(W.findChild<QTableWidget*>("scheduleTable")->rowCount()==6);

    W.findChild<QLineEdit*>("staffId")->setText("BS03");
    W.findChild<QLineEdit*>("staffName")->setText("Du phong");
    W.findChild<QLineEdit*>("staffSpecialty")->setText(QString::fromUtf8("Cấp cứu"));
    W.findChild<QComboBox*>("staffRank")->setCurrentIndex(1);
    Click("staffAdd");
    assert(W.LayDuLieu().NhanSu->KichThuoc()==5);
    assert(!W.findChild<QLineEdit*>("staffId")->isVisible());
    W.findChild<QTableWidget*>("scheduleTable")->selectRow(1);
    Click("replacementFind");
    auto* UngVien = W.findChild<QListWidget*>("replacementCandidates");
    const int ViTri = TimUngVien(*UngVien, "BS03");
    assert(ViTri >= 0);
    assert(!W.findChild<QPushButton*>("replacementApply")->isEnabled());
    UngVien->setCurrentRow(ViTri);
    assert(UngVien->currentItem()->text().contains("Du phong"));
    assert(W.findChild<QPushButton*>("replacementApply")->isEnabled());
    Click("replacementApply");
    assert(W.findChild<QLabel*>("adminAssignmentDetail")->text().contains("QL02"));
    assert(W.LayDuLieu().Lich.PhanCong[0].LayTrangThai()==AssignmentStatus::DaHuy);
    assert(W.LayDuLieu().Lich.PhanCong[0].LayMaQuanLyXacNhan()=="QL01");
    const int Cuoi=W.LayDuLieu().Lich.PhanCong.KichThuoc()-1;
    assert(W.LayDuLieu().Lich.PhanCong[Cuoi].MaNhanVien=="BS03");
    assert(W.LayDuLieu().Lich.PhanCong[Cuoi].LayTrangThai()==AssignmentStatus::DaXacNhan);
    assert(W.LayDuLieu().Lich.PhanCong[Cuoi].LayMaQuanLyXacNhan()=="QL02");
    assert(W.findChild<QLabel*>("adminAssignmentCount")->text()=="3");
    Click("adminSave");
    assert(!NutLuu->isEnabled());
    assert(Doc.NapTep(Tep));
    assert(Doc.LayDuLieu().Lich.PhanCong[Cuoi].MaNhanVien=="BS03");
    assert(Doc.LayDuLieu().Lich.PhanCong[0].LayTrangThai()==AssignmentStatus::DaHuy);
    assert(Doc.LayDuLieu().Lich.PhanCong[0].LayMaQuanLyXacNhan()=="QL01");
    assert(Doc.LayDuLieu().Lich.PhanCong[Cuoi].LayMaQuanLyXacNhan()=="QL02");
    if (!qEnvironmentVariable("PBL2_ADMIN_CAPTURE").isEmpty()) {
        W.findChild<QTabWidget*>()->setCurrentIndex(2); App.processEvents();
        assert(W.grab().save(qEnvironmentVariable("PBL2_ADMIN_CAPTURE")));
    }
    W.resize(580,680); App.processEvents();
    assert(W.width()==580);
    auto* CacTab=W.findChild<QTabWidget*>();
    CacTab->setCurrentIndex(2); App.processEvents();
    auto* Cuon=qobject_cast<QScrollArea*>(CacTab->widget(2));
    assert(Cuon && Cuon->verticalScrollBar()->maximum()>0);
    assert(W.findChild<QTableWidget*>("scheduleTable")->horizontalScrollBar()->maximum()==0);
    W.resize(520,680); App.processEvents();
    const auto* TuanTruoc = W.findChild<QPushButton*>("shiftWeekPrevious");
    const auto* TuanSau = W.findChild<QPushButton*>("shiftWeekNext");
    const auto* ThanhTuan = TuanSau->parentWidget();
    assert(TuanTruoc->geometry().bottom() < TuanSau->geometry().top());
    assert(ThanhTuan->rect().contains(TuanSau->geometry()));
    CacTab->setCurrentIndex(0); App.processEvents();
    assert(ThanhTuan->isVisible() && ThanhTuan->rect().contains(TuanSau->geometry()));
    if (!qEnvironmentVariable("PBL2_ADMIN_CAPTURE_NARROW").isEmpty()) {
        CacTab->setCurrentIndex(2); App.processEvents();
        assert(W.grab().save(qEnvironmentVariable("PBL2_ADMIN_CAPTURE_NARROW")));
    }
    W.close(); Doc.close();

    AdminData Mau;
    DieuDuong DD("D","Lan",CapBac::DieuDuongChinh,4);
    DD.BatDauTrucSangLoc(); DD.CongDonGioSangLoc(4); DD.CongDonGioLam(8);
    DD.CapNhatThongTinCaNhan("Lan",Gender::Nu,Date{1,1,2000});
    Mau.NhanSu->Them(DD);
    const QString TepSua=Tmp.path()+"/sua.pbl2";
    AdminFileManager::Luu(TepSua.toStdString(),Mau);
    AdminPanel Sua(nullptr,TepSua);
    Sua.findChild<QTabBar*>("staffGroups")->setCurrentIndex(1);
    Sua.findChild<QTableWidget*>("staffTable")->selectRow(0);
    Sua.findChild<QPushButton*>("staffEditSelect")->click();
    Sua.findChild<QLineEdit*>("staffName")->setText(QString::fromUtf8("Đặng Lan"));
    Sua.findChild<QPushButton*>("staffUpdate")->click();
    const auto* DDSo=static_cast<const DieuDuong*>(Sua.LayDuLieu().NhanSu->Tim("D"));
    assert(DDSo && DDSo->LayHoTen()=="Đặng Lan" && DDSo->LayGioLamTuan()==8);
    assert(DDSo->DangSangLoc() && DDSo->CanXoayTuaSangLoc());
    assert(DDSo->LayNgaySinh().Nam==2000);
    assert(Sua.findChild<QTableWidget*>("staffTable")->item(0,0)->toolTip().isEmpty());
    auto* TimTenSua=Sua.findChild<QLineEdit*>("staffSearchEmployee");
    TimTenSua->setText("khong khop");
    assert(Sua.findChild<QTableWidget*>("staffTable")->rowCount()==0);
    TimTenSua->setText("dang lan");
    assert(Sua.findChild<QTableWidget*>("staffTable")->rowCount()==1);
    assert(Sua.LuuTep(TepSua)); Sua.close();

    AdminPanel NhanSu;
    NhanSu.findChild<QPushButton*>("adminSeed")->click();
    auto* BangNV=NhanSu.findChild<QTableWidget*>("staffTable");
    auto* TimNhanVien=NhanSu.findChild<QLineEdit*>("staffSearchEmployee");
    assert(TimNhanVien && TimNhanVien->accessibleName()=="Tìm nhân viên theo tên");
    for (const auto* TuKhoa : {"Nguyễn", "nguyen", "NGUYỄN"}) {
        TimNhanVien->setText(QString::fromUtf8(TuKhoa));
        assert(BangNV->rowCount()==1 && BangNV->item(0,0)->data(Qt::UserRole).toString()=="BS01");
    }
    auto* Nhom=NhanSu.findChild<QTabBar*>("staffGroups");
    Nhom->setCurrentIndex(1);
    assert(BangNV->rowCount()==0);
    TimNhanVien->setText("LE");
    assert(BangNV->rowCount()==1 && BangNV->item(0,0)->data(Qt::UserRole).toString()=="DD01");
    TimNhanVien->clear();
    assert(BangNV->rowCount()==2);
    assert(BangNV->item(1,0)->data(Qt::UserRole).toString()=="DD02");
    BangNV->selectRow(0);
    for (const char* Ma : {"staffTriageStart", "staffTriageRefresh", "staffTriageEnd"})
        assert(!NhanSu.findChild<QPushButton*>(Ma));

    AdminData CaDangDienRa;
    CaDangDienRa.NhanSu->Them(BacSi("B","An",CapBac::BacSiChinh,5,"Cap cuu"));
    const auto BayGio=QDateTime::currentSecsSinceEpoch();
    const auto Dau=BayGio-BayGio%60;
    CaDangDienRa.Lich.CacCa.ThemCuoi(Shift::TuThoiDiem("NOW",Dau,Dau+3600,1,0,true));
    CaDangDienRa.Lich.PhanCong.ThemCuoi(ShiftAssignment("P-NOW","B","NOW",AssignmentRole::TruongCa));
    const auto TepCa=Tmp.path()+"/ca-hien-tai.pbl2";
    AdminFileManager::Luu(TepCa.toStdString(),CaDangDienRa);
    AdminPanel Truc(nullptr,TepCa);
    auto* BangTruc = Truc.findChild<QTableWidget*>("scheduleTable");
    const auto HomNay = QDateTime::fromSecsSinceEpoch(Dau, QTimeZone(7 * 3600)).date();
    Truc.findChild<QPushButton*>(QString("scheduleDay%1").arg(HomNay.dayOfWeek() - 1))->click();
    BangTruc->selectRow(1);
    assert(!Truc.findChild<QAction*>("assignmentStart"));
    assert(Truc.findChild<QComboBox*>("scheduleStatusFilter")->count()==4);
    assert(Truc.LayDuLieu().Lich.PhanCong[0].LayTrangThai()==AssignmentStatus::DuKien);
    Truc.findChild<QPushButton*>("assignmentConfirm")->click();
    assert(Truc.LayDuLieu().Lich.PhanCong[0].LayTrangThai()==AssignmentStatus::DuKien);
    Truc.DatMaQuanLy("QL01");
    Truc.findChild<QPushButton*>("assignmentConfirm")->click();
    assert(Truc.LayDuLieu().Lich.PhanCong[0].LayTrangThai()==AssignmentStatus::DaXacNhan);
    assert(Truc.LuuTep(TepCa)); Truc.close();
    AdminPanel MoLai(nullptr,TepCa);
    assert(MoLai.LayDuLieu().Lich.PhanCong[0].LayTrangThai()==AssignmentStatus::DaXacNhan);
    MoLai.close();


    const QString TepNV=Tmp.path()+"/nhan-vien.pbl2";
    assert(MoLai.LuuNhanSu(TepNV));
    const auto* DiaChiCu=MoLai.LayDuLieu().NhanSu->Tim("B");
    StaffRegistry Trong;
    StaffFileManager::LuuNhanVien(TepNV.toStdString(),Trong);
    assert(!MoLai.NapNhanSu(TepNV));
    assert(MoLai.LayDuLieu().NhanSu->Tim("B")==DiaChiCu);
    StaffRegistry Moi;
    Moi.Them(BacSi("B","Ten moi",CapBac::BacSiChinh,5,"Cap cuu"));
    StaffFileManager::LuuNhanVien(TepNV.toStdString(),Moi);
    assert(MoLai.NapNhanSu(TepNV));
    assert(MoLai.LayDuLieu().NhanSu->Tim("B")->LayHoTen()=="Ten moi");
    assert(MoLai.findChild<QTableWidget*>("staffTable")->item(0,0)->text().startsWith("Ten moi\n"));
    assert(MoLai.LayDuLieu().Lich.PhanCong[0].LayTrangThai()==AssignmentStatus::DaXacNhan);
    assert(!MoLai.findChild<QPushButton*>("staffImport"));
    assert(!MoLai.findChild<QPushButton*>("staffExport"));
    assert(MoLai.LuuTep(TepCa)); MoLai.close();


    const QString TepLoiGhi=Tmp.path()+"/loi-ghi.pbl2";
    AdminPanel LoiGhi(nullptr,TepLoiGhi);
    LoiGhi.findChild<QPushButton*>("adminSeed")->click();
    assert(QDir().mkdir(TepLoiGhi));
    LoiGhi.findChild<QPushButton*>("adminSave")->click();
    assert(LoiGhi.findChild<QPushButton*>("adminSave")->isEnabled());
    assert(LoiGhi.findChild<QLabel*>("adminMessage")->text().startsWith("Lỗi:"));
    assert(LoiGhi.LayDuLieu().NhanSu->KichThuoc()==4);
    assert(QDir().rmdir(TepLoiGhi));
    LoiGhi.findChild<QPushButton*>("adminSave")->click();
    assert(!LoiGhi.findChild<QPushButton*>("adminSave")->isEnabled());
    AdminPanel MoSauLoi(nullptr,TepLoiGhi);
    assert(MoSauLoi.LayDuLieu().NhanSu->KichThuoc()==4);


    AdminPanel LoiDoc(nullptr,Hong);
    assert(!LoiDoc.findChild<QPushButton*>("adminSave")->isEnabled());
    LoiDoc.findChild<QPushButton*>("adminSave")->click();
    QFile FileHong(Hong); assert(FileHong.open(QIODevice::ReadOnly));
    assert(FileHong.readAll()=="khong hop le");

}
