#include "repository/PatientFileManager.h"

#include <fstream>
#include <filesystem>
#include <iomanip>
#include <sstream>
#include <string>

#include "dsa/Vector.h"
#include "model/Date.h"
#include "model/Gender.h"
#include "model/Patient.h"
#include "model/NhomTuoi.h"
#include "repository/PatientRegistry.h"
#include "util/My_stdexcept.h"
#include "util/CsvFile.h"

namespace {
struct BanGhiBenhNhan {
    std::string Ma, HoTen, SoCanCuoc, DiUng, TienSu;
    Gender GioiTinh = Gender::ChuaXacDinh;
    BloodGroup NhomMau = BloodGroup::ChuaXacDinh;
    Date NgaySinh{0, 0, 0};
    bool CoNgaySinh = false;
    NhomTuoi ThuHai = NhomTuoi::ChuaXacDinh;
    NhomTuoi NhomDuKien = NhomTuoi::ChuaXacDinh;
};

void BaoLoiDong(int Dong, const char* NoiDung) {
    const std::string ThongBao = "Dong " + std::to_string(Dong) + ": " + NoiDung;
    throw My_stdexcept(My_stdexcept::LoaiLoi::DoiSoKhongHopLe, ThongBao.c_str());
}

void KiemTraTieuDe(const Vector<std::string>& CacTruong, int Dong) {
    const char* TenCot[] = {"MaBenhNhan", "HoTen", "GioiTinh", "NgaySinh", "SoCanCuoc",
                            "NhomMau", "ThongTinDiUng", "TienSuBenh", "NhomTuoiDuKien"};
    if (CacTruong.KichThuoc() == 10) {
        if (CacTruong[8] != "NhomTuoiDuKien" || CacTruong[9] != "NhomTuoiThuHai")
            BaoLoiDong(Dong, "Tieu de CSV khong hop le");
    } else if (CacTruong.KichThuoc() != 9) BaoLoiDong(Dong, "Tieu de CSV khong hop le");
    for (int I = 0; I < 8; ++I)
        if (CacTruong[I] != TenCot[I]) BaoLoiDong(Dong, "Tieu de CSV khong hop le");
    if (CacTruong[8] != "NhomTuoiDuKien" && CacTruong[8] != "TuoiUocLuong")
        BaoLoiDong(Dong, "Tieu de CSV khong hop le");
}

Gender DocGioiTinh(const std::string& VanBan) {
    if (VanBan == "Nam") return Gender::Nam;
    if (VanBan == "Nu") return Gender::Nu;
    if (VanBan == "Khac") return Gender::Khac;
    if (VanBan == "ChuaXacDinh") return Gender::ChuaXacDinh;
    throw My_stdexcept(My_stdexcept::LoaiLoi::DoiSoKhongHopLe, "Gioi tinh khong hop le");
}

BloodGroup DocNhomMau(const std::string& VanBan) {
    if (VanBan == "A") return BloodGroup::A;
    if (VanBan == "B") return BloodGroup::B;
    if (VanBan == "AB") return BloodGroup::AB;
    if (VanBan == "O") return BloodGroup::O;
    if (VanBan == "ChuaXacDinh") return BloodGroup::ChuaXacDinh;
    throw My_stdexcept(My_stdexcept::LoaiLoi::DoiSoKhongHopLe, "Nhom mau khong hop le");
}

int DocChuSo(char KyTu) {
    if (KyTu < '0' || KyTu > '9')
        throw My_stdexcept(My_stdexcept::LoaiLoi::DoiSoKhongHopLe, "Gia tri so khong hop le");
    return KyTu - '0';
}

Date DocNgay(const std::string& VanBan) {
    if (VanBan.size() != 10 || VanBan[4] != '-' || VanBan[7] != '-')
        throw My_stdexcept(My_stdexcept::LoaiLoi::DoiSoKhongHopLe, "Ngay sinh phai theo YYYY-MM-DD");
    Date Ngay{DocChuSo(VanBan[8]) * 10 + DocChuSo(VanBan[9]),
              DocChuSo(VanBan[5]) * 10 + DocChuSo(VanBan[6]),
              DocChuSo(VanBan[0]) * 1000 + DocChuSo(VanBan[1]) * 100 +
                  DocChuSo(VanBan[2]) * 10 + DocChuSo(VanBan[3])};
    if (!Ngay.HopLe())
        throw My_stdexcept(My_stdexcept::LoaiLoi::DoiSoKhongHopLe, "Ngay sinh khong hop le");
    return Ngay;
}

int DocTuoi(const std::string& VanBan) {
    int Tuoi = 0;
    for (char KyTu : VanBan) {
        Tuoi = Tuoi * 10 + DocChuSo(KyTu);
        if (Tuoi > 150)
            throw My_stdexcept(My_stdexcept::LoaiLoi::DoiSoKhongHopLe, "Tuoi uoc luong khong hop le");
    }
    return Tuoi;
}

BanGhiBenhNhan ChuyenBanGhi(const Vector<std::string>& CacTruong, bool LaFileCu, int SoCot) {
    if (CacTruong.KichThuoc() != SoCot)
        throw My_stdexcept(My_stdexcept::LoaiLoi::DoiSoKhongHopLe, "So cot khong hop le");
    BanGhiBenhNhan BanGhi;
    BanGhi.Ma = CacTruong[0];
    BanGhi.HoTen = CacTruong[1];
    BanGhi.GioiTinh = DocGioiTinh(CacTruong[2]);
    BanGhi.CoNgaySinh = !CacTruong[3].empty();
    if (BanGhi.CoNgaySinh) BanGhi.NgaySinh = DocNgay(CacTruong[3]);
    BanGhi.SoCanCuoc = CacTruong[4];
    BanGhi.NhomMau = DocNhomMau(CacTruong[5]);
    BanGhi.DiUng = CacTruong[6];
    BanGhi.TienSu = CacTruong[7];
    // File cũ giữ được ý nghĩa tuổi 0 khi chuyển sang nhóm dưới 1 tuổi.
    if (!CacTruong[8].empty())
        BanGhi.NhomDuKien = LaFileCu ? NhomTuoiTheoTuoi(DocTuoi(CacTruong[8])) : DocNhomTuoi(CacTruong[8]);
    if (SoCot == 10) BanGhi.ThuHai = DocNhomTuoi(CacTruong[9]);
    return BanGhi;
}

void ThemBenhNhan(PatientRegistry& SoBo, const BanGhiBenhNhan& BanGhi) {
    Patient HoSo(BanGhi.Ma, BanGhi.HoTen, BanGhi.GioiTinh, BanGhi.SoCanCuoc);
    if (BanGhi.CoNgaySinh)
        HoSo.CapNhatThongTinCaNhan(BanGhi.HoTen, BanGhi.GioiTinh, BanGhi.NgaySinh);
    HoSo.CapNhatNhomMau(BanGhi.NhomMau);
    HoSo.CapNhatThongTinDiUng(BanGhi.DiUng);
    HoSo.CapNhatTienSuBenh(BanGhi.TienSu);
    HoSo.DatNhomTuoiDuKien(BanGhi.NhomDuKien, BanGhi.ThuHai);
    SoBo.ThemBenhNhan(HoSo);
}

std::string GhiGioiTinh(Gender GioiTinh) {
    switch (GioiTinh) {
        case Gender::Nam: return "Nam";
        case Gender::Nu: return "Nu";
        case Gender::Khac: return "Khac";
        case Gender::ChuaXacDinh: return "ChuaXacDinh";
    }
    throw My_stdexcept(My_stdexcept::LoaiLoi::DoiSoKhongHopLe, "Gioi tinh khong hop le");
}

std::string GhiNhomMau(BloodGroup NhomMau) {
    switch (NhomMau) {
        case BloodGroup::A: return "A";
        case BloodGroup::B: return "B";
        case BloodGroup::AB: return "AB";
        case BloodGroup::O: return "O";
        case BloodGroup::ChuaXacDinh: return "ChuaXacDinh";
    }
    throw My_stdexcept(My_stdexcept::LoaiLoi::DoiSoKhongHopLe, "Nhom mau khong hop le");
}

std::string GhiNgay(const Patient& BenhNhan) {
    if (!BenhNhan.CoNgaySinh()) return "";
    const Date Ngay = BenhNhan.LayNgaySinh();

    std::ostringstream Tep;
    Tep << std::setfill('0') << std::setw(4) << Ngay.Nam << '-'
        << std::setw(2) << Ngay.Thang << '-' << std::setw(2) << Ngay.Ngay;
    return Tep.str();
}

Vector<std::string> TaoTruongBenhNhan(const Patient& BenhNhan) {
    Vector<std::string> CacTruong;
    CacTruong.ThemCuoi(BenhNhan.LayMaDinhDanh());
    CacTruong.ThemCuoi(BenhNhan.LayHoTen());
    CacTruong.ThemCuoi(GhiGioiTinh(BenhNhan.LayGioiTinh()));
    CacTruong.ThemCuoi(GhiNgay(BenhNhan));
    CacTruong.ThemCuoi(BenhNhan.LaySoCanCuoc());
    CacTruong.ThemCuoi(GhiNhomMau(BenhNhan.LayNhomMau()));
    CacTruong.ThemCuoi(BenhNhan.LayThongTinDiUng());
    CacTruong.ThemCuoi(BenhNhan.LayTienSuBenh());
    CacTruong.ThemCuoi(LayMaNhomTuoi(BenhNhan.LayNhomTuoiDuKien()));
    CacTruong.ThemCuoi(LayMaNhomTuoi(BenhNhan.LayNhomTuoiThuHai()));
    return CacTruong;
}

void SapXepTheoMa(Vector<const Patient*>& DanhSach) {

    for (int I = 1; I < DanhSach.KichThuoc(); ++I) {
        const Patient* BenhNhan = DanhSach[I];
        int J = I;
        while (J > 0 && DanhSach[J - 1]->LayMaDinhDanh() > BenhNhan->LayMaDinhDanh()) {
            DanhSach[J] = DanhSach[J - 1];
            --J;
        }
        DanhSach[J] = BenhNhan;
    }
}
}

PatientRegistry* PatientFileManager::DocBenhNhan(const std::string& DuongDan) const {
    std::ifstream Tep(std::filesystem::u8path(DuongDan), std::ios::binary);
    if (!Tep.is_open())
        throw My_stdexcept(My_stdexcept::LoaiLoi::LoiThucThi, "Khong mo duoc file benh nhan");
    CsvFile::BoQuaBom(Tep);
    int DongHienTai = 1, DongBatDau = 1;
    Vector<std::string> CacTruong;
    if (!CsvFile::DocBanGhi(Tep, CacTruong, DongHienTai, DongBatDau))
        BaoLoiDong(1, "Thieu tieu de CSV");
    KiemTraTieuDe(CacTruong, DongBatDau);
    const int SoCot = CacTruong.KichThuoc();
    const bool LaFileCu = CacTruong[8] == "TuoiUocLuong";

    PatientRegistry* SoBo = new PatientRegistry();
    try {
        while (CsvFile::DocBanGhi(Tep, CacTruong, DongHienTai, DongBatDau)) {
            try {
                const BanGhiBenhNhan BanGhi = ChuyenBanGhi(CacTruong, LaFileCu, SoCot);
                ThemBenhNhan(*SoBo, BanGhi);
            } catch (const My_stdexcept& Loi) {
                BaoLoiDong(DongBatDau, Loi.LayThongBao());
            }
        }
    } catch (...) {

        delete SoBo;
        throw;
    }
    return SoBo;
}

void PatientFileManager::LuuBenhNhan(const PatientRegistry& SoBo,
                                    const std::string& DuongDan) const {
    std::ostringstream Tep;
    Tep << "MaBenhNhan,HoTen,GioiTinh,NgaySinh,SoCanCuoc,NhomMau,ThongTinDiUng,"
           "TienSuBenh,NhomTuoiDuKien,NhomTuoiThuHai\n";
    Vector<const Patient*> DanhSach = SoBo.LayDanhSachBenhNhan();
    SapXepTheoMa(DanhSach);
    for (int I = 0; I < DanhSach.KichThuoc(); ++I)
        CsvFile::GhiBanGhi(Tep, TaoTruongBenhNhan(*DanhSach[I]));
    CsvFile::GhiFileAnToan(DuongDan, Tep.str());
}
