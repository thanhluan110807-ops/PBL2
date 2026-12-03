#include "model/NhomTuoi.h"
#include "model/Patient.h"

#include <cassert>
#include <string>

#include "model/Date.h"
#include "model/Gender.h"
#include "util/My_stdexcept.h"

int main() {

    const int CacTuoi[] = {0, 1, 5, 6, 12, 13, 64, 65, 150};
    const NhomTuoi CacNhom[] = {NhomTuoi::Duoi1, NhomTuoi::Tu1Den5, NhomTuoi::Tu1Den5,
        NhomTuoi::Tu6Den12, NhomTuoi::Tu6Den12, NhomTuoi::Tu13Den64, NhomTuoi::Tu13Den64,
        NhomTuoi::Tu65TroLen, NhomTuoi::Tu65TroLen};
    for (int I = 0; I < 9; ++I) assert(NhomTuoiTheoTuoi(CacTuoi[I]) == CacNhom[I]);
    Patient TheoNhom("NHOM");
    TheoNhom.DatNhomTuoiDuKien(NhomTuoi::Tu1Den5);
    assert(TheoNhom.CoNhomTuoiDuKien());
    assert(TheoNhom.LayNhomTuoiDuKien() == NhomTuoi::Tu1Den5);
    bool LoiNhom = false;
    try { TheoNhom.DatNhomTuoiDuKien(static_cast<NhomTuoi>(99)); }
    catch (const My_stdexcept&) { LoiNhom = true; }
    assert(LoiNhom && TheoNhom.LayNhomTuoiDuKien() == NhomTuoi::Tu1Den5);
    TheoNhom.XoaNhomTuoiDuKien();
    assert(!TheoNhom.CoNhomTuoiDuKien());
    Patient CoCanCuoc("BN_CCCD", "Le An", Gender::Nu, "001234567890");
    assert(CoCanCuoc.LaySoCanCuoc() == "001234567890");
    assert(!CoCanCuoc.CoNgaySinh());
    Patient ChiBietCanCuoc("BN_CCCD2", "", Gender::ChuaXacDinh, "009876543210");
    assert(ChiBietCanCuoc.LaySoCanCuoc() == "009876543210");
    assert(ChiBietCanCuoc.LaBenhNhanVoDanh());
    Patient DuThongTin("BN_CCCD3", "Le B", Gender::Nam, Date{1, 1, 2000}, "001111111111");
    assert(DuThongTin.LaySoCanCuoc() == "001111111111" && DuThongTin.CoNgaySinh());
    Patient VoDanh("BN001");
    assert(VoDanh.LaBenhNhanVoDanh());
    assert(VoDanh.LayHoTen().empty());
    assert(!VoDanh.CoNgaySinh());
    assert(VoDanh.LayNhomMau() == BloodGroup::ChuaXacDinh);
    assert(!VoDanh.CoNhomTuoiDuKien());
    VoDanh.DatNhomTuoiDuKien(NhomTuoi::Tu13Den64);
    assert(VoDanh.LayNhomTuoiDuKien() == NhomTuoi::Tu13Den64);
    VoDanh.CapNhatNhomMau(BloodGroup::O);
    VoDanh.CapNhatThongTinDiUng("Penicillin");
    VoDanh.CapNhatTienSuBenh("Hen");
    VoDanh.BoSungDanhTinh("123456789012", "Nguyen Van A", Gender::Nam, Date{1, 1, 2000});
    assert(!VoDanh.LaBenhNhanVoDanh());
    assert(VoDanh.LaySoCanCuoc() == "123456789012");
    assert(VoDanh.LayNhomMau() == BloodGroup::O);
    assert(VoDanh.LayThongTinDiUng() == "Penicillin");
    assert(VoDanh.LayTienSuBenh() == "Hen");
    assert(VoDanh.LayMaDinhDanh() == "BN001");
    VoDanh.CapNhatThongTinCaNhan("Nguyen Van A", Gender::Nam, Date{1, 1, 2000});
    assert(VoDanh.LayMaDinhDanh() == "BN001");
    assert(VoDanh.LayHoTen() == "Nguyen Van A");
    assert(VoDanh.TinhTuoi(Date{1, 1, 2026}) == 26);

    Patient Nguoi("BN002", "Tran Thi B", Gender::Nu, Date{2, 3, 1990});
    assert(Nguoi.LayMaDinhDanh() == "BN002");
    assert(Nguoi.TinhTuoi(Date{1, 3, 2026}) == 35);
    bool DaBaoLoi = false;
    try { Patient KhongHopLe(""); }
    catch (const My_stdexcept& Loi) {
        DaBaoLoi = Loi.LayLoaiLoi() == My_stdexcept::LoaiLoi::DoiSoKhongHopLe;
    }
    assert(DaBaoLoi);
    DaBaoLoi = false;
    try { VoDanh.DatNhomTuoiDuKien(static_cast<NhomTuoi>(99)); }
    catch (const My_stdexcept& Loi) { DaBaoLoi = Loi.LayLoaiLoi() == My_stdexcept::LoaiLoi::DoiSoKhongHopLe; }
    assert(DaBaoLoi && VoDanh.LayNhomTuoiDuKien() == NhomTuoi::Tu13Den64);
    DaBaoLoi = false;
    try { VoDanh.CapNhatNhomMau(static_cast<BloodGroup>(99)); }
    catch (const My_stdexcept& Loi) { DaBaoLoi = Loi.LayLoaiLoi() == My_stdexcept::LoaiLoi::DoiSoKhongHopLe; }
    assert(DaBaoLoi && VoDanh.LayNhomMau() == BloodGroup::O);
    DaBaoLoi = false;
    try { VoDanh.BoSungDanhTinh("moi", "Ten Moi", Gender::Nu, Date{31, 2, 2000}); }
    catch (const My_stdexcept& Loi) { DaBaoLoi = Loi.LayLoaiLoi() == My_stdexcept::LoaiLoi::DoiSoKhongHopLe; }
    assert(DaBaoLoi && VoDanh.LaySoCanCuoc() == "123456789012" && VoDanh.LayHoTen() == "Nguyen Van A");
    VoDanh.XoaNhomTuoiDuKien();
    assert(!VoDanh.CoNhomTuoiDuKien());
}
