
#pragma once
#include "repository/AdminFileManager.h"
#include <string>
#include <QDialog>
#include <QDate>
#include <functional>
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


class AdminPanel : public QDialog {
    bool TrongTrangChinh = false;
    AdminData DuLieu;
    Schedule LichTuan, LichLanCan;
    std::string MaQuanLyHienTai;
    QString DuongDan;
    std::function<void(const NhanVienYTe&)> MoLichSu;
    std::function<void()> MoTrangLich;
    bool DaSua = false;
    bool LoiTepLienKet = false;
    QPushButton* NutLuu;
    QLabel *ThongBao;
    QLabel *TieuDe;
    QWidget *ChonTuan;
    QWidget *KhungNhapNhanSu, *KhungNhapCa;
    QPushButton *NutNapMau, *NutTuanTruoc, *NutTuanSau, *NutThemCa, *NutXoaCa, *NutXemPhanCong;
    QPushButton* NutDeXuatLich;
    QStackedWidget *CacTrang = nullptr;
    QTabWidget *CacTab = nullptr;
    QBoxLayout *BoCucNhanSu = nullptr, *BoCucTuan = nullptr;
    QLabel *TrangThaiTep;
    QLabel *SoNhanSu, *SoCa, *SoPhanCong, *BuocTiep;
    QLabel *ChiTietNhanSu, *ChiTietCa, *ChiTietPhanCong;
    QLabel *TomTatCa, *CaChuaXep, *LichTuanTrong, *ChuThichCaDem;
    QDateEdit *Tuan;
    QDate TuanDangXem;
    QTableWidget *BangNhanSu, *BangCa, *BangLich;
    QTabBar *NhomNhanSu;
    QLineEdit *TimNhanSu;
    QLineEdit *MaNV, *TenNV, *ChuyenKhoa, *MaCa;
    QComboBox *LoaiNV, *CapNV, *NgayCa, *ChonNguoiThay;
    QSpinBox *KinhNghiem, *SoBS, *SoDD, *GioMongDau, *GioMongCuoi;
    QDoubleSpinBox *DiemNen;
    QTimeEdit *GioDau, *GioCuoi;
    QCheckBox *TruongCa, *MongCuoiTuan, *DangKyDuPhong;
    QFormLayout *BieuMauNhanSu = nullptr, *BieuMauCa = nullptr;
    void ThemTrang(QWidget* NoiDung, const QString& Ten);
    void TaoNhanSu();
    void TaoCa();
    void TaoLich();
    void LamMoi();
    void LamMoiNhanSu();
    void LamMoiLichTuan();
    void CapNhatLichCa();
    void HienChiTietCa();
    void XoaCa();
    void XemPhanCong();
    const Shift* CaDangChon() const;
    void GhiLichTuan(const Schedule& LichMoi);
    const NhanVienYTe* NhanVienDangChon() const;
    void BaoLoi(const char* Loi);
    void ThemNhanSu(bool CapNhat = false);
    void CapNhatSangLoc(int Lenh);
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
