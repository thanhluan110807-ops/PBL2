
#pragma once
#include "model/ShiftAssignment.h"
#include "repository/AdminFileManager.h"
#include <string>
#include <QDialog>
#include <QDate>
#include <functional>
#include <array>
class NhanVienYTe;
class QLineEdit;
class QComboBox;
class QSpinBox;
class QDoubleSpinBox;
class QTableWidget;
class QLabel;
class QDateEdit;
class QTimeEdit;
class QCheckBox;
class QCloseEvent;
class QFormLayout;
class QResizeEvent;
class QPushButton;
class QStackedWidget;
class QTabWidget;
class QTabBar;
class QBoxLayout;
class QVBoxLayout;
class QGridLayout;
class QListWidget;
class QAction;


class AdminPanel : public QDialog {
    bool TrongTrangChinh = false;
    AdminData DuLieu;
    Schedule LichTuan, LichLanCan;
    std::string MaQuanLyHienTai;
    QString DuongDan;
    std::function<void(const NhanVienYTe&)> MoLichSu;
    std::function<void()> MoTrangLich;
    bool DaSua = false;
    bool DaCoBanLuu = false;
    bool LoiTepLienKet = false;
    QPushButton* NutLuu;
    QLabel *ThongBao;
    QLabel *TieuDe;
    QWidget *ChonTuan;
    QWidget *KhungNhapNhanSu, *KhungNhapCa;
    QWidget *KhungHoSoNhanSu, *NoiDungHoSoNhanSu, *ThongTinBacSi;
    QPushButton *NutThemNhanSu, *NutLichSuNhanSu;
    QLabel *NhanSuTrong, *HoSoTrong, *TieuDeBieuMauNhanSu, *MaVaCapBac, *KinhNghiemHoSo;
    QLabel *NhanChuyenMon, *ChuyenMon, *NoiTru, *TruongCaHoSo, *GioGhiNhan, *DiemHienTai;
    QLabel *DemVaCuoiTuan, *DuBaoCuoiTuan, *NguyenVong;
    QPushButton *NutNapMau, *NutTuanTruoc, *NutTuanSau, *NutThemCa, *NutXoaCa, *NutXemPhanCong;
    QPushButton *NutTuanNay = nullptr;
    QPushButton* NutDeXuatLich;
    QPushButton* NutPhanCongThuCong;
    QStackedWidget *CacTrang = nullptr;
    QTabWidget *CacTab = nullptr;
    QBoxLayout *BoLocNhanSu = nullptr;
    QBoxLayout *HangTieuDe = nullptr;
    QGridLayout *BoCucNhanSu = nullptr;
    bool NhanSuXepDoc = false, BangNhanSuGon = false;
    QGridLayout *BoCucTuan = nullptr;
    int SoCotTuan = 0;
    QBoxLayout *BoCucLich = nullptr;
    QGridLayout *DaiNgay = nullptr;
    std::array<QPushButton*, 7> NutNgay{};
    int SoCotNgay = 0;
    QDate NgayPhanCong;
    QStackedWidget *KhungPhanCong;
    QComboBox *LocPhanCong;
    QListWidget *ChonNguoiThay;
    QLabel *LichNgayTrong, *TenNguoiPhanCong, *VaiTroVaTrangThai, *CaCanThay, *SoNguoiThay;
    QPushButton *NutXacNhan, *NutTimThay, *NutXacNhanThay, *NutThaoTac;
    QAction* MucHuy;
    QLabel *TrangThaiTep;
    QLabel *SoNhanSu, *SoCa, *SoPhanCong, *BuocTiep;
    QLabel *ChiTietNhanSu, *ChiTietCa, *ChiTietPhanCong;
    QLabel *TomTatCa, *CaChuaXep, *LichTuanTrong, *ChuThichCaDem;
    QDateEdit* Tuan;
    QDate TuanDangXem;
    QTableWidget *BangNhanSu = nullptr, *BangCa, *BangLich;
    QTabBar *NhomNhanSu;
    QLineEdit *TimNhanSu;
    QLineEdit *MaNV, *TenNV, *ChuyenKhoa;
    QComboBox *LoaiNV, *CapNV, *NgayCa, *ThoiLuongCa;
    QSpinBox *KinhNghiem, *SoBS, *SoDD, *GioMongDau, *GioMongCuoi;
    QDoubleSpinBox *DiemNen;
    QTimeEdit* GioDau;
    QLabel *GioCuoi, *NhanMaCa;
    QCheckBox *TruongCa, *MongCuoiTuan, *DangKyDuPhong;
    QFormLayout *BieuMauNhanSu = nullptr, *BieuMauCa = nullptr;
    void ThemTrang(QWidget* NoiDung, const QString& Ten);
    void TaoNhanSu();
    void TaoHoSoNhanSu(QVBoxLayout* CotHoSo, QPushButton*& Sua, QAction*& Xoa);
    void HienHoSoNhanSu();
    void CapNhatDiemMetMoiHienTai(const NhanVienYTe& NhanVien);
    void ChonBieuMauNhanSu(bool Mo, bool Sua = false);
    void CuonDenNhanSu(QWidget* Dich);
    void CapKichThuocTrangNhanSu();
    void TaoCa();
    void TaoLich();
    void TaoChiTietPhanCong();
    void DatBoCucLich();
    void DatBoCucTuan();
    void CuonDenChiTietPhanCong();
    void CapNhatNgayPhanCong();
    void CapNhatBangPhanCong();
    void HienChiTietPhanCong();
    void ChonDongPhanCong(const QString& Ma);
    const ShiftAssignment* PhanCongDangChon() const;
    void LamMoi();
    void LamMoiNhanSu();
    void LamMoiLichTuan();
    void CapNhatLichCa();
    void HienChiTietCa();
    void HienGioKetThucCa();
    void XoaCa();
    void XemPhanCong();
    void PhanCongThuCong();
    void ThemPhanCongThuCong(const std::string& MaCa, const std::string& MaNhanVien, AssignmentRole Vai);
    const Shift* CaDangChon() const;
    void GhiLichTuan(const Schedule& LichMoi);
    const NhanVienYTe* NhanVienDangChon() const;
    void BaoLoi(const char* Loi);
    void ThemNhanSu(bool CapNhat = false);
    void ThemCa();
    void LapLich();
    void ThaoTacPhanCong(int Lenh);
    void NapMau();
    void TimThay();
    void ThayNguoi();
    bool ChoPhepBoThayDoi();
    void reject() override;
protected:
    void closeEvent(QCloseEvent* SuKien) override;
    void resizeEvent(QResizeEvent* SuKien) override;
public:
    explicit AdminPanel(QWidget* Cha = nullptr, const QString& TepMacDinh = QString(), bool TrongTrangChinh = false, std::function<void(const NhanVienYTe&)> MoLichSu = {}, std::function<void()> MoTrangLich = {});
    void ChonTrang(int ChiSo, const QString& Ten);
    void DatMaQuanLy(const std::string& Ma);
    bool ChoPhepDong();
    bool LuuTruocKhiDoiVaiTro();
    bool LuuNhanSu(const QString& Tep);
    bool NapNhanSu(const QString& Tep);
    bool LuuTep(const QString& Tep);
    bool NapTep(const QString& Tep);
    const AdminData& LayDuLieu() const { return DuLieu; }
};
