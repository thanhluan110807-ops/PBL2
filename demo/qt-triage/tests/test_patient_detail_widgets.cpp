#include "model/NhomTuoi.h"
#include "RoleTestSupport.h"
#include "ui/DemoWindow.h"
#include "repository/SessionFileManager.h"
#include "model/Patient.h"
#include "model/Visit.h"
#include <QApplication>
#include <QComboBox>
#include <QDialog>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QScrollArea>
#include <QScrollBar>
#include <QTemporaryDir>
#include <QTimer>
#include <cassert>
#include <ctime>

template<class T> T* Tim(QWidget* Cha, const char* Ma) {
    auto* W=Cha->findChild<T*>(Ma); assert(W); return W;
}
QWidget* Hop() { auto* W=QApplication::activeModalWidget(); assert(W); return W; }
void Bam(QWidget* H, const char* Ma) { Tim<QPushButton>(H,Ma)->click(); }
void Nhap(QWidget* H, const char* Ma, const QString& GiaTri) { Tim<QLineEdit>(H,Ma)->setText(GiaTri); }
void Chup(QWidget* H, const char* Bien) {
    QApplication::processEvents();
    const auto Tep=qEnvironmentVariable(Bien);
    if (!Tep.isEmpty()) assert(H->grab().save(Tep));
}

int main(int argc, char** argv) {
    QApplication App(argc,argv);
    QTemporaryDir Tmp; assert(Tmp.isValid());
    qputenv("XDG_DATA_HOME",Tmp.path().toUtf8());
    PatientRegistry R;
    Patient P("P1","Nguyễn An",Gender::Nam,Date{1,1,1996});
    P.CapNhatNhomMau(BloodGroup::O);
    P.CapNhatThongTinDiUng("Penicillin");
    P.CapNhatTienSuBenh("Hen phế quản");
    const auto* Cu=R.ThemBenhNhan(P);
    R.ThemBenhNhan("P2");
    R.ThemBenhNhan("P3","Người khác",Gender::Nu,Date{1,1,2000},"999");
    TriageService T(R); VisitSearchService S(R);
    T.TiepNhan("V1","P1",std::time(nullptr),"Đau đầu và chóng mặt");
    const auto TepPatient=(Tmp.path()+"/patient.csv").toStdString();
    const auto TepVisit=(Tmp.path()+"/visit.csv").toStdString();
    TaoNhanSuMau(Tmp.path());
    DemoWindow W(R,T,S,TepPatient,TepVisit);
    HenChonVaiTro("vaiTroDieuDuong", "DD01");
    assert(W.ChonVaiTro());
    W.show(); App.processEvents();

    QTimer::singleShot(0,[&] {
        auto* H=Hop();
        assert(!Tim<QLineEdit>(H,"HoTen")->isVisible());
        assert(!Tim<QPushButton>(H,"luu")->isVisible());
        assert(Tim<QPushButton>(H,"suaThongTin")->text()=="Bổ sung / cập nhật thông tin");
        auto* Ten=Tim<QLabel>(H,"hoSoHoTen");
        auto* Gioi=Tim<QLabel>(H,"hoSoGioiTinh");
        auto* Mau=Tim<QLabel>(H,"hoSoNhomMau");
        assert(Ten->text()=="Họ tên: Nguyễn An");
        assert(Tim<QLabel>(H,"hoSoCanCuoc")->text().trimmed()=="CCCD:");
        assert(Gioi->text()=="Giới tính: Nam" && Mau->text()=="Nhóm máu: O");
        assert(Tim<QLabel>(H,"hoSoDiUng")->text()=="Dị ứng: Penicillin");
        assert(Ten->font().pixelSize()==18);
        assert(Mau->y()>Gioi->y() && Mau->y()-Gioi->y()<55);
        auto* Cuon=Tim<QScrollArea>(H,"dialogScroll");
        assert(Ten->mapTo(Cuon->widget(),QPoint()).y()<40);
        Chup(H,"PBL2_PROFILE_VIEW");
        H->resize(496,720); App.processEvents();
        assert(Cuon->horizontalScrollBar()->maximum()==0);
        Chup(H,"PBL2_PROFILE_NARROW");


        Bam(H,"suaThongTin");
        assert(Tim<QLineEdit>(H,"HoTen")->isVisible() && !Ten->isVisible());
        Chup(H,"PBL2_PROFILE_EDIT");
        Nhap(H,"HoTen","Chưa lưu"); Bam(H,"dongHop");
        assert(Cu->LayHoTen()=="Nguyễn An" && Ten->isVisible());
        Bam(H,"suaThongTin");
        assert(Tim<QLineEdit>(H,"HoTen")->text()=="Nguyễn An");
        Nhap(H,"HoTen","Nguyễn An cập nhật"); Nhap(H,"NgaySinh","");
        Bam(H,"luu");
        assert(!Tim<QLabel>(H,"loiTong")->text().isEmpty());
        assert(Cu->LayHoTen()=="Nguyễn An");
        Nhap(H,"NgaySinh","31/02/1996");
        Bam(H,"luu");
        assert(!Tim<QLabel>(H,"loiTong")->text().isEmpty());
        assert(Cu->LayHoTen()=="Nguyễn An");
        Nhap(H,"NgaySinh","02/03/1996"); Nhap(H,"CanCuoc","999"); Bam(H,"luu");
        assert(Cu->LayHoTen()=="Nguyễn An" && Cu->LaySoCanCuoc().empty());
        Nhap(H,"CanCuoc","001"); Tim<QComboBox>(H,"GioiTinh")->setCurrentIndex(1);
        Bam(H,"luu");
        assert(Ten->isVisible() && Ten->text()=="Họ tên: Nguyễn An cập nhật");
        assert(!Tim<QLineEdit>(H,"HoTen")->isVisible());
        assert(Tim<QLabel>(H,"hoSoCanCuoc")->text()=="CCCD: 001");
        assert(Tim<QLabel>(H,"hoSoGioiTinh")->text()=="Giới tính: Nữ");
        Bam(H,"dongHop");
    });
    W.MoHoSo("P1");
    assert(R.TimBenhNhan("P1")==Cu && R.TimLanKham("V1")->LayMaBenhNhan()=="P1");
    assert(Cu->LayNhomMau()==BloodGroup::O && Cu->LayThongTinDiUng()=="Penicillin");
    TrangThaiHangCho Hang;
    auto* Doc=SessionFileManager().DocBoFile(TepPatient,TepVisit,Hang);
    assert(Doc->TimBenhNhan("P1")->LayHoTen()=="Nguyễn An cập nhật"); delete Doc;

    QTimer::singleShot(0,[] {
        auto* H=Hop();
        for (const auto* Ma : {"hoSoHoTen","hoSoCanCuoc","hoSoNgaySinh","hoSoGioiTinh","hoSoNhomMau"}) {
            const auto Chuoi=Tim<QLabel>(H,Ma)->text();
            assert(Chuoi.mid(Chuoi.indexOf(':')+1).trimmed().isEmpty());
        }
        Bam(H,"dongHop");
    });
    W.MoHoSo("P2");

    R.ThemBenhNhan("P4","Tên đã biết");
    QTimer::singleShot(0,[] {
        auto* H=Hop(); Bam(H,"suaThongTin"); Nhap(H,"HoTen","");
        Tim<QComboBox>(H,"NhomTuoiDuKien")->setCurrentIndex(2); Bam(H,"luu");
        assert(!Tim<QLabel>(H,"loiTong")->text().isEmpty());
        Bam(H,"dongHop"); Bam(H,"dongHop");
    });
    W.MoHoSo("P4");
    assert(R.TimBenhNhan("P4")->LayHoTen()=="Tên đã biết");
    assert(!R.TimBenhNhan("P4")->CoNhomTuoiDuKien());

    T.TiepNhan("V2","P2",std::time(nullptr),"Chưa biết ngày sinh");
    QTimer::singleShot(0,[] {
        auto* H=Hop(); Bam(H,"suaThongTin");
        auto* Nhom=Tim<QComboBox>(H,"NhomTuoiDuKien");
        assert(Nhom->isEnabled() && Nhom->count()==6);
        Nhom->setCurrentIndex(2); Bam(H,"dongHop");
        Bam(H,"suaThongTin"); assert(Nhom->currentIndex()==0);
        Nhap(H,"CanCuoc","999"); Nhom->setCurrentIndex(2); Bam(H,"luu");
        assert(!Tim<QLabel>(H,"loiTong")->text().isEmpty());
        Nhap(H,"CanCuoc",""); Nhap(H,"NgaySinh","31/02/2000"); Bam(H,"luu");
        assert(!Tim<QLabel>(H,"loiTong")->text().isEmpty());
        Nhap(H,"NgaySinh",""); assert(Nhom->isEnabled());
        Bam(H,"luu");
        assert(Tim<QLabel>(H,"hoSoNhomTuoi")->text().contains("1–5"));
        Bam(H,"dongHop");
    });
    W.MoHoSo("P2");
    assert(R.TimBenhNhan("P2")->LayNhomTuoiDuKien()==NhomTuoi::Tu1Den5);
    assert(!R.TimBenhNhan("P2")->CoNgaySinh());
    T.DanhGia("V2",VitalSigns(100,75,24,98,15),std::time(nullptr),"DD01");
    assert(R.TimLanKham("V2")->LayDanhGiaGanNhat().LayMuc()==2);
    assert(W.DanhDauThayDoi());
    auto* TheoNhom=SessionFileManager().DocBoFile(TepPatient,TepVisit,Hang);
    assert(TheoNhom->TimBenhNhan("P2")->LayNhomTuoiDuKien()==NhomTuoi::Tu1Den5);
    assert(TheoNhom->TimLanKham("V2")->LayDanhGiaGanNhat().LaNhomTuoiDuKien());
    delete TheoNhom;
    QTimer::singleShot(0,[] {
        auto* H=Hop(); Bam(H,"suaThongTin");
        Nhap(H,"NgaySinh","01/01/2022"); Bam(H,"luu");
        assert(Tim<QLabel>(H,"hoSoNgaySinh")->isVisible());
        assert(Tim<QLabel>(H,"hoSoNgaySinh")->text().contains("01/01/2022"));
        assert(!Tim<QLabel>(H,"hoSoNhomTuoi")->isVisible()); Bam(H,"dongHop");
    });
    W.MoHoSo("P2");
    assert(R.TimBenhNhan("P2")->CoNgaySinh() && R.TimBenhNhan("P2")->LayHoTen().empty());
    assert(R.TimLanKham("V2")->LayDanhGiaGanNhat().LaNhomTuoiDuKien());
    T.Huy("V2");
    assert(W.DanhDauThayDoi());


    QTimer::singleShot(0,[] {
        auto* H=Hop();
        assert(Tim<QLabel>(H,"chiTietHoTen")->text()=="Họ tên: Nguyễn An cập nhật");
        auto* TrieuChung=Tim<QLabel>(H,"chiTietTrieuChung");
        auto* TiepNhan=Tim<QLabel>(H,"chiTietTiepNhan");
        assert(TrieuChung->font().pixelSize()==18);
        assert(TiepNhan->y()>TrieuChung->y() && TiepNhan->y()-TrieuChung->y()<55);
        assert(H->findChild<QPushButton*>("danhGia") && !H->findChild<QPushButton*>("chuyenCls"));
        Chup(H,"PBL2_VISIT_VIEW"); Bam(H,"dongHop");
    });
    W.MoChiTiet("V1");
    T.DanhGia("V1",VitalSigns(80,120,18,98,15),std::time(nullptr),"DD1");
    const auto ThoiDiemTiepNhan = R.TimLanKham("V1")->LayThoiDiemTiepNhan();
    QTimer::singleShot(0, [] {
        auto* ChiTiet = Hop();
        QTimer::singleShot(0, [] {
            auto* Sua = Hop();
            assert(Tim<QLineEdit>(Sua,"TrieuChung")->text() == "Đau đầu và chóng mặt");
            Nhap(Sua,"TrieuChung","   ");
            Bam(Sua,"luu");
            assert(Tim<QLabel>(Sua,"loiTong")->isVisible());
            Nhap(Sua,"TrieuChung","Bản nháp");
            QTimer::singleShot(0, [] {
                auto* ChiTietMoLai = Hop();
                assert(Tim<QLabel>(ChiTietMoLai,"chiTietTrieuChung")->text() == "Triệu chứng: Đau đầu và chóng mặt");
                QTimer::singleShot(0, [] {
                    auto* SuaLanHai = Hop();
                    Nhap(SuaLanHai,"TrieuChung","  Đau đầu, chóng mặt khi đứng  ");
                    QTimer::singleShot(0, [] {
                        auto* ChiTietDaSua = Hop();
                        assert(Tim<QLabel>(ChiTietDaSua,"chiTietTrieuChung")->text() == "Triệu chứng: Đau đầu, chóng mặt khi đứng");
                        Bam(ChiTietDaSua,"dongHop");
                    });
                    Bam(SuaLanHai,"luu");
                });
                Bam(ChiTietMoLai,"suaLanKham");
            });
            Bam(Sua,"dongHop");
        });
        Bam(ChiTiet,"suaLanKham");
    });
    W.MoChiTiet("V1");
    auto* SauKhiSua = SessionFileManager().DocBoFile(TepPatient,TepVisit,Hang);
    const auto* LanKhamDaSua = SauKhiSua->TimLanKham("V1");
    assert(LanKhamDaSua->LayTrieuChungChinh() == "Đau đầu, chóng mặt khi đứng");
    assert(LanKhamDaSua->LayThoiDiemTiepNhan() == ThoiDiemTiepNhan);
    assert(LanKhamDaSua->SoDanhGia() == 1 && LanKhamDaSua->LayTrangThai() == VisitStatus::ChoKhamLanDau);
    delete SauKhiSua;
    for (const bool ChiDoc : {false, true}) {
        QTimer::singleShot(0, [] {
            auto* H = Hop();
            assert(!H->findChild<QPushButton*>("suaLanKham"));
            Bam(H,"dongHop");
        });
        W.MoChiTiet(ChiDoc ? "V1" : "V2", ChiDoc);
    }
    assert(T.GoiTiep("BS1").LayMaLanKham()=="V1");
    T.ChuyenCanLamSang("V1","Xét nghiệm máu","BS1");
    assert(W.DanhDauThayDoi());
    HenChonVaiTro("vaiTroBacSi", "BS1");
    Bam(&W,"doiVaiTro");
    QTimer::singleShot(0,[] {
        auto* H=Hop();
        assert(Tim<QLabel>(H,"chiTietChiDinh")->text()=="Chỉ định: Xét nghiệm máu");
        assert(Tim<QLabel>(H,"danhGiaNhipTim")->text().contains("80"));
        assert(H->findChildren<QPushButton*>("quayLai").size()==1);
        assert(!H->findChild<QPushButton*>("danhGia"));
        H->resize(496,720); QApplication::processEvents();
        assert(Tim<QScrollArea>(H,"dialogScroll")->horizontalScrollBar()->maximum()==0);
        Chup(H,"PBL2_VISIT_NARROW"); Bam(H,"dongHop");
    });
    W.MoChiTiet("V1");
}
