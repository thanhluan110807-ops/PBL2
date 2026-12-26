#pragma once
#include "model/Person.h"
#include <string>


// Mã định danh của Person cũng là mã dùng để xác nhận phân công.
class QuanLy : public Person {
public:
    QuanLy(const std::string& MaQuanLy, const std::string& HoTen);
    static bool MaHopLe(const std::string& MaQuanLy);
    const std::string& LayMaQuanLy() const { return LayMaDinhDanh(); }
};
