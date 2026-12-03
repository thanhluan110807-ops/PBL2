#include "model/NhomTuoi.h"
#include "RoleTestSupport.h"
#include "util/My_stdexcept.h"
#include <QPixmap>
#include <QString>
#include <QWidget>
#include "ui/DemoWindow.h"
#include "ui/AdminPanel.h"
#include <QByteArray>
#include <QtGlobal>
#include "ui/DemoStyle.h"
#include "repository/PatientRegistry.h"
#include "service/TriageService.h"
#include "service/VisitSearchService.h"
#include "model/Patient.h"
#include "model/Visit.h"
#include "model/Gender.h"
#include <QApplication>
#include <QTemporaryDir>
#include <QComboBox>
#include <QDateTime>
#include <QKeyEvent>
#include <QTimeZone>
#include <QListWidget>
#include <QDialog>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QTableWidget>
#include <QTabBar>
#include <QScrollArea>
#include <QScrollBar>
#include <QStackedWidget>
#include <QStandardPaths>
#include <QTimer>
#include <cassert>
#include <ctime>

template<class T> T* Tim(QWidget* Cha, const char* Ma) {
    auto* KetQua = Cha->findChild<T*>(Ma);
    assert(KetQua);
    return KetQua;
}
QWidget* Hop() { auto* H = QApplication::activeModalWidget(); assert(H); return H; }
void Nhap(QWidget* H, const char* Ma, const QString& Chu) { Tim<QLineEdit>(H, Ma)->setText(Chu); }
void Bam(QWidget* H, const char* Ma) { Tim<QPushButton>(H, Ma)->click(); }

int main(int SoThamSo, char** ThamSo) {
    QApplication UngDung(SoThamSo, ThamSo);

    assert(DemoUi::ThoiDiem(0) == "01/01/1970 07:00");
    assert(DemoUi::ThoiDiem(17 * 3600) == "02/01/1970 00:00");
    PatientRegistry R;
    TriageService T(R);
    VisitSearchService S(R);
    QTemporaryDir KhoDuLieu; assert(KhoDuLieu.isValid());
    qputenv("XDG_DATA_HOME",KhoDuLieu.path().toUtf8());
    DemoWindow W(R, T, S, (KhoDuLieu.path()+"/patient.csv").toStdString(), (KhoDuLieu.path()+"/visit.csv").toStdString());
    QTimer::singleShot(0, [] {
        auto* H = Hop();
        auto* Vao = Tim<QPushButton>(H, "xacNhanVaiTro");
        assert(!Vao->isEnabled());
        Bam(H, "vaiTroBacSi");
        assert(!Vao->isEnabled());
        Bam(H, "vaiTroQuanLy");
        assert(!Vao->isEnabled());
        auto* DanhSach = Tim<QComboBox>(H, "chonNhanVienVaiTro");
        DanhSach->setEditText("QL-KHONG-CO");
        assert(!Vao->isEnabled());
        DanhSach->setEditText("ql01");
        assert(Vao->isEnabled());
        H->activateWindow();
        QApplication::processEvents();
        auto* NhapMa = DanhSach->lineEdit();
        NhapMa->setFocus();
        QKeyEvent Enter(QEvent::KeyPress, Qt::Key_Return, Qt::NoModifier);
        QApplication::sendEvent(NhapMa, &Enter);
        assert(H->isVisible() && Vao->isEnabled());
        Vao->click();
    });
    assert(W.ChonVaiTro());
    W.show(); UngDung.processEvents();
    const auto DoiVaiTro = [&](const char* VaiTro, const QString& Ma = {}) {
        HenChonVaiTro(VaiTro, Ma);
        Bam(&W, "doiVaiTro");
    };
    assert(!W.findChild<QLineEdit*>("timChung"));
    assert(!W.findChild<QPushButton*>("nav0"));

    Bam(&W,"nav5");
    auto* Trang=W.findChild<QStackedWidget*>("mainPages");
    auto* QuanTri=W.findChild<AdminPanel*>("adminPanel");
    assert(Trang && QuanTri && Trang->currentWidget()==QuanTri);
    assert(QApplication::activeModalWidget()==nullptr);
    assert(!QuanTri->findChild<QPushButton*>("adminClose")->isVisible());
    QKeyEvent Esc(QEvent::KeyPress,Qt::Key_Escape,Qt::NoModifier);
    UngDung.sendEvent(QuanTri,&Esc);
    assert(Trang->currentWidget()==QuanTri && QuanTri->isVisible());
    for (int I=1; I<=9; ++I)
        assert(Tim<QPushButton>(&W,qPrintable(QString("nav%1").arg(I)))->isVisible()==(I>=3 && I<=7));
    Bam(QuanTri,"adminSeed");
    assert(Tim<QTableWidget>(QuanTri,"staffTable")->rowCount()==2);
    auto* CacMucQuanTri=Tim<QStackedWidget>(QuanTri,"adminPages");
    W.resize(1440,768); UngDung.processEvents();
    Tim<QTableWidget>(QuanTri,"staffTable")->selectRow(0);
    UngDung.processEvents();
    const char* NhanTrangQuanTri[] = {"Nhân sự","Ca trực","Lịch và thay ca"};
    const char* BangQuanTri[] = {"staffTable","shiftTable","scheduleTable"};
    for (int I=0; I<3; ++I) {
        auto* NutTrang=Tim<QPushButton>(&W,qPrintable(QString("nav%1").arg(I+5)));
        assert(NutTrang->isVisible() && NutTrang->text()==NhanTrangQuanTri[I]);
        NutTrang->click();
        UngDung.processEvents();
        assert(NutTrang->isChecked() && CacMucQuanTri->currentIndex()==I);
        assert(Tim<QLabel>(QuanTri,"adminTitle")->text()==NhanTrangQuanTri[I]);
        for (int J=0; J<3; ++J)
            assert(Tim<QTableWidget>(QuanTri,BangQuanTri[J])->isVisible()==(I==J));
        auto* CuonTrang=qobject_cast<QScrollArea*>(CacMucQuanTri->currentWidget());
        assert(Tim<QPushButton>(QuanTri,"shiftWeekPrevious")->isVisible());
        assert(CuonTrang && CuonTrang->verticalScrollBar()->maximum()==0);
    }

    Bam(&W,"nav5");
    auto* MaNhanVien=Tim<QLineEdit>(QuanTri,"staffId");
    auto* BangNhanVien=Tim<QTableWidget>(QuanTri,"staffTable");
    assert(!MaNhanVien->isVisible());
    Bam(QuanTri,"staffOpenAdd");
    UngDung.processEvents();
    assert(MaNhanVien->isVisible() && !MaNhanVien->isReadOnly() && MaNhanVien->text().isEmpty());
    assert(MaNhanVien->mapTo(&W,QPoint()).x()>BangNhanVien->mapTo(&W,QPoint()).x());
    MaNhanVien->setText("BO-QUA");
    BangNhanVien->selectRow(1);
    assert(MaNhanVien->isVisible() && MaNhanVien->text()=="BO-QUA");
    Bam(QuanTri,"staffCancel");
    assert(!MaNhanVien->isVisible() && BangNhanVien->rowCount()==2);
    Bam(QuanTri,"staffOpenAdd");
    assert(MaNhanVien->text().isEmpty());
    Bam(QuanTri,"staffCancel");
    BangNhanVien->selectRow(0);
    Bam(QuanTri,"staffEditSelect");
    assert(MaNhanVien->isVisible() && MaNhanVien->isReadOnly() && MaNhanVien->text()=="BS01");
    assert(Tim<QPushButton>(QuanTri,"staffUpdate")->isVisible());
    Bam(QuanTri,"staffCancel");

    Bam(&W,"nav6");
    auto* MaCaMoi=Tim<QLabel>(QuanTri,"shiftId");
    auto* BangCaTruc=Tim<QTableWidget>(QuanTri,"shiftTable");
    assert(!MaCaMoi->isVisible() && BangCaTruc->rowCount()==2);
    Bam(QuanTri,"shiftOpenAdd");
    assert(MaCaMoi->isVisible() && MaCaMoi->text()=="CA-003");
    Bam(QuanTri,"shiftCancel");
    assert(!MaCaMoi->isVisible() && BangCaTruc->rowCount()==2);
    Bam(QuanTri,"shiftOpenAdd");
    assert(MaCaMoi->text()=="CA-003");
    Tim<QComboBox>(QuanTri,"shiftDay")->setCurrentIndex(2);
    Bam(QuanTri,"shiftAdd");
    assert(!MaCaMoi->isVisible() && BangCaTruc->item(0,2)->data(Qt::UserRole).toString()=="CA-003");
    auto* NutMoLich = Tim<QPushButton>(QuanTri,"shiftViewAssignments");
    auto* NutDeXuat = Tim<QPushButton>(QuanTri,"scheduleGenerate");
    auto* BangLich = Tim<QTableWidget>(QuanTri,"scheduleTable");
    BangCaTruc->setCurrentCell(0,2);
    assert(NutMoLich->isEnabled() && NutMoLich->text()=="Mở đề xuất lịch");
    NutMoLich->click();
    UngDung.processEvents();
    assert(CacMucQuanTri->currentIndex()==2 && Tim<QPushButton>(&W,"nav7")->isChecked());
    assert(NutDeXuat->isVisible() && QuanTri->focusWidget()==NutDeXuat);
    assert(BangLich->rowCount()==0);
    NutDeXuat->click();
    assert(BangLich->rowCount()>0);
    Bam(&W,"nav6");
    assert(NutMoLich->text()=="Xem phân công");
    NutMoLich->click();
    const int DongPhanCong = BangLich->currentRow();
    auto* ChiTiet = Tim<QLabel>(QuanTri,"adminAssignmentDetail");
    assert(DongPhanCong > 0 && ChiTiet->text().contains("CA-003"));
    assert(BangLich->item(DongPhanCong,2)->text() == "Dự kiến");
    Bam(QuanTri,"assignmentConfirm");
    assert(BangLich->currentRow() == DongPhanCong && ChiTiet->text().contains("QL01"));
    assert(Tim<QPushButton>(QuanTri,"adminSave")->isEnabled());
    Bam(&W,"nav5");
    W.resize(1440,980);

    if (!qEnvironmentVariable("PBL2_MAIN_ADMIN_CAPTURE").isEmpty()) {
        UngDung.processEvents();
        assert(W.grab().save(qEnvironmentVariable("PBL2_MAIN_ADMIN_CAPTURE")));
    }
    Bam(&W,"nav4");
    assert(Trang->currentWidget()!=QuanTri);
    Bam(&W,"nav5");
    assert(Tim<QTableWidget>(QuanTri,"staffTable")->rowCount()==2);

    QTimer::singleShot(0, [] {
        auto* H = Hop();
        Bam(H, "vaiTroDieuDuong");
        auto* DanhSach = Tim<QComboBox>(H, "chonNhanVienVaiTro");
        auto* Vao = Tim<QPushButton>(H, "xacNhanVaiTro");
        assert(DanhSach->isEditable() && !Vao->isEnabled());
        DanhSach->setCurrentIndex(DanhSach->findData("DD02"));
        assert(Vao->isEnabled());
        DanhSach->setEditText("BS01");
        assert(!Vao->isEnabled());
        DanhSach->setEditText("DD0");
        assert(!Vao->isEnabled());
        DanhSach->setEditText(" dd01 ");
        assert(Vao->isEnabled());
        Bam(H, "xacNhanVaiTro");
        QTimer::singleShot(0, [] {
            auto* BaoLuu = qobject_cast<QMessageBox*>(QApplication::activeModalWidget());
            assert(BaoLuu && BaoLuu->button(QMessageBox::Cancel));
            BaoLuu->button(QMessageBox::Cancel)->click();
        });
    });
    Bam(&W,"doiVaiTro");
    assert(Tim<QPushButton>(QuanTri,"adminSave")->isEnabled());
    assert(Tim<QLabel>(&W,"vaiTroHienTai")->text().startsWith("Quản lý · QL01"));
    QTimer::singleShot(0, [] {
        auto* H=qobject_cast<QMessageBox*>(QApplication::activeModalWidget());
        assert(H && H->button(QMessageBox::No));
        H->button(QMessageBox::No)->click();
    });
    assert(!W.close() && W.isVisible());
    Bam(QuanTri,"adminSave");
    assert(QApplication::activeModalWidget()==nullptr);
    assert(!Tim<QPushButton>(QuanTri,"adminSave")->isEnabled());
    AdminPanel MoLaiNhanSu(nullptr,QStandardPaths::writableLocation(QStandardPaths::AppDataLocation)+"/nhan-su-lich.pbl2");
    assert(MoLaiNhanSu.LayDuLieu().NhanSu->KichThuoc()==4);
    DoiVaiTro("vaiTroDieuDuong", "DD01");
    for (int I=1; I<=9; ++I)
        assert(Tim<QPushButton>(&W,qPrintable(QString("nav%1").arg(I)))->isVisible()==(I<=4 || I==8));
    assert(!QuanTri->isEnabled());
    assert(!Tim<QLabel>(&W,"tinhTrangLuu")->text().contains("Nơi lưu"));
    assert(!Tim<QLabel>(&W,"tinhTrangLuu")->text().contains(KhoDuLieu.path()));
    for (auto* N : W.findChildren<QLabel*>()) {
        assert(!N->text().contains("Mức 1 ưu tiên cao nhất"));
        assert(!N->text().contains("Thời điểm hiển thị theo UTC+7"));
    }
    assert(!W.findChild<QPushButton*>("baMot"));
    assert(!W.findChild<QPushButton*>("tienGio"));
    QTimer::singleShot(0, [&] {
        auto* H = Hop();
        assert(Tim<QLineEdit>(H,"MaBenhNhan")->isReadOnly()); Nhap(H, "HoTen", "Nguyễn An");
        Tim<QComboBox>(H,"NhomTuoiDuKien")->setCurrentIndex(4); assert(Tim<QLineEdit>(H,"MaLanKham")->isReadOnly());
        Nhap(H, "TrieuChung", "Đau đầu"); Bam(H, "luu");
    });
    W.MoTiepNhan();
    assert(R.SoBenhNhan() == 1 && R.SoLanKham() == 1);
    QTimer::singleShot(0, [&] {
        auto* H = Hop();
        assert(Tim<QComboBox>(H,"MucXacNhan")->currentIndex() == 0);
        if (!qEnvironmentVariable("PBL2_VITAL_GUIDE_CAPTURE").isEmpty()) {
            UngDung.processEvents();
            assert(H->grab().save(qEnvironmentVariable("PBL2_VITAL_GUIDE_CAPTURE")));
        }
        const QSize KichThuocCu=H->size();
        H->resize(496,752); UngDung.processEvents();
        QApplication::sendPostedEvents(nullptr,QEvent::LayoutRequest);
        UngDung.processEvents();
        assert(Tim<QScrollArea>(H,"dialogScroll")->horizontalScrollBar()->maximum()==0);
        if (!qEnvironmentVariable("PBL2_VITAL_GUIDE_NARROW").isEmpty())
            assert(H->grab().save(qEnvironmentVariable("PBL2_VITAL_GUIDE_NARROW")));
        for (const auto* Ma : {"Mach","HuyetAp","NhipTho","SpO2","GCS"}) {
            auto* O=Tim<QLineEdit>(H,Ma);
            auto* GoiY=Tim<QLabel>(H,qPrintable(QString(Ma)+"Hint"));
            assert(GoiY->y()>=O->y()+O->height());
        }
        H->resize(KichThuocCu); UngDung.processEvents();
        Nhap(H, "Mach", "sai"); Nhap(H, "HuyetAp", "120");
        Nhap(H, "NhipTho", "18"); Nhap(H, "SpO2", "98"); Nhap(H, "GCS", "15");
        Bam(H, "luu");
        assert(!Tim<QLabel>(H, "loiTong")->text().isEmpty());
        assert(R.TimLanKham("LK001")->SoDanhGia() == 0);
        Nhap(H, "Mach", "80"); Bam(H, "luu");
    });
    W.MoDanhGia("LK001");
    assert(T.SoDangCho() == 1);
    assert(R.TimLanKham("LK001")->LayDanhGiaGanNhat().LayMuc() == 5);
    assert(R.TimLanKham("LK001")->LayDanhGiaGanNhat().LayMaDieuDuong()=="DD01");
    T.DanhGia("LK001", VitalSigns(81,120,18,98,15), std::time(nullptr), "DD01");
    Bam(&W, "nav2");
    assert(Tim<QTableWidget>(&W, "hangCho")->rowCount() == 1);
    assert(!Tim<QPushButton>(&W, "goiTiep")->isVisible());
    Bam(&W, "goiTiep");
    assert(T.SoDangCho() == 1);
    QTimer::singleShot(0, [] {
        assert(!Hop()->findChild<QPushButton*>("danhGia"));
        assert(!Hop()->findChild<QPushButton*>("huyLuot"));
        Bam(Hop(), "dongHop");
    });
    W.MoChiTiet("LK001");
    DoiVaiTro("vaiTroBacSi", "BS01");
    for (int I=1; I<=9; ++I)
        assert(Tim<QPushButton>(&W,qPrintable(QString("nav%1").arg(I)))->isVisible()==
               (I==2 || I==3 || I==4 || I==8 || I==9));
    assert(!W.findChild<QLineEdit*>("maBacSi"));
    Bam(&W, "nav9");
    UngDung.processEvents();
    assert(Tim<QLabel>(&W, "chuaGoiKham")->isVisible());
    Bam(&W, "moHangCho");
    Bam(&W, "goiTiep");
    assert(R.TimLanKham("LK001")->LayTrangThai() == VisitStatus::DangKham);
    assert(Tim<QLabel>(&W, "maLuotDangKham")->text().contains("LK001"));
    assert(R.TimLanKham("LK001")->LayBacSiThamGiaKhamTai(0)=="BS01");
    DoiVaiTro("vaiTroBacSi", "BS02");
    Bam(&W, "nav9");
    UngDung.processEvents();
    assert(Tim<QLabel>(&W, "chuaGoiKham")->isVisible());
    W.MoCanLamSang("LK001", false);
    assert(R.TimLanKham("LK001")->LayTrangThai()==VisitStatus::DangKham);
    DoiVaiTro("vaiTroBacSi", "BS01");
    Bam(&W, "nav9");
    assert(Tim<QLabel>(&W, "benhNhanDangKham")->text()=="Nguyễn An");
    QTimer::singleShot(0, [] {
        assert(Hop()->findChild<QPushButton*>("chuyenCls"));
        assert(Hop()->findChild<QPushButton*>("ketThuc"));
        Bam(Hop(), "dongHop");
    });
    Bam(&W, "moChiTietKham");
    QTimer::singleShot(0, [] {
        assert(!Hop()->findChild<QLineEdit*>("MaBacSi"));
        Nhap(Hop(), "NoiDung", "Xét nghiệm"); Bam(Hop(), "luu");
    });
    W.MoCanLamSang("LK001", false);
    assert(R.TimLanKham("LK001")->LayTrangThai() == VisitStatus::ChoCanLamSang);
    QTimer::singleShot(0, [&] { Nhap(Hop(), "NoiDung", "Bình thường"); Bam(Hop(), "luu"); });
    W.MoCanLamSang("LK001", true);
    assert(T.SoDangCho() == 1);
    Patient P("BN2", "Bình", Gender::Nam); P.DatNhomTuoiDuKien(NhomTuoi::Tu13Den64); R.ThemBenhNhan(P);
    T.TiepNhan("LK2", "BN2", std::time(nullptr), "Khám");
    T.DanhGia("LK2", VitalSigns(80,120,18,98,15), std::time(nullptr), "DD1");
    W.LamMoi();
    UngDung.processEvents();
    assert(W.grab().save("demo-core-workflow.png"));

    Bam(&W, "nav2"); Bam(&W, "locLuong1"); Bam(&W, "goiTiep");
    assert(R.TimLanKham("LK001")->LayTrangThai() == VisitStatus::DangKham);
    assert(R.TimLanKham("LK2")->LayTrangThai() == VisitStatus::ChoKhamLanDau);
    Bam(&W, "nav2"); Bam(&W, "goiTiep");
    assert(R.TimLanKham("LK2")->LayTrangThai() == VisitStatus::ChoKhamLanDau);
    assert(Tim<QLabel>(&W, "maLuotDangKham")->text().contains("LK001"));
    Bam(&W, "nav3"); Nhap(&W, "timHang", "nguyễn");
    assert(Tim<QTableWidget>(&W, "hangCho")->rowCount() == 1);
    Nhap(&W, "maLanKhamLoc", "LK2");
    assert(Tim<QTableWidget>(&W, "hangCho")->rowCount() == 0);
    auto* BangLuot = Tim<QTableWidget>(&W, "hangCho");
    Nhap(&W, "maLanKhamLoc", "  lk  ");
    assert(BangLuot->rowCount() == 1);
    Nhap(&W, "timHang", "");
    assert(BangLuot->rowCount() == 2);
    Nhap(&W, "maLanKhamLoc", "001");
    assert(BangLuot->rowCount() == 1 && BangLuot->item(0, 1)->data(Qt::UserRole).toString() == "LK001");

    Nhap(&W, "ngayLoc", "01/01/2000"); Bam(&W, "nav2");
    assert(Tim<QLineEdit>(&W, "timHang")->text().isEmpty());
    assert(Tim<QLineEdit>(&W, "maLanKhamLoc")->text().isEmpty());
    assert(Tim<QLineEdit>(&W, "ngayLoc")->text().isEmpty());
    assert(Tim<QTableWidget>(&W, "hangCho")->rowCount() == 1);
    R.ThemBenhNhan("BN3", "Chưa khám"); Bam(&W, "nav4");
    assert(Tim<QTableWidget>(&W, "hangCho")->rowCount() == 3);
    DoiVaiTro("vaiTroDieuDuong", "DD01");

    bool TrungMa = false;
    try { R.ThemLanKham("LK001", "BN001", std::time(nullptr), "Khám"); }
    catch (const My_stdexcept&) { TrungMa = true; }
    assert(TrungMa);
    QTimer::singleShot(0, [&] {
        auto *H = Hop(); Nhap(H, "MaBenhNhan", "BN_KHONG_TAO");
        Nhap(H, "MaLanKham", "LK001"); Nhap(H, "TrieuChung", ""); Bam(H, "luu");
        assert(!Tim<QLabel>(H, "loiTong")->text().isEmpty());
        assert(R.TimBenhNhan("BN_KHONG_TAO") == nullptr); Bam(H, "dongHop");
    });
    W.MoTiepNhan();

    QTimer::singleShot(0, [&] {
        auto *H = Hop(); Tim<QComboBox>(H, "cheDo")->setCurrentIndex(1);
        Nhap(H, "timHoSo", "BN001"); auto *L = Tim<QListWidget>(H, "chonHoSo");
        assert(L->count() == 1); L->setCurrentRow(0);
        Nhap(H, "MaLanKham", "LK_KHONG_TAO"); Nhap(H, "TrieuChung", "Khám"); Bam(H, "luu");
        assert(R.TimLanKham("LK_KHONG_TAO") == nullptr);
        assert(!Tim<QLabel>(H, "loiTong")->text().isEmpty()); Bam(H, "dongHop");
    });
    W.MoTiepNhan();

    const Patient *Cu = R.TimBenhNhan("BN001");
    QTimer::singleShot(0, [&] {
        auto *H = Hop(); Bam(H,"suaThongTin"); Nhap(H, "HoTen", "Nguyễn An mới");
        Nhap(H, "NgaySinh", "01/01/1996"); Nhap(H, "CanCuoc", "001"); Bam(H, "luu");
        Bam(H,"dongHop");
    });
    W.MoHoSo("BN001"); assert(R.TimBenhNhan("BN001") == Cu);
    assert(Cu->LayHoTen() == "Nguyễn An mới" && R.TimLanKham("LK001")->SoDanhGia() == 2);
    Bam(&W, "nav3"); Nhap(&W, "timHang", "an mới");
    const QString Ngay = QDateTime::fromSecsSinceEpoch(R.TimLanKham("LK001")->LayThoiDiemTiepNhan(), QTimeZone(0))
        .addSecs(7*3600).toString("dd/MM/yyyy");
    Nhap(&W, "ngayLoc", Ngay); assert(Tim<QTableWidget>(&W, "hangCho")->rowCount() == 1);
    Nhap(&W, "ngayLoc", "31/02/2026"); assert(Tim<QTableWidget>(&W, "hangCho")->rowCount() == 0);
    assert(Tim<QLabel>(&W, "soKetQua")->text().contains("không hợp lệ"));
    Nhap(&W, "ngayLoc", "01/01/2000"); assert(Tim<QTableWidget>(&W, "hangCho")->rowCount() == 0);

    DoiVaiTro("vaiTroBacSi", "BS01");
    QTimer::singleShot(0, [&] {
        assert(!Hop()->findChild<QPushButton*>("danhGia"));
        assert(!Hop()->findChild<QLabel*>("chiTietKetThuc"));
        assert(Hop()->findChild<QPushButton*>("chuyenCls")); Bam(Hop(), "dongHop");
    });
    W.MoChiTiet("LK001");
    const auto TruocKetThuc = std::time(nullptr);
    QTimer::singleShot(0, [] { Bam(Hop(), "xacNhanDong"); }); W.XacNhanDong("LK001", false);
    assert(R.TimLanKham("LK001")->LayTrangThai() == VisitStatus::DaKetThuc);
    const auto SauKetThuc = std::time(nullptr);
    const auto LucKetThuc = R.TimLanKham("LK001")->LayThoiDiemKetThuc();
    assert(TruocKetThuc <= LucKetThuc && LucKetThuc <= SauKetThuc);
    QTimer::singleShot(0, [=] {
        const auto HienThi = Tim<QLabel>(Hop(), "chiTietKetThuc")->text();
        assert(HienThi == "Thời điểm kết thúc: " + DemoUi::ThoiDiem(LucKetThuc) + " (UTC+7)");
        Bam(Hop(), "dongHop");
    });
    W.MoChiTiet("LK001");
    Bam(&W, "nav9");
    UngDung.processEvents();
    assert(Tim<QLabel>(&W, "chuaGoiKham")->isVisible());
    DoiVaiTro("vaiTroDieuDuong", "DD01");
    T.XacNhanDanhGia("LK2",VitalSigns(80,75,18,98,15),std::time(nullptr),"DD02",2,"Đã đối chiếu");
    assert(R.TimLanKham("LK2")->LayDanhGiaGanNhat().CanDanhGiaLaiNgay());
    QTimer::singleShot(0, [] { static_cast<QDialog*>(Hop())->reject(); }); W.XacNhanDong("LK2", true);
    assert(T.SoDangCho() == 1);
    QTimer::singleShot(0, [] { Bam(Hop(), "xacNhanDong"); }); W.XacNhanDong("LK2", true);
    assert(R.TimLanKham("LK2")->LayTrangThai() == VisitStatus::DaHuy && T.SoDangCho() == 0);
    Bam(&W, "nav3"); Nhap(&W, "maLanKhamLoc", "LK2");
    auto* BangDong = Tim<QTableWidget>(&W, "hangCho");
    assert(BangDong->rowCount() == 1 && !BangDong->item(0,5)->text().contains("Đánh giá lại ngay"));
    QTimer::singleShot(0, [] {
        assert(!Hop()->findChild<QLabel*>("canhBaoDanhGia"));
        assert(!Hop()->findChild<QLabel*>("chiTietKetThuc"));
        bool CoLichSu = false;
        for (auto* N : Hop()->findChildren<QLabel*>())
            if (N->text().contains("Đánh giá lại ngay")) CoLichSu = true;
        assert(CoLichSu); Bam(Hop(), "dongHop");
    });
    W.MoChiTiet("LK2");
    DoiVaiTro("vaiTroQuanLy", "QL01");

    Bam(&W,"nav5");
    BangNhanVien->selectRow(0);
    QTimer::singleShot(0, [] {
        auto* H = Hop();
        assert(H->objectName()=="staffHistoryDialog");
        auto CacLuot=H->findChildren<QLabel*>("staffHistoryVisit");
        assert(CacLuot.size()==1 && CacLuot[0]->text().contains("LK001"));
        QTimer::singleShot(0, [] {
            auto* ChiTiet = Hop();
            assert(Tim<QLabel>(ChiTiet,"chiTietMaLanKham")->text().contains("LK001"));
            assert(!ChiTiet->findChild<QPushButton*>("ketThuc"));
            Bam(ChiTiet,"dongHop");
        });
        Bam(H,"staffHistoryDetails");
        Bam(H,"dongHop");
    });
    Bam(QuanTri,"staffHistory");
    auto* NhomNhanSu = Tim<QTabBar>(QuanTri,"staffGroups");
    NhomNhanSu->setCurrentIndex(1);
    assert(BangNhanVien->rowCount()==2 && BangNhanVien->item(0,0)->data(Qt::UserRole).toString()=="DD01");
    BangNhanVien->selectRow(0);
    QTimer::singleShot(0, [] {
        auto* H = Hop();
        auto CacLuot=H->findChildren<QLabel*>("staffHistoryVisit");
        assert(CacLuot.size()==1 && CacLuot[0]->text().contains("LK001"));
        assert(!H->findChild<QLabel*>("danhGiaNhipTim"));
        QTimer::singleShot(0, [] {
            auto* ChiTiet = Hop();
            assert(Tim<QLabel>(ChiTiet,"chiTietMaLanKham")->text().contains("LK001"));
            const auto CacMuc = ChiTiet->findChildren<QLabel*>("danhGiaNhipTim");
            assert(CacMuc.size() == 2);
            assert(CacMuc[0]->text().contains("81") && CacMuc[1]->text().contains("80"));
            Bam(ChiTiet,"dongHop");
        });
        Bam(H,"staffHistoryDetails");
        Bam(H,"dongHop");
    });
    Bam(QuanTri,"staffHistory");
    NhomNhanSu->setCurrentIndex(0);
    Bam(&W, "nav4");
    W.resize(520, 800); UngDung.processEvents();
    assert(Tim<QScrollArea>(&W, "mainScroll")->horizontalScrollBar()->maximum() == 0);
    for (int I=2; I>=0; --I) {
        QTimer::singleShot(0, [&, I] {
            for (auto* N : Hop()->findChildren<QPushButton*>("chonTrang"))
                if (N->text()==NhanTrangQuanTri[I]) { N->click(); return; }
            assert(false);
        });
        Bam(&W,"menu"); UngDung.processEvents();
        assert(CacMucQuanTri->currentIndex()==I);
    }
    assert(W.width()==520 && Trang->currentWidget()==QuanTri);
    Bam(QuanTri,"staffOpenAdd");
    UngDung.processEvents();
    auto* OMa=Tim<QLineEdit>(QuanTri,"staffId");
    assert(OMa->isVisible());
    assert(!Tim<QPushButton>(QuanTri,"adminSeed")->isVisible());
    auto* ThemNhanVien=Tim<QPushButton>(QuanTri,"staffOpenAdd");
    if (!qEnvironmentVariable("PBL2_MAIN_ADMIN_NARROW").isEmpty())
        assert(W.grab().save(qEnvironmentVariable("PBL2_MAIN_ADMIN_NARROW")));
    auto* CuonNhanSu=qobject_cast<QScrollArea*>(CacMucQuanTri->currentWidget());
    assert(CuonNhanSu && CuonNhanSu->widget()->width()==CuonNhanSu->viewport()->width());
    assert(BangNhanVien->columnWidth(0)>=150 && BangNhanVien->horizontalScrollBar()->maximum()==0);
    assert(ThemNhanVien->mapTo(&W,QPoint(ThemNhanVien->width(),0)).x()<=W.width());
    Bam(&W,"nav4");
    assert(W.grab().save("demo-core-narrow.png"));
    W.resize(1440, 980); UngDung.processEvents();
    Bam(&W, "nav3"); assert(W.grab().save("demo-core-wide.png"));
}
