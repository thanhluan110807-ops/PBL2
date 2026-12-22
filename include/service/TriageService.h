#pragma once

#include <ctime>
#include <string>
#include "dsa/PriorityQueue.h"
#include "dsa/Vector.h"
#include "model/Visit.h"
#include "repository/PatientRegistry.h"


struct MucChoKham {
    Visit* LanKham = nullptr;
    int Muc = 5;
    std::time_t ThoiDiemVaoHang = 0;
    unsigned long long ThuTu = 0;
};

struct SoSanhChoKham {
    bool operator()(const MucChoKham& Trai, const MucChoKham& Phai) const noexcept {
        if (Trai.Muc != Phai.Muc) return Trai.Muc > Phai.Muc;
        if (Trai.ThoiDiemVaoHang != Phai.ThoiDiemVaoHang)
            return Trai.ThoiDiemVaoHang > Phai.ThoiDiemVaoHang;
        return Trai.ThuTu > Phai.ThuTu;
    }
};


struct MucChoLuu {
    std::string MaLanKham;
    std::time_t ThoiDiemVaoHang = 0;
    unsigned long long ThuTu = 0;
};
struct TrangThaiHangCho {
    Vector<MucChoLuu> CacMuc;
    unsigned long long ThuTu = 0;
    bool UuTienQuayLai = true;
};


class TriageService {
    using HangCho = PriorityQueue<MucChoKham, SoSanhChoKham>;
    PatientRegistry& Registry;
    HangCho HangLanDau, HangQuayLai;
    unsigned long long ThuTu = 0;
    bool UuTienQuayLai = true;
    Visit& TimLanKham(const std::string& Ma);
    TriageAssessment DuKien(const Visit& LanKham, const VitalSigns& S, std::time_t Luc, const std::string& Ma) const;
    void GhiDanhGiaTrongHang(Visit& LanKham, const TriageAssessment& A);
    int TimTrongHang(const HangCho& Hang, const Visit* LanKham) const;
    void KiemTraHang() const;
    static bool ChonHangQuayLai(const HangCho& Dau, const HangCho& Lai, bool UuTienLai);
    MucChoKham TaoMuc(Visit& LanKham, std::time_t ThoiDiem);
public:
    explicit TriageService(PatientRegistry& Registry) : Registry(Registry) {}
    TriageService(const TriageService&) = delete;
    TriageService& operator=(const TriageService&) = delete;
    const Visit& TiepNhan(const std::string& MaLanKham, const std::string& MaBenhNhan,
                          std::time_t ThoiDiem, const std::string& TrieuChung);

    void DanhGia(const std::string& MaLanKham, const VitalSigns& SinhHieu,
                 std::time_t ThoiDiem, const std::string& MaDieuDuong);
    void XacNhanDanhGia(const std::string& MaLanKham, const VitalSigns& S, std::time_t Luc,
                        const std::string& MaDieuDuong, int Muc, const std::string& LyDo,
                        bool YeuCauDanhGiaLai = false);
    // Ghi quyết định của bác sĩ theo sinh hiệu đã lưu và giữ thứ tự vào hàng của lượt đang chờ.
    void BacSiXacNhanMuc(const std::string& MaLanKham, std::time_t Luc,
                         const std::string& MaBacSi, int Muc, const std::string& GhiChu = "",
                         bool YeuCauDanhGiaLai = false);
    const Visit& GoiTiep(const std::string& MaBacSi);
    Vector<const Visit*> LayDanhSachCho() const;
    void ChuyenCanLamSang(const std::string& MaLanKham, const std::string& ChiDinh,
                          const std::string& MaBacSi);
    void QuayLai(const std::string& MaLanKham, const std::string& KetQua, std::time_t ThoiDiem);
    void KetThuc(const std::string& MaLanKham);
    void Huy(const std::string& MaLanKham);
    TrangThaiHangCho LayTrangThaiHangCho() const;

    void KhoiPhucHangCho(const TrangThaiHangCho& BanLuu);
    int SoDangCho() const { return HangLanDau.KichThuoc() + HangQuayLai.KichThuoc(); }
};
