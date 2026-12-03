#pragma once

#include <ctime>
#include <string>
#include "dsa/Vector.h"
#include "model/Patient.h"
#include "model/NhomTuoi.h"
#include "model/DoctorParticipation.h"


class VitalSigns {
    int NhipTim, HuyetApTamThu, NhipTho, DiemGcs;
    double Spo2;
    int HuyetApTamTruong = -1; // -1 biểu thị chưa ghi nhận, khác với số đo 0.
public:
    VitalSigns(int NhipTim, int HuyetApTamThu, int NhipTho, double Spo2, int DiemGcs);
    VitalSigns(int NhipTim, int HuyetApTamThu, int NhipTho, double Spo2, int DiemGcs, int HuyetApTamTruong);
    int LayNhipTim() const { return NhipTim; }
    int LayHuyetApTamThu() const { return HuyetApTamThu; }
    bool CoHuyetApTamTruong() const { return HuyetApTamTruong >= 0; }
    int LayHuyetApTamTruong() const;
    int LayNhipTho() const { return NhipTho; }
    double LaySpo2() const { return Spo2; }
    static bool GcsNguyCap(int Diem) { return Diem >= 3 && Diem <= 8; }
    static bool Spo2NguyCap(double Oxy) { return Oxy >= 0 && Oxy < 90; }
    bool CoDauHieuNguyCap() const { return GcsNguyCap(DiemGcs) || Spo2NguyCap(Spo2); }
    int LayDiemGcs() const { return DiemGcs; }
};

enum class VisitStatus { ChoKhamLanDau, DangKham, ChoCanLamSang, ChoKhamQuayLai, DaKetThuc, DaHuy };


class TriageAssessment {
    VitalSigns SinhHieu;
    int Muc, Tuoi;
    bool TuoiUocLuong; // Chỉ dùng để đọc lại đánh giá dạng tuổi của file cũ.
    NhomTuoi NhomDuKien = NhomTuoi::ChuaXacDinh;
    std::time_t ThoiDiemDanhGia;

    NhomTuoi NhomThuHai = NhomTuoi::ChuaXacDinh;
    int MucNhomChinh = 0, MucNhomThuHai = 0;
    bool DaXacNhan = false, YeuCauDanhGiaLai = false, BacSiDanhGia = false;
    bool BacSiDanhGiaKhiCho = false;
    int ChiSoLanDo = -1; // Chỉ quyết định dựa trên số đo đã có mới tham chiếu một lần đo.
    std::time_t ThoiDiemDoGoc = 0;
    std::string MaNguoiDanhGia, LyDo;
public:
    TriageAssessment();
    TriageAssessment(const VitalSigns& SinhHieu, int Tuoi, bool TuoiUocLuong,
                     std::time_t ThoiDiemDanhGia, const std::string& MaDieuDuong);
    TriageAssessment(const VitalSigns& SinhHieu, NhomTuoi Nhom,
                     std::time_t ThoiDiemDanhGia, const std::string& MaDieuDuong);
    // Tuổi -1 và nhóm trống biểu thị chưa có căn cứ tuổi.
    static TriageAssessment DuKien(const Patient& P, const VitalSigns& S,
                                   std::time_t Luc, const std::string& Ma);
    static TriageAssessment TuDuLieuTuoi(const VitalSigns& S, int Tuoi, NhomTuoi Chinh,
                                         NhomTuoi ThuHai, std::time_t Luc, const std::string& Ma);
    void XacNhan(int MucChon, const std::string& LyDo, bool YeuCauXemLai, bool LaBacSi);
    // Các lần xác nhận liên tiếp cùng tham chiếu lần đo gốc và giữ căn cứ tuổi tại thời điểm đo.
    static TriageAssessment XacNhanMucDaDo(const TriageAssessment& GanNhat, int ViTriGanNhat,
        std::time_t Luc, const std::string& BacSi, int Muc, const std::string& GhiChu, bool XemLai, bool DangCho);
    bool LaXacNhanMucDaDo() const { return ChiSoLanDo >= 0; }
    int LayChiSoLanDo() const { return ChiSoLanDo; }
    std::time_t LayThoiDiemDo() const { return LaXacNhanMucDaDo() ? ThoiDiemDoGoc : ThoiDiemDanhGia; }
    bool KhopSoDoGoc(const TriageAssessment& Goc) const;
    void XacNhanBacSiKhiCho(int MucChon, const std::string& LyDo, bool YeuCauXemLai);
    bool LaDanhGiaBacSiKhiCho() const { return BacSiDanhGiaKhiCho; }
    int LayMucNhomChinh() const { return MucNhomChinh; }
    int LayMucNhomThuHai() const { return MucNhomThuHai; }
    int LayMucDeXuat() const {
        if (SinhHieu.CoDauHieuNguyCap()) return 1;
        return HaiMucKhacNhau() ? 0 : MucNhomChinh;
    }
    bool HaiMucKhacNhau() const { return MucNhomThuHai && MucNhomChinh != MucNhomThuHai; }
    bool DaXacNhanMuc() const { return DaXacNhan; }
    bool CoYeuCauDanhGiaLai() const { return YeuCauDanhGiaLai; }
    bool CanDanhGiaLaiNgay() const;
    bool CanDanhGiaLai() const { return YeuCauDanhGiaLai || (!LaXacNhanMucDaDo() && HaiMucKhacNhau()) || CanDanhGiaLaiNgay(); }
    bool LaBacSiDanhGia() const { return BacSiDanhGia; }
    const std::string& LayMaNguoiDanhGia() const { return MaNguoiDanhGia; }
    const std::string& LayLyDo() const { return LyDo; }
    bool CoTuoiCuThe() const { return Tuoi >= 0; }
    NhomTuoi LayNhomTuoiThuHai() const { return NhomThuHai; }
    NhomTuoi LayNhomTuoi() const;
    bool LaNhomTuoiDuKien() const { return NhomDuKien != NhomTuoi::ChuaXacDinh; }
    const VitalSigns& LaySinhHieu() const { return SinhHieu; }
    int LayMuc() const { return Muc; }
    int LayTuoi() const;
    bool LaTuoiUocLuong() const { return TuoiUocLuong; }
    std::time_t LayThoiDiemDanhGia() const { return ThoiDiemDanhGia; }
    const std::string& LayMaDieuDuong() const;
};


class BanGhiCanLamSang {
    std::string ChiDinh, KetQua, MaBacSiChiDinh;
    bool CoKetQua = false;
    friend class Visit;
    void GhiKetQua(const std::string& KetQua);
public:
    BanGhiCanLamSang() = default;
    BanGhiCanLamSang(const std::string& ChiDinh, const std::string& MaBacSiChiDinh)
        : ChiDinh(ChiDinh), MaBacSiChiDinh(MaBacSiChiDinh) {}

    BanGhiCanLamSang(const std::string& ChiDinh, const std::string& MaBacSiChiDinh,
                    bool CoKetQua, const std::string& KetQua);
    const std::string& LayChiDinh() const { return ChiDinh; }
    const std::string& LayKetQua() const { return KetQua; }
    const std::string& LayMaBacSiChiDinh() const { return MaBacSiChiDinh; }
    bool DaCoKetQua() const { return CoKetQua; }
};


struct BanChupLanKham {
    std::string MaLanKham, MaBenhNhan, TrieuChungChinh;
    std::time_t ThoiDiemTiepNhan = 0;
    VisitStatus TrangThai = VisitStatus::ChoKhamLanDau;
    Vector<TriageAssessment> DanhGia;
    Vector<BanGhiCanLamSang> CanLamSang;
    Vector<std::string> BacSiPhanCong, BacSiThamGia;


    Vector<DoctorParticipation> BacSiThamGiaChiTiet;
    std::time_t ThoiDiemKetThuc = 0; // 0 khi chưa có mốc kết thúc, kể cả trong hồ sơ cũ.
};

class Visit {
    friend class TriageService;
    void GhiDanhGia(const TriageAssessment& DanhGia);
    const std::string MaLanKham, MaBenhNhan;
    std::string TrieuChungChinh;
    std::time_t ThoiDiemTiepNhan;
    std::time_t ThoiDiemKetThuc = 0;
    VisitStatus TrangThaiLanKham;
    Vector<TriageAssessment> LichSuDanhGia;
    Vector<BanGhiCanLamSang> LichSuCanLamSang;
    Vector<std::string> DanhSachBacSiDuocPhanCong;
    Vector<DoctorParticipation> LichSuBacSiThamGiaKham;
    bool DaThamGiaKham(const std::string& MaBacSi) const;
    void KiemTraDangMo() const;
public:
    Visit(const std::string& MaLanKham, const std::string& MaBenhNhan,
          std::time_t ThoiDiemTiepNhan, const std::string& TrieuChungChinh);


    Visit(const Visit&) = default;
    Visit(Visit&&) = delete;
    BanChupLanKham LayBanChup() const;

    static Visit* TuBanChup(const BanChupLanKham& BanChup);
    const std::string& LayMaLanKham() const { return MaLanKham; }
    const std::string& LayMaBenhNhan() const { return MaBenhNhan; }
    const std::string& LayTrieuChungChinh() const { return TrieuChungChinh; }
    void CapNhatTrieuChungChinh(const std::string& TrieuChungMoi);
    std::string LayKetQuaCanLamSang() const;
    std::time_t LayThoiDiemTiepNhan() const { return ThoiDiemTiepNhan; }
    std::time_t LayThoiDiemKetThuc() const { return ThoiDiemKetThuc; }
    VisitStatus LayTrangThai() const { return TrangThaiLanKham; }
    // Kiểm tra cờ xem lại mới nhất và quyền của bác sĩ theo trạng thái lượt khám.
    bool ChoPhepBacSiDanhGiaLai(const std::string& MaBacSi) const;
    int SoDanhGia() const { return LichSuDanhGia.KichThuoc(); }
    const TriageAssessment& LayDanhGiaTai(int ChiSo) const { return LichSuDanhGia.Lay(ChiSo); }
    const TriageAssessment& LayDanhGiaGanNhat() const;
    int SoLanCanLamSang() const { return LichSuCanLamSang.KichThuoc(); }
    const BanGhiCanLamSang& LayCanLamSangTai(int ChiSo) const { return LichSuCanLamSang.Lay(ChiSo); }
    int SoBacSiDuocPhanCong() const { return DanhSachBacSiDuocPhanCong.KichThuoc(); }
    const std::string& LayBacSiDuocPhanCongTai(int ChiSo) const { return DanhSachBacSiDuocPhanCong.Lay(ChiSo); }
    int SoLanBacSiThamGiaKham() const { return LichSuBacSiThamGiaKham.KichThuoc(); }
    const std::string& LayBacSiThamGiaKhamTai(int ChiSo) const { return LichSuBacSiThamGiaKham.Lay(ChiSo).LayMaBacSi(); }

    void DanhGia(const Patient& BenhNhan, const VitalSigns& SinhHieu,
                 std::time_t ThoiDiemDanhGia, const std::string& MaDieuDuong);
    void PhanCongBacSi(const std::string& MaBacSi);
    void GhiNhanBacSiThamGiaKham(const std::string& MaBacSi);
    void BatDauKham(const std::string& MaBacSi);
    const DoctorParticipation& LayThamGiaTai(int I) const { return LichSuBacSiThamGiaKham.Lay(I); }
    void GhiNhanBacSiThamGiaKham(const DoctorParticipation& ThamGia);
    void BatDauKham(const DoctorParticipation& ThamGia);
    void KiemTraThamGia(const DoctorParticipation& ThamGia) const;
    void ChuyenDiCanLamSang(const std::string& ChiDinh, const std::string& MaBacSiChiDinh);
    void GhiNhanKetQua(const std::string& KetQua);
    void DanhDauQuayLai();
    void KetThucLanKham();
    void HuyLanKham();
};
