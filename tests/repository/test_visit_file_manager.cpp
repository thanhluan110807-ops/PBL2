#include "model/NhomTuoi.h"
#include <cassert>
#include <ctime>
#include <cstdio>
#include <fstream>
#include <string>
#include <iterator>
#include "repository/PatientFileManager.h"
#include "repository/VisitFileManager.h"
#include "repository/PatientRegistry.h"
#include "model/Patient.h"
#include "model/Gender.h"
#include "model/Visit.h"
#include "model/DoctorParticipation.h"
#include "service/TriageService.h"
#include "util/My_stdexcept.h"

namespace {
const char* Tep = "test_visit_roundtrip.csv";
void Them(PatientRegistry& R,const char* Ma) {
    Patient P(Ma,"Tên, \"thử\"\nCSV",Gender::Nu); P.DatNhomTuoiDuKien(NhomTuoi::Tu13Den64); R.ThemBenhNhan(P);
}
void VaoHang(TriageService& T,const char* Ma,const char* P) {
    T.TiepNhan(Ma,P,100,"Triệu chứng, \"đau\"\nDòng 2");
    T.DanhGia(Ma,VitalSigns(80,120,18,98.25,15),101,"DD1");
}
void KiemTraKhoiPhuc() {
    PatientRegistry R; for(const char* Ma:{"P1","P2","P3","P4","P5","P6"}) Them(R,Ma);
    TriageService T(R);
    VaoHang(T,"V1","P1"); T.GoiTiep("BS1");
    T.ChuyenCanLamSang("V1","Xét nghiệm, \"thử\"\nABC","BS1"); T.QuayLai("V1","KQ\nBình thường",102);
    VaoHang(T,"V2","P2");
    assert(T.GoiTiep("BS2").LayMaLanKham()=="V1");
    T.ChuyenCanLamSang("V1","Chụp","BS2"); T.QuayLai("V1","KQ2",103);
    T.DanhGia("V1",VitalSigns(80,120,18,98.25,15,80),104,"DD2");
    VaoHang(T,"V3","P3"); T.DanhGia("V3",VitalSigns(80,120,18,89,15),105,"DD1");
    assert(T.GoiTiep("BS3").LayMaLanKham()=="V3"); T.KetThuc("V3");
    const auto LucKetThuc = R.TimLanKham("V3")->LayThoiDiemKetThuc();
    assert(LucKetThuc > 0 && LucKetThuc >= R.TimLanKham("V3")->LayThamGiaTai(0).LayThoiDiemThamGia());
    T.TiepNhan("V4","P4",100,"Chờ đánh giá");
    T.TiepNhan("V5","P5",100,"Hủy"); T.Huy("V5");
    VaoHang(T,"V6","P6"); T.DanhGia("V6",VitalSigns(80,120,18,89,15),105,"DD1");
    T.GoiTiep("BS4"); T.ChuyenCanLamSang("V6","CLS chưa có kết quả","BS4");
    VisitFileManager F; F.LuuLanKham(R,T,Tep);
    PatientRegistry Moi; for(const char* Ma:{"P1","P2","P3","P4","P5","P6"}) Them(Moi,Ma);
    const auto Hang=F.DocLanKham(Moi,Tep); TriageService KhoiPhuc(Moi); KhoiPhuc.KhoiPhucHangCho(Hang);
    assert(Moi.SoLanKham()==6 && KhoiPhuc.SoDangCho()==2);
    assert(Moi.TimLanKham("V1")->SoDanhGia()==2);
    assert(Moi.TimLanKham("V1")->SoLanCanLamSang()==2);
    assert(Moi.TimLanKham("V1")->LayCanLamSangTai(0).LayKetQua()=="KQ\nBình thường");
    assert(Moi.TimLanKham("V1")->LayBacSiThamGiaKhamTai(1)=="BS2");
    assert(Moi.TimLanKham("V1")->LayDanhGiaGanNhat().LaySinhHieu().LaySpo2()==98.25);
    assert(Moi.TimLanKham("V1")->LayDanhGiaGanNhat().LaySinhHieu().LayHuyetApTamTruong() == 80);
    assert(!Moi.TimLanKham("V1")->LayDanhGiaTai(0).LaySinhHieu().CoHuyetApTamTruong());
    assert(Moi.TimLanKham("V3")->LayTrangThai()==VisitStatus::DaKetThuc);
    assert(Moi.TimLanKham("V3")->LayThoiDiemKetThuc() == LucKetThuc);
    assert(Moi.TimLanKham("V4")->SoDanhGia()==0);
    assert(Moi.TimLanKham("V5")->LayTrangThai()==VisitStatus::DaHuy);
    assert(Moi.TimLanKham("V5")->LayThoiDiemKetThuc() == 0);
    assert(Moi.TimLanKham("V6")->LayTrangThai()==VisitStatus::ChoCanLamSang);
    assert(KhoiPhuc.GoiTiep("BS5").LayMaLanKham()=="V2");
    assert(KhoiPhuc.GoiTiep("BS6").LayMaLanKham()=="V1");
    F.LuuLanKham(Moi,KhoiPhuc,Tep);
    PatientRegistry Lan3; for(const char* Ma:{"P1","P2","P3","P4","P5","P6"}) Them(Lan3,Ma);
    F.DocLanKham(Lan3,Tep); assert(Lan3.TimLanKham("V2")->LayTrangThai()==VisitStatus::DangKham);
    F.LuuLanKham(R,T,Tep);
}
void KiemTraFifo() {
    PatientRegistry R; Them(R,"P1"); Them(R,"P2"); TriageService T(R);
    VaoHang(T,"Z","P1"); VaoHang(T,"A","P2");

    VisitFileManager F; F.LuuLanKham(R,T,Tep);
    PatientRegistry Moi; Them(Moi,"P1"); Them(Moi,"P2");
    const auto Hang=F.DocLanKham(Moi,Tep); TriageService Tai(Moi); Tai.KhoiPhucHangCho(Hang);
    assert(Tai.GoiTiep("BS").LayMaLanKham()=="Z");
    assert(Tai.GoiTiep("BS").LayMaLanKham()=="A");
    const auto Cu=T.LayTrangThaiHangCho(); auto Sai=Cu;
    Sai.CacMuc[1].ThuTu=Sai.CacMuc[0].ThuTu;
    bool Loi=false; try { T.KhoiPhucHangCho(Sai); } catch(const My_stdexcept&) { Loi=true; }
    assert(Loi && T.LayDanhSachCho()[0]->LayMaLanKham()=="Z");
}
void KiemTraThamGiaDayDu() {
    PatientRegistry R; Them(R, "P1");
    Visit* V = R.ThemLanKham("V1", "P1", 100, "Dau");
    V->DanhGia(*R.TimBenhNhan("P1"), VitalSigns(80,120,18,98,15), 101, "DD");
    V->BatDauKham(DoctorParticipation("BS,1", 102));
    V->GhiNhanBacSiThamGiaKham(DoctorParticipation("BS2", 103, DoctorRole::HoTro));
    V->GhiNhanBacSiThamGiaKham(DoctorParticipation("BS3", 104, DoctorRole::ThayThe, "BS,1"));
    V->GhiNhanBacSiThamGiaKham(DoctorParticipation("BS,1", 105));
    TriageService T(R); VisitFileManager F;
    F.LuuLanKham(R,T,Tep);
    PatientRegistry Moi; Them(Moi, "P1"); F.DocLanKham(Moi,Tep);
    const Visit* Sau = Moi.TimLanKham("V1");
    assert(Sau->SoLanBacSiThamGiaKham() == 4);
    for (int I = 0; I < 4; ++I) {
        const auto& A = V->LayThamGiaTai(I); const auto& B = Sau->LayThamGiaTai(I);
        assert(A.LayMaBacSi() == B.LayMaBacSi());
        assert(A.LayThoiDiemThamGia() == B.LayThoiDiemThamGia());
        assert(A.LayVaiTro() == B.LayVaiTro());
        assert(A.LayMaBacSiDuocThay() == B.LayMaBacSiDuocThay());
    }
    std::ifstream Vao(Tep, std::ios::binary);
    const std::string DayDu((std::istreambuf_iterator<char>(Vao)), {});
    assert(DayDu.find("PBL2_VISIT,8\n") == 0);
    const auto TuChoi = [&](const std::string& Cu, const std::string& Moi) {
        std::string Sai = DayDu;
        const auto ViTri = Sai.find(Cu); assert(ViTri != std::string::npos);
        Sai.replace(ViTri, Cu.size(), Moi);
        { std::ofstream Ra(Tep, std::ios::binary | std::ios::trunc); Ra << Sai; }
        PatientRegistry Tam; Them(Tam, "P1"); bool CoLoi = false;
        try { F.DocLanKham(Tam, Tep); } catch (const My_stdexcept&) { CoLoi = true; }
        assert(CoLoi && Tam.SoLanKham() == 0 && Tam.SoBenhNhan() == 1);
    };
    TuChoi("103,HoTro", "103,KhongBiet");
    TuChoi("103,HoTro", "99,HoTro");
    TuChoi("103,HoTro", "101,HoTro");
    TuChoi("104,ThayThe,\"BS,1\"", "104,ThayThe,THIEU");
    TuChoi("THAMGIA,V1,BS2,103,HoTro,", "THAMGIA,V1,BS2");
}
void KiemTraBacSiPhuTrachLucXacNhan() {
    const auto Thu = [](const char* BacSi, int Luc, int LucBanGiao, bool HopLe) {
        {
            std::ofstream Ra(Tep);
            Ra << "PBL2_VISIT,4\nMETA,0,1\nVISIT,V1,P1,100,DangKham,Kham\n"
                  "DANHGIA,V1,101,30,0,DD,80,120,18,98,15,5\n"
                  "XACNHAN,V1," << Luc << "," << BacSi << ",80,120,18,98,15,30,,,5,0,5,5,Do lai,0,1\n"
                  "THAMGIA,V1,BS1,110,KhamChinh,\nTHAMGIA,V1,BS2," << LucBanGiao << ",ThayThe,BS1\nKETTHUC,6\n";
        }
        PatientRegistry R; Them(R,"P1");
        try { VisitFileManager().DocLanKham(R,Tep); }
        catch (const My_stdexcept&) { assert(!HopLe && R.SoLanKham() == 0); return; }
        assert(HopLe && R.TimLanKham("V1")->LayDanhGiaGanNhat().LayMaNguoiDanhGia() == BacSi);
    };
    Thu("BS1",150,120,false);
    Thu("BS2",150,120,true);
    Thu("BS1",120,120,true);
    Thu("BS2",120,120,true);
    Thu("BS2",119,120,false);
    Thu("BS2",150,0,true);
}

void KiemTraMocDanhGiaTaiHangCho() {
    const auto Thu = [](int LucDanhGia, int LucGoi, bool CoKetQua, int LucGoiLai, bool HopLe, const char* BacSiChiDinh = "BS1") {
        {
            std::ofstream Ra(Tep);
            Ra << "PBL2_VISIT,5\nMETA,0,1\nVISIT,V1,P1,100,DangKham,Kham\n"
                  "XACNHAN,V1,101,DD,80,120,18,98,15,30,,,5,0,5,5,Xin xem lai,1,0\n"
                  "XACNHAN_CHO,V1," << LucDanhGia << ",BS2,80,120,18,98,15,30,,,5,0,5,5,Do lai,0,1\n"
                  "THAMGIA,V1,BS1," << LucGoi << ",KhamChinh,\n";
            int SoDong = 5;
            if (CoKetQua) { Ra << "CLS,V1,Xet nghiem," << BacSiChiDinh << ",1,Ket qua\n"; ++SoDong; }
            if (LucGoiLai) { Ra << "THAMGIA,V1,BS3," << LucGoiLai << ",KhamChinh,\n"; ++SoDong; }
            Ra << "KETTHUC," << SoDong << "\n";
        }
        PatientRegistry R; Them(R,"P1");
        try { VisitFileManager().DocLanKham(R,Tep); }
        catch (const My_stdexcept&) { assert(!HopLe && R.SoLanKham() == 0); return; }
        assert(HopLe && R.TimLanKham("V1")->LayDanhGiaGanNhat().LaDanhGiaBacSiKhiCho());
    };
    Thu(150,110,false,0,false); // Đã vào khám, chưa từng có kết quả để quay lại hàng.
    Thu(109,110,false,0,true);
    Thu(110,110,false,0,true);  // Hai thao tác có thể xảy ra trong cùng một giây.
    Thu(150,0,false,0,true);    // Dữ liệu cũ thiếu mốc bắt đầu khám.
    Thu(150,110,true,160,true); // Có thể thuộc hàng quay lại trước lần gọi thứ hai.
    Thu(150,110,true,160,false,"BS3"); // Người chỉ định CLS đầu tiên chưa tham gia lúc đánh giá.
    Thu(170,110,true,160,false); // Không có lần gọi tiếp sau đánh giá để đang khám.
}

void KiemTraThamChieuLanDoV6() {
    const auto Thu = [](const char* ChiSo, bool HopLe) {
        {
            std::ofstream Ra(Tep);
            Ra << "PBL2_VISIT,6\nMETA,0,1\nVISIT,V1,P1,100,DangKham,Kham\n"
                  "DANHGIA,V1,101,30,1,DD1,80,120,18,98,15,5\n"
                  "DANHGIA,V1,102,30,1,DD2,81,120,18,98,15,5\n"
                  "XACNHAN_MUC,V1,110,BS1,1,3,Y kien,0\n"
                  "XACNHAN_MUC,V1,112,BS1," << ChiSo << ",2,Y kien,0\n"
                  "THAMGIA,V1,BS1,105,KhamChinh,\nKETTHUC,7\n";
        }
        PatientRegistry R; Them(R,"P1");
        try { VisitFileManager().DocLanKham(R,Tep); }
        catch (const My_stdexcept&) { assert(!HopLe && R.SoLanKham() == 0); return; }
        const auto& A = R.TimLanKham("V1")->LayDanhGiaGanNhat();
        assert(HopLe && A.LayThoiDiemDo() == 102 && A.LaySinhHieu().LayNhipTim() == 81);
        assert(!A.LaySinhHieu().CoHuyetApTamTruong());
        assert(A.LaTuoiUocLuong() && A.LayTuoi() == 30 && A.LayChiSoLanDo() == 1);
    };
    Thu("1",true);
    for (const char* Sai : {"", "-1", "0", "2", "3", "4"}) Thu(Sai,false);
}

void KiemTraDocV1() {

    {
        std::ofstream Ra(Tep, std::ios::binary | std::ios::trunc);
        Ra << "PBL2_VISIT,1\nMETA,0,1\nVISIT,V1,P1,100,DangKham,Dau\n"
              "DANHGIA,V1,101,30,1,DD,80,120,18,98,15,5\n"
              "THAMGIA,V1,BS1\nTHAMGIA,V1,BS1\nKETTHUC,5\n";
    }
    PatientRegistry R; Them(R, "P1"); VisitFileManager F;
    const auto Hang = F.DocLanKham(R,Tep);
    const Visit* V = R.TimLanKham("V1");
    assert(V->SoLanBacSiThamGiaKham() == 2);
    assert(V->LayBacSiThamGiaKhamTai(0) == "BS1" && V->LayBacSiThamGiaKhamTai(1) == "BS1");
    assert(V->LayThamGiaTai(0).LayThoiDiemThamGia() == 0);
    TriageService T(R); T.KhoiPhucHangCho(Hang);

    R.TimLanKham("V1")->GhiNhanBacSiThamGiaKham(DoctorParticipation("BS2",102,DoctorRole::ThayThe,"BS1"));
    F.LuuLanKham(R,T,Tep);
    PatientRegistry Moi; Them(Moi,"P1"); F.DocLanKham(Moi,Tep);
    assert(Moi.TimLanKham("V1")->LayThamGiaTai(0).LayThoiDiemThamGia() == 0);
    assert(Moi.TimLanKham("V1")->LayThamGiaTai(2).LayThoiDiemThamGia() == 102);
    assert(Moi.TimLanKham("V1")->LayThamGiaTai(2).LayVaiTro() == DoctorRole::ThayThe);
}

void KiemTraMocKetThuc() {
    const auto Thu = [](int PhienBan, const char* TrangThai, const char* CotCuoi, bool HopLe) {
        {
            std::ofstream Ra(Tep);
            Ra << "PBL2_VISIT," << PhienBan << "\nMETA,0,1\nVISIT,V1,P1,100," << TrangThai << ",Dau" << CotCuoi
               << "\nDANHGIA,V1,101,30,0,DD,80,120,18,98,15,5,80\nTHAMGIA,V1,BS1,102,KhamChinh,\nKETTHUC,4\n";
        }
        PatientRegistry R; Them(R, "P1");
        VisitFileManager F;
        try { F.DocLanKham(R, Tep); }
        catch (const My_stdexcept&) { assert(!HopLe && R.SoLanKham() == 0); return; }
        assert(HopLe);
        TriageService T(R);
        F.LuuLanKham(R, T, Tep);
        PatientRegistry Moi; Them(Moi, "P1");
        F.DocLanKham(Moi, Tep);
        assert(Moi.TimLanKham("V1")->LayTrangThai() == VisitStatus::DaKetThuc);
        assert(Moi.TimLanKham("V1")->LayThoiDiemKetThuc() == (PhienBan == 7 ? 0 : 102));
    };
    Thu(7, "DaKetThuc", "", true);
    Thu(8, "DaKetThuc", ",102", true);
    Thu(8, "DaKetThuc", ",101", false);
    Thu(8, "DaKetThuc", ",0", false);
    Thu(8, "DangKham", ",103", false);
    Thu(8, "DaHuy", ",103", false);
}
void KiemTraNhomVaLichSuCu() {
    // Tuổi 1 với HA 75 từng cho mức 5. Đọc file cũ phải giữ kết quả đó.
    for (const char* PhienBan : {"1", "2", "3"}) {
        {
            std::ofstream Ra(Tep);
            Ra << "PBL2_VISIT," << PhienBan << "\nMETA,1,1\nVISIT,V1,P1,100,ChoKhamLanDau,Dau\n"
                  "DANHGIA,V1,101,1,1,DD,100,75,24,98,15,5\nHANGCHO,V1,101,1\nKETTHUC,4\n";
        }
        PatientRegistry R; Patient P("P1"); P.DatNhomTuoiDuKien(NhomTuoi::Tu1Den5); R.ThemBenhNhan(P);
        VisitFileManager F; auto Hang = F.DocLanKham(R,Tep);
        TriageService T(R); T.KhoiPhucHangCho(Hang);
        assert(R.TimLanKham("V1")->LayDanhGiaTai(0).LayMuc() == 5);
        T.DanhGia("V1",VitalSigns(100,75,24,98,15),102,"DD2");
        assert(R.TimLanKham("V1")->LayDanhGiaGanNhat().LayMuc() == 2);
        F.LuuLanKham(R,T,Tep);
        PatientRegistry Moi; Moi.ThemBenhNhan(P);
        Hang = F.DocLanKham(Moi,Tep); TriageService Tai(Moi); Tai.KhoiPhucHangCho(Hang);
        const auto* V = Moi.TimLanKham("V1");
        assert(V->SoDanhGia() == 2 && V->LayDanhGiaTai(0).LayTuoi() == 1);
        assert(V->LayDanhGiaTai(0).LaTuoiUocLuong() && V->LayDanhGiaTai(0).LayMuc() == 5);
        assert(V->LayDanhGiaTai(1).LaNhomTuoiDuKien());
        assert(V->LayDanhGiaTai(1).LayNhomTuoi() == NhomTuoi::Tu1Den5 && V->LayDanhGiaTai(1).LayMuc() == 2);
        assert(Tai.LayDanhSachCho()[0]->LayMaLanKham() == "V1");
    }
}

void KiemTraLoi() {
    std::ifstream Vao(Tep,std::ios::binary); const std::string DayDu((std::istreambuf_iterator<char>(Vao)),{});
    assert(!DayDu.empty());
    const auto ThuLoi=[&](const std::string& Chuoi) {
        { std::ofstream Ra(Tep,std::ios::binary|std::ios::trunc); Ra<<Chuoi; }
        PatientRegistry R; for(const char* Ma:{"P1","P2","P3","P4","P5","P6"}) Them(R,Ma); bool Loi=false;
        try { VisitFileManager().DocLanKham(R,Tep); } catch(const My_stdexcept&) { Loi=true; }
        assert(Loi && R.SoLanKham()==0 && R.SoBenhNhan()==6);
    };
    ThuLoi(DayDu.substr(0,DayDu.rfind("KETTHUC,")));
    ThuLoi(DayDu + "LA,DU,LIEU\n");
    std::string Sai=DayDu; Sai.replace(Sai.find("PBL2_VISIT,8"),12,"PBL2_VISIT,9"); ThuLoi(Sai);
    Sai=DayDu; auto ViTri=Sai.find("HANGCHO,"); assert(ViTri!=std::string::npos);
    Sai.replace(ViTri,7,"KHONGBIET"); ThuLoi(Sai);
    Sai=DayDu; ViTri=Sai.find("META,"); auto Cuoi=Sai.find('\n',ViTri);
    Sai.replace(ViTri,Cuoi-ViTri,"META,0,1"); ThuLoi(Sai);
    { std::ofstream Ra(Tep,std::ios::binary|std::ios::trunc); Ra<<DayDu; }
    PatientRegistry Thieu; Them(Thieu,"P1"); bool DaLoi=false;
    try { VisitFileManager().DocLanKham(Thieu,Tep); } catch(const My_stdexcept&) { DaLoi=true; }
    assert(DaLoi && Thieu.SoLanKham()==0);
}
}
int main() {
    KiemTraNhomVaLichSuCu();
    KiemTraThamGiaDayDu();
    KiemTraBacSiPhuTrachLucXacNhan();
    KiemTraMocDanhGiaTaiHangCho();
    KiemTraThamChieuLanDoV6();
    KiemTraDocV1();
    KiemTraMocKetThuc();
    KiemTraFifo();
    KiemTraKhoiPhuc();
    KiemTraLoi();
    std::remove(Tep);
}
