#include "model/NhomTuoi.h"
#include "model/Patient.h"

#include <string>

#include "model/Date.h"
#include "model/Gender.h"
#include "util/My_stdexcept.h"

Patient::Patient(const std::string& MaDinhDanh, const std::string& HoTen,
                 Gender GioiTinh, const std::string& SoCanCuoc)
    : Person(MaDinhDanh, HoTen, GioiTinh), SoCanCuoc(SoCanCuoc),
      TrangThaiDanhTinh(HoTen.empty() ? IdentityStatus::ChuaXacDinh : IdentityStatus::DaXacDinh) {}

Patient::Patient(const std::string& MaDinhDanh, const std::string& HoTen,
                 Gender GioiTinh, const Date& NgaySinh, const std::string& SoCanCuoc)
    : Person(MaDinhDanh, HoTen, GioiTinh, NgaySinh), SoCanCuoc(SoCanCuoc),
      TrangThaiDanhTinh(HoTen.empty() ? IdentityStatus::ChuaXacDinh : IdentityStatus::DaXacDinh) {}

bool Patient::LaBenhNhanVoDanh() const { return TrangThaiDanhTinh == IdentityStatus::ChuaXacDinh; }
IdentityStatus Patient::LayTrangThaiDanhTinh() const { return TrangThaiDanhTinh; }
const std::string& Patient::LaySoCanCuoc() const { return SoCanCuoc; }
BloodGroup Patient::LayNhomMau() const { return NhomMau; }
const std::string& Patient::LayThongTinDiUng() const { return ThongTinDiUng; }
const std::string& Patient::LayTienSuBenh() const { return TienSuBenh; }
bool Patient::CoNhomTuoiDuKien() const { return NhomTuoiDuKien != NhomTuoi::ChuaXacDinh; }
NhomTuoi Patient::LayNhomTuoiDuKien() const { return NhomTuoiDuKien; }
void Patient::DatNhomTuoiDuKien(NhomTuoi Nhom, NhomTuoi ThuHai) {
    // Kiểm tra trước khi gán để dữ liệu cũ được giữ khi đầu vào sai.
    KiemTraCapNhomTuoi(Nhom, ThuHai);
    NhomThuHai = ThuHai;
    NhomTuoiDuKien = Nhom;
}
void Patient::XoaNhomTuoiDuKien() { DatNhomTuoiDuKien(NhomTuoi::ChuaXacDinh); }
void Patient::CapNhatNhomMau(BloodGroup NhomMau) {
    switch (NhomMau) {
        case BloodGroup::A: case BloodGroup::B: case BloodGroup::AB:
        case BloodGroup::O: case BloodGroup::ChuaXacDinh: this->NhomMau = NhomMau; return;
    }
    throw My_stdexcept(My_stdexcept::LoaiLoi::DoiSoKhongHopLe, "Nhom mau khong hop le");
}
void Patient::CapNhatThongTinDiUng(const std::string& ThongTin) { ThongTinDiUng = ThongTin; }
void Patient::CapNhatTienSuBenh(const std::string& ThongTin) { TienSuBenh = ThongTin; }
void Patient::BoSungDanhTinh(const std::string& SoCanCuoc, const std::string& HoTen,
                             Gender GioiTinh, const Date& NgaySinh) {
    if (HoTen.empty()) throw My_stdexcept(My_stdexcept::LoaiLoi::DoiSoKhongHopLe, "Ho ten khong duoc rong");

    std::string CanCuocMoi = SoCanCuoc;
    CapNhatThongTinCaNhan(HoTen, GioiTinh, NgaySinh);
    this->SoCanCuoc.swap(CanCuocMoi);
    TrangThaiDanhTinh = IdentityStatus::DaXacDinh;
}

void Patient::CapNhatHoSo(const std::string& SoCanCuoc, const std::string& HoTen,
                           Gender GioiTinh, const Date* NgaySinh, NhomTuoi NhomDuKien, NhomTuoi ThuHai) {
    if (HoTen.empty() && !LayHoTen().empty())
        throw My_stdexcept(My_stdexcept::LoaiLoi::DoiSoKhongHopLe, "Ho ten khong duoc rong");
    // Chuẩn bị trên bản sao để mọi thông tin cùng được cập nhật hoặc cùng giữ lại.
    Patient Moi(*this);
    if (NgaySinh != nullptr) Moi.CapNhatThongTinCaNhan(HoTen, GioiTinh, *NgaySinh);
    else Moi.CapNhatThongTinCaNhan(HoTen, GioiTinh);
    Moi.DatNhomTuoiDuKien(NhomDuKien, ThuHai);
    Moi.SoCanCuoc = SoCanCuoc;
    const auto DanhTinh = HoTen.empty() ? IdentityStatus::ChuaXacDinh : IdentityStatus::DaXacDinh;
    HoanDoiThongTin(Moi);
    this->SoCanCuoc.swap(Moi.SoCanCuoc);
    NhomTuoiDuKien = NhomDuKien;
    NhomThuHai = ThuHai;
    TrangThaiDanhTinh = DanhTinh;
}

void Patient::BoSungThongTinConThieu(const Patient& ThongTin) {
    if (LayMaDinhDanh()!=ThongTin.LayMaDinhDanh())
        throw My_stdexcept(My_stdexcept::LoaiLoi::DoiSoKhongHopLe,"Thong tin bo sung khong cung ma benh nhan");

    Patient Moi(*this);
    const auto& Ten=LayHoTen().empty() ? ThongTin.LayHoTen() : LayHoTen();
    const auto Gioi=LayGioiTinh()==Gender::ChuaXacDinh ? ThongTin.LayGioiTinh() : LayGioiTinh();
    if (!CoNgaySinh() && ThongTin.CoNgaySinh())
        Moi.CapNhatThongTinCaNhan(Ten,Gioi,ThongTin.LayNgaySinh());
    else Moi.CapNhatThongTinCaNhan(Ten,Gioi);
    if (SoCanCuoc.empty()) Moi.SoCanCuoc=ThongTin.SoCanCuoc;
    if (!CoNhomTuoiDuKien() && ThongTin.CoNhomTuoiDuKien())
        Moi.DatNhomTuoiDuKien(ThongTin.NhomTuoiDuKien, ThongTin.NhomThuHai);
    else if (!Moi.CoNgaySinh() && NhomThuHai == NhomTuoi::ChuaXacDinh &&
             NhomTuoiDuKien == ThongTin.NhomTuoiDuKien)
        Moi.DatNhomTuoiDuKien(NhomTuoiDuKien, ThongTin.NhomThuHai);
    if (NhomMau==BloodGroup::ChuaXacDinh) Moi.NhomMau=ThongTin.NhomMau;
    if (ThongTinDiUng.empty()) Moi.ThongTinDiUng=ThongTin.ThongTinDiUng;
    if (TienSuBenh.empty()) Moi.TienSuBenh=ThongTin.TienSuBenh;
    Moi.TrangThaiDanhTinh=Moi.LayHoTen().empty() ? IdentityStatus::ChuaXacDinh : IdentityStatus::DaXacDinh;


    HoanDoiThongTin(Moi);
    SoCanCuoc.swap(Moi.SoCanCuoc); ThongTinDiUng.swap(Moi.ThongTinDiUng); TienSuBenh.swap(Moi.TienSuBenh);
    NhomMau=Moi.NhomMau; TrangThaiDanhTinh=Moi.TrangThaiDanhTinh;
    NhomTuoiDuKien=Moi.NhomTuoiDuKien;
    NhomThuHai=Moi.NhomThuHai;
}
