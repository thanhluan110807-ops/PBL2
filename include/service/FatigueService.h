
#pragma once
#include "model/NhanVienYTe.h"
#include "model/Shift.h"
#include <ctime>

struct DuBaoMetMoi {
    double CaoNhat;
    double CuoiKhoang;
};

class FatigueService {
public:

    static double DiemCa(const Shift& Ca);
    static double TinhDiem(const NhanVienYTe& NV, const Schedule& Lich);
    // Tính đến mốc Luc theo giờ trên lịch của các phân công đã xác nhận.
    static double TinhDiemHienTai(const NhanVienYTe& NV, const Schedule& Lich, std::time_t Luc);
    static DuBaoMetMoi DuBaoTrongKhoang(const NhanVienYTe& NV, const Schedule& Lich,
                                        std::time_t Tu, std::time_t Den);
    static double TinhGio(const std::string& Ma, const Schedule& Lich);


    static void CapNhatTheoCongThucGoc(NhanVienYTe& NhanVien, double HeSoApLuc);
};
