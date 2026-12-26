#include "model/NhomTuoi.h"
#include "repository/ScheduleFileManager.h"
#include "repository/AdminFileManager.h"
#include "service/SchedulerService.h"
#include "model/BacSi.h"
#include "model/DieuDuong.h"
#include "model/Gender.h"
#include "model/Person.h"
#include "model/QuanLy.h"
#include "model/Visit.h"
#include "util/My_stdexcept.h"
#include <cassert>
#include <cstdio>
#include <fstream>
#include <filesystem>
#include <chrono>
#include <sstream>

template<class F> void PhaiLoiTai(int Dong, F Ham) {
    bool Loi=false; try { Ham(); } catch (const My_stdexcept&) { Loi=true; } if (!Loi) std::fprintf(stderr,"Thieu loi tai dong %d\n",Dong); assert(Loi);
}
#define PhaiLoi(...) PhaiLoiTai(__LINE__, __VA_ARGS__)
int main() {

    constexpr std::time_t Tuan=1793552400;
    const auto C=Shift::TuThoiDiem("S",Tuan+7*3600,Tuan+15*3600,1,1,true);
    assert(C.HopLe() && C.TinhSoGio()==8 && !C.LaCaDem() && !C.LaCaCuoiTuan());
    assert(C.LayPhutBatDau()==420 && C.LayPhutKetThuc()==900);
    auto Ke=Shift::TuThoiDiem("K",C.LayKetThuc(),C.LayKetThuc()+3600,1,0,false);
    assert(!C.CoChongGio(Ke));
    auto Trung=Shift::TuThoiDiem("K",C.LayKetThuc()-60,C.LayKetThuc()+3600,1,0,false);
    assert(C.CoChongGio(Trung));
    auto Dem=Shift::TuThoiDiem("D",Tuan+6*86400+22*3600,Tuan+7*86400+6*3600,1,0,true);
    assert(Dem.LaCaDem() && Dem.LaCaCuoiTuan() && Dem.TinhSoGio()==8);
    PhaiLoi([&] { Shift::TuThoiDiem("X",Tuan,Tuan,1,0,false); });
    PhaiLoi([&] { Shift::TuThoiDiem("X",Tuan,Tuan+86460,1,0,false); });
    PhaiLoi([&] { Shift::TuThoiDiem("X",Tuan+1,Tuan+3600,1,0,false); });
    ShiftAssignment P("P","B1","S",AssignmentRole::TruongCa);
    P.XacNhan(); P.XacNhan(); P.Huy("nghi");
    assert(P.LayTrangThai() == AssignmentStatus::DaHuy);
    ShiftAssignment H("H","B2","S",AssignmentRole::BacSi);
    PhaiLoi([&] { H.Huy("  "); }); H.Huy("Nghi om");
    PhaiLoi([&] { H.XacNhan(); });
    StaffRegistry N;
    N.ThemNhanVien(BacSi("B1","An",CapBac::BacSiChinh,5,"Cap cuu"));
    N.ThemNhanVien(BacSi("B2","Binh",CapBac::BacSiChinh,5,"Cap cuu"));
    N.ThemNhanVien(BacSi("B3","Chi",CapBac::BacSiChinh,5,"Noi"));
    N.ThemNhanVien(DieuDuong("D1","Lan",CapBac::DieuDuongChinh,5));
    assert(N.TimNhanVien("B1"));
    ScheduleRegistry R; R.ThemCaTruc(C);
    PhaiLoi([&] { R.ThemCaTruc(C); });
    PhaiLoi([&] { R.ThemCaTruc(Shift::TuThoiDiem("TuanSau",Tuan+604800,Tuan+604800+3600)); });
    PhaiLoi([&] { R.ThemPhanCong(ShiftAssignment("X","KhongCo","S",AssignmentRole::BacSi),N); });
    auto DeXuat=SchedulerService(N,R).LapLichDuKien();
    assert(DeXuat.KichThuoc()==2 && R.SoPhanCong()==0);
    for (int I=0; I<DeXuat.KichThuoc(); ++I) R.ThemPhanCong(DeXuat[I],N);
    const auto Ma=R.LayPhanCong(0).LayMaPhanCong();
    const auto DiaChi=R.TimPhanCong(Ma);
    assert(SchedulerService(N,R).LapLichDuKien().Rong());
    auto Thay=SchedulerService(N,R).TimNguoiThayCa(Ma);
    assert(Thay.KichThuoc()==1 && Thay[0]->LayMaDinhDanh()=="B2");
    PhaiLoi([] { QuanLy("QL 01", "Quản lý"); });
    PhaiLoi([] { QuanLy("QL01", ""); });
    PhaiLoi([&] { R.XacNhanPhanCong(Ma,N,"QL 01"); });
    assert(DiaChi->LayTrangThai()==AssignmentStatus::DuKien);
    R.XacNhanPhanCong(Ma,N,"QL01"); assert(R.TimPhanCong(Ma)==DiaChi);
    R.XacNhanPhanCong(Ma,N,"QL02");
    assert(DiaChi->LayMaQuanLyXacNhan()=="QL01");
    auto Tang=SchedulerService(N,R).DeXuatTangCuong("S",1,0);
    assert(Tang.KichThuoc()==1 && Tang[0].MaNhanVien!="B1" && R.SoPhanCong()==2);
    PhaiLoi([&] { SchedulerService(N,R).DeXuatTangCuong("S",0,1); });
    PhaiLoi([&] { SchedulerService(N,R).DeXuatTangCuong("S",2,0,1); });
    N.ThemNhanVien(DieuDuong("D2","Mai",CapBac::DieuDuongChinh,5));
    N.ThemNhanVien(DieuDuong("D3","Hoa",CapBac::DieuDuongTre,1));
    const auto ThayDieuDuong = SchedulerService(N,R).TimNguoiThayCa(R.LayPhanCong(1).LayMaPhanCong());
    assert(ThayDieuDuong.KichThuoc() == 1 && ThayDieuDuong[0]->LayMaDinhDanh() == "D2");
    R.HuyPhanCong(Ma,"Nghi dot xuat");
    assert(R.LayLichHieuLuc().PhanCong.KichThuoc()==1);
    auto Bu=SchedulerService(N,R).LapLichDuKien();
    assert(Bu.KichThuoc()==1 && Bu[0].LayMaPhanCong()!=Ma);
    R.ThemPhanCong(Bu[0],N); R.XacNhanPhanCong(Bu[0].LayMaPhanCong(),N,"QL02");
    PhaiLoi([&] { SchedulerService(N,R).TimNguoiThayCa(Ma); });
    assert(!SchedulerService(N,R).TimNguoiThayCa(Bu[0].LayMaPhanCong()).Rong());
    const auto ThuMuc=std::filesystem::temp_directory_path()/("pbl2-uml-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    std::filesystem::create_directory(ThuMuc); const auto Tep=(ThuMuc/"lich.txt").string();
    ScheduleFileManager::LuuLichTruc(Tep,R); ScheduleFileManager::LuuLichTruc(Tep,R);
    auto Doc=ScheduleFileManager::DocLichTruc(Tep,N);
    assert(Doc->SoPhanCong()==3 && Doc->TimCaTruc("S")->LayBatDau()==C.LayBatDau());
    assert(Doc->TimPhanCong(Ma)->LayLyDoHuy()=="Nghi dot xuat");
    assert(Doc->TimPhanCong(Ma)->LayMaQuanLyXacNhan()=="QL01");
    assert(Doc->TimPhanCong(Bu[0].LayMaPhanCong())->LayMaQuanLyXacNhan()=="QL02");
    assert(Doc->TimPhanCong(Bu[0].LayMaPhanCong())->LayTrangThai()==AssignmentStatus::DaXacNhan);
    std::stringstream DongPhanCong;
    ScheduleFileManager::GhiPhanCong(DongPhanCong, *Doc->TimPhanCong(Ma));
    std::string LoaiDong; DongPhanCong >> LoaiDong;
    assert(LoaiDong=="PC" && ScheduleFileManager::DocPhanCong(DongPhanCong).LayMaQuanLyXacNhan()=="QL01");
    StaffRegistry Thieu; PhaiLoi([&] { ScheduleFileManager::DocLichTruc(Tep,Thieu); });
    { std::ofstream F(Tep,std::ios::app); F<<"PC hong\n"; }
    PhaiLoi([&] { ScheduleFileManager::DocLichTruc(Tep,N); });
    assert(Doc->SoPhanCong()==3);
    { std::ofstream F(Tep); F<<"PBL2_SCHEDULE 1\nCA hong\nEND\n"; }
    PhaiLoi([&] { ScheduleFileManager::DocLichTruc(Tep,N); });
    { std::ofstream F(Tep); F<<"PBL2_SCHEDULE 1\n"; }
    PhaiLoi([&] { ScheduleFileManager::DocLichTruc(Tep,N); });
    std::istringstream Sai("\"P\" \"B1\" \"S\" 0 0 10 \"\"");
    PhaiLoi([&] { ScheduleFileManager::DocPhanCong(Sai); });
    std::istringstream BanCu("\"P-CU\" \"B1\" \"S\" 1 2 1793577600 \"\" \"QL01\"");
    const auto DaChuyen = ScheduleFileManager::DocPhanCong(BanCu, true);
    assert(DaChuyen.LayTrangThai() == AssignmentStatus::DaXacNhan);
    assert(DaChuyen.LayMaPhanCong() == "P-CU" && DaChuyen.LayMaQuanLyXacNhan() == "QL01");
    std::ostringstream DongDaChuyen;
    ScheduleFileManager::GhiPhanCong(DongDaChuyen, DaChuyen);
    assert(DongDaChuyen.str() == "PC \"P-CU\" \"B1\" \"S\" 1 1 0 \"\" \"QL01\"\n");

    AdminData A;
    QuanLy NguoiQuanLy("QL02", "Bình");
    Person& Nguoi = NguoiQuanLy;
    Nguoi.CapNhatThongTinCaNhan("Nguyễn, \"Bình\"", Gender::ChuaXacDinh);
    assert(Nguoi.LayMaDinhDanh() == NguoiQuanLy.LayMaQuanLy());
    A.DanhSachQuanLy.Themcuoi(NguoiQuanLy);
    for (int I=0; I<N.KichThuoc(); ++I) A.NhanSu->Them(N.Lay(I));
    A.Lich.CacCa.ThemCuoi(C);
    for (int I=0; I<R.SoPhanCong(); ++I) A.Lich.PhanCong.ThemCuoi(R.LayPhanCong(I));
    AdminFileManager::Luu(Tep,A); auto AD=AdminFileManager::Doc(Tep);
    assert(AD.Lich.PhanCong[0].LayTrangThai()==AssignmentStatus::DaHuy);
    assert(AD.Lich.PhanCong[2].LayTrangThai()==AssignmentStatus::DaXacNhan);
    assert(AD.Lich.PhanCong[0].LayMaQuanLyXacNhan()=="QL01");
    assert(AD.Lich.PhanCong[2].LayMaQuanLyXacNhan()=="QL02");
    assert(AD.TimQuanLy("QL02") && AD.TimQuanLy("QL02")->LayHoTen()=="Nguyễn, \"Bình\"");
    const auto TepCsv=(ThuMuc/"lich.csv").string();
    AdminFileManager::Luu(TepCsv,A);
    auto Csv=AdminFileManager::Doc(TepCsv);
    assert(Csv.Lich.PhanCong[0].LayMaQuanLyXacNhan()=="QL01");
    assert(Csv.Lich.PhanCong[2].LayMaQuanLyXacNhan()=="QL02");
    assert(Csv.TimQuanLy("QL02") && Csv.TimQuanLy("QL02")->LayHoTen()=="Nguyễn, \"Bình\"");
    A.DanhSachQuanLy.Cuoi().CapNhatThongTinCaNhan("", Gender::ChuaXacDinh);
    PhaiLoi([&] { AdminFileManager::Luu(TepCsv, A); });

    Patient BenhNhan("BN","Nguoi benh"); BenhNhan.DatNhomTuoiDuKien(NhomTuoi::Tu13Den64);
    Visit V("V","BN",Tuan,"Dau dau");
    V.PhanCongBacSi("B1"); assert(V.SoLanBacSiThamGiaKham()==0);
    V.DanhGia(BenhNhan,VitalSigns(80,120,18,98,15),Tuan,"D1");
    V.BatDauKham(DoctorParticipation("B1",Tuan+60));
    V.GhiNhanBacSiThamGiaKham(DoctorParticipation("B2",Tuan+120,DoctorRole::ThayThe,"B1"));
    assert(V.LayThamGiaTai(1).LayVaiTro()==DoctorRole::ThayThe && V.LayThamGiaTai(1).LayMaBacSiDuocThay()=="B1");
    PhaiLoi([&] { V.GhiNhanBacSiThamGiaKham(DoctorParticipation("B3",Tuan+100)); });
    PhaiLoi([&] { V.GhiNhanBacSiThamGiaKham(DoctorParticipation("B3",Tuan+180,DoctorRole::ThayThe,"KhongCo")); });
    PhaiLoi([&] { DoctorParticipation("B1",Tuan,DoctorRole::ThayThe,"B1"); });
    std::filesystem::remove_all(ThuMuc);
}
