#pragma once
#include "model/Person.h"
#include <string>


class QuanLy : public Person {
public:
    QuanLy(const std::string& MaQuanLy, const std::string& HoTen);
    static bool MaHopLe(const std::string& MaQuanLy);
    const std::string& LayMaQuanLy() const { return LayMaDinhDanh(); }
};
