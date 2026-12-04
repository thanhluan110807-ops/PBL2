#include "RoleTestSupport.h"
#include "ui/DemoWindow.h"
#include "ui/DemoStartup.h"
#include "repository/SessionFileManager.h"
#include "repository/AdminFileManager.h"
#include "model/BacSi.h"
#include "model/Shift.h"
#include "model/ShiftAssignment.h"
#include "ui/AdminPanel.h"
#include "repository/PatientRegistry.h"
#include "service/TriageService.h"
#include "service/VisitSearchService.h"
#include "model/Patient.h"
#include "model/NhomTuoi.h"
#include "model/Gender.h"
#include "model/Visit.h"
#include <QApplication>
#include <QDialog>
#include <QDate>
#include <QDateTime>
#include <QTime>
#include <QTimeZone>
#include <ctime>
#include <QLabel>
#include <QLineEdit>
#include <QComboBox>
#include <QCheckBox>
#include <QPushButton>
#include <QPixmap>
#include <QEvent>
#include <QKeyEvent>
#include <QTimer>
#include <QTemporaryDir>
#include <QMetaObject>
#include <QScrollArea>
#include <QScrollBar>
#include <QString>
#include <QWidget>
#include <filesystem>
#include <fstream>
#include <cassert>

QWidget* Hop() { auto* W=QApplication::activeModalWidget(); assert(W); return W; }
void Nhap(const char* Ma,const QString& Chuoi) { auto* E=Hop()->findChild<QLineEdit*>(Ma); assert(E); E->setText(Chuoi); }
int main(int So,char** Args) {
    QApplication A(So,Args); QTemporaryDir ThuMuc; assert(ThuMuc.isValid());
    const std::string Goc=ThuMuc.path().toStdString()+"/tu-dong";
    std::filesystem::create_directory(std::filesystem::u8path(Goc));
    const std::string TepPatient=Goc+"/patient.csv", TepVisit=Goc+"/visit.csv";
    std::string NhoP,NhoV;
    assert(!DemoUi::DocBoFileGanNhat(ThuMuc.path().toStdString(),NhoP,NhoV));
    DemoUi::NhoBoFileDaChon(ThuMuc.path().toStdString(),TepPatient,TepVisit);
    assert(DemoUi::DocBoFileGanNhat(ThuMuc.path().toStdString(),NhoP,NhoV));
    assert(NhoP==TepPatient && NhoV==TepVisit);
    PatientRegistry R; TriageService T(R); VisitSearchService S(R);
    AdminData NhanSu;
    NhanSu.NhanSu->Them(BacSi("BS1","Bác sĩ mẫu",CapBac::BacSiChinh,8,"Cấp cứu"));
    NhanSu.NhanSu->Them(DieuDuong("DD01","Điều dưỡng mẫu",CapBac::DieuDuongChinh,5));
    NhanSu.TuanBatDau = "2026-11-09";
    const auto DauTuan = static_cast<std::time_t>(QDateTime(QDate(2026,11,9),QTime(0,0),QTimeZone(7*3600)).toSecsSinceEpoch());
    NhanSu.Lich.CacCa.ThemCuoi(Shift::TuThoiDiem("CA-BS",DauTuan+7*3600,DauTuan+15*3600,1,0,false));
    NhanSu.Lich.CacCa.ThemCuoi(Shift::TuThoiDiem("CA-DD",DauTuan+7*3600,DauTuan+15*3600,0,1,false));
    NhanSu.Lich.CacCa.ThemCuoi(Shift::TuThoiDiem("CA-HUY",DauTuan+31*3600,DauTuan+39*3600,0,1,false));
    NhanSu.Lich.PhanCong.ThemCuoi(ShiftAssignment("PC-BS","BS1","CA-BS",AssignmentRole::BacSi));
    NhanSu.Lich.PhanCong.ThemCuoi(ShiftAssignment("PC-DD","DD01","CA-DD",AssignmentRole::DieuDuong));
    ShiftAssignment DaHuy("PC-HUY","DD01","CA-HUY",AssignmentRole::DieuDuong);
    DaHuy.Huy("Ca đã đổi");
    NhanSu.Lich.PhanCong.ThemCuoi(DaHuy);
    NhanSu.Lich.CacCa.ThemCuoi(Shift::TuThoiDiem("CA-DD-SAU",DauTuan+175*3600,DauTuan+183*3600,0,1,false));
    NhanSu.Lich.PhanCong.ThemCuoi(ShiftAssignment("PC-DD-SAU","DD01","CA-DD-SAU",AssignmentRole::DieuDuong));
    const std::string TepNhanSu=Goc+"/nhan-su-lich.csv";
    AdminFileManager::Luu(TepNhanSu,NhanSu);
    DemoWindow W(R,T,S,TepPatient,TepVisit);
    const auto DaChuyen = AdminFileManager::DocBoCsv(Goc);
    assert(DaChuyen.NhanSu->KichThuoc() == 2 && DaChuyen.Lich.PhanCong.KichThuoc() == 4);
    assert(AdminFileManager::Doc(TepNhanSu).Lich.PhanCong.KichThuoc() == 4);
    HenChonVaiTro("vaiTroDieuDuong","DD01");
    assert(W.ChonVaiTro());
    W.show(); A.processEvents();
    const auto Bam = [&](const char* Ma) {
        auto* Nut = W.findChild<QPushButton*>(Ma);
        assert(Nut && Nut->isVisible());
        Nut->click();
    };
    const auto KiemTraLich = [&](const QString& MaCa) {
        Bam("nav8");
        A.processEvents();
        const auto Ca = W.findChildren<QLabel*>("caTrucCaNhan");
        assert(Ca.size()==1 && Ca[0]->isVisible() && Ca[0]->text()==MaCa);
        assert(W.findChild<QLabel*>("tuanLichCaNhan")->text().contains("09/11/2026 – 15/11/2026"));
        assert(!W.findChild<QPushButton*>("adminSave")->isVisible());
    };
    KiemTraLich("CA-DD");
    Bam("personalWeekNext");
    A.processEvents();
    assert(W.findChild<QLabel*>("caTrucCaNhan")->text() == "CA-DD-SAU");
    Bam("personalWeekPrevious");
    A.processEvents();
    KiemTraLich("CA-DD");
    W.resize(520,800); A.processEvents();
    assert(W.width()==520);
    assert(W.findChild<QScrollArea*>("trangCaNhan")->horizontalScrollBar()->maximum()==0);
    W.resize(1440,980); A.processEvents();
    Bam("nav1");

    auto* QuanTri=W.findChild<AdminPanel*>("adminPanel"); assert(QuanTri);
    assert(QuanTri->LayDuLieu().NhanSu->KichThuoc()==2);
    assert(!W.findChild<QPushButton*>("luuDuLieu"));

    QTimer::singleShot(0,[] {
        Nhap("HoTen","Nguyễn An"); Hop()->findChild<QComboBox*>("NhomTuoiDuKien")->setCurrentIndex(4);
        auto* ThuHai = Hop()->findChild<QComboBox*>("NhomTuoiThuHai"); assert(ThuHai);
        ThuHai->setCurrentIndex(ThuHai->findData(static_cast<int>(NhomTuoi::Tu65TroLen)));
        Nhap("TrieuChung","Khám");
        Hop()->findChild<QPushButton*>("luu")->click();
    });
    W.MoTiepNhan(); assert(!W.isWindowModified());
    TrangThaiHangCho Hang;
    PatientRegistry* Moi=SessionFileManager().DocBoFile(TepPatient,TepVisit,Hang);
    assert(Moi && Moi->SoBenhNhan()==1 && Moi->SoLanKham()==1);
    assert(Moi->TaoMaBenhNhan()=="BN002" && Moi->TaoMaLanKham()=="LK002"); delete Moi;
    QTimer::singleShot(0,[] {
        Nhap("Mach","80"); Nhap("HuyetAp","85"); Nhap("NhipTho","18");
        Nhap("SpO2","98"); Nhap("GCS","15");
        auto* H=Hop();
        auto* LuaChon = H->findChild<QComboBox*>("MucXacNhan"); assert(LuaChon && LuaChon->currentIndex() == 0);
        auto* GoiY = H->findChild<QLabel*>("goiYPhanLoai");
        assert(GoiY && GoiY->text().contains("mức 1") && GoiY->text().contains("mức 2"));
        H->findChild<QPushButton*>("luu")->click();
        assert(H->isVisible() && !H->findChild<QLabel*>("loiTong")->text().isEmpty());
        LuaChon->setCurrentIndex(2);
        Nhap("HuyetApTamTruong","86");
        H->findChild<QPushButton*>("luu")->click();
        assert(H->isVisible() && H->findChild<QLabel*>("loiTong")->text().contains("tâm trương"));
        Nhap("HuyetApTamTruong","55");
        Nhap("Mach","81");
        assert(LuaChon->currentIndex() == 2);
        Nhap("GCS","8");
        assert(!LuaChon->isEnabled() && LuaChon->currentIndex() == 1);
        Nhap("GCS","15");
        assert(LuaChon->isEnabled() && LuaChon->currentIndex() == 0);
        LuaChon->setCurrentIndex(2);
        H->findChild<QPushButton*>("luu")->click();
        assert(!H->isVisible());
    });
    W.MoDanhGia("LK001"); assert(!W.isWindowModified());

    Moi=DemoUi::KhoiDongTuDong(TepPatient,TepVisit,Hang);
    assert(Moi && Moi->TimLanKham("LK001")->SoDanhGia()==1);
    assert(Moi->TimLanKham("LK001")->LayDanhGiaGanNhat().LayMaDieuDuong()=="DD01");
    assert(Moi->TimLanKham("LK001")->LayDanhGiaGanNhat().LaySinhHieu().LayHuyetApTamTruong() == 55);
    { TriageService Tai(*Moi); Tai.KhoiPhucHangCho(Hang); assert(Tai.SoDangCho()==1); }
    delete Moi;
    HenChonVaiTro("vaiTroBacSi","BS1"); Bam("doiVaiTro");
    KiemTraLich("CA-BS");
    Bam("nav2");
    auto* CanXem = W.findChild<QComboBox*>("cacLuotCanChuY");
    assert(CanXem && CanXem->isVisible() && CanXem->itemText(1).contains("Đánh giá lại ngay"));
    auto* LocMuc = W.findChild<QComboBox*>("locMuc"); assert(LocMuc);
    LocMuc->setCurrentIndex(5);
    assert(CanXem->isVisible() && CanXem->itemText(1).contains("LK001"));
    LocMuc->setCurrentIndex(0);
    QTimer::singleShot(0, [] {
        assert(!Hop()->findChild<QPushButton*>("bacSiDanhGiaLai"));
        Hop()->findChild<QPushButton*>("dongHop")->click();
    });
    W.MoChiTiet("LK001",true);
    QTimer::singleShot(0, [] {
        auto* H = Hop();
        auto* DanhGia = H->findChild<QPushButton*>("bacSiDanhGiaLai");
        assert(DanhGia && DanhGia->isVisible());
        assert(!H->findChild<QPushButton*>("chuyenCls") && !H->findChild<QPushButton*>("ketThuc"));
        const auto Tep = qEnvironmentVariable("PBL2_WAITING_REVIEW_CAPTURE");
        if (!Tep.isEmpty()) assert(H->grab().save(Tep));
        QTimer::singleShot(0, [] {
            auto* H = Hop();
            for (const auto* Ma : {"Mach","HuyetAp","HuyetApTamTruong","NhipTho","SpO2","GCS"})
                assert(!H->findChild<QLineEdit*>(Ma));
            auto* SoDo = H->findChild<QLabel*>("sinhHieuDaDo");
            assert(SoDo && SoDo->text().contains("85/55 mmHg"));
            auto* GoiY = H->findChild<QLabel*>("goiYPhanLoai");
            assert(GoiY && GoiY->text().contains("mức 1") && GoiY->text().contains("mức 2"));
            H->findChild<QComboBox*>("MucXacNhan")->setCurrentIndex(2);
            const auto Anh = qEnvironmentVariable("PBL2_DOCTOR_LEVEL_CAPTURE");
            QApplication::sendPostedEvents(nullptr, QEvent::LayoutRequest);
            QApplication::processEvents();
            auto* Khung = H->findChild<QScrollArea*>("dialogScroll")->viewport();
            auto* Muc = H->findChild<QComboBox*>("MucXacNhan");
            for (QWidget* O : {static_cast<QWidget*>(SoDo), static_cast<QWidget*>(GoiY), static_cast<QWidget*>(Muc)}) {
                assert(O->isVisible() && !O->size().isEmpty());
                assert(Khung->rect().contains(O->mapTo(Khung,O->rect().center())));
            }
            if (!Anh.isEmpty()) assert(H->grab().save(Anh));
            QTimer::singleShot(0, [] {
                auto* H = Hop(); assert(H->objectName() == "chiTietDialog");
                assert(!H->findChild<QPushButton*>("bacSiDanhGiaLai"));
                int SoBanGhi = 0;
                for (auto* Nhan : H->findChildren<QLabel*>())
                    if (Nhan->text().contains("Huyết áp tâm trương: 55 mmHg")) ++SoBanGhi;
                assert(SoBanGhi == 2); // Lần đo và lần bác sĩ xác nhận cùng hiển thị số đo gốc.
                H->findChild<QPushButton*>("dongHop")->click();
            });
            H->findChild<QPushButton*>("luu")->click();
        });
        DanhGia->click();
    });
    Bam("chiTiet0");
    assert(T.SoDangCho() == 1 && R.TimLanKham("LK001")->LayTrangThai() == VisitStatus::ChoKhamLanDau);
    assert(!R.TimLanKham("LK001")->SoLanBacSiThamGiaKham());
    assert(R.TimLanKham("LK001")->LayDanhGiaGanNhat().LayMaNguoiDanhGia() == "BS1");
    Bam("goiTiep");
    assert(R.TimLanKham("LK001")->LayTrangThai() == VisitStatus::DangKham);
    A.processEvents();
    QTimer::singleShot(0,[] {
        auto* H = Hop();
        assert(!H->findChild<QPushButton*>("bacSiDanhGiaLai"));
        assert(H->findChild<QPushButton*>("chuyenCls") && H->findChild<QPushButton*>("ketThuc"));
        H->findChild<QPushButton*>("dongHop")->click();
    });
    Bam("moChiTietKham");
    assert(R.TimLanKham("LK001")->SoDanhGia() == 2);
    assert(R.TimLanKham("LK001")->LayDanhGiaGanNhat().LaBacSiDanhGia());
    assert(!R.TimLanKham("LK001")->LayDanhGiaGanNhat().CanDanhGiaLai());
    Moi=SessionFileManager().DocBoFile(TepPatient,TepVisit,Hang);
    assert(Moi->TimLanKham("LK001")->LayTrangThai()==VisitStatus::DangKham); delete Moi;
    HenChonVaiTro("vaiTroDieuDuong","DD01"); Bam("doiVaiTro");

    namespace Fs=std::filesystem;
    Fs::rename(Fs::u8path(Goc),Fs::u8path(Goc+"-giu"));
    { std::ofstream Chan(Fs::u8path(Goc)); Chan<<"chan ghi"; }
    R.ThemBenhNhan("P2"); W.DanhDauThayDoi(); assert(W.isWindowModified());
    assert(!W.close() && W.isVisible());
    W.MoTiepNhan(); assert(QApplication::activeModalWidget()==nullptr);
    Fs::remove(Fs::u8path(Goc)); Fs::rename(Fs::u8path(Goc+"-giu"),Fs::u8path(Goc));

    auto* ThuLai=W.findChild<QTimer*>("thuLuuTuDong"); assert(ThuLai);
    assert(QMetaObject::invokeMethod(ThuLai,"timeout",Qt::DirectConnection));
    assert(!W.isWindowModified());
    Moi=SessionFileManager().DocBoFile(TepPatient,TepVisit,Hang); assert(Moi->TimBenhNhan("P2")); delete Moi;
    Bam("nav1");
    QTimer::singleShot(0,[] {
        Nhap("TrieuChung","Chưa rõ danh tính và tuổi");
        Hop()->findChild<QPushButton*>("luu")->click();
    });
    W.MoTiepNhan();
    assert(R.TimLanKham("LK002") && R.TimLanKham("LK002")->SoDanhGia() == 0);
    QTimer::singleShot(0,[] {
        Nhap("GCS","8");
        auto* Chon = Hop()->findChild<QComboBox*>("MucXacNhan");
        auto* GoiY = Hop()->findChild<QLabel*>("goiYPhanLoai");
        assert(Chon && !Chon->isEnabled() && Chon->currentIndex() == 1 && GoiY->text().contains("xử trí ngay"));
        Nhap("GCS","15"); Nhap("Mach","80"); Nhap("HuyetAp","120"); Nhap("NhipTho","18"); Nhap("SpO2","98");
        assert(Chon->currentIndex() == 0 && GoiY->text().contains("Chưa rõ tuổi"));
        Chon->setCurrentIndex(3);
        auto* H = Hop();
        auto* XemLai = H->findChild<QCheckBox*>();
        assert(XemLai);
        XemLai->setChecked(true);
        H->findChild<QPushButton*>("luu")->click();
        assert(!H->isVisible());
    });
    W.MoDanhGia("LK002");
    assert(T.SoDangCho() == 1 && R.TimLanKham("LK002")->LayDanhGiaGanNhat().LayMucDeXuat() == 0);
    const auto& V = *R.TimLanKham("LK002");
    assert(V.LayDanhGiaGanNhat().CanDanhGiaLai());
    R.CapNhatHoSo(V.LayMaBenhNhan(), "", "", Gender::ChuaXacDinh, nullptr, NhomTuoi::Tu13Den64);
    QTimer::singleShot(0, [] {
        Nhap("Mach", "80"); Nhap("HuyetAp", "120"); Nhap("NhipTho", "18");
        Nhap("SpO2", "95"); Nhap("GCS", "10");
        auto* H = Hop();
        auto* Chon = H->findChild<QComboBox*>("MucXacNhan");
        assert(Chon && Chon->currentIndex() == 2);
        auto* Luu = H->findChild<QPushButton*>("luu");
        H->activateWindow();
        QApplication::processEvents();
        auto* Gcs = H->findChild<QLineEdit*>("GCS");
        Gcs->setFocus();
        QKeyEvent Enter(QEvent::KeyPress, Qt::Key_Return, Qt::NoModifier);
        QApplication::sendEvent(Gcs, &Enter);
        assert(H->isVisible() && Gcs->text() == "10");
        Chon->setCurrentIndex(3);
        Luu->click();
        assert(H->isVisible() && H->findChild<QLabel*>("loiTong")->text().contains("khác mức gợi ý"));
        Chon->setCurrentIndex(2);
        Luu->click();
        assert(!H->isVisible());
    });
    W.MoDanhGia("LK002");
    assert(V.SoDanhGia() == 2 && V.LayDanhGiaGanNhat().LayMuc() == 2 && !V.LayDanhGiaGanNhat().CanDanhGiaLai());
    HenChonVaiTro("vaiTroBacSi","BS1"); Bam("doiVaiTro");
    for (const QString SoDo : {"89.99999", "94.99999", "96.99999", "98"}) {
        const double SpO2 = SoDo.toDouble();
        const int Muc = SpO2 < 90 ? 1 : 3;
        T.XacNhanDanhGia("LK002",VitalSigns(80,120,18,SpO2,15),std::time(nullptr),"DD01",Muc,"Xin xem lại",true);
        QTimer::singleShot(0, [SoDo, Muc] {
            auto* Nut = Hop()->findChild<QPushButton*>("bacSiDanhGiaLai");
            QTimer::singleShot(0, [SoDo, Muc] {
                auto* MucChon = Hop()->findChild<QComboBox*>("MucXacNhan");
                assert(Hop()->findChild<QLabel*>("sinhHieuDaDo")->text().contains("SpO₂ " + SoDo + "%"));
                assert(Hop()->findChild<QLabel*>("sinhHieuDaDo")->text().contains("Tâm trương chưa ghi nhận"));
                assert(MucChon->isEnabled() == (Muc != 1));
                MucChon->setCurrentIndex(Muc);
                QTimer::singleShot(0, [SoDo] {
                    int SoBanGhi = 0;
                    for (auto* Nhan : Hop()->findChildren<QLabel*>())
                        if (Nhan->text() == "SpO₂: " + SoDo + "%") ++SoBanGhi;
                    assert(SoBanGhi >= 2); // Cả lần đo và lần bác sĩ xác nhận mức.
                    Hop()->findChild<QPushButton*>("dongHop")->click();
                });
                Hop()->findChild<QPushButton*>("luu")->click();
            });
            Nut->click();
        });
        W.MoChiTiet("LK002");
    }
    assert(W.close());
}
