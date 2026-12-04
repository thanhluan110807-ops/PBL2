
#include "service/FatigueService.h"
#include "model/BacSi.h"
#include "model/DieuDuong.h"
#include "util/My_stdexcept.h"
#include "dsa/Vector.h"
#include <algorithm>
#include <cmath>
#include <ctime>
namespace {
const Shift* TimCa(const Schedule& Lich, const std::string& Ma) {
    for (int I = 0; I < Lich.CacCa.KichThuoc(); ++I)
        if (Lich.CacCa[I].LayMaCaTruc() == Ma) return &Lich.CacCa[I];
    return nullptr;
}

double DiemSauNghi(double Diem, std::time_t Tu, std::time_t Den) {
    const double GioNghi = std::max(0.0, std::difftime(Den, Tu) / 3600.0);
    return std::max(0.0, Diem - 0.5 * GioNghi);
}

Vector<const Shift*> LayCaTheoThoiGian(const NhanVienYTe& NV, const Schedule& Lich,
                                      std::time_t Den, bool ChiDaXacNhan) {
    Vector<const Shift*> CacCa;
    for (int I = 0; I < Lich.PhanCong.KichThuoc(); ++I) {
        const auto& PhanCong = Lich.PhanCong[I];
        if (!PhanCong.DangHieuLuc() || PhanCong.MaNhanVien != NV.LayMaDinhDanh()) continue;
        if (ChiDaXacNhan && PhanCong.LayTrangThai() != AssignmentStatus::DaXacNhan) continue;
        const Shift* Ca = TimCa(Lich, PhanCong.MaCa);
        if (Ca && Ca->LayBatDau() < Den) CacCa.ThemCuoi(Ca);
    }
    if (!CacCa.Rong()) {
        // Vector lưu các phần tử liên tiếp, nên có thể sắp xếp trực tiếp vùng này.
        auto* Dau = &CacCa[0];
        std::sort(Dau, Dau + CacCa.KichThuoc(), [](const Shift* A, const Shift* B) {
            return A->LayBatDau() < B->LayBatDau();
        });
    }
    return CacCa;
}
DuBaoMetMoi TinhDuBao(const NhanVienYTe& NV, const Schedule& Lich, std::time_t Tu,
                     std::time_t Den, bool ChiDaXacNhan) {
    if (Den < Tu)
        throw My_stdexcept(My_stdexcept::LoaiLoi::DoiSoKhongHopLe, "Khoang du bao met moi khong hop le");
    const auto CacCa = LayCaTheoThoiGian(NV, Lich, Den, ChiDaXacNhan);
    double Diem = NV.LayDiemMetMoi();
    int ViTri = 0;
    std::time_t KetThuc = 0;
    const auto DiemTai = [&](std::time_t Moc) {
        // Cộng điểm khi ca kết thúc. Giữa hai ca chỉ trừ thời gian trống theo lịch.
        while (ViTri < CacCa.KichThuoc() && CacCa[ViTri]->LayKetThuc() <= Moc) {
            const auto& Ca = *CacCa[ViTri];
            if (ViTri > 0) Diem = DiemSauNghi(Diem, KetThuc, Ca.LayBatDau());
            Diem += FatigueService::DiemCa(Ca);
            KetThuc = Ca.LayKetThuc();
            ++ViTri;
        }
        if (ViTri == 0) return Diem; // Chưa có ca kết thúc để xác định giờ nghỉ.
        const auto NghiDen = ViTri < CacCa.KichThuoc() ? std::min(Moc, CacCa[ViTri]->LayBatDau()) : Moc;
        return DiemSauNghi(Diem, KetThuc, NghiDen);
    };

    double CaoNhat = DiemTai(Tu);
    while (ViTri < CacCa.KichThuoc() && CacCa[ViTri]->LayKetThuc() <= Den)
        CaoNhat = std::max(CaoNhat, DiemTai(CacCa[ViTri]->LayKetThuc()));
    return {CaoNhat, DiemTai(Den)};
}
}

double FatigueService::DiemCa(const Shift& Ca) {
    return Ca.TinhSoGio() * (Ca.LaCaDem() ? 1.5 : 1.0) + (Ca.LaCuoiTuan() ? 2 : 0);
}

double FatigueService::TinhDiem(const NhanVienYTe& NV, const Schedule& Lich) {
    double Diem = NV.LayDiemMetMoi();
    for (int I = 0; I < Lich.PhanCong.KichThuoc(); ++I) {
        const auto& P = Lich.PhanCong[I];
        if (!P.DangHieuLuc() || P.MaNhanVien != NV.LayMaDinhDanh()) continue;
        const Shift* Ca = TimCa(Lich, P.MaCa);
        if (Ca) Diem += DiemCa(*Ca);
    }
    return Diem;
}

double FatigueService::TinhDiemHienTai(const NhanVienYTe& NV, const Schedule& Lich, std::time_t Luc) {
    return TinhDuBao(NV, Lich, Luc, Luc, true).CuoiKhoang;
}

DuBaoMetMoi FatigueService::DuBaoTrongKhoang(const NhanVienYTe& NV, const Schedule& Lich,
                                            std::time_t Tu, std::time_t Den) {
    return TinhDuBao(NV, Lich, Tu, Den, false);
}

double FatigueService::TinhGio(const std::string& Ma, const Schedule& Lich) {
    double Gio = 0;
    for (int I = 0; I < Lich.PhanCong.KichThuoc(); ++I) {
        if (!Lich.PhanCong[I].DangHieuLuc() || Lich.PhanCong[I].MaNhanVien != Ma) continue;
        const Shift* Ca = TimCa(Lich, Lich.PhanCong[I].MaCa);
        if (Ca) Gio += Ca->TinhSoGio();
    }
    return Gio;
}

void FatigueService::CapNhatTheoCongThucGoc(NhanVienYTe& NV, double HeSoApLuc) {
    if (!std::isfinite(HeSoApLuc) || HeSoApLuc < 0)
        throw My_stdexcept(My_stdexcept::LoaiLoi::DoiSoKhongHopLe, "He so ap luc khong hop le");
    double DiemTang = 0;
    if (NV.LayLoaiNhanVien() == StaffType::BacSi) {
        const auto& BS = static_cast<const BacSi&>(NV);
        DiemTang = HeSoApLuc * (NV.LaySoCaDemThang() * 1.5 + NV.LayGioLamTuan() * 0.12);
        if (BS.LaBacSiNoiTru()) DiemTang *= 1.2;
    } else {
        const auto& DD = static_cast<const DieuDuong&>(NV);
        DiemTang = HeSoApLuc * NV.LayGioLamTuan() * 0.15;
        if (DD.DangSangLoc()) DiemTang += HeSoApLuc * DD.LayGioSangLocLienTuc() * 0.8;
    }
    NV.GhiNhanDiemMetMoi(NV.LayDiemMetMoi() + DiemTang);
}
