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
        T.BacSiDanhGiaLai("V1",S,Luc,"BS2",Muc,LyDo);
    };
    PhaiTuChoi([&] { DanhGia(2,"Chua danh gia ban dau"); });
    T.XacNhanDanhGia("V1",S,Luc,"DD1",3,"Xin xem lai",true);
    T.XacNhanDanhGia("V2",S,Luc,"DD1",2,"Da do");
    assert(T.LayDanhSachCho()[0]->LayMaLanKham() == "V2");
    PhaiTuChoi([&] { DanhGia(2," "); });
    PhaiTuChoi([&] { DanhGia(6,"Sai muc"); });
    PhaiTuChoi([&] { T.BacSiDanhGiaLai("V1",VitalSigns(80,120,18,89,15),Luc,"BS2",2,"Da do"); });
    assert(V.SoDanhGia() == 1 && T.SoDangCho() == 2 && T.LayDanhSachCho()[0]->LayMaLanKham() == "V2");
    DanhGia(2,"Da do lai tai hang cho");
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
        const auto ViTri = DuLieu.find("XACNHAN_CHO");
        assert(ViTri != std::string::npos);
        // Cùng bản ghi đó với ngữ cảnh bác sĩ điều trị phải có bằng chứng đã tham gia khám.
        DuLieu.replace(ViTri, 11, "XACNHAN");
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
    assert(Sau.LayDanhGiaGanNhat().LayLyDo() == "Da do lai tai hang cho");
    assert(Sau.LayDanhGiaGanNhat().LayThoiDiemDanhGia() == Luc);
    auto Sai = Sau.LayBanChup();
    Sai.DanhGia[0] = TriageAssessment(S,30,false,Luc,"DD1");
    PhaiTuChoi([&] { delete Visit::TuBanChup(Sai); });
    PhaiTuChoi([&] { Moi.TimLanKham("V1")->BatDauKham(DoctorParticipation("BS1",Luc - 1)); });
    assert(Tai.GoiTiep("BS1").LayMaLanKham() == "V1");
    PhaiTuChoi([&] { Tai.BacSiDanhGiaLai("V1",S,Luc,"BS2",2,"Khong phu trach"); });
    Tai.ChuyenCanLamSang("V1","Xet nghiem","BS1");
    PhaiTuChoi([&] { Tai.BacSiDanhGiaLai("V1",S,Luc,"BS2",2,"Dang cho xet nghiem"); });
    Tai.QuayLai("V1","Ket qua",Luc);
    Tai.XacNhanDanhGia("V1",S,Luc,"DD1",3,"Xin xem lai",true);
    Tai.BacSiDanhGiaLai("V1",S,Luc,"BS3",1,"Da xem lai khi quay lai");
    assert(Sau.SoLanBacSiThamGiaKham() == 1 && Sau.LayTrangThai() == VisitStatus::ChoKhamQuayLai);
    assert(Tai.LayDanhSachCho()[0]->LayMaLanKham() == "V1");
    Tai.Huy("V1");
    PhaiTuChoi([&] { Tai.BacSiDanhGiaLai("V1",S,Luc,"BS3",2,"Da huy"); });
    std::remove("bac-si-xem-lai.csv");
}

int main() {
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
    const VitalSigns KhacMuc(80,85,18,99,15), OnDinh(80,120,18,99,15);
    const auto XacNhan = [&](int Muc, const char* LyDo) {
        T.XacNhanDanhGia("V1", KhacMuc, 101, "DD1", Muc, LyDo);
    };
    PhaiTuChoi([&] { XacNhan(2, " "); });
    PhaiTuChoi([&] { XacNhan(6, "Ly do"); });
    PhaiTuChoi([&] { T.DanhGia("V1", KhacMuc,101,"DD1"); });
    assert(V.SoDanhGia() == 0 && T.SoDangCho() == 0);
    XacNhan(2, "Da doi chieu hai nhom");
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
    PhaiTuChoi([&] { T.XacNhanDanhGia("V1", OnDinh,102,"DD2",5,""); });
    // Khi đã làm rõ tuổi, API cũ cũng không được xóa cảnh báo chỉ bằng phép tính lại.
    R.CapNhatHoSo("BN1","","",Gender::ChuaXacDinh,nullptr,NhomTuoi::Tu13Den64);
    PhaiTuChoi([&] { T.DanhGia("V1", OnDinh,102,"DD2"); });
    PhaiTuChoi([&] { T.XacNhanDanhGia("V1", OnDinh,102,"DD2",5,"\t"); });
    R.CapNhatHoSo("BN1","","",Gender::ChuaXacDinh,nullptr,NhomTuoi::Tu13Den64,NhomTuoi::Tu65TroLen);
    PhaiTuChoi([&] { T.XacNhanDanhGia("V2", OnDinh,101,"DD1",2,""); });
    for (const auto& NguyCap : {VitalSigns(80,120,18,89,15), VitalSigns(80,120,18,99,8)})
    {
        const auto ChuaBiet = TriageAssessment::DuKien(*R.TimBenhNhan("BN2"), NguyCap,101,"DD1");
        assert(ChuaBiet.LayMucNhomChinh() == 0 && ChuaBiet.LayMucDeXuat() == 1);
        PhaiTuChoi([&] { T.XacNhanDanhGia("V2", NguyCap,101,"DD1",2,"Da xem"); });
    }
    assert(U.SoDanhGia() == 0 && V.SoDanhGia() == 1 && T.SoDangCho() == 1);
    T.XacNhanDanhGia("V2", OnDinh,101,"DD2",2,"Chua ro tuoi");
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
    PhaiTuChoi([&] { Tai.BacSiDanhGiaLai("V1",OnDinh,105,"BS2",2,"Da do lai"); });
    PhaiTuChoi([&] { Tai.BacSiDanhGiaLai("V1",OnDinh,105,"BS1",2,"Truoc luc goi"); });
    Tai.BacSiDanhGiaLai("V1",OnDinh,std::time(nullptr),"BS1",2,"Da do lai");
    const auto& Sau = Moi->TimLanKham("V1")->LayDanhGiaGanNhat();
    assert(!Sau.CanDanhGiaLai() && Sau.LayMucDeXuat() == 5 && Sau.LayMuc() == 2);
    assert(Sau.LaBacSiDanhGia() && Sau.LayMaNguoiDanhGia() == "BS1");
    assert(Moi->TimLanKham("V1")->SoDanhGia() == 3 && Tai.SoDangCho() == 1);
    // Bản chụp đã bị sửa để xóa cờ bằng một đánh giá tự động phải bị từ chối.
    auto Sai = Moi->TimLanKham("V1")->LayBanChup();
    Sai.DanhGia[2] = TriageAssessment(OnDinh, 30, false, std::time(nullptr), "DD");
    PhaiTuChoi([&] { delete Visit::TuBanChup(Sai); });
    delete Moi;
    std::remove("nhom-thu-hai.csv");
    std::remove("xac-nhan.csv");
}
