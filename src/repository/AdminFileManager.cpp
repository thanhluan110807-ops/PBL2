
#include "model/BacSi.h"
#include "model/DieuDuong.h"
#include "repository/AdminFileManager.h"
#include "repository/StaffFileManager.h"
#include "repository/ScheduleFileManager.h"
#include "service/SchedulerService.h"
#include "model/Date.h"
#include "model/QuanLy.h"
#include "model/Shift.h"
#include "util/My_stdexcept.h"
#include "util/CsvFile.h"
#include "dsa/HashTable.h"
#include "dsa/Vector.h"
#include "repository/ScheduleRegistry.h"
#include <ctime>
#include <fstream>
#include <ostream>
#include <sstream>
#include <iomanip>
#include <map>
#include <utility>
#include <filesystem>
#include <chrono>
#include <string>
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

std::string AdminFileManager::TaoMaCa(const Schedule& Lich) {
    for (int So = 1; ; ++So) {
        std::ostringstream Ma;
        Ma << "CA-" << std::setw(3) << std::setfill('0') << So;
        bool DaDung = false;
        for (int I = 0; I < Lich.CacCa.KichThuoc(); ++I)
            if (Lich.CacCa[I].LayMaCaTruc() == Ma.str()) DaDung = true;
        if (!DaDung) return Ma.str();
    }
}

bool AdminFileManager::ChuyenMaCaCu(Schedule& Lich) {
    bool DaDoi = false;
    for (int I = 0; I < Lich.CacCa.KichThuoc(); ++I) {
        const Shift Ca = Lich.CacCa[I];
        const std::string MaCu = Ca.LayMaCaTruc();
        // Chỉ chuyển mã mẫu cũ, không đổi mã tùy chỉnh của người dùng.
        if (MaCu.size() < 5 || MaCu[0] != 'T' || MaCu[1] < '2' || MaCu[1] > '8' ||
            (MaCu.substr(2) != "-SANG" && MaCu.substr(2) != "-DEM")) continue;
        const std::string MaMoi = TaoMaCa(Lich);
        Lich.CacCa[I] = Shift::TuThoiDiem(MaMoi, Ca.LayBatDau(), Ca.LayKetThuc(), Ca.SoBacSi, Ca.SoDieuDuong, Ca.CanTruongCa);
        for (int J = 0; J < Lich.PhanCong.KichThuoc(); ++J)
            if (Lich.PhanCong[J].MaCa == MaCu) Lich.PhanCong[J].MaCa = MaMoi;
        DaDoi = true;
    }
    return DaDoi;
}

namespace {
void Loi(const char* NoiDung) { throw My_stdexcept(My_stdexcept::LoaiLoi::LoiThucThi, NoiDung); }
void HetDong(std::istringstream& Dong) {
    Dong >> std::ws;
    if (!Dong.eof()) Loi("Du lieu thua cuoi dong");
}
bool TuanHopLe(const std::string& Tuan) {
    if (Tuan.size() != 10 || Tuan[4] != '-' || Tuan[7] != '-') return false;
    for (int I = 0; I < 10; ++I) if (I != 4 && I != 7 && (Tuan[I] < '0' || Tuan[I] > '9')) return false;
    const int Nam = std::stoi(Tuan.substr(0, 4)), Thang = std::stoi(Tuan.substr(5, 2)), Ngay = std::stoi(Tuan.substr(8, 2));
    if (!Date{Ngay, Thang, Nam}.HopLe()) return false;

    const int Bu[] = {0,3,2,5,0,3,5,1,4,6,2,4};
    const int Y = Nam - (Thang < 3 ? 1 : 0);
    return (Y + Y/4 - Y/100 + Y/400 + Bu[Thang-1] + Ngay) % 7 == 1;
}
void KiemTraChuoi(const std::string& S) {
    if (S.size() > 1000 || S.find_first_of("\r\n") != std::string::npos || S.find('\0') != std::string::npos)
        Loi("Chuoi qua dai hoac chua ky tu khong ho tro");
}
std::time_t DauTuan(const Shift& Ca) {
    return Ca.LayBatDau() - Ca.LayPhutBatDau() * 60;
}
bool CoNhieuTuan(const Schedule& Lich) {
    for (int I = 1; I < Lich.CacCa.KichThuoc(); ++I)
        if (DauTuan(Lich.CacCa[I]) != DauTuan(Lich.CacCa[0])) return true;
    return false;
}
void KiemTra(const AdminData& D) {
    if (!D.NhanSu || D.NhanSu->KichThuoc() > 100 || !TuanHopLe(D.TuanBatDau)) Loi("Nhan su hoac ngay thu Hai khong hop le");
    if (D.DanhSachQuanLy.Rong() || D.DanhSachQuanLy.KichThuoc() > 100)
        Loi("Can tu 1 den 100 quan ly");
    for (int I = 0; I < D.DanhSachQuanLy.KichThuoc(); ++I) {
        const auto& Nguoi = D.DanhSachQuanLy[I];
        if (!QuanLy::MaHopLe(Nguoi.LayMaQuanLy()) || D.TimQuanLy(Nguoi.LayMaQuanLy()) != &Nguoi)
            Loi("Ma quan ly khong hop le hoac trung ma");
        KiemTraChuoi(Nguoi.LayMaQuanLy()); KiemTraChuoi(Nguoi.LayHoTen());
    }
    AdminFileManager::KiemTraLich(D.Lich, *D.NhanSu);
    for (int I = 0; I < D.NhanSu->KichThuoc(); ++I) {
        const auto& NV = D.NhanSu->Lay(I);
        KiemTraChuoi(NV.LayMaDinhDanh()); KiemTraChuoi(NV.LayHoTen());
        if (NV.LayLoaiNhanVien() == StaffType::BacSi) KiemTraChuoi(static_cast<const BacSi&>(NV).LayChuyenKhoa());
    }
    for (int I = 0; I < D.Lich.CacCa.KichThuoc(); ++I) KiemTraChuoi(D.Lich.CacCa[I].LayMaCaTruc());
    D.DuPhong.Duyet([&](const std::string& Ma) { if (!D.NhanSu->Tim(Ma)) Loi("Ma du phong khong ton tai"); });
}

void DoiMaCaChuNhat(Schedule& Lich) {
    const auto CoMaCa = [&](const std::string& Ma) {
        for (int I = 0; I < Lich.CacCa.KichThuoc(); ++I)
            if (Lich.CacCa[I].LayMaCaTruc() == Ma) return true;
        return false;
    };
    for (int I = 0; I < Lich.CacCa.KichThuoc(); ++I) {
        auto& Ca = Lich.CacCa[I];
        const auto MaCu = Ca.LayMaCaTruc();
        // Mã T8 của bộ mẫu cũ chỉ đổi khi ca bắt đầu vào Chủ nhật.
        if ((MaCu != "T8-SANG" && MaCu != "T8-DEM") || Ca.LayPhutBatDau() / 1440 != 6) continue;
        const std::string MaGoc = "CN" + MaCu.substr(2);
        std::string MaMoi = MaGoc;
        for (int So = 2; CoMaCa(MaMoi); ++So)
            MaMoi = MaGoc + "-" + std::to_string(So);
        Ca = Shift::TuThoiDiem(MaMoi, Ca.LayBatDau(), Ca.LayKetThuc(), Ca.SoBacSi, Ca.SoDieuDuong, Ca.CanTruongCa);
        // Giữ nguyên bản ghi phân công, chỉ chuyển tham chiếu sang mã mới.
        for (int J = 0; J < Lich.PhanCong.KichThuoc(); ++J)
            if (Lich.PhanCong[J].MaCa == MaCu) Lich.PhanCong[J].MaCa = MaMoi;
    }
}

bool LaTepCsv(const std::string& DuongDan) {
    return std::filesystem::path(DuongDan).extension() == ".csv";
}


bool LaCotChuoi(const std::string& Loai, int Cot) {
    if (Loai == "NV") return Cot == 2 || Cot == 3 || Cot == 7;
    if (Loai == "QL") return true;
    if (Loai == "CA" || Loai == "DP") return Cot == 1;
    return Loai == "PC" && (Cot == 1 || Cot == 2 || Cot == 3 || Cot == 7 || Cot == 8);
}

std::string ChuyenDongCsv(const Vector<std::string>& CacO, int PhienBan) {
    if (CacO.KichThuoc() == 1 && CacO[0].empty()) return "";
    const auto& Loai = CacO[0];
    if (PhienBan == 0) {
        if (Loai != "PBL2_ADMIN_CSV" || CacO.KichThuoc() != 3 ||
            (CacO[1] != "1" && CacO[1] != "2" && CacO[1] != "3") || !TuanHopLe(CacO[2]))
            Loi("Tieu de CSV nhan su/lich khong hop le");
        return std::string(CacO[1] == "1" ? "PBL2_ADMIN 4 " : CacO[1] == "2" ? "PBL2_ADMIN 5 " : "PBL2_ADMIN 6 ") + CacO[2];
    }
    const int SoCot = Loai == "NV" ? 27 : Loai == "CA" ? 7 : Loai == "PC" ? (PhienBan >= 5 ? 9 : 8) :
                      Loai == "QL" && PhienBan >= 5 ? 3 : Loai == "DP" ? 2 : Loai == "END" ? 1 : 0;
    if (!SoCot || CacO.KichThuoc() != SoCot) Loi("Loai dong hoac so cot CSV nhan su/lich sai");
    std::ostringstream Dong; Dong << Loai;
    for (int I = 1; I < SoCot; ++I) {
        KiemTraChuoi(CacO[I]);
        Dong << ' ';
        if (LaCotChuoi(Loai,I)) Dong << std::quoted(CacO[I]);
        else {

            if (CacO[I].empty() || CacO[I].find_first_not_of("0123456789+-.eE") != std::string::npos)
                Loi("Cot so CSV nhan su/lich khong hop le");
            Dong << CacO[I];
        }
    }
    return Dong.str();
}

void GhiCsv(std::ostream& Tep, const std::string& NoiDung) {
    std::istringstream CacDong(NoiDung);
    std::string Dong;
    while (std::getline(CacDong,Dong)) {
        std::istringstream CacTu(Dong);
        Vector<std::string> CacO;
        std::string Tu;

        while (CacTu >> std::quoted(Tu)) CacO.ThemCuoi(Tu);
        if (CacO[0] == "PBL2_ADMIN") { CacO[0] = "PBL2_ADMIN_CSV"; CacO[1] = CacO[1] == "6" ? "3" : "2"; }
        CsvFile::GhiBanGhi(Tep,CacO);
    }
}
}

AdminData::AdminData() {

    DanhSachQuanLy.ThemCuoi(QuanLy("QL01", "Quản lý mẫu"));
}

const QuanLy* AdminData::TimQuanLy(const std::string& Ma) const {
    for (int I = 0; I < DanhSachQuanLy.KichThuoc(); ++I)
        if (DanhSachQuanLy[I].LayMaQuanLy() == Ma) return &DanhSachQuanLy[I];
    return nullptr;
}

void AdminFileManager::KiemTraLich(const Schedule& Lich, const StaffRegistry& NhanSu) {
    std::map<std::time_t, ScheduleRegistry> CacTuan;
    std::map<std::string, const Shift*> CacCa;
    std::map<std::pair<std::string, std::time_t>, const Shift*> CaTheoNhanVien;
    HashTable<std::string, bool> MaPhanCong;
    for (int I = 0; I < Lich.CacCa.KichThuoc(); ++I) {
        const auto& Ca = Lich.CacCa[I];
        if (!Ca.HopLe() || !CacCa.emplace(Ca.LayMaCaTruc(), &Ca).second)
            Loi("Ca khong hop le hoac trung ma");
        CacTuan[DauTuan(Ca)].ThemCaTruc(Ca);
    }
    for (int I = 0; I < Lich.PhanCong.KichThuoc(); ++I) {
        const auto& PhanCong = Lich.PhanCong[I];
        const auto ViTri = CacCa.find(PhanCong.MaCa);
        if (ViTri == CacCa.end() || MaPhanCong.Timkiem(PhanCong.LayMaPhanCong()))
            Loi("Phan cong thieu ca hoac trung ma");
        MaPhanCong.Them(PhanCong.LayMaPhanCong(), true);
        const auto* Ca = ViTri->second;
        CacTuan.at(DauTuan(*Ca)).ThemPhanCong(PhanCong, NhanSu);
        if (PhanCong.DangHieuLuc() &&
            !CaTheoNhanVien.emplace(std::make_pair(PhanCong.MaNhanVien, Ca->LayBatDau()), Ca).second)
            Loi("Nhan vien co hai ca cung gio bat dau");
    }

    // Registry kiểm tra trong từng tuần. Ở ranh giới tuần vẫn phải đủ giờ nghỉ.
    const SchedulerRules Luat;
    auto Truoc = CaTheoNhanVien.end();
    for (auto Sau = CaTheoNhanVien.begin(); Sau != CaTheoNhanVien.end(); ++Sau) {
        if (Truoc != CaTheoNhanVien.end() && Truoc->first.first == Sau->first.first &&
            DauTuan(*Truoc->second) != DauTuan(*Sau->second)) {
            if (!SchedulerService::DuGioNghi(*Truoc->second, *Sau->second, Luat))
                Loi("Nhan vien khong du gio nghi giua hai tuan");
        }
        Truoc = Sau;
    }
}

void AdminFileManager::Luu(const std::string& DuongDan, const AdminData& D) {
    KiemTra(D);
    const std::filesystem::path Dich(DuongDan);

    const auto Tam = Dich.string() + ".tmp-" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count());
    try {
        std::ofstream Tep(Tam, std::ios::binary | std::ios::trunc);
        if (!Tep) Loi("Khong tao duoc file tam");
        std::ostringstream NoiDung;
        NoiDung << "PBL2_ADMIN " << (CoNhieuTuan(D.Lich) ? 6 : 5) << ' ' << D.TuanBatDau << '\n' << std::setprecision(17);
        for (int I = 0; I < D.DanhSachQuanLy.KichThuoc(); ++I) {
            const auto& Nguoi = D.DanhSachQuanLy[I];
            NoiDung << "QL " << std::quoted(Nguoi.LayMaQuanLy()) << ' ' << std::quoted(Nguoi.LayHoTen()) << '\n';
        }
        for (int I = 0; I < D.NhanSu->KichThuoc(); ++I) StaffFileManager::GhiDong(NoiDung,D.NhanSu->Lay(I));
        for (int I=0; I<D.Lich.CacCa.KichThuoc(); ++I) ScheduleFileManager::GhiCa(NoiDung,D.Lich.CacCa[I]);
        for (int I=0; I<D.Lich.PhanCong.KichThuoc(); ++I) ScheduleFileManager::GhiPhanCong(NoiDung,D.Lich.PhanCong[I]);
        D.DuPhong.Duyet([&](const std::string& Ma) { NoiDung << "DP " << std::quoted(Ma) << '\n'; });
        NoiDung << "END\n";
        if (!NoiDung) Loi("Khong tao duoc day du ban chup de luu");
        if (LaTepCsv(DuongDan)) GhiCsv(Tep,NoiDung.str());
        else Tep << NoiDung.str();
        Tep.flush();
        if (!Tep) Loi("Khong ghi duoc day du du lieu");
        Tep.close();
        if (Tep.fail()) Loi("Khong dong duoc file");
#ifdef _WIN32

        if (!MoveFileExW(std::filesystem::path(Tam).c_str(), Dich.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH))
            Loi("Khong thay the duoc file dich; file goc duoc giu nguyen");
#else
        std::error_code EC;
        std::filesystem::rename(Tam, Dich, EC);
        if (EC) Loi("Khong thay the duoc file dich; file goc duoc giu nguyen");
#endif
    } catch (...) { std::error_code EC; std::filesystem::remove(Tam, EC); throw; }
}
AdminData AdminFileManager::Doc(const std::string& DuongDan) {
    int DongHienTai=1;
    try {
    std::ifstream Tep(DuongDan, std::ios::binary);
    if (!Tep) Loi("Khong mo duoc file");
    const bool Csv = LaTepCsv(DuongDan);
    int DongCsv = 1;
    CsvFile::BoQuaBom(Tep);
    AdminData D;
    std::string Dong, Loai;
    int PhienBan = 0;
    auto DocDong = [&] {
        if (!Csv) return static_cast<bool>(std::getline(Tep,Dong));
        Vector<std::string> CacO;
        if (!CsvFile::DocBanGhi(Tep,CacO,DongCsv,DongHienTai)) return false;
        Dong = ChuyenDongCsv(CacO,PhienBan);
        return true;
    };
    if (!DocDong() || Dong.size()>8192) Loi("File rong");
    std::istringstream Dau(Dong);
    if (!(Dau >> Loai >> PhienBan >> D.TuanBatDau) || Loai != "PBL2_ADMIN" || PhienBan < 1 || PhienBan > 6)
        Loi("Sai dinh dang hoac phien ban");
    HetDong(Dau);
    if (PhienBan >= 5) D.DanhSachQuanLy.XoaHet();
    bool DaKetThuc = false;
    int SoDong = 0;
    while (DocDong()) {
        if (!Csv) ++DongHienTai;

        if ((PhienBan < 6 && ++SoDong > (PhienBan == 5 ? 900 : 800)) || Dong.size() > (PhienBan >= 5 ? 12000u : 8192u))
            Loi("File vuot gioi han");
        if (!Dong.empty() && Dong.back() == '\r') Dong.pop_back();
        if (Dong.empty()) continue;
        std::istringstream S(Dong); if (!(S >> Loai)) continue;
        if (DaKetThuc) Loi("Du lieu sau END");
        if (Loai == "NV") {
            StaffFileManager::DocDong(S,*D.NhanSu,PhienBan>=4?3:PhienBan);
        } else if (Loai == "QL" && PhienBan >= 5) {
            std::string Ma, Ten;
            if (!(S >> std::quoted(Ma) >> std::quoted(Ten)) || D.TimQuanLy(Ma) || D.DanhSachQuanLy.KichThuoc() >= 100)
                Loi("Dong quan ly khong hop le, trung ma hoac qua 100 quan ly");
            D.DanhSachQuanLy.ThemCuoi(QuanLy(Ma,Ten));
        } else if (Loai == "CA" && PhienBan>=4) {
            if (PhienBan < 6 && D.Lich.CacCa.KichThuoc()>=32) Loi("Qua 32 ca");
            D.Lich.CacCa.ThemCuoi(ScheduleFileManager::DocCa(S));
            continue;
        } else if (Loai == "PC" && PhienBan>=4) {
            if (PhienBan < 6 && D.Lich.PhanCong.KichThuoc()>=512) Loi("Qua 512 phan cong");
            D.Lich.PhanCong.ThemCuoi(ScheduleFileManager::DocPhanCong(S,PhienBan>=5));
            continue;
        } else if (Loai == "CA") {
            Shift C; int Truong, Dau, Cuoi, BS, DD; std::string Ma;
            if (!(S >> std::quoted(Ma) >> Dau >> Cuoi >> BS >> DD >> Truong) || Truong < 0 || Truong > 1)
                Loi("Dong ca khong hop le");
            C = Shift(Ma,Dau,Cuoi,BS,DD,Truong == 1);
            if (D.Lich.CacCa.KichThuoc() >= 32) Loi("Toi da 32 ca");
            D.Lich.CacCa.ThemCuoi(C);
        } else if (Loai == "PC") {
            ShiftAssignment P; int VaiTro;
            if (!(S >> std::quoted(P.MaNhanVien) >> std::quoted(P.MaCa) >> VaiTro) || VaiTro < 0 || VaiTro > 2) Loi("Dong phan cong khong hop le");
            P = ShiftAssignment(P.MaNhanVien,P.MaCa,static_cast<AssignmentRole>(VaiTro));
            if (D.Lich.PhanCong.KichThuoc() >= 128) Loi("Toi da 128 phan cong");
            D.Lich.PhanCong.ThemCuoi(P);
        } else if (Loai == "DP") {
            std::string Ma;
            if (!(S >> std::quoted(Ma)) || !D.DuPhong.Them(Ma)) Loi("Dong du phong khong hop le hoac trung ma");
        } else if (Loai == "END") DaKetThuc = true;
        else Loi("Loai dong khong duoc ho tro");
        HetDong(S);
    }
    if (Tep.bad() || !DaKetThuc) Loi("File doc loi hoac bi cat ngang");
    if (PhienBan<4 && !SchedulerService::LichHopLe(*D.NhanSu,D.Lich)) Loi("Lich cu khong day du hoac sai rang buoc");
    if (PhienBan<4) {

        if (!TuanHopLe(D.TuanBatDau)) Loi("Ngay tuan cu khong hop le");
        const int Nam=std::stoi(D.TuanBatDau.substr(0,4));
        const int Thang=std::stoi(D.TuanBatDau.substr(5,2)), Ngay=std::stoi(D.TuanBatDau.substr(8,2));
        if (!TuanHopLe(D.TuanBatDau) || Nam<1970) Loi("Ngay tuan cu khong hop le");
        long long SoNgay=0;
        for (int Y=1970; Y<Nam; ++Y) SoNgay+=(Y%4==0 && (Y%100!=0 || Y%400==0))?366:365;
        const int NgayThang[]={31,28,31,30,31,30,31,31,30,31,30,31};
        for (int M=1; M<Thang; ++M) SoNgay+=NgayThang[M-1]+(M==2 && Nam%4==0 && (Nam%100!=0 || Nam%400==0)?1:0);
        SoNgay+=Ngay-1;
        const std::time_t Moc=SoNgay*86400-7*3600;
        for (int I=0; I<D.Lich.CacCa.KichThuoc(); ++I) {
            const auto C=D.Lich.CacCa[I];
            D.Lich.CacCa[I]=Shift::TuThoiDiem(C.LayMaCaTruc(),Moc+C.LayPhutBatDau()*60,Moc+C.LayPhutKetThuc()*60,C.SoBacSi,C.SoDieuDuong,C.CanTruongCa);
        }
    }
    if (PhienBan < 6 && CoNhieuTuan(D.Lich)) Loi("File lich cu chi ho tro mot tuan");
    KiemTra(D);
    DoiMaCaChuNhat(D.Lich);
    return D;
    } catch (const My_stdexcept& E) {
        const std::string ThongBao="Dong " + std::to_string(DongHienTai) + ": " + E.LayThongBao() + " | File: " + DuongDan;
        throw My_stdexcept(E.LayLoaiLoi(),ThongBao.c_str());
    }
}
