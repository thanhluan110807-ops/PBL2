#include "model/QuanLy.h"
#include <string>
#include "util/My_stdexcept.h"

QuanLy::QuanLy(const std::string& MaQuanLy, const std::string& HoTen)
    : Person(MaQuanLy, HoTen) {
    // Một mã quản lý phải dùng được khi xác nhận ca và phải có họ tên đi kèm.
    if (!MaHopLe(MaQuanLy) || HoTen.empty())
        throw My_stdexcept(My_stdexcept::LoaiLoi::DoiSoKhongHopLe, "Ma hoac ho ten quan ly khong hop le");
}

bool QuanLy::MaHopLe(const std::string& MaQuanLy) {
    return !MaQuanLy.empty() && MaQuanLy.find_first_of(" \t\r\n\f\v") == std::string::npos &&
           MaQuanLy.find('\0') == std::string::npos;
}
