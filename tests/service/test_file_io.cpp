
#include "repository/StaffFileManager.h"
#include "repository/ScheduleFileManager.h"
#include "repository/AdminFileManager.h"
#include "model/BacSi.h"
#include "model/Shift.h"
#include "model/ShiftAssignment.h"
#include "util/My_stdexcept.h"
#include <cassert>
#include <fstream>
#include <filesystem>
#include <chrono>
#include <string>
namespace {
void Ghi(const std::string& Ten, const std::string& NoiDung) {
    std::ofstream Tep(Ten,std::ios::binary); Tep<<NoiDung; assert(Tep.good());
}
template<class F> void PhaiLoiTai(F Ham, int Dong) {
    bool Loi=false;
    try { Ham(); } catch (const My_stdexcept& E) {
        Loi=true;
        assert(std::string(E.LayThongBao()).find("Dong "+std::to_string(Dong)+":")!=std::string::npos);
        assert(std::string(E.LayThongBao()).find("File:")!=std::string::npos);
    }
    assert(Loi);
}

void KiemTraLuuHaiTuan(const std::string& Tep) {
    AdminData DuLieu;
    DuLieu.TuanBatDau = "2026-11-09";
    DuLieu.NhanSu->Them(BacSi("BS1", "An", CapBac::BacSiChinh, 5, "Cấp cứu"));
    DuLieu.Lich.CacCa.ThemCuoi(Shift::TuThoiDiem("CN-DEM", 1794754800, 1794783600, 1, 0, true));
    DuLieu.Lich.CacCa.ThemCuoi(Shift::TuThoiDiem("T2-SANG", 1794787200, 1794816000, 1, 0, true));
    ShiftAssignment CaCu("PC-CN", "BS1", "CN-DEM", AssignmentRole::TruongCa);
    CaCu.XacNhan("QL01");
    DuLieu.Lich.PhanCong.ThemCuoi(CaCu);
    AdminFileManager::Luu(Tep, DuLieu);

    const auto Doc = AdminFileManager::Doc(Tep);
    assert(Doc.Lich.CacCa.KichThuoc() == 2);
    assert(Doc.Lich.CacCa[0].LayKetThuc() == 1794783600);
    assert(Doc.Lich.CacCa[1].LayBatDau() == 1794787200);
    assert(Doc.Lich.PhanCong.KichThuoc() == 1);
    assert(Doc.Lich.PhanCong[0].LayMaQuanLyXacNhan() == "QL01");

    DuLieu.Lich.PhanCong.ThemCuoi(ShiftAssignment("PC-T2", "BS1", "T2-SANG", AssignmentRole::TruongCa));
    bool BiChan = false;
    try { AdminFileManager::Luu(Tep, DuLieu); }
    catch (const My_stdexcept&) { BiChan = true; }
    assert(BiChan);
    assert(AdminFileManager::Doc(Tep).Lich.PhanCong.KichThuoc() == 1);
}

void KiemTraMaCaChuNhat(const std::string& Tep) {
    AdminData DuLieu;
    DuLieu.TuanBatDau = "2026-11-09";
    DuLieu.NhanSu->Them(BacSi("BS1", "An", CapBac::BacSiChinh, 5, "Cấp cứu"));
    DuLieu.Lich.CacCa.ThemCuoi(Shift::TuThoiDiem("T8-SANG", 1794700800, 1794729600, 1, 0, true));
    DuLieu.Lich.CacCa.ThemCuoi(Shift::TuThoiDiem("T8-DEM", 1794754800, 1794783600, 1, 0, true));
    DuLieu.Lich.CacCa.ThemCuoi(Shift::TuThoiDiem("CN-DEM", 1794754800, 1794783600, 1, 0, true));
    ShiftAssignment PhanCong("PC1", "BS1", "T8-SANG", AssignmentRole::TruongCa);
    PhanCong.XacNhan("QL01");
    DuLieu.Lich.PhanCong.ThemCuoi(PhanCong);
    AdminFileManager::Luu(Tep, DuLieu);

    const auto Doc = AdminFileManager::Doc(Tep);
    assert(Doc.Lich.CacCa.KichThuoc() == 3 && Doc.Lich.PhanCong.KichThuoc() == 1);
    assert(Doc.Lich.CacCa[0].LayMaCaTruc() == "CN-SANG");
    assert(Doc.Lich.CacCa[0].LayBatDau() == 1794700800 && Doc.Lich.CacCa[0].LayKetThuc() == 1794729600);
    assert(Doc.Lich.CacCa[1].LayMaCaTruc() == "CN-DEM-2" && Doc.Lich.CacCa[2].LayMaCaTruc() == "CN-DEM");
    const auto& P = Doc.Lich.PhanCong[0];
    assert(P.MaCa == "CN-SANG" && P.LayMaPhanCong() == "PC1" && P.MaNhanVien == "BS1");
    assert(P.LayTrangThai() == AssignmentStatus::DaXacNhan && P.LayMaQuanLyXacNhan() == "QL01");
    AdminFileManager::Luu(Tep, Doc);
    const auto DocLai = AdminFileManager::Doc(Tep);
    assert(DocLai.Lich.PhanCong[0].MaCa == "CN-SANG" && DocLai.Lich.CacCa[1].LayMaCaTruc() == "CN-DEM-2");
}
}
int main() {
    const auto ThuMuc=std::filesystem::temp_directory_path()/("pbl2-file-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    std::filesystem::create_directory(ThuMuc); const auto Tep=(ThuMuc/"du-lieu.pbl2").string();
    StaffRegistry N;
    N.Them(BacSi("B1","Nguyễn An \"A\"",CapBac::BacSiChinh,5,"Cấp cứu"));
    StaffFileManager::LuuNhanVien(Tep,N);
    auto Doc=StaffFileManager::DocNhanVien(Tep);
    assert(Doc->Tim("B1")->LayHoTen()==N.Tim("B1")->LayHoTen());
    StaffRegistry Hong;
    Hong.Them(BacSi("B2","Ten\nkhong hop le",CapBac::BacSiChinh,5,"Noi"));
    bool Loi=false;
    try { StaffFileManager::LuuNhanVien(Tep,Hong); } catch (const My_stdexcept&) { Loi=true; }
    assert(Loi && StaffFileManager::DocNhanVien(Tep)->Tim("B1"));
    Ghi(Tep,"PBL2_STAFF 3\r\n  \t\r\nNV hong\r\nEND\r\n");
    PhaiLoiTai([&] { StaffFileManager::DocNhanVien(Tep); },3);
    Ghi(Tep,"PBL2_STAFF 3\nEND\nNV hong\n");
    PhaiLoiTai([&] { StaffFileManager::DocNhanVien(Tep); },3);
    Ghi(Tep,std::string(8193,'X')+"\n");
    PhaiLoiTai([&] { StaffFileManager::DocNhanVien(Tep); },1);

    Ghi(Tep,"PBL2_STAFF 1\nNV 0 \"B1\" \"An\" 3 5 0 \"Noi\" 7 15 0\nEND\n \t\n");
    assert(StaffFileManager::DocNhanVien(Tep)->Tim("B1"));

    Ghi(Tep,"PBL2_SCHEDULE 1\nPC \"P\" \"KhongCo\" \"C\" 1 0 0 \"\"\nCA \"C\" 1793577600 1793606400 1 0 1\nEND\n");
    PhaiLoiTai([&] { ScheduleFileManager::DocLichTruc(Tep,N); },2);
    Ghi(Tep,"PBL2_SCHEDULE 1\nPC \"P\" \"B1\" \"C\" 1 0 0 \"\"\nCA \"C\" 1793577600 1793606400 1 0 1\nEND\n");
    auto L=ScheduleFileManager::DocLichTruc(Tep,N); assert(L->SoPhanCong()==1);
    assert(L->LayPhanCong(0).LayMaQuanLyXacNhan().empty());
    Ghi(Tep,"PBL2_ADMIN 4 2026-11-02\n \t\r\nEND\n  \t\r\n");
    auto Cu = AdminFileManager::Doc(Tep);
    assert(Cu.NhanSu->KichThuoc()==0 && Cu.TimQuanLy("QL01"));
    Ghi(Tep,"PBL2_ADMIN 4 2026-11-02\nNV hong\nEND\n");
    PhaiLoiTai([&] { AdminFileManager::Doc(Tep); },2);
    Ghi(Tep,"PBL2_ADMIN 4 2026-11-02\nEND\nCA hong\n");
    PhaiLoiTai([&] { AdminFileManager::Doc(Tep); },3);

    KiemTraMaCaChuNhat((ThuMuc / "lich-cu.csv").string());
    KiemTraMaCaChuNhat(Tep);
    KiemTraLuuHaiTuan(Tep);
    KiemTraLuuHaiTuan((ThuMuc / "lich-hai-tuan.csv").string());

    for (const auto& Muc:std::filesystem::directory_iterator(ThuMuc))
        assert(Muc.path().filename().string().find(".tmp-")==std::string::npos);
    std::filesystem::remove_all(ThuMuc);
}
