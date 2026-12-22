#pragma once

#include <string>

#include "model/Date.h"
#include "model/Gender.h"
#include "model/Person.h"
#include "model/NhomTuoi.h"

enum class BloodGroup { A, B, AB, O, ChuaXacDinh };
enum class IdentityStatus { ChuaXacDinh, DaXacDinh };


class Patient : public Person {
private:
    std::string SoCanCuoc;
    BloodGroup NhomMau = BloodGroup::ChuaXacDinh;
    std::string ThongTinDiUng;
    std::string TienSuBenh;
    IdentityStatus TrangThaiDanhTinh = IdentityStatus::ChuaXacDinh;
    NhomTuoi NhomThuHai = NhomTuoi::ChuaXacDinh;
    NhomTuoi NhomTuoiDuKien = NhomTuoi::ChuaXacDinh;

public:

    explicit Patient(const std::string& MaDinhDanh, const std::string& HoTen = "",
                     Gender GioiTinh = Gender::ChuaXacDinh,
                     const std::string& SoCanCuoc = "");
    Patient(const std::string& MaDinhDanh, const std::string& HoTen,
            Gender GioiTinh, const Date& NgaySinh, const std::string& SoCanCuoc = "");

    bool LaBenhNhanVoDanh() const;
    IdentityStatus LayTrangThaiDanhTinh() const;
    const std::string& LaySoCanCuoc() const;
    BloodGroup LayNhomMau() const;
    const std::string& LayThongTinDiUng() const;
    const std::string& LayTienSuBenh() const;
    bool CoNhomTuoiDuKien() const;
    NhomTuoi LayNhomTuoiDuKien() const;
    NhomTuoi LayNhomTuoiThuHai() const { return NhomThuHai; }
    void DatNhomTuoiDuKien(NhomTuoi Nhom, NhomTuoi ThuHai = NhomTuoi::ChuaXacDinh);
    void XoaNhomTuoiDuKien();
    void CapNhatNhomMau(BloodGroup NhomMau);
    void CapNhatThongTinDiUng(const std::string& ThongTin);
    void CapNhatTienSuBenh(const std::string& ThongTin);
    void BoSungDanhTinh(const std::string& SoCanCuoc, const std::string& HoTen,
                       Gender GioiTinh, const Date& NgaySinh);

    // Ngày sinh rỗng cho phép cập nhật nhóm tuổi của hồ sơ chưa rõ danh tính.
    void CapNhatHoSo(const std::string& SoCanCuoc, const std::string& HoTen,
                    Gender GioiTinh, const Date* NgaySinh, NhomTuoi NhomDuKien,
                    NhomTuoi ThuHai = NhomTuoi::ChuaXacDinh);
    void BoSungThongTinConThieu(const Patient& ThongTin);
};
