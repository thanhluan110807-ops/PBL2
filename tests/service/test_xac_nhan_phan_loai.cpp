#include "model/Patient.h"
#include "model/NhomTuoi.h"
#include "model/Visit.h"
#include "repository/PatientRegistry.h"
#include "repository/PatientFileManager.h"
#include "repository/VisitFileManager.h"
#include "service/TriageService.h"
#include "util/My_stdexcept.h"
#include <cassert>
#include <cstdio>
#include <fstream>
#include <iterator>
#include <ctime>
#include <string>
#include "model/Gender.h"
#include "model/Date.h"
#include "model/DoctorParticipation.h"

template<class ThaoTac> void PhaiTuChoi(ThaoTac Thu) {
    try { Thu(); } catch (const My_stdexcept&) { return; }
    assert(false);
}

void KiemTraBacSiDanhGiaKhiCho() {
    PatientRegistry R;
    R.ThemBenhNhan("P1"); R.ThemBenhNhan("P2");
    TriageService T(R);
    const auto Luc = std::time(nullptr);
    const auto& V = T.TiepNhan("V1","P1",Luc - 5,"Kham");
    T.TiepNhan("V2","P2",Luc,"Kham");
    const VitalSigns S(80,120,18,98,15);
    const auto DanhGia = [&](int Muc, const std::string& LyDo) {
        T.BacSiXacNhanMuc("V1",Luc,"BS2",Muc,LyDo);
    };
    PhaiTuChoi([&] { DanhGia(2,"Chua danh gia ban dau"); });
    T.XacNhanDanhGia("V1",S,Luc,"DD1",3,"Xin xem lai",true);
    T.XacNhanDanhGia("V2",S,Luc,"DD1",2,"Da do");
    assert(T.LayDanhSachCho()[0]->LayMaLanKham() == "V2");
    PhaiTuChoi([&] { T.BacSiXacNhanMuc("V1",Luc," ",2); });
    PhaiTuChoi([&] { DanhGia(6,"Sai muc"); });

    assert(V.SoDanhGia() == 1 && T.SoDangCho() == 2 && T.LayDanhSachCho()[0]->LayMaLanKham() == "V2");
    const auto TaoQuyetDinh = [&](int ChiSo, bool KhiCho) {
        return TriageAssessment::XacNhanMucDaDo(V.LayDanhGiaGanNhat(),ChiSo,Luc,"BS2",2,"",false,KhiCho);
    };
    const auto TuChoiBanChup = [&](const TriageAssessment& QuyetDinh) {
        auto BanChup = V.LayBanChup();
        BanChup.DanhGia.ThemCuoi(QuyetDinh);
        PhaiTuChoi([&] { delete Visit::TuBanChup(BanChup); });
    };
    TuChoiBanChup(TaoQuyetDinh(9,true));
    TuChoiBanChup(TaoQuyetDinh(0,false));
    auto SaiVaiTro = TaoQuyetDinh(0,true);
    SaiVaiTro.XacNhan(2,"Da xem",false,false);
    TuChoiBanChup(SaiVaiTro);
    assert(V.SoDanhGia() == 1);
    DanhGia(2,"Da xem muc tai hang cho");
    assert(V.LayTrangThai() == VisitStatus::ChoKhamLanDau && !V.SoBacSiDuocPhanCong() && !V.SoLanBacSiThamGiaKham());
    assert(T.LayDanhSachCho()[0]->LayMaLanKham() == "V1");
    PhaiTuChoi([&] { DanhGia(2,"Khong con co"); });
    VisitFileManager F;
    F.LuuLanKham(R,T,"bac-si-xem-lai.csv");
    PatientRegistry Moi; Moi.ThemBenhNhan("P1"); Moi.ThemBenhNhan("P2");
    auto Hang = F.DocLanKham(Moi,"bac-si-xem-lai.csv");
    {
        std::ifstream Vao("bac-si-xem-lai.csv");
        std::string DuLieu((std::istreambuf_iterator<char>(Vao)), {});
        const auto ViTri = DuLieu.find("XACNHAN_MUC_CHO");
        assert(ViTri != std::string::npos);
        // Cùng bản ghi đó với ngữ cảnh bác sĩ điều trị phải có bằng chứng đã tham gia khám.
        DuLieu.replace(ViTri, 15, "XACNHAN_MUC");
        { std::ofstream Ra("sai-ngu-canh.csv"); Ra << DuLieu; }
        PatientRegistry Tam; Tam.ThemBenhNhan("P1"); Tam.ThemBenhNhan("P2");
        PhaiTuChoi([&] { F.DocLanKham(Tam,"sai-ngu-canh.csv"); });
        assert(Tam.SoLanKham() == 0);
        std::remove("sai-ngu-canh.csv");
    }
    TriageService Tai(Moi); Tai.KhoiPhucHangCho(Hang);
    const auto& Sau = *Moi.TimLanKham("V1");
    assert(Sau.LayDanhGiaGanNhat().LaBacSiDanhGia() && Sau.LayDanhGiaGanNhat().LayMaNguoiDanhGia() == "BS2");
    assert(Sau.LayDanhGiaGanNhat().LaDanhGiaBacSiKhiCho());
    assert(Sau.LayDanhGiaGanNhat().LayLyDo() == "Da xem muc tai hang cho");
    assert(Sau.LayDanhGiaGanNhat().LayThoiDiemDanhGia() == Luc);
    auto Sai = Sau.LayBanChup();
    Sai.DanhGia[0] = TriageAssessment(S,30,false,Luc,"DD1");
    PhaiTuChoi([&] { delete Visit::TuBanChup(Sai); });
    PhaiTuChoi([&] { Moi.TimLanKham("V1")->BatDauKham(DoctorParticipation("BS1",Luc - 1)); });
    assert(Tai.GoiTiep("BS1").LayMaLanKham() == "V1");
    const int SoDanhGia = Sau.SoDanhGia();
    PhaiTuChoi([&] { Tai.BacSiXacNhanMuc("V1",std::time(nullptr),"BS1",2); });
    assert(Sau.SoDanhGia() == SoDanhGia && Sau.LayTrangThai() == VisitStatus::DangKham);
    PhaiTuChoi([&] { Tai.BacSiXacNhanMuc("V1",Luc,"BS2",2,"Khong phu trach"); });
    Tai.ChuyenCanLamSang("V1","Xet nghiem","BS1");
    PhaiTuChoi([&] { Tai.BacSiXacNhanMuc("V1",Luc,"BS2",2,"Dang cho xet nghiem"); });
    Tai.QuayLai("V1","Ket qua",Luc);
    Tai.XacNhanDanhGia("V1",VitalSigns(80,120,18,89,15),Luc,"DD1",1,"Xin xem lai",true);
    PhaiTuChoi([&] { Tai.BacSiXacNhanMuc("V1",Luc,"BS3",2); });
    Tai.BacSiXacNhanMuc("V1",Luc,"BS3",1,"Da xem lai khi quay lai");
    assert(Sau.SoLanBacSiThamGiaKham() == 1 && Sau.LayTrangThai() == VisitStatus::ChoKhamQuayLai);
    assert(Tai.LayDanhSachCho()[0]->LayMaLanKham() == "V1");
    Tai.Huy("V1");
    PhaiTuChoi([&] { Tai.BacSiXacNhanMuc("V1",Luc,"BS3",2,"Da huy"); });
    std::remove("bac-si-xem-lai.csv");
}

void KiemTraLyDoDieuDuong() {
    PatientRegistry R;
    Patient P("P1");
    P.DatNhomTuoiDuKien(NhomTuoi::Tu13Den64);
    R.ThemBenhNhan(P);
    TriageService T(R);
    const auto& V = T.TiepNhan("V1", "P1", 100, "Kham");
    const VitalSigns S(80, 120, 18, 98, 10);
    T.XacNhanDanhGia("V1", S, 101, "DD1", 3, "Muc khac goi y", true);
    // Với lần đánh giá lại, chỉ cần lý do khi chọn khác gợi ý mới.
    PhaiTuChoi([&] { T.XacNhanDanhGia("V1", S, 102, "DD1", 3, " \t"); });
    assert(V.SoDanhGia() == 1 && V.LayDanhGiaGanNhat().CanDanhGiaLai());
    T.XacNhanDanhGia("V1", S, 102, "DD1", 2, "");
    assert(V.SoDanhGia() == 2 && !V.LayDanhGiaGanNhat().CanDanhGiaLai());
    T.XacNhanDanhGia("V1", S, 103, "DD1", 2, "", true);
    assert(V.LayDanhGiaGanNhat().CanDanhGiaLai());

    VisitFileManager F;
    F.LuuLanKham(R, T, "ly-do-dieu-duong.csv");
    PatientRegistry Moi; Moi.ThemBenhNhan(P);
    F.DocLanKham(Moi, "ly-do-dieu-duong.csv");
    const auto& Sau = *Moi.TimLanKham("V1");
    assert(Sau.SoDanhGia() == 3 && Sau.LayDanhGiaTai(1).LayMuc() == 2);
    assert(Sau.LayDanhGiaTai(1).LayLyDo().empty() && Sau.LayDanhGiaGanNhat().CanDanhGiaLai());
    std::remove("ly-do-dieu-duong.csv");
}

int main() {
    KiemTraLyDoDieuDuong();
    KiemTraBacSiDanhGiaKhiCho();
    PatientRegistry R;
    Patient P("BN1");
    P.DatNhomTuoiDuKien(NhomTuoi::Tu13Den64, NhomTuoi::Tu65TroLen);
    const auto MucKhac = TriageAssessment::DuKien(P,VitalSigns(80,95,18,99,15),100,"DD1");
    assert(MucKhac.LayMucNhomChinh() == 5 && MucKhac.LayMucNhomThuHai() == 2);
    assert(MucKhac.CanDanhGiaLai() && !MucKhac.CanDanhGiaLaiNgay());
    PhaiTuChoi([&] { P.DatNhomTuoiDuKien(NhomTuoi::Duoi1, NhomTuoi::Tu65TroLen); });
    R.ThemBenhNhan(P);
    R.ThemBenhNhan("BN2", "");
    TriageService T(R);
    const auto& V = T.TiepNhan("V1", "BN1", 100, "Kham");
    const auto& U = T.TiepNhan("V2", "BN2", 100, "Kham");
    const VitalSigns KhacMuc(80,85,18,99,15,55), OnDinh(80,120,18,99,15);
    const auto XacNhan = [&](int Muc, const char* LyDo) {
        T.XacNhanDanhGia("V1", KhacMuc, 101, "DD1", Muc, LyDo);
    };
    PhaiTuChoi([&] { XacNhan(6, "Ly do"); });
    PhaiTuChoi([&] { T.DanhGia("V1", KhacMuc,101,"DD1"); });
    assert(V.SoDanhGia() == 0 && T.SoDangCho() == 0);
    XacNhan(2, "");
    // Khi đã rõ ngày sinh, lần đo mới dùng tuổi thật, không phụ thuộc hai nhóm cũ.
    Patient CoNgaySinh("BN3", "", Gender::ChuaXacDinh, Date{1,1,1940});
    CoNgaySinh.DatNhomTuoiDuKien(NhomTuoi::Tu13Den64, NhomTuoi::Tu65TroLen);
    auto TheoNgay = TriageAssessment::DuKien(CoNgaySinh, KhacMuc, 101, "DD");
    assert(TheoNgay.CoTuoiCuThe() && TheoNgay.LayMucNhomThuHai() == 0 && TheoNgay.LayMucDeXuat() == 2);
    PhaiTuChoi([&] { TheoNgay.XacNhan(3, "", false, false); });
    TheoNgay.XacNhan(3, "Ket qua tham kham", false, false);
    assert(TheoNgay.LayMuc() == 3 && TheoNgay.LayMucDeXuat() == 2);
    const auto& A = V.LayDanhGiaGanNhat();
    assert(A.LayMuc() == 2 && A.LayMucNhomChinh() == 2 && A.LayMucNhomThuHai() == 1);
    assert(A.CanDanhGiaLaiNgay() && A.CanDanhGiaLai());
    // Khi đã làm rõ tuổi, API cũ cũng không được xóa cảnh báo chỉ bằng phép tính lại.
    R.CapNhatHoSo("BN1","","",Gender::ChuaXacDinh,nullptr,NhomTuoi::Tu13Den64);
    PhaiTuChoi([&] { T.DanhGia("V1", OnDinh,102,"DD2"); });
    R.CapNhatHoSo("BN1","","",Gender::ChuaXacDinh,nullptr,NhomTuoi::Tu13Den64,NhomTuoi::Tu65TroLen);
    for (const auto& NguyCap : {VitalSigns(80,120,18,89,15), VitalSigns(80,120,18,99,8)})
    {
        const auto ChuaBiet = TriageAssessment::DuKien(*R.TimBenhNhan("BN2"), NguyCap,101,"DD1");
        assert(ChuaBiet.LayMucNhomChinh() == 0 && ChuaBiet.LayMucDeXuat() == 1);
        PhaiTuChoi([&] { T.XacNhanDanhGia("V2", NguyCap,101,"DD1",2,"Da xem"); });
    }
    assert(U.SoDanhGia() == 0 && V.SoDanhGia() == 1 && T.SoDangCho() == 1);
    T.XacNhanDanhGia("V2", OnDinh,101,"DD2",2,"");
    assert(U.LayDanhGiaGanNhat().LayMucDeXuat() == 0 && !U.LayDanhGiaGanNhat().CanDanhGiaLai());
    T.XacNhanDanhGia("V1", KhacMuc,103,"DD1",2,"Da doi chieu hai nhom");
    assert(T.LayDanhSachCho()[0]->LayMaLanKham() == "V1");
    PatientFileManager F;
    F.LuuBenhNhan(R,"nhom-thu-hai.csv");
    auto* Moi = F.DocBenhNhan("nhom-thu-hai.csv");
    assert(Moi->TimBenhNhan("BN1")->LayNhomTuoiThuHai() == NhomTuoi::Tu65TroLen);
    VisitFileManager L;
    L.LuuLanKham(R,T,"xac-nhan.csv");
    const auto Hang = L.DocLanKham(*Moi,"xac-nhan.csv");
    TriageService Tai(*Moi);
    Tai.KhoiPhucHangCho(Hang);
    const auto& Cu = Moi->TimLanKham("V1")->LayDanhGiaGanNhat();
    assert(Cu.CanDanhGiaLaiNgay() && Cu.LayMuc() == 2 && Cu.LayMucNhomThuHai() == 1);
    assert(Cu.LayLyDo() == "Da doi chieu hai nhom" && Cu.LayMaDieuDuong() == "DD1");
    assert(Tai.GoiTiep("BS1").LayMaLanKham() == "V1");
    PhaiTuChoi([&] { Tai.BacSiXacNhanMuc("V1",105,"BS2",2,"Da do lai"); });
    PhaiTuChoi([&] { Tai.BacSiXacNhanMuc("V1",105,"BS1",2,"Truoc luc goi"); });
    const auto LucQuyetDinh = std::time(nullptr);
    Moi->CapNhatHoSo("BN1","","",Gender::ChuaXacDinh,nullptr,NhomTuoi::Tu1Den5);
    Tai.BacSiXacNhanMuc("V1",LucQuyetDinh,"BS1",2,"",true);
    const auto& Sau = Moi->TimLanKham("V1")->LayDanhGiaGanNhat();
    assert(Sau.CanDanhGiaLai() && Sau.CoYeuCauDanhGiaLai() && !Sau.CanDanhGiaLaiNgay() && Sau.LayMuc() == 2);
    assert(Sau.LayMucNhomChinh() == 2 && Sau.LayMucNhomThuHai() == 1 && !Sau.LayLyDo().empty());
    assert(Sau.LayChiSoLanDo() == 1 && Sau.LayThoiDiemDo() == 103 && Sau.LayThoiDiemDanhGia() == LucQuyetDinh);
    assert(Sau.LaySinhHieu().LayHuyetApTamThu() == 85 && Sau.LayNhomTuoi() == NhomTuoi::Tu13Den64);
    assert(Sau.LaBacSiDanhGia() && Sau.LayMaNguoiDanhGia() == "BS1");
    assert(Moi->TimLanKham("V1")->SoDanhGia() == 3 && Tai.SoDangCho() == 1);
    // Bản chụp đã bị sửa để xóa cờ bằng một đánh giá tự động phải bị từ chối.
    auto Sai = Moi->TimLanKham("V1")->LayBanChup();
    auto DoiSinhHieu = Sai;
    auto LanDoKhac = TriageAssessment::DuKien(P,VitalSigns(80,85,18,99,15,56),103,"DD1");
    LanDoKhac.XacNhan(2,"Da doi chieu hai nhom",false,false);
    DoiSinhHieu.DanhGia[1] = LanDoKhac;
    PhaiTuChoi([&] { delete Visit::TuBanChup(DoiSinhHieu); });
    Sai.DanhGia[2] = TriageAssessment(OnDinh, 30, false, std::time(nullptr), "DD");
    PhaiTuChoi([&] { delete Visit::TuBanChup(Sai); });
    Tai.BacSiXacNhanMuc("V1",LucQuyetDinh,"BS1",3);
    assert(!Moi->TimLanKham("V1")->LayDanhGiaGanNhat().CanDanhGiaLai());
    PhaiTuChoi([&] { Tai.BacSiXacNhanMuc("V1",LucQuyetDinh,"BS1",2); });
    L.LuuLanKham(*Moi,Tai,"xac-nhan.csv");
    PatientRegistry TaiLanHai;
    TaiLanHai.ThemBenhNhan("BN1"); TaiLanHai.ThemBenhNhan("BN2");
    L.DocLanKham(TaiLanHai,"xac-nhan.csv");
    const auto& Cuoi = TaiLanHai.TimLanKham("V1")->LayDanhGiaGanNhat();
    assert(Cuoi.LayChiSoLanDo() == 1 && Cuoi.LayThoiDiemDo() == 103 && Cuoi.LayMucNhomThuHai() == 1);
    assert(Cuoi.LaySinhHieu().LayHuyetApTamTruong() == 55);
    delete Moi;
    std::remove("nhom-thu-hai.csv");
    std::remove("xac-nhan.csv");
}
