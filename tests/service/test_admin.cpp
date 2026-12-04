#include "model/BacSi.h"
#include "model/DieuDuong.h"
#include "repository/AdminFileManager.h"
#include "service/FatigueService.h"
#include "service/SchedulerService.h"
#include "util/My_stdexcept.h"
#include <cassert>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <limits>
#include <chrono>
#include <ctime>
#include <sstream>
#include <string>

template<class F> void PhaiLoi(F Ham) {
    bool Loi = false;
    try { Ham(); } catch (const My_stdexcept&) { Loi = true; }
    assert(Loi);
}

static void ThemDongDuPhongCu(const std::filesystem::path& Tep, const std::string& DongCu) {
    std::ifstream Vao(Tep);
    std::ostringstream NoiDung;
    std::string Dong;
    while (std::getline(Vao, Dong) && Dong != "END") {
        assert(Dong.compare(0, 3, "DP,") != 0 && Dong.compare(0, 3, "DP ") != 0);
        NoiDung << Dong << '\n';
    }
    assert(Dong == "END");
    Vao.close();
    std::ofstream Ra(Tep, std::ios::binary);
    Ra << NoiDung.str() << DongCu << "\nEND\n";
    assert(Ra);
}

static void KiemTraDuBaoMetMoi() {
    const BacSi Bac("B1", "An", CapBac::BacSiChinh, 5, "Cấp cứu", 30.0);
    Schedule Lich;
    // Thêm ca thứ Hai trước để kiểm tra dự báo sắp ca theo thời gian.
    const Shift ThuHai("T2", 7*1440+420, 7*1440+900, 1, 0, true);
    const Shift ChuNhat("CN", 6*1440+420, 6*1440+900, 1, 0, true);
    Lich.CacCa.ThemCuoi(ThuHai);
    Lich.CacCa.ThemCuoi(ChuNhat);
    Lich.PhanCong.ThemCuoi({"B1", "T2", AssignmentRole::TruongCa});
    Lich.PhanCong.ThemCuoi({"B1", "CN", AssignmentRole::TruongCa});
    const auto BatDauTuan = ThuHai.LayBatDau() - 7*3600;
    const auto SauCa = ThuHai.LayKetThuc();
    const auto TruocCa = FatigueService::DuBaoTrongKhoang(Bac, Lich, ThuHai.LayBatDau(), ThuHai.LayBatDau());
    assert(TruocCa.CuoiKhoang == 32.0); // 30 + 10 điểm ca Chủ nhật - 8 điểm cho 16 giờ nghỉ.
    const auto GiuaCa = ThuHai.LayBatDau() + 4*3600;
    assert(FatigueService::DuBaoTrongKhoang(Bac, Lich, GiuaCa, GiuaCa).CuoiKhoang == 32.0);
    const auto DuBao = FatigueService::DuBaoTrongKhoang(Bac, Lich, BatDauTuan, SauCa + 90*60);
    assert(DuBao.CaoNhat == 40.0 && DuBao.CuoiKhoang == 39.25);
    assert(FatigueService::DuBaoTrongKhoang(Bac, Lich, BatDauTuan, SauCa + 100*3600).CuoiKhoang == 0.0);
    // Ca thứ Hai còn dự kiến nên khoảng nghỉ từ Chủ nhật tiếp tục được tính.
    Lich.PhanCong[1].XacNhan();
    assert(FatigueService::TinhDiemHienTai(Bac, Lich, GiuaCa) == 30.0);
    Lich.PhanCong[0].XacNhan();
    assert(FatigueService::TinhDiemHienTai(Bac, Lich, GiuaCa) == 32.0);
    assert(FatigueService::TinhDiemHienTai(Bac, Lich, SauCa) == 40.0);
    assert(FatigueService::TinhDiemHienTai(Bac, Lich, SauCa + 90*60) == 39.25);
    Lich.PhanCong[0].Huy("Đổi lịch");
    assert(FatigueService::TinhDiemHienTai(Bac, Lich, SauCa) == 28.0);
    assert(FatigueService::DuBaoTrongKhoang(Bac, Lich, BatDauTuan, SauCa).CuoiKhoang == 28.0);
    assert(Bac.LayDiemMetMoi() == 30.0);
}

int main() {
    KiemTraDuBaoMetMoi();
    Schedule LichCu;
    LichCu.CacCa.ThemCuoi({"T3-SANG", 1860, 2340, 1, 0, true});
    LichCu.CacCa.ThemCuoi({"CA-001", 420, 900, 1, 0, true});
    LichCu.PhanCong.ThemCuoi({"PC1", "B1", "T3-SANG", AssignmentRole::TruongCa});
    LichCu.PhanCong[0].Huy("Ly do");
    assert(AdminFileManager::ChuyenMaCaCu(LichCu));
    assert(LichCu.CacCa[0].LayMaCaTruc()=="CA-002");
    assert(LichCu.PhanCong[0].MaCa=="CA-002");
    assert(LichCu.PhanCong[0].LayTrangThai()==AssignmentStatus::DaHuy);
    assert(!AdminFileManager::ChuyenMaCaCu(LichCu));
    PhaiLoi([] { BacSi N("B", "B", CapBac::DieuDuongTre, 1, "Noi"); });
    PhaiLoi([] { DieuDuong N("D", "D", CapBac::DieuDuongTre, -1); });
    PhaiLoi([] { DieuDuong N("D", "D", CapBac::DieuDuongTre, 0, std::numeric_limits<double>::quiet_NaN()); });
    AdminData D;
    BacSi B("B1", "Bác sĩ \"An\"; Nguyễn", CapBac::BacSiChinh, 8, "Cấp cứu");
    D.NhanSu->Them(B);
    D.NhanSu->Them(BacSi("B2", "Binh", CapBac::BacSiChinh, 7, "Cấp cứu"));
    D.NhanSu->Them(DieuDuong("D1", "Lan", CapBac::DieuDuongChinh, 4));
    D.NhanSu->Them(DieuDuong("D2", "Mai", CapBac::DieuDuongTre, 0));
    PhaiLoi([&] { D.NhanSu->Them(B); });
    assert(D.NhanSu->Tim("B1")->CoTheLamTruongCa());
    assert(!D.NhanSu->Tim("D1")->CoTheLamTruongCa());
    assert(D.NhanSu->Tim("khong-co") == nullptr);
    StaffRegistry Sua;
    Sua.Them(B);
    Sua.CapNhat(BacSi("B1","Ten moi",CapBac::TruongKhoa,10,"Noi"));
    assert(Sua.Tim("B1")->LayHoTen()=="Ten moi" && Sua.KichThuoc()==1);
    assert(Sua.Xoa("B1") && !Sua.Xoa("B1") && !Sua.Tim("B1"));
    Vector<Shift> Ca;
    Ca.ThemCuoi({"Sang", 7*60, 15*60, 1, 1, true});
    Ca.ThemCuoi({"Dem", 22*60, 30*60, 1, 1, true});
    auto KQ = SchedulerService::LapLich(*D.NhanSu, Ca);
    assert(KQ.TrangThai == ScheduleStatus::ThanhCong);
    assert(SchedulerService::LichHopLe(*D.NhanSu, KQ.Lich));
    D.Lich = KQ.Lich;
    assert(D.Lich.PhanCong.KichThuoc() == 4);
    const double Diem = FatigueService::TinhDiem(B, D.Lich);
    assert(Diem == FatigueService::TinhDiem(B, D.Lich));
    assert(B.LayDiemMetMoiNen() == 0);
    auto Het = SchedulerService::LapLich(*D.NhanSu, Ca, {}, 1);
    assert(Het.TrangThai == ScheduleStatus::HetLuotTim && Het.Lich.PhanCong.Rong());
    StaffRegistry Thieu;
    Thieu.Them(B);
    assert(SchedulerService::LapLich(Thieu, Ca).TrangThai == ScheduleStatus::KhongCoLich);
    Schedule Mot;
    Mot.CacCa.ThemCuoi({"Dem", 22*60, 30*60, 1, 0, true});
    Mot.PhanCong.ThemCuoi({"B1", "Dem", AssignmentRole::TruongCa});
    Shift SatMoc{"Sau", 54*60, 62*60, 1, 0, true};
    assert(SchedulerService::CoThePhanCong(B, SatMoc, AssignmentRole::TruongCa, Mot, {}));
    SatMoc=Shift("Sau",54*60-1,62*60,1,0,true);
    assert(!SchedulerService::CoThePhanCong(B, SatMoc, AssignmentRole::TruongCa, Mot, {}));
    Shift Trung{"Trung", 23*60, 25*60, 1, 0, true};
    assert(!SchedulerService::CoThePhanCong(B, Trung, AssignmentRole::TruongCa, Mot, {}));
    SchedulerRules L; L.GioToiDaTuan = 15;
    assert(!SchedulerService::CoThePhanCong(B, Shift{"Sau",54*60,62*60,1,0,true}, AssignmentRole::TruongCa, Mot, L));
    L = {}; L.DiemMetMoiToiDa = 19;
    assert(!SchedulerService::CoThePhanCong(B, Shift{"Sau",54*60,62*60,1,0,true}, AssignmentRole::TruongCa, Mot, L));
    auto Thay = SchedulerService::TimNguoiThay(*D.NhanSu, Mot, 0);
    assert(Thay.KichThuoc() == 1 && Thay[0] == "B2");
    Schedule Sai = D.Lich; Sai.PhanCong.ThemCuoi(Sai.PhanCong[0]);
    assert(!SchedulerService::LichHopLe(*D.NhanSu, Sai));
    PhaiLoi([&] { Vector<Shift> C; C.ThemCuoi({"X",0,1,1,0,true}); C.ThemCuoi(C[0]); SchedulerService::LapLich(*D.NhanSu,C); });

    StaffRegistry N;
    N.Them(BacSi("CH", "Chinh", CapBac::BacSiChinh, 5, "Noi"));
    N.Them(BacSi("NT", "Noi tru", CapBac::BacSiNoiTru, 1, "Noi"));
    Vector<Shift> C;
    C.ThemCuoi({"A",420,900,1,0,false}); C.ThemCuoi({"B",420,900,1,0,true});
    auto Lui = SchedulerService::LapLich(N,C);
    assert(Lui.TrangThai == ScheduleStatus::ThanhCong && Lui.Lich.PhanCong[0].MaNhanVien == "NT");
    assert(Lui.SoLuotThu > 2);
    const auto ThuMuc = std::filesystem::temp_directory_path() / ("pbl2-admin-test-" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    std::filesystem::create_directory(ThuMuc);
    const auto Tep = (ThuMuc / "du-lieu.txt").string();
    AdminFileManager::Luu(Tep,D);
    AdminFileManager::Luu(Tep,D);
    ThemDongDuPhongCu(Tep, "DP \"B2\"");
    auto Doc = AdminFileManager::Doc(Tep);
    assert(Doc.NhanSu->KichThuoc() == 4 && Doc.NhanSu->Tim("B1")->LayHoTen() == B.LayHoTen());
    assert(SchedulerService::LichHopLe(*Doc.NhanSu, Doc.Lich));
    assert(Doc.Lich.PhanCong.KichThuoc() == 4);

    const auto TepCsv = (ThuMuc / "nhan-su-lich.csv").string();
    AdminFileManager::Luu(TepCsv,D);
    { std::ifstream Vao(TepCsv); std::string Dau; std::getline(Vao,Dau);
      assert(Dau == "PBL2_ADMIN_CSV,2,2026-11-02"); }
    ThemDongDuPhongCu(TepCsv, "DP,B2");
    auto Csv = AdminFileManager::Doc(TepCsv);
    assert(Csv.NhanSu->KichThuoc()==4 && Csv.Lich.PhanCong.KichThuoc()==4);
    Csv.NhanSu->CapNhat(BacSi("B1","Nguyễn, \"An\"",CapBac::BacSiChinh,8,"Cấp cứu"));
    AdminFileManager::Luu(TepCsv,Csv);
    assert(AdminFileManager::Doc(TepCsv).NhanSu->Tim("B1")->LayHoTen()=="Nguyễn, \"An\"");
    const auto TenThuMuc = ThuMuc.u8string();
    assert(!AdminFileManager::CoBoCsv(TenThuMuc));
    AdminFileManager::LuuBoCsv(TenThuMuc, Csv);
    ThemDongDuPhongCu(ThuMuc / "trang-thai-nhan-su.csv", "DP,B2");
    auto BoTach = AdminFileManager::DocBoCsv(TenThuMuc);
    assert(BoTach.NhanSu->KichThuoc() == 4);
    assert(BoTach.NhanSu->Tim("B1")->LayHoTen() == "Nguyễn, \"An\"");
    assert(BoTach.Lich.PhanCong.KichThuoc() == Csv.Lich.PhanCong.KichThuoc());
    const auto LichCsv = ThuMuc / "lich-truc.csv";
    std::filesystem::remove(LichCsv);
    assert(AdminFileManager::CoBoCsv(TenThuMuc));
    PhaiLoi([&] { AdminFileManager::DocBoCsv(TenThuMuc); });

    // Cản lần thay file thứ ba để tạo đúng trạng thái của một lần ghi dở.
    std::filesystem::create_directory(LichCsv);
    BoTach.DanhSachQuanLy.ThemCuoi(QuanLy("QL02", "Bình"));
    BoTach.Lich.PhanCong[0].XacNhan("QL02");
    PhaiLoi([&] { AdminFileManager::LuuBoCsv(TenThuMuc, BoTach); });
    std::filesystem::remove(LichCsv);
    const auto PhucHoi = AdminFileManager::DocBoCsv(TenThuMuc);
    assert(PhucHoi.TimQuanLy("QL02"));
    assert(PhucHoi.Lich.PhanCong[0].LayMaQuanLyXacNhan() == "QL02");
    assert(!std::filesystem::exists(ThuMuc / ".pbl2-nhan-su-lich" / "pending.csv"));
    const auto HongCsv = (ThuMuc / "hong.csv").string();
    for (const auto* NoiDung : {
        "PBL2_ADMIN_CSV,99,2026-11-02\nEND\n",
        "PBL2_ADMIN_CSV,1,2026-11-02\n",
        "PBL2_ADMIN_CSV,2,2026-11-02\nQL,QL02,Bình\nQL,QL02,An\nEND\n",
        "PBL2_ADMIN_CSV,2,2026-11-02\nEND\n",
        "PBL2_ADMIN_CSV,1,2026-11-02\nPC,thieu-cot\nEND\n",
        "PBL2_ADMIN_CSV,1,2026-11-02\nCA,C1,\"100 200\",300,1,1,1\nEND\n",
        "PBL2_ADMIN_CSV,1,2026-11-02\nEND\nDP,B1\n"}) {
        { std::ofstream Ra(HongCsv); Ra << NoiDung; }
        PhaiLoi([&] { AdminFileManager::Doc(HongCsv); });
    }
    D.TuanBatDau = "2026-11-03";
    PhaiLoi([&] { AdminFileManager::Luu(Tep,D); });
    assert(AdminFileManager::Doc(Tep).TuanBatDau == "2026-11-02");
    const auto Hong = (ThuMuc / "hong.txt").string();
    { std::ofstream F(Hong); F << "PBL2_ADMIN 1 2026-11-02\nCA \"X\" 420 900 1 0 1\nEND\n"; }
    PhaiLoi([&] { AdminFileManager::Doc(Hong); });
    { std::ofstream F(Hong); F << "PBL2_ADMIN 1 2026-11-02\n"; }
    PhaiLoi([&] { AdminFileManager::Doc(Hong); });
    { std::ofstream F(Hong); F << "PBL2_ADMIN 99 2026-11-02\nEND\n"; }
    PhaiLoi([&] { AdminFileManager::Doc(Hong); });
    std::filesystem::remove_all(ThuMuc);
}
