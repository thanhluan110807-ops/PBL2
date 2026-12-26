
#pragma once
#include "repository/StaffRegistry.h"
#include "model/QuanLy.h"
#include "model/Shift.h"
#include "dsa/LinkedList.h"
#include <memory>
#include <string>



struct AdminData {
    std::unique_ptr<StaffRegistry> NhanSu = std::make_unique<StaffRegistry>();
    // Danh sách tạo từng quản lý với mã định danh cố định ngay khi thêm.
    LinkedList<QuanLy> DanhSachQuanLy;
    Schedule Lich;
    std::string TuanBatDau = "2026-11-02";
    AdminData();
    const QuanLy* TimQuanLy(const std::string& Ma) const;
};
class AdminFileManager {
public:

    static void Luu(const std::string& DuongDan, const AdminData& DuLieu);
    static void KiemTraLich(const Schedule& Lich, const StaffRegistry& NhanSu);
    static bool ChuyenMaCaCu(Schedule& Lich);
    static std::string TaoMaCa(const Schedule& Lich);
    static AdminData Doc(const std::string& DuongDan);
    static bool CoBoCsv(const std::string& ThuMuc);
    static AdminData DocBoCsv(const std::string& ThuMuc);
    static void LuuBoCsv(const std::string& ThuMuc, const AdminData& DuLieu);
};
