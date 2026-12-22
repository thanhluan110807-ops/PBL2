#include <string>
#include <ctime>
#include "model/Patient.h"
#include "model/NhomTuoi.h"
#include "model/Date.h"
#include "dsa/Vector.h"
#include "model/Visit.h"
#include "model/DoctorParticipation.h"
#include "util/My_stdexcept.h"

namespace {
void BaoLoi(const char* ThongBao) { throw My_stdexcept(My_stdexcept::LoaiLoi::DoiSoKhongHopLe, ThongBao); }
void SaiTrangThai() { throw My_stdexcept(My_stdexcept::LoaiLoi::TrangThaiKhongHopLe, "Trang thai lan kham khong hop le"); }

Date LayNgayVietNam(std::time_t ThoiDiemDanhGia) {
    const std::tm* LichUtc = std::gmtime(&ThoiDiemDanhGia);
    if (LichUtc == nullptr) BaoLoi("Thoi diem danh gia khong hop le");
    Date Ngay{LichUtc->tm_mday, LichUtc->tm_mon + 1, LichUtc->tm_year + 1900};


    if (LichUtc->tm_hour >= 17) {
        ++Ngay.Ngay;
        if (!Ngay.HopLe()) {
            Ngay.Ngay = 1;
            ++Ngay.Thang;
            if (Ngay.Thang > 12) {
                Ngay.Thang = 1;
                ++Ngay.Nam;
            }
        }
    }
    if (!Ngay.HopLe()) BaoLoi("Ngay danh gia khong hop le");
    return Ngay;
}


int TinhMuc(const VitalSigns& S, NhomTuoi Nhom, int NguongTreNho) {
    int Tim = S.LayNhipTim(), Ap = S.LayHuyetApTamThu(), Tho = S.LayNhipTho();
    if (S.CoDauHieuNguyCap()) return 1;
    if (S.LayDiemGcs() <= 12 || S.LaySpo2() < 95) return 2;
    if (Nhom == NhomTuoi::Duoi1) {
        if (Tim < 60 || Tim > 200 || Tho < 20 || Tho > 70 || Ap < 60) return 1;
        if (Tim < 90 || Tim > 170 || Tho < 30 || Tho > 55 || Ap < 70) return 2;
        if (Tim > 160 || Tho > 50) return 3;
    } else if (Nhom == NhomTuoi::Tu1Den5) {
        int Nguong = NguongTreNho;
        if (Tim < 60 || Tim > 180 || Tho < 12 || Tho > 50 || Ap < Nguong - 10) return 1;
        if (Tim < 80 || Tim > 140 || Tho < 18 || Tho > 35 || Ap < Nguong) return 2;
        if (Tim > 120 || Tho > 30) return 3;
    } else if (Nhom == NhomTuoi::Tu6Den12) {
        if (Tim < 50 || Tim > 160 || Tho < 10 || Tho > 40 || Ap < 75) return 1;
        if (Tim < 60 || Tim > 120 || Tho < 14 || Tho > 28 || Ap < 85) return 2;
        if (Tim > 100 || Tho > 24) return 3;
    } else if (Nhom == NhomTuoi::Tu13Den64) {
        if (Tho < 10 || Tho >= 35 || Ap < 80 || Tim < 40 || Tim > 150) return 1;
        if (Tho < 12 || Tho >= 25 || Ap < 90 || Ap > 180 || Tim < 50 || Tim > 120) return 2;
        if (Tho > 20 || Ap > 140 || Tim > 100) return 3;
    } else {
        if (Tho < 10 || Tho >= 30 || Ap < 90 || Tim < 45 || Tim > 130) return 1;
        if (Tho < 12 || Tho >= 24 || Ap < 100 || Ap > 170 || Tim < 55 || Tim > 110) return 2;
        if (Tho > 20 || Ap > 140 || Tim > 90) return 3;
    }
    return S.LaySpo2() < 97 ? 4 : 5;
}

bool CoMaBacSi(const Vector<std::string>& DanhSach, const std::string& MaBacSi) {
    for (int I = 0; I < DanhSach.KichThuoc(); ++I)
        if (DanhSach[I] == MaBacSi) return true;
    return false;
}

// Dùng cùng kiểm tra khi thêm vào Visit và khi đọc lại lịch sử từ CSV.
void KiemTraDanhGiaKeTiep(const TriageAssessment& A, std::time_t LucNhan, const TriageAssessment* Truoc) {
    if (A.LayMuc() < 1 || A.LayMuc() > 5 || A.LayThoiDiemDanhGia() < LucNhan ||
        (Truoc && A.LayThoiDiemDanhGia() < Truoc->LayThoiDiemDanhGia()))
        BaoLoi("Thời điểm hoặc mức đánh giá không hợp lệ");
    if (!A.DaXacNhanMuc() && (!A.LayMucNhomChinh() || A.LayMucNhomThuHai()))
        BaoLoi("Cần xác nhận mức phân loại");
    if (A.LaDanhGiaBacSiKhiCho() && (!Truoc || !Truoc->CanDanhGiaLai()))
        BaoLoi("Đánh giá của bác sĩ tại hàng chờ phải theo sau một lượt cần đánh giá lại");
    // Sau khi có cờ xem lại, cần xác nhận mức mới. Lý do được kiểm tra khi chọn mức.
    if (Truoc && Truoc->CanDanhGiaLai() && !A.DaXacNhanMuc())
        BaoLoi("Cần xác nhận mức sau khi đánh giá lại");
}

bool LaBacSiPhuTrachLucDanhGia(const Vector<DoctorParticipation>& LichSu, const TriageAssessment& A) {
    bool CoThePhuTrach = false;
    for (int I = 0; I < LichSu.KichThuoc(); ++I) {
        const auto& Lan = LichSu[I];
        const auto Luc = Lan.LayThoiDiemThamGia();
        if (Luc != 0 && Luc > A.LayThoiDiemDanhGia()) break;
        const bool DungMa = Lan.LayMaBacSi() == A.LayMaNguoiDanhGia();
        if (Luc != 0 && Luc < A.LayThoiDiemDanhGia())
            CoThePhuTrach = DungMa;
        else
            // Cùng giây hoặc thiếu giờ trong dữ liệu cũ: thứ tự với lần đo chưa chắc chắn.
            CoThePhuTrach = CoThePhuTrach || DungMa;
    }
    return CoThePhuTrach;
}

bool CoTheDangChoLucDanhGia(const BanChupLanKham& V, std::time_t Luc, bool DaCoDanhGiaTrongKham) {
    const auto& BacSi = V.BacSiThamGiaChiTiet;
    bool DaVaoKham = DaCoDanhGiaTrongKham;
    for (int I = 0; I < BacSi.KichThuoc(); ++I) {
        const auto Moc = BacSi[I].LayThoiDiemThamGia();
        if (Moc != 0 && Moc < Luc) DaVaoKham = true;
    }
    if (!DaVaoKham) return true; // Có thể vẫn đang chờ lần đầu.

    // Muốn quay lại hàng, chỉ định CLS đầu tiên phải có thể xảy ra trước lần đo.
    if (V.CanLamSang.Rong() || !V.CanLamSang[0].DaCoKetQua()) return false;
    bool CoTheDaChiDinh = BacSi.Rong(); // Bản chụp cũ chỉ có danh sách mã.
    for (int I = 0; I < BacSi.KichThuoc(); ++I) {
        const auto Moc = BacSi[I].LayThoiDiemThamGia();
        if (Moc != 0 && Moc > Luc) break;
        if (BacSi[I].LayMaBacSi() == V.CanLamSang[0].LayMaBacSiChiDinh()) CoTheDaChiDinh = true;
    }
    if (!CoTheDaChiDinh) return false;
    if (V.TrangThai == VisitStatus::ChoKhamQuayLai || V.TrangThai == VisitStatus::DaHuy) return true;

    // Để từ hàng quay lại sang đang khám/CLS/kết thúc phải có lần gọi sau đó.
    // Giữ khả năng cùng giây hoặc thiếu thời điểm vì file không lưu giờ trả CLS.
    if (BacSi.Rong()) return true;
    const auto MocCuoi = BacSi[BacSi.KichThuoc() - 1].LayThoiDiemThamGia();
    return MocCuoi == 0 || MocCuoi >= Luc;
}

void KiemTraLichSuDanhGia(const BanChupLanKham& BanChup) {
    bool DaCoDanhGiaTrongKham = false;
    int LanDoGanNhat = -1;
    for (int I = 0; I < BanChup.DanhGia.KichThuoc(); ++I) {
        const auto& A = BanChup.DanhGia[I];
        if (A.LaXacNhanMucDaDo()) {
            if (!A.LaBacSiDanhGia() || A.LayChiSoLanDo() != LanDoGanNhat || LanDoGanNhat < 0 ||
                !A.KhopSoDoGoc(BanChup.DanhGia[LanDoGanNhat]))
                BaoLoi("Quyết định phân loại không khớp lần đo sinh hiệu gần nhất");
        } else LanDoGanNhat = I;
        KiemTraDanhGiaKeTiep(A, BanChup.ThoiDiemTiepNhan, I ? &BanChup.DanhGia[I - 1] : nullptr);
        if (A.LaDanhGiaBacSiKhiCho()) {
            if (!CoTheDangChoLucDanhGia(BanChup, A.LayThoiDiemDanhGia(), DaCoDanhGiaTrongKham))
                BaoLoi("Thời điểm đánh giá tại hàng chờ không phù hợp với lịch sử khám");
        } else if (A.LaBacSiDanhGia()) {
            if (I == 0 || !LaBacSiPhuTrachLucDanhGia(BanChup.BacSiThamGiaChiTiet, A))
                BaoLoi("Bác sĩ chưa phụ trách lượt khám tại thời điểm đánh giá lại");
            DaCoDanhGiaTrongKham = true;
        }
    }
}

void KiemTraLichSuBacSi(const BanChupLanKham& BanChup) {
    for (int I = 0; I < BanChup.BacSiPhanCong.KichThuoc(); ++I) {
        if (BanChup.BacSiPhanCong[I].empty()) BaoLoi("Ma bac si phan cong bi rong");
        for (int J = 0; J < I; ++J)
            if (BanChup.BacSiPhanCong[I] == BanChup.BacSiPhanCong[J])
                BaoLoi("Ma bac si phan cong bi trung");
    }

    for (int I = 0; I < BanChup.BacSiThamGia.KichThuoc(); ++I)
        if (BanChup.BacSiThamGia[I].empty()) BaoLoi("Ma bac si tham gia bi rong");
    if (!BanChup.BacSiThamGia.Rong() && BanChup.DanhGia.Rong())
        BaoLoi("Bac si tham gia truoc khi co danh gia");
}

void KiemTraThamGiaChiTiet(const BanChupLanKham& BanChup) {
    const auto& ChiTiet = BanChup.BacSiThamGiaChiTiet;
    if (ChiTiet.Rong()) return;
    if (ChiTiet.KichThuoc() != BanChup.BacSiThamGia.KichThuoc())
        BaoLoi("So ban ghi bac si tham gia khong khop");
    std::time_t ThoiDiemTruoc = BanChup.ThoiDiemTiepNhan;
    for (int I = 0; I < ChiTiet.KichThuoc(); ++I) {
        const auto& P = ChiTiet[I];
        if (P.LayMaBacSi() != BanChup.BacSiThamGia[I])
            BaoLoi("Ma bac si tham gia khong khop chi tiet");

        DoctorParticipation HopLe(P.LayMaBacSi(), P.LayThoiDiemThamGia(),
                                  P.LayVaiTro(), P.LayMaBacSiDuocThay());

        if (P.LayThoiDiemThamGia() != 0) {
            if (P.LayThoiDiemThamGia() < ThoiDiemTruoc)
                BaoLoi("Thoi diem tham gia khong hop le");
            ThoiDiemTruoc = P.LayThoiDiemThamGia();
        }
        if (P.LayVaiTro() == DoctorRole::ThayThe) {
            bool DaThamGia = false;
            for (int J = 0; J < I; ++J)
                if (ChiTiet[J].LayMaBacSi() == P.LayMaBacSiDuocThay()) DaThamGia = true;
            if (!DaThamGia) BaoLoi("Bac si duoc thay chua tham gia lan kham");
        }
    }
}

void KiemTraLichSuCanLamSang(const BanChupLanKham& BanChup) {
    for (int I = 0; I < BanChup.CanLamSang.KichThuoc(); ++I) {
        const BanGhiCanLamSang& BanGhi = BanChup.CanLamSang[I];
        if (BanGhi.LayChiDinh().empty() || BanGhi.LayMaBacSiChiDinh().empty() ||
            !CoMaBacSi(BanChup.BacSiThamGia, BanGhi.LayMaBacSiChiDinh()) ||
            BanGhi.DaCoKetQua() != !BanGhi.LayKetQua().empty())
            BaoLoi("Lich su can lam sang khong hop le");

        if (!BanGhi.DaCoKetQua() && I + 1 < BanChup.CanLamSang.KichThuoc())
            BaoLoi("Chi dinh truoc chua co ket qua");
    }
}

// Mốc kết thúc phải từ lúc tiếp nhận trở đi và không trước diễn biến đã ghi.
void KiemTraMocKetThuc(std::time_t Luc, std::time_t LucNhan,
                       const Vector<TriageAssessment>& DanhGia,
                       const Vector<DoctorParticipation>& BacSi) {
    if (Luc <= 0 || Luc < LucNhan ||
        (!DanhGia.Rong() && Luc < DanhGia[DanhGia.KichThuoc() - 1].LayThoiDiemDanhGia()))
        BaoLoi("Thời điểm kết thúc lần khám không hợp lệ");
    for (int I = 0; I < BacSi.KichThuoc(); ++I)
        if (Luc < BacSi[I].LayThoiDiemThamGia())
            BaoLoi("Không thể kết thúc trước khi bác sĩ tham gia khám");
}

void KiemTraTrangThaiBanChup(const BanChupLanKham& BanChup) {
    if (BanChup.ThoiDiemKetThuc != 0) {
        if (BanChup.TrangThai != VisitStatus::DaKetThuc) SaiTrangThai();
        KiemTraMocKetThuc(BanChup.ThoiDiemKetThuc, BanChup.ThoiDiemTiepNhan,
                          BanChup.DanhGia, BanChup.BacSiThamGiaChiTiet);
    }
    const bool DaKham = !BanChup.DanhGia.Rong() && !BanChup.BacSiThamGia.Rong();
    const bool CoCls = !BanChup.CanLamSang.Rong();
    const bool CoKetQuaCuoi = CoCls &&
        BanChup.CanLamSang[BanChup.CanLamSang.KichThuoc() - 1].DaCoKetQua();
    switch (BanChup.TrangThai) {
    case VisitStatus::ChoKhamLanDau:
        if (!BanChup.BacSiThamGia.Rong() || CoCls) SaiTrangThai();
        break;
    case VisitStatus::DangKham:
    case VisitStatus::DaKetThuc:
        if (!DaKham || (CoCls && !CoKetQuaCuoi)) SaiTrangThai();
        break;
    case VisitStatus::ChoCanLamSang:

        if (!DaKham || !CoCls) SaiTrangThai();
        break;
    case VisitStatus::ChoKhamQuayLai:
        if (!DaKham || !CoKetQuaCuoi) SaiTrangThai();
        break;
    case VisitStatus::DaHuy:
        break;
    default:
        SaiTrangThai();
    }
}
}

VitalSigns::VitalSigns(int Tim, int Ap, int Tho, double Oxy, int Gcs)
    : NhipTim(Tim), HuyetApTamThu(Ap), NhipTho(Tho), DiemGcs(Gcs), Spo2(Oxy) {

    if (Tim < 0 || Tim > 300 || Ap < 0 || Ap > 300 || Tho < 0 || Tho > 120 ||
        !(Oxy >= 0 && Oxy <= 100) || Gcs < 3 || Gcs > 15) BaoLoi("Sinh hieu khong hop le");
}
VitalSigns::VitalSigns(int Tim, int Ap, int Tho, double Oxy, int Gcs, int TamTruong)
    : VitalSigns(Tim, Ap, Tho, Oxy, Gcs) {
    if (TamTruong < 0 || TamTruong > Ap)
        BaoLoi("Huyết áp tâm trương phải từ 0 đến giá trị tâm thu");
    HuyetApTamTruong = TamTruong;
}
int VitalSigns::LayHuyetApTamTruong() const {
    if (!CoHuyetApTamTruong()) SaiTrangThai();
    return HuyetApTamTruong;
}
TriageAssessment::TriageAssessment() : SinhHieu(0,0,0,0,3), Muc(0), Tuoi(0), TuoiUocLuong(false), ThoiDiemDanhGia(0) {}
TriageAssessment::TriageAssessment(const VitalSigns& SinhHieu, int Tuoi, bool TuoiUocLuong,
                                   std::time_t ThoiDiemDanhGia, const std::string& MaDieuDuong)
    : SinhHieu(SinhHieu), Muc(0), Tuoi(Tuoi), TuoiUocLuong(TuoiUocLuong), ThoiDiemDanhGia(ThoiDiemDanhGia), MaNguoiDanhGia(MaDieuDuong) {

    if (Tuoi < 0 || Tuoi > 150) BaoLoi("Du lieu danh gia khong hop le");
    Muc = MucNhomChinh = TinhMuc(SinhHieu, NhomTuoiTheoTuoi(Tuoi), 70 + 2 * Tuoi);
}
TriageAssessment::TriageAssessment(const VitalSigns& SinhHieu, NhomTuoi Nhom,
                                   std::time_t ThoiDiemDanhGia, const std::string& MaDieuDuong)
    : SinhHieu(SinhHieu), Muc(0), Tuoi(-1), TuoiUocLuong(false), NhomDuKien(Nhom),
      ThoiDiemDanhGia(ThoiDiemDanhGia), MaNguoiDanhGia(MaDieuDuong) {
    LayMaNhomTuoi(Nhom);
    if (Nhom == NhomTuoi::ChuaXacDinh) BaoLoi("Chua co nhom tuoi de danh gia");
    // Trong nhóm 1–5, mức khẩn cấp cao nhất đạt tại ngưỡng 70 + 2 * 5 = 80.
    Muc = MucNhomChinh = TinhMuc(SinhHieu, Nhom, 80);
}
TriageAssessment TriageAssessment::TuDuLieuTuoi(const VitalSigns& S, int Tuoi, NhomTuoi Chinh,
                                                NhomTuoi ThuHai, std::time_t Luc, const std::string& Ma) {
    KiemTraCapNhomTuoi(Chinh, ThuHai);
    if (Tuoi != -1) {
        if (Chinh != NhomTuoi::ChuaXacDinh) BaoLoi("Nguồn tuổi không hợp lệ");
        return TriageAssessment(S, Tuoi, false, Luc, Ma);
    }
    TriageAssessment A;
    A.SinhHieu = S;
    A.Tuoi = -1;
    A.ThoiDiemDanhGia = Luc;
    A.MaNguoiDanhGia = Ma;
    A.NhomDuKien = Chinh;
    A.NhomThuHai = ThuHai;
    if (Chinh != NhomTuoi::ChuaXacDinh) A.MucNhomChinh = TinhMuc(S, Chinh, 80);
    if (ThuHai != NhomTuoi::ChuaXacDinh) A.MucNhomThuHai = TinhMuc(S, ThuHai, 80);
    A.Muc = A.LayMucDeXuat();
    return A;
}
TriageAssessment TriageAssessment::DuKien(const Patient& P, const VitalSigns& S,
                                          std::time_t Luc, const std::string& Ma) {
    if (P.CoNgaySinh()) return TriageAssessment(S, P.TinhTuoi(LayNgayVietNam(Luc)), false, Luc, Ma);
    return TuDuLieuTuoi(S, -1, P.LayNhomTuoiDuKien(), P.LayNhomTuoiThuHai(), Luc, Ma);
}
void TriageAssessment::XacNhan(int MucChon, const std::string& GhiChu, bool YeuCauXemLai, bool LaBacSi) {
    if (MucChon < 1 || MucChon > 5) BaoLoi("Chọn mức xác nhận từ 1 đến 5");
    if (MaNguoiDanhGia.find_first_not_of(" \t\r\n") == std::string::npos) BaoLoi("Thiếu người xác nhận");
    if (SinhHieu.CoDauHieuNguyCap() && MucChon != 1) BaoLoi("Có dấu hiệu nguy cấp, cần xử trí ngay ở mức 1");
    const int MucGoiY = LayMucDeXuat();
    // Mức 0 biểu thị chưa có một gợi ý chung để so sánh.
    if (GhiChu.find_first_not_of(" \t\r\n") == std::string::npos) {
        if (LaBacSi) BaoLoi("Thiếu nội dung xác nhận của bác sĩ");
        if (MucGoiY > 0 && MucChon != MucGoiY)
            BaoLoi("Nhập lý do khi mức xác nhận khác mức gợi ý");
    }
    LyDo = GhiChu;
    Muc = MucChon;
    DaXacNhan = true;
    YeuCauDanhGiaLai = YeuCauXemLai;
    BacSiDanhGia = LaBacSi;
    BacSiDanhGiaKhiCho = false;
}
void TriageAssessment::XacNhanBacSiKhiCho(int MucChon, const std::string& GhiChu, bool YeuCauXemLai) {
    XacNhan(MucChon, GhiChu, YeuCauXemLai, true);
    BacSiDanhGiaKhiCho = true;
}
TriageAssessment TriageAssessment::XacNhanMucDaDo(const TriageAssessment& GanNhat, int ViTriGanNhat,
        std::time_t Luc, const std::string& BacSi, int Muc, const std::string& GhiChu, bool XemLai, bool DangCho) {
    if (ViTriGanNhat < 0 || Luc < GanNhat.LayThoiDiemDanhGia()) BaoLoi("Mốc xác nhận mức không hợp lệ");
    TriageAssessment A = GanNhat;
    A.MaNguoiDanhGia = BacSi;
    A.ThoiDiemDanhGia = Luc;
    A.ChiSoLanDo = GanNhat.LaXacNhanMucDaDo() ? GanNhat.LayChiSoLanDo() : ViTriGanNhat;
    A.ThoiDiemDoGoc = GanNhat.LayThoiDiemDo();
    const bool Trong = GhiChu.find_first_not_of(" \t\r\n") == std::string::npos;
    A.XacNhan(Muc, Trong ? "Bác sĩ xác nhận mức theo sinh hiệu đã ghi." : GhiChu, XemLai, true);
    A.BacSiDanhGiaKhiCho = DangCho;
    return A;
}
bool TriageAssessment::KhopSoDoGoc(const TriageAssessment& Goc) const {
    return !Goc.LaXacNhanMucDaDo() && LayThoiDiemDo() == Goc.LayThoiDiemDo() &&
        Tuoi == Goc.Tuoi && TuoiUocLuong == Goc.TuoiUocLuong && NhomDuKien == Goc.NhomDuKien &&
        NhomThuHai == Goc.NhomThuHai && MucNhomChinh == Goc.MucNhomChinh && MucNhomThuHai == Goc.MucNhomThuHai &&
        SinhHieu.LayNhipTim() == Goc.SinhHieu.LayNhipTim() && SinhHieu.LayNhipTho() == Goc.SinhHieu.LayNhipTho() &&
        SinhHieu.LayHuyetApTamThu() == Goc.SinhHieu.LayHuyetApTamThu() &&
        SinhHieu.CoHuyetApTamTruong() == Goc.SinhHieu.CoHuyetApTamTruong() &&
        (!SinhHieu.CoHuyetApTamTruong() || SinhHieu.LayHuyetApTamTruong() == Goc.SinhHieu.LayHuyetApTamTruong()) &&
        SinhHieu.LaySpo2() == Goc.SinhHieu.LaySpo2() && SinhHieu.LayDiemGcs() == Goc.SinhHieu.LayDiemGcs();
}
bool TriageAssessment::CanDanhGiaLaiNgay() const {
    if (LaXacNhanMucDaDo()) return false;
    const bool CoMucMot = MucNhomChinh == 1 || MucNhomThuHai == 1;
    return CoMucMot && (HaiMucKhacNhau() || Muc > 1);
}
const std::string& TriageAssessment::LayMaDieuDuong() const {
    static const std::string Rong;
    return BacSiDanhGia ? Rong : MaNguoiDanhGia;
}
int TriageAssessment::LayTuoi() const {
    if (!CoTuoiCuThe()) SaiTrangThai();
    return Tuoi;
}
NhomTuoi TriageAssessment::LayNhomTuoi() const {
    return CoTuoiCuThe() ? NhomTuoiTheoTuoi(Tuoi) : NhomDuKien;
}
BanGhiCanLamSang::BanGhiCanLamSang(const std::string& ChiDinh,
                                   const std::string& MaBacSiChiDinh,
                                   bool CoKetQua, const std::string& KetQua)
    : ChiDinh(ChiDinh), KetQua(KetQua), MaBacSiChiDinh(MaBacSiChiDinh), CoKetQua(CoKetQua) {
    if (ChiDinh.empty() || MaBacSiChiDinh.empty() || CoKetQua != !KetQua.empty())
        BaoLoi("Ban ghi can lam sang khong hop le");
}
void BanGhiCanLamSang::GhiKetQua(const std::string& KetQua) {
    if (CoKetQua) SaiTrangThai();
    if (KetQua.empty()) BaoLoi("Ket qua khong duoc rong");
    this->KetQua = KetQua;
    CoKetQua = true;
}
Visit::Visit(const std::string& MaLanKham, const std::string& MaBenhNhan,
             std::time_t ThoiDiemTiepNhan, const std::string& TrieuChungChinh)
    : MaLanKham(MaLanKham), MaBenhNhan(MaBenhNhan), TrieuChungChinh(TrieuChungChinh),
      ThoiDiemTiepNhan(ThoiDiemTiepNhan), TrangThaiLanKham(VisitStatus::ChoKhamLanDau) {
    if (MaLanKham.empty() || MaBenhNhan.empty()) BaoLoi("Ma lan kham va ma benh nhan la bat buoc");
}
BanChupLanKham Visit::LayBanChup() const {
    BanChupLanKham BanChup;
    BanChup.MaLanKham = MaLanKham;
    BanChup.MaBenhNhan = MaBenhNhan;
    BanChup.TrieuChungChinh = TrieuChungChinh;
    BanChup.ThoiDiemTiepNhan = ThoiDiemTiepNhan;
    BanChup.ThoiDiemKetThuc = ThoiDiemKetThuc;
    BanChup.TrangThai = TrangThaiLanKham;
    BanChup.DanhGia = LichSuDanhGia;
    BanChup.CanLamSang = LichSuCanLamSang;
    BanChup.BacSiPhanCong = DanhSachBacSiDuocPhanCong;
    BanChup.BacSiThamGiaChiTiet = LichSuBacSiThamGiaKham;
    for (int I = 0; I < LichSuBacSiThamGiaKham.KichThuoc(); ++I)
        BanChup.BacSiThamGia.ThemCuoi(LichSuBacSiThamGiaKham[I].LayMaBacSi());
    return BanChup;
}

Visit* Visit::TuBanChup(const BanChupLanKham& BanChup) {
    KiemTraLichSuDanhGia(BanChup);
    KiemTraLichSuBacSi(BanChup);
    KiemTraThamGiaChiTiet(BanChup);
    KiemTraLichSuCanLamSang(BanChup);
    KiemTraTrangThaiBanChup(BanChup);
    Visit* Moi = new Visit(BanChup.MaLanKham, BanChup.MaBenhNhan,
                           BanChup.ThoiDiemTiepNhan, BanChup.TrieuChungChinh);
    try {

        Moi->LichSuDanhGia = BanChup.DanhGia;
        Moi->LichSuCanLamSang = BanChup.CanLamSang;
        Moi->DanhSachBacSiDuocPhanCong = BanChup.BacSiPhanCong;
        if (!BanChup.BacSiThamGiaChiTiet.Rong())
            Moi->LichSuBacSiThamGiaKham = BanChup.BacSiThamGiaChiTiet;
        else {

            for (int I = 0; I < BanChup.BacSiThamGia.KichThuoc(); ++I)
                Moi->LichSuBacSiThamGiaKham.ThemCuoi(DoctorParticipation(BanChup.BacSiThamGia[I], 0));
        }
        Moi->TrangThaiLanKham = BanChup.TrangThai;
        Moi->ThoiDiemKetThuc = BanChup.ThoiDiemKetThuc;
    } catch (...) {
        delete Moi;
        throw;
    }
    return Moi;
}
void Visit::KiemTraDangMo() const {
    if (TrangThaiLanKham == VisitStatus::DaKetThuc || TrangThaiLanKham == VisitStatus::DaHuy) SaiTrangThai();
}

void Visit::CapNhatTrieuChungChinh(const std::string& TrieuChungMoi) {
    KiemTraDangMo();
    if (TrieuChungMoi.find_first_not_of(" \t\n\r\f\v") == std::string::npos)
        BaoLoi("Hãy nhập triệu chứng hoặc lý do khám.");
    TrieuChungChinh = TrieuChungMoi;
}
const TriageAssessment& Visit::LayDanhGiaGanNhat() const {
    if (LichSuDanhGia.Rong()) SaiTrangThai();
    return LichSuDanhGia.Lay(LichSuDanhGia.KichThuoc() - 1);
}
std::string Visit::LayKetQuaCanLamSang() const {
    if (LichSuCanLamSang.Rong()) return "";
    return LichSuCanLamSang.Lay(LichSuCanLamSang.KichThuoc() - 1).LayKetQua();
}
void Visit::DanhGia(const Patient& BenhNhan, const VitalSigns& SinhHieu,
                    std::time_t ThoiDiemDanhGia, const std::string& MaDieuDuong) {
    if (BenhNhan.LayMaDinhDanh() != MaBenhNhan) BaoLoi("Sai ma benh nhan");
    GhiDanhGia(TriageAssessment::DuKien(BenhNhan, SinhHieu, ThoiDiemDanhGia, MaDieuDuong));
}
bool Visit::ChoPhepBacSiDanhGiaLai(const std::string& MaBacSi) const {
    if (MaBacSi.empty() || SoDanhGia() == 0 || !LayDanhGiaGanNhat().CanDanhGiaLai()) return false;
    if (TrangThaiLanKham == VisitStatus::ChoKhamLanDau || TrangThaiLanKham == VisitStatus::ChoKhamQuayLai)
        return true;
    const int Cuoi = SoLanBacSiThamGiaKham() - 1;
    return TrangThaiLanKham == VisitStatus::DangKham && Cuoi >= 0 && LayBacSiThamGiaKhamTai(Cuoi) == MaBacSi;
}
void Visit::GhiDanhGia(const TriageAssessment& A) {
    KiemTraDangMo();
    if (A.LaDanhGiaBacSiKhiCho() && TrangThaiLanKham != VisitStatus::ChoKhamLanDau &&
        TrangThaiLanKham != VisitStatus::ChoKhamQuayLai)
        SaiTrangThai();
    KiemTraDanhGiaKeTiep(A, ThoiDiemTiepNhan, SoDanhGia() ? &LayDanhGiaGanNhat() : nullptr);
    LichSuDanhGia.ThemCuoi(A);
}
void Visit::PhanCongBacSi(const std::string& MaBacSi) {
    KiemTraDangMo();
    if (MaBacSi.empty()) BaoLoi("Ma bac si khong duoc rong");
    for (int I = 0; I < DanhSachBacSiDuocPhanCong.KichThuoc(); ++I) {
        if (DanhSachBacSiDuocPhanCong.Lay(I) == MaBacSi) return;
    }
    DanhSachBacSiDuocPhanCong.ThemCuoi(MaBacSi);
}
void Visit::GhiNhanBacSiThamGiaKham(const std::string& MaBacSi) {
    GhiNhanBacSiThamGiaKham(DoctorParticipation(MaBacSi, std::time(nullptr)));
}
void Visit::KiemTraThamGia(const DoctorParticipation& P) const {
    if (P.LayMaBacSi().empty() || P.LayThoiDiemThamGia() < ThoiDiemTiepNhan ||
        (!LichSuBacSiThamGiaKham.Rong() && P.LayThoiDiemThamGia() < LichSuBacSiThamGiaKham.Lay(LichSuBacSiThamGiaKham.KichThuoc()-1).LayThoiDiemThamGia()))
        BaoLoi("Thoi diem tham gia khong hop le");
    if (P.LayVaiTro() == DoctorRole::ThayThe && !DaThamGiaKham(P.LayMaBacSiDuocThay()))
        BaoLoi("Bac si duoc thay chua tham gia lan kham");
}
void Visit::GhiNhanBacSiThamGiaKham(const DoctorParticipation& P) {
    if (TrangThaiLanKham != VisitStatus::DangKham) SaiTrangThai();
    KiemTraThamGia(P);

    LichSuBacSiThamGiaKham.ThemCuoi(P);
}
bool Visit::DaThamGiaKham(const std::string& MaBacSi) const {
    for (int I = 0; I < LichSuBacSiThamGiaKham.KichThuoc(); ++I) {
        if (LichSuBacSiThamGiaKham.Lay(I).LayMaBacSi() == MaBacSi) return true;
    }
    return false;
}
void Visit::BatDauKham(const std::string& MaBacSi) {
    BatDauKham(DoctorParticipation(MaBacSi, std::time(nullptr)));
}
void Visit::BatDauKham(const DoctorParticipation& P) {
    if (LichSuDanhGia.Rong()) SaiTrangThai();
    // Mốc gọi khám mới phải phù hợp với đánh giá tại hàng chờ đã ghi trước đó.
    for (int I = SoDanhGia() - 1; I >= 0; --I) {
        const auto& A = LichSuDanhGia[I];
        if (!A.LaDanhGiaBacSiKhiCho()) continue;
        if (P.LayThoiDiemThamGia() != 0 && P.LayThoiDiemThamGia() < A.LayThoiDiemDanhGia())
            BaoLoi("Không thể gọi khám trước lần đánh giá tại hàng chờ");
        break;
    }
    if (TrangThaiLanKham != VisitStatus::ChoKhamLanDau && TrangThaiLanKham != VisitStatus::ChoKhamQuayLai) SaiTrangThai();
    KiemTraThamGia(P);

    LichSuBacSiThamGiaKham.ThemCuoi(P);
    TrangThaiLanKham = VisitStatus::DangKham;
}
void Visit::ChuyenDiCanLamSang(const std::string& ChiDinh, const std::string& MaBacSiChiDinh) {
    if (TrangThaiLanKham != VisitStatus::DangKham) SaiTrangThai();
    if (ChiDinh.empty() || MaBacSiChiDinh.empty()) BaoLoi("Chi dinh va ma bac si khong duoc rong");
    if (!DaThamGiaKham(MaBacSiChiDinh)) SaiTrangThai();

    LichSuCanLamSang.ThemCuoi(BanGhiCanLamSang(ChiDinh, MaBacSiChiDinh));
    TrangThaiLanKham = VisitStatus::ChoCanLamSang;
}
void Visit::GhiNhanKetQua(const std::string& KetQua) {
    if (TrangThaiLanKham != VisitStatus::ChoCanLamSang) SaiTrangThai();
    LichSuCanLamSang.Lay(LichSuCanLamSang.KichThuoc() - 1).GhiKetQua(KetQua);
}
void Visit::DanhDauQuayLai() {
    if (TrangThaiLanKham != VisitStatus::ChoCanLamSang ||
        !LichSuCanLamSang.Lay(LichSuCanLamSang.KichThuoc() - 1).DaCoKetQua()) SaiTrangThai();
    TrangThaiLanKham = VisitStatus::ChoKhamQuayLai;
}
void Visit::KetThucLanKham() {
    if (TrangThaiLanKham != VisitStatus::DangKham || LichSuBacSiThamGiaKham.Rong()) SaiTrangThai();
    const auto Luc = std::time(nullptr);
    KiemTraMocKetThuc(Luc, ThoiDiemTiepNhan, LichSuDanhGia, LichSuBacSiThamGiaKham);
    ThoiDiemKetThuc = Luc;
    TrangThaiLanKham = VisitStatus::DaKetThuc;
}
void Visit::HuyLanKham() { KiemTraDangMo(); TrangThaiLanKham = VisitStatus::DaHuy; }
