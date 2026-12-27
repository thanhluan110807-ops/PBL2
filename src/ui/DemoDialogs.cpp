#include <QWidget>
#include <QString>
#include <QObject>
#include <QListWidgetItem>
#include <QVariant>
#include "ui/DemoWindow.h"
#include "ui/DemoStyle.h"
#include "model/Date.h"
#include "model/Gender.h"
#include "model/Patient.h"
#include "model/NhomTuoi.h"
#include "model/NhanVienYTe.h"
#include "service/TriageService.h"
#include "service/VisitSearchService.h"
#include "model/Visit.h"
#include "dsa/HashTable.h"
#include "dsa/Vector.h"
#include "util/My_stdexcept.h"
#include <ctime>
#include <string>
#include <QComboBox>
#include <QCheckBox>
#include <QDate>
#include <QDialog>
#include <QFormLayout>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QLocale>
#include <QListWidget>
#include <QMessageBox>
#include <QPushButton>
#include <QScrollArea>
#include <QScrollBar>
#include <QSignalBlocker>
#include <QSizePolicy>
#include <QStatusBar>
#include <QVBoxLayout>
using namespace DemoUi;
namespace {
QLabel* ThemVanBan(QVBoxLayout* Cot, const QString& Chuoi, const char* Ma = "") {
    auto* N=Nhan(Chuoi); N->setObjectName(Ma);
    N->setWordWrap(true); N->setAlignment(Qt::AlignLeft|Qt::AlignTop);
    N->setTextInteractionFlags(Qt::TextSelectableByMouse|Qt::TextSelectableByKeyboard);
    Cot->addWidget(N); return N;
}
QLabel* ThemThongTin(QVBoxLayout* Cot, const QString& Ten, const QString& GiaTri, const char* Ma = "") {
    return ThemVanBan(Cot,Ten+": "+GiaTri,Ma);
}
QString MoTaGoiY(const TriageAssessment& A) {
    if (A.LayMucNhomChinh() == 0)
        return A.LaySinhHieu().CoDauHieuNguyCap()
            ? "Chưa rõ tuổi. Dấu hiệu nguy cấp chung: mức 1, cần xử trí ngay."
            : "Chưa rõ tuổi. Chưa có mức gợi ý theo tuổi.";
    QString Chuoi = QString("%1: mức %2").arg(LayTenNhomTuoi(A.LayNhomTuoi())).arg(A.LayMucNhomChinh());
    if (A.LayMucNhomThuHai())
        Chuoi += QString("\n%1: mức %2").arg(LayTenNhomTuoi(A.LayNhomTuoiThuHai())).arg(A.LayMucNhomThuHai());
    if (A.HaiMucKhacNhau()) Chuoi += "\nHai nhóm cho kết quả khác nhau.";
    return Chuoi;
}
void ThemKetQuaDanhGia(QVBoxLayout* The, const TriageAssessment& A) {
    QString Nguoi = A.LaBacSiDanhGia() ? "Bác sĩ phụ trách khám" : "Điều dưỡng";
    if (A.LaDanhGiaBacSiKhiCho()) Nguoi = "Bác sĩ đánh giá tại hàng chờ";
    ThemThongTin(The, Nguoi, Chu(A.LayMaNguoiDanhGia()));
    ThemThongTin(The, "Gợi ý theo dữ liệu lúc đo", MoTaGoiY(A));
    ThemThongTin(The, A.DaXacNhanMuc() ? "Mức xác nhận" : "Mức tự động", QString::number(A.LayMuc()));
    if (A.CoTuoiCuThe())
        ThemThongTin(The,"Tuổi khi đánh giá",QString::number(A.LayTuoi())+
            (A.LaTuoiUocLuong() ? " (ước lượng trong dữ liệu cũ)" : " (theo ngày sinh)"));
    if (!A.LayLyDo().empty()) ThemThongTin(The, "Lý do / kết quả đánh giá lại", Chu(A.LayLyDo()));
    if (A.CoYeuCauDanhGiaLai()) ThemVanBan(The, "Nhân viên yêu cầu đánh giá lại.");
    if (!CanhBaoPhanLoai(A).isEmpty()) ThemThongTin(The, "Cảnh báo lúc đánh giá", CanhBaoPhanLoai(A));
}
QString HienThiSpO2(double GiaTri) {
    return QLocale::c().toString(GiaTri, 'g', QLocale::FloatingPointShortest) + "%";
}
void ThemSinhHieu(QVBoxLayout* The, const VitalSigns& S) {
    ThemThongTin(The,"Mạch",QString::number(S.LayNhipTim())+" lần/phút","danhGiaNhipTim");
    ThemThongTin(The,"Huyết áp tâm thu",QString::number(S.LayHuyetApTamThu())+" mmHg");
    ThemThongTin(The, "Huyết áp tâm trương", S.CoHuyetApTamTruong()
        ? QString::number(S.LayHuyetApTamTruong()) + " mmHg" : "Chưa ghi nhận");
    ThemThongTin(The,"Nhịp thở",QString::number(S.LayNhipTho())+" lần/phút");
    ThemThongTin(The,"SpO₂",HienThiSpO2(S.LaySpo2()));
    ThemThongTin(The,"GCS",QString::number(S.LayDiemGcs()));
}
QVBoxLayout* ThemThe(QVBoxLayout* Cot) {
    auto* The=new QFrame; The->setObjectName("card");
    auto* NoiDung=new QVBoxLayout(The);
    NoiDung->setContentsMargins(16,14,16,14); NoiDung->setSpacing(8);
    NoiDung->setAlignment(Qt::AlignTop); Cot->addWidget(The); return NoiDung;
}

struct KhungHop {
    QDialog Hop;
    QVBoxLayout *NoiDung;
    QWidget *VungNhap;
    QFormLayout *Form;
    QHBoxLayout *Chan;
    QLabel *Loi;
    void ChuLon() {
        Hop.setStyleSheet(R"(
QWidget { font-size:18px; }
QLabel[role="section"] { font-size:24px; }
QLabel[role="muted"], QLabel[role="error"] { font-size:16px; }
QLabel[role="inputHint"] { font-size:14px; color:#686571; }
QPushButton, QLineEdit, QComboBox { font-size:18px; }
)");
    }
    KhungHop(QWidget *Cha, const QString &Ten, const QString &MoTa, bool DocChiTiet = false) : Hop(Cha) {
        Hop.setObjectName("demoDialog"); Hop.setWindowTitle(Ten);
        Hop.resize(qMin(760, Cha->width() - 24), qMin(DocChiTiet ? 760 : 850, Cha->height() - 48));
        if (DocChiTiet) ChuLon();
        auto *Goc = new QVBoxLayout(&Hop);
        if (DocChiTiet) { Goc->setContentsMargins(20,20,20,16); Goc->setSpacing(12); }
        Goc->addWidget(Nhan(Ten, "section"));
        auto *Phu = Nhan(MoTa, "muted"); Phu->setWordWrap(true); Goc->addWidget(Phu);
        auto *Cuon = new QScrollArea;
        Cuon->setObjectName("dialogScroll");
        Cuon->setWidgetResizable(true);
        auto *Than = new QWidget;
        Than->setObjectName("dialogContent");
        NoiDung = new QVBoxLayout(Than);

        NoiDung->setAlignment(Qt::AlignTop); NoiDung->setSpacing(12);
        VungNhap = new QWidget; VungNhap->setObjectName("dialogForm");
        Form = new QFormLayout(VungNhap); Form->setContentsMargins(0,0,0,0);
        Form->setRowWrapPolicy(DocChiTiet ? QFormLayout::WrapAllRows : QFormLayout::WrapLongRows);
        Form->setVerticalSpacing(10);
        Form->setFieldGrowthPolicy(QFormLayout::AllNonFixedFieldsGrow);
        NoiDung->addWidget(VungNhap); VungNhap->setVisible(!DocChiTiet);
        Loi = Nhan("", "error"); Loi->setObjectName("loiTong"); Loi->setWordWrap(true);
        NoiDung->addWidget(Loi); Loi->hide();
        Cuon->setWidget(Than); Goc->addWidget(Cuon,1);
        Chan = new QHBoxLayout; Goc->addLayout(Chan);
        auto *Dong = Nut("Đóng", "dongHop"); Chan->addWidget(Dong);
        QObject::connect(Dong, &QPushButton::clicked, &Hop, &QDialog::reject);
    }
    QLineEdit *Truong(const char *Ma, const QString &Ten, const QString &GiaTri = "", const QString &GoiY = "") {
        auto *E = new QLineEdit(GiaTri); E->setObjectName(Ma); E->setAccessibleName(Ten);
        Form->addRow(Ten,E);
        if (!GoiY.isEmpty()) {
            auto* GoiYTruong=Nhan(GoiY,"inputHint"); GoiYTruong->setObjectName(QString(Ma)+"Hint");
            GoiYTruong->setWordWrap(true); Form->addRow(GoiYTruong);
            E->setAccessibleDescription(GoiY);
        }
        return E;
    }
    QPushButton *Luu(const QString &Ten) {
        auto *N = Nut(Ten, "luu", true); Chan->addWidget(N); return N;
    }
    void BaoLoi(const My_stdexcept &E) { Loi->setText(QString::fromUtf8(E.LayThongBao())); Loi->show(); }
    void VanBan(const QString &Chuoi) {
        ThemVanBan(NoiDung,Chuoi);
    }
};
std::string Doc(QLineEdit *E) { return E->text().trimmed().toStdString(); }
void BaoLoi(const char *Chuoi) { throw My_stdexcept(My_stdexcept::LoaiLoi::DoiSoKhongHopLe, Chuoi); }
Date DocNgay(QLineEdit *E) {
    const QDate D = QDate::fromString(E->text().trimmed(), "dd/MM/yyyy");
    if (!D.isValid()) BaoLoi("Ngay sinh khong hop le: nhap dd/MM/yyyy");
    return {D.day(), D.month(), D.year()};
}
int DocSo(QLineEdit *E) {
    bool HopLe = false; const int So = E->text().trimmed().toInt(&HopLe);
    if (!HopLe) BaoLoi("Can nhap so nguyen hop le vao cac truong so do");
    return So;
}
QComboBox* TaoNhomTuoi(KhungHop& K, NhomTuoi Nhom = NhomTuoi::ChuaXacDinh) {
    auto* Chon = new QComboBox;
    Chon->setObjectName("NhomTuoiDuKien");
    const NhomTuoi CacNhom[] = {NhomTuoi::ChuaXacDinh, NhomTuoi::Duoi1, NhomTuoi::Tu1Den5,
        NhomTuoi::Tu6Den12, NhomTuoi::Tu13Den64, NhomTuoi::Tu65TroLen};
    for (NhomTuoi GiaTri : CacNhom)
        Chon->addItem(LayTenNhomTuoi(GiaTri), static_cast<int>(GiaTri));
    Chon->setCurrentIndex(Chon->findData(static_cast<int>(Nhom)));
    Chon->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
    Chon->setMinimumContentsLength(16);
    Chon->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    K.Form->addRow("Nhóm tuổi dự kiến", Chon);
    return Chon;
}
// Chỉ cho chọn nhóm kề nhóm chính để tránh ghi một khoảng tuổi rời rạc.
QComboBox* TaoNhomThuHai(KhungHop& K, QComboBox* Chinh) {
    auto* ThuHai = new QComboBox;
    ThuHai->setObjectName("NhomTuoiThuHai");
    ThuHai->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
    ThuHai->setMinimumContentsLength(16);
    const auto Nap = [Chinh, ThuHai] {
        const int Cu = ThuHai->currentData().toInt(), Nhom = Chinh->currentData().toInt();
        ThuHai->clear();
        ThuHai->addItem("Không chọn thêm", 0);
        for (int I = 1; I < Chinh->count(); ++I) {
            if (Nhom > 0 && (I == Nhom - 1 || I == Nhom + 1))
                ThuHai->addItem(Chinh->itemText(I), Chinh->itemData(I));
        }
        ThuHai->setCurrentIndex(qMax(0, ThuHai->findData(Cu)));
    };
    QObject::connect(Chinh, qOverload<int>(&QComboBox::currentIndexChanged), &K.Hop, Nap);
    Nap();
    K.Form->addRow("Nhóm liền kề nếu chưa chắc", ThuHai);
    return ThuHai;
}
QString MoTaNhom(const Patient& P) {
    QString Chuoi = LayTenNhomTuoi(P.LayNhomTuoiDuKien());
    if (P.LayNhomTuoiThuHai() != NhomTuoi::ChuaXacDinh)
        Chuoi += QString(" hoặc ") + LayTenNhomTuoi(P.LayNhomTuoiThuHai());
    return Chuoi;
}
QComboBox *TaoGioiTinh(KhungHop &K, Gender GiaTri = Gender::ChuaXacDinh) {
    auto *E = new QComboBox;
    E->setObjectName("GioiTinh"); E->setAccessibleName("Giới tính");
    E->addItems({"Nam", "Nữ", "Khác", "Chưa xác định"});
    E->setCurrentIndex(static_cast<int>(GiaTri)); K.Form->addRow("Giới tính", E); return E;
}
QString NgaySinh(const Patient &P) {
    if (!P.CoNgaySinh()) return "";
    const Date D = P.LayNgaySinh(); return QDate(D.Nam, D.Thang, D.Ngay).toString("dd/MM/yyyy");
}
}

void DemoWindow::MoTiepNhan() {
    if (!LaDieuDuongThaoTac() || !CoTheThayDoi()) return;
    KhungHop K(this, "Tiếp nhận bệnh nhân", "Mã bệnh nhân và mã lần khám là hai mã riêng. Chọn đúng hồ sơ cũ trước khi tiếp nhận.");
    K.ChuLon();
    K.Hop.setStyleSheet(K.Hop.styleSheet()+R"(
QLineEdit:read-only, QLineEdit:disabled, QComboBox:disabled { background:#ECEBF0; color:#514B61; border-color:#DCD7E6; }
QListWidget#chonHoSo { background:white; border:1px solid #D6D1DE; border-radius:8px; padding:4px; }
QListWidget#chonHoSo::item { padding:6px; }
QListWidget#chonHoSo::item:selected { background:#EEE9FA; color:#593AB8; }
)");
    auto *CheDo = new QComboBox;
    CheDo->setObjectName("cheDo"); CheDo->addItems({"Tạo hồ sơ mới", "Chọn hồ sơ đã có"});
    K.Form->addRow("Cách tiếp nhận", CheDo);
    auto* VungChon=new QWidget; VungChon->setObjectName("vungChonHoSoCu");
    auto* CotChon=new QVBoxLayout(VungChon); CotChon->setContentsMargins(0,0,0,0); CotChon->setSpacing(8);
    auto* Tim=new QLineEdit; Tim->setObjectName("timHoSo");
    Tim->setAccessibleName("Tìm hồ sơ cũ theo tên / CCCD / mã");
    Tim->setPlaceholderText("Nhập tên, CCCD hoặc mã bệnh nhân…");
    Tim->setClearButtonEnabled(true);
    auto* NhanTim=Nhan("Tìm hồ sơ cũ theo tên / CCCD / mã"); NhanTim->setBuddy(Tim);
    CotChon->addWidget(NhanTim); CotChon->addWidget(Tim);
    auto *DanhSach = new QListWidget; DanhSach->setObjectName("chonHoSo");
    DanhSach->setAccessibleName("Danh sách hồ sơ bệnh nhân cũ");
    DanhSach->setMaximumHeight(160); CotChon->addWidget(DanhSach);
    auto* KhongCoHoSo = Nhan("Không tìm thấy hồ sơ phù hợp.", "muted");
    KhongCoHoSo->setObjectName("khongCoHoSo");
    CotChon->addWidget(KhongCoHoSo);
    K.Form->addRow(VungChon);
    auto* HuongDan=Nhan("", "muted"); HuongDan->setWordWrap(true); K.Form->addRow(HuongDan);
    auto *Ma = K.Truong("MaBenhNhan", "Mã bệnh nhân (tự động)");
    auto *Ten = K.Truong("HoTen", "Họ tên (để trống nếu chưa rõ)");
    auto *Gioi = TaoGioiTinh(K);
    auto *Sinh = K.Truong("NgaySinh", "Ngày sinh dd/MM/yyyy");
    auto* Nhom = TaoNhomTuoi(K);
    auto* ThuHai = TaoNhomThuHai(K, Nhom);
    auto *Cccd = K.Truong("CanCuoc", "CCCD");
    auto *DiUng = K.Truong("DiUng", "Dị ứng");
    auto *TienSu = K.Truong("TienSu", "Tiền sử bệnh");
    auto *MaLuot = K.Truong("MaLanKham", "Mã lần khám (tự động)");
    Ma->setReadOnly(true); Ma->setPlaceholderText("Tự cấp khi tiếp nhận");
    MaLuot->setReadOnly(true); MaLuot->setPlaceholderText("Tự cấp khi tiếp nhận");
    auto *TrieuChung = K.Truong("TrieuChung", "Triệu chứng / lý do khám *");
    K.VanBan("Có thể tiếp nhận và đánh giá ban đầu ngay khi chưa rõ tuổi.");
    auto *Luu = K.Luu("Tiếp nhận và mở lần khám");
    const auto LayMaHoSoDaChon = [&] {

        const auto* Dong = DanhSach->selectedItems().value(0);
        return Dong ? Dong->data(Qt::UserRole).toString().toStdString() : std::string{};
    };
    const auto CapNhatKhoaNhom = [&](bool Moi, const Patient* P) {
        const bool CoTheNhap = Sinh->text().trimmed().isEmpty() && (Moi || P);
        Nhom->setEnabled(CoTheNhap && (Moi || !P->CoNhomTuoiDuKien()));
        ThuHai->setEnabled(CoTheNhap && (Moi || P->LayNhomTuoiThuHai() == NhomTuoi::ChuaXacDinh));
    };
    const auto DienThongTin=[&] {
        const bool Moi=CheDo->currentIndex()==0;
        const Patient* P = Moi ? nullptr : Registry.TimBenhNhan(LayMaHoSoDaChon());
        const auto Dat=[&](QLineEdit* O, const QString& GiaTri, bool DaBiet) {
            O->setText(GiaTri); O->setEnabled(Moi || P!=nullptr);
            O->setReadOnly(!Moi && DaBiet);
            O->setToolTip(!Moi && DaBiet ? "Thông tin đã có trong hồ sơ; được giữ nguyên khi tiếp nhận lại." : "");
        };
        Dat(Ma,P ? Chu(P->LayMaDinhDanh()) : "",P!=nullptr);
        Ma->setReadOnly(true);
        Dat(Ten,P ? Chu(P->LayHoTen()) : "",P && !P->LayHoTen().empty());
        Dat(Sinh,P ? NgaySinh(*P) : "",P && P->CoNgaySinh());
        Nhom->setCurrentIndex(Nhom->findData(static_cast<int>(P ? P->LayNhomTuoiDuKien() : NhomTuoi::ChuaXacDinh)));
        CapNhatKhoaNhom(Moi, P);
        ThuHai->setCurrentIndex(ThuHai->findData(P ? static_cast<int>(P->LayNhomTuoiThuHai()) : 0));
        Dat(Cccd,P ? Chu(P->LaySoCanCuoc()) : "",P && !P->LaySoCanCuoc().empty());
        Dat(DiUng,P ? Chu(P->LayThongTinDiUng()) : "",P && !P->LayThongTinDiUng().empty());
        Dat(TienSu,P ? Chu(P->LayTienSuBenh()) : "",P && !P->LayTienSuBenh().empty());
        Gioi->setCurrentIndex(static_cast<int>(P ? P->LayGioiTinh() : Gender::ChuaXacDinh));
        Gioi->setEnabled(Moi || (P && P->LayGioiTinh()==Gender::ChuaXacDinh));
        Gioi->setToolTip(!Moi && P && !Gioi->isEnabled() ? "Giới tính đã có trong hồ sơ." : "");
        static_cast<QLabel*>(K.Form->labelForField(Ma))->setText(Moi ? "Mã bệnh nhân (tự động)" : "Mã bệnh nhân");
        Luu->setEnabled(Moi || P!=nullptr);
        K.Loi->clear(); K.Loi->hide();
    };
    const auto TimLai = [&] {
        const QSignalBlocker ChanTinHieu(DanhSach);
        DanhSach->clear();
        const QString TuKhoa = ChuanHoa(Tim->text().simplified());
        if (!TuKhoa.isEmpty()) {
            const QString DauTu = " " + TuKhoa;
            int SoDongUuTien = 0;
            const auto CacHoSo = Registry.LayDanhSachBenhNhan();
            for (int I = 0; I < CacHoSo.KichThuoc(); ++I) {
                const Patient &P = *CacHoSo[I];
                const QString MaHoSo = Chu(P.LayMaDinhDanh());
                const QString HoTen = Chu(P.LayHoTen());
                const QString CanCuoc = Chu(P.LaySoCanCuoc());
                const QString TenTim = " " + ChuanHoa(HoTen.simplified());
                const QString MaTim = ChuanHoa(MaHoSo);
                if (!TenTim.contains(TuKhoa) && !MaTim.contains(TuKhoa) && !CanCuoc.contains(TuKhoa)) continue;

                QString NoiDung = MaHoSo;
                if (!HoTen.isEmpty()) NoiDung += " · " + HoTen;
                if (!CanCuoc.isEmpty()) NoiDung += " · " + CanCuoc;
                auto* Dong = new QListWidgetItem(NoiDung);
                Dong->setData(Qt::UserRole, MaHoSo);

                if (TenTim.contains(DauTu) || MaTim.startsWith(TuKhoa) || CanCuoc.startsWith(TuKhoa))
                    DanhSach->insertItem(SoDongUuTien++, Dong);
                else
                    DanhSach->addItem(Dong);
            }
        }
        DanhSach->setVisible(DanhSach->count() > 0);
        KhongCoHoSo->setVisible(!TuKhoa.isEmpty() && DanhSach->count() == 0);
        DanhSach->scrollToTop();

        DienThongTin();
    };
    connect(Sinh, &QLineEdit::textChanged, &K.Hop, [&] {
        const bool Moi = CheDo->currentIndex() == 0;
        const Patient* P = Moi ? nullptr : Registry.TimBenhNhan(LayMaHoSoDaChon());
        CapNhatKhoaNhom(Moi, P);
    });
    connect(Tim, &QLineEdit::textChanged, &K.Hop, TimLai);
    connect(DanhSach, &QListWidget::itemSelectionChanged, &K.Hop, DienThongTin);
    const auto DoiCheDo = [&] {
        const bool Moi = CheDo->currentIndex() == 0;
        VungChon->setVisible(!Moi);
        HuongDan->setText(Moi ? "Nhập thông tin người bệnh và lần khám mới." :
            "Chọn đúng người từ danh sách. Ô xám là thông tin đã có; ô trắng có thể bổ sung.");
        if (Moi) DienThongTin();
        else {
            TimLai();
            Tim->setFocus();
        }
    };
    connect(CheDo, qOverload<int>(&QComboBox::currentIndexChanged), &K.Hop, DoiCheDo); DoiCheDo();
    const auto DocHoSo=[&](const std::string& MaHoSo) {
        const Gender G=static_cast<Gender>(Gioi->currentIndex());
        Patient P=Doc(Sinh).empty() ? Patient(MaHoSo,Doc(Ten),G,Doc(Cccd))
            : Patient(MaHoSo,Doc(Ten),G,DocNgay(Sinh),Doc(Cccd));
        if (!P.CoNgaySinh()) P.DatNhomTuoiDuKien(static_cast<NhomTuoi>(Nhom->currentData().toInt()),
                                                  static_cast<NhomTuoi>(ThuHai->currentData().toInt()));
        P.CapNhatThongTinDiUng(Doc(DiUng)); P.CapNhatTienSuBenh(Doc(TienSu));
        return P;
    };
    connect(Luu, &QPushButton::clicked, &K.Hop, [&] {
        try {
            if (Doc(TrieuChung).empty()) BaoLoi("Nhap trieu chung");
            const std::string MaLanMoi = Registry.TaoMaLanKham();
            std::string MaChon;
            if (CheDo->currentIndex() == 1) {
                MaChon = LayMaHoSoDaChon();
                if (MaChon.empty()) BaoLoi("Chon dung ho so benh nhan truoc");
                Registry.BoSungThongTinConThieu(MaChon,DocHoSo(MaChon));
                if (!DanhDauThayDoi()) { K.Hop.accept(); return; }
                DienThongTin();
            } else {
                Patient P=DocHoSo(Registry.TaoMaBenhNhan());
                Registry.ThemBenhNhan(P); MaChon = P.LayMaDinhDanh();
                if (!DanhDauThayDoi()) { K.Hop.accept(); return; }

                CheDo->setCurrentIndex(1);
                Tim->setText(Chu(MaChon));
                for (int I = 0; I < DanhSach->count(); ++I)
                    if (DanhSach->item(I)->data(Qt::UserRole).toString() == Chu(MaChon)) {
                        DanhSach->setCurrentRow(I);
                        break;
                    }
            }
            DichVu.TiepNhan(MaLanMoi, MaChon, std::time(nullptr), Doc(TrieuChung));
            DanhDauThayDoi();
            K.Hop.accept();
        } catch (const My_stdexcept &E) { K.BaoLoi(E); }
    });
    K.Hop.exec(); LamMoi();
}

void DemoWindow::MoXacNhanMucBacSi(const Visit& V) {
    const auto& A = V.LayDanhGiaGanNhat();
    const auto& S = A.LaySinhHieu();
    KhungHop K(this, "Xác nhận mức phân loại", Chu(V.LayMaLanKham()) +
        QString(" · Mức hiện tại %1").arg(A.LayMuc()));
    K.ChuLon();
    K.Hop.resize(K.Hop.width(), qMin(K.Hop.height(), 560));
    auto* LucDo = Nhan(ThoiDiem(A.LayThoiDiemDo()) + " (UTC+7)");
    K.Form->addRow("Thời điểm đo sinh hiệu", LucDo);
    const auto HuyetAp = S.CoHuyetApTamTruong()
        ? QString("Huyết áp %1/%2 mmHg").arg(S.LayHuyetApTamThu()).arg(S.LayHuyetApTamTruong())
        : QString("HA tâm thu %1 mmHg · Tâm trương chưa ghi nhận").arg(S.LayHuyetApTamThu());
    auto* SoDo = Nhan(QString("Mạch %1 lần/phút\n%2\nNhịp thở %3 lần/phút · SpO₂ %4 · GCS %5")
        .arg(S.LayNhipTim()).arg(HuyetAp).arg(S.LayNhipTho()).arg(HienThiSpO2(S.LaySpo2())).arg(S.LayDiemGcs()));
    SoDo->setWordWrap(true); SoDo->setObjectName("sinhHieuDaDo");
    K.Form->addRow("Sinh hiệu đã ghi", SoDo);
    auto* GoiY = Nhan(MoTaGoiY(A), "notice");
    GoiY->setWordWrap(true); GoiY->setObjectName("goiYPhanLoai");
    K.Form->addRow("Gợi ý lúc đo", GoiY);
    auto* Muc = new QComboBox;
    Muc->setObjectName("MucXacNhan"); Muc->addItem("Chọn mức");
    for (int I = 1; I <= 5; ++I) Muc->addItem(QString("Mức %1").arg(I));
    if (S.CoDauHieuNguyCap()) {
        Muc->setCurrentIndex(1); Muc->setEnabled(false);
        K.Form->addRow(Nhan("Dấu hiệu nguy cấp trong lần đo: cần xử trí ngay ở mức 1.", "error"));
    }
    K.Form->addRow("Mức bác sĩ xác nhận", Muc);
    auto* GhiChu = K.Truong("LyDoXacNhan", "Ghi chú (tùy chọn)");
    auto* Luu = K.Luu("Xác nhận mức");
    connect(Luu, &QPushButton::clicked, &K.Hop, [&] {
        try {
            DichVu.BacSiXacNhanMuc(V.LayMaLanKham(), std::time(nullptr), MaNguoiDung,
                                  Muc->currentIndex(), Doc(GhiChu));
            DanhDauThayDoi(); K.Hop.accept();
        } catch (const My_stdexcept& E) { K.BaoLoi(E); }
    });
    if (K.Hop.exec() == QDialog::Accepted) LamMoi();
}

void DemoWindow::MoDanhGia(const std::string &MaLanKham) {
    const Visit* V = Registry.TimLanKham(MaLanKham);
    if (!V || !CoTheThayDoi()) return;
    if (VaiTroHienTai == VaiTro::BacSi) {
        if (V->ChoPhepBacSiDanhGiaLai(MaNguoiDung)) MoXacNhanMucBacSi(*V);
        return;
    }
    const bool DangCho = V->LayTrangThai() == VisitStatus::ChoKhamLanDau || V->LayTrangThai() == VisitStatus::ChoKhamQuayLai;
    if (!LaDieuDuongThaoTac() || !DangCho) return;
    KhungHop K(this, "Đánh giá sinh hiệu", Chu(MaLanKham) + " · Nhập số đo mới và xác nhận mức phân loại.");
    K.ChuLon();
    K.Form->setRowWrapPolicy(QFormLayout::WrapAllRows);
    K.Form->setLabelAlignment(Qt::AlignLeft|Qt::AlignTop);
    K.Form->setVerticalSpacing(6);
    auto *Mach = K.Truong("Mach", "Mạch (lần/phút)", "", "Hợp lệ: 0–300 lần/phút, số nguyên.");
    auto *Ha = K.Truong("HuyetAp", "Huyết áp tâm thu (mmHg)", "", "Hợp lệ: 0–300 mmHg, số nguyên.");
    auto *TamTruong = K.Truong("HuyetApTamTruong", "Huyết áp tâm trương (mmHg)", "",
        "Số nguyên từ 0 đến giá trị tâm thu. Để trống nếu chưa có số đo.");
    auto *Tho = K.Truong("NhipTho", "Nhịp thở (lần/phút)", "", "Hợp lệ: 0–120 lần/phút, số nguyên.");
    auto *Spo = K.Truong("SpO2", "SpO₂ (%)", "", "Hợp lệ: 0–100% (ví dụ 98,5 hoặc 98.5).");
    auto *Gcs = K.Truong("GCS", "GCS (3–15)", "", "Hợp lệ: 3–15 điểm, số nguyên.");
    const Patient *P = Registry.TimBenhNhan(V->LayMaBenhNhan());
    if (V->SoDanhGia() && V->LayDanhGiaGanNhat().CanDanhGiaLai())
        K.VanBan("Lượt này cần đánh giá lại. Ghi số đo mới và xác nhận mức.");
    auto* GoiY = Nhan("", "notice");
    GoiY->setWordWrap(true); GoiY->setObjectName("goiYPhanLoai"); K.Form->addRow(GoiY);
    auto* ChonMuc = new QComboBox;
    ChonMuc->setObjectName("MucXacNhan"); ChonMuc->addItem("Chọn mức");
    for (int I = 1; I <= 5; ++I) ChonMuc->addItem(QString("Mức %1").arg(I));
    K.Form->addRow("Mức xác nhận", ChonMuc);
    auto* LyDo = K.Truong("LyDoXacNhan", "Lý do xác nhận / kết quả đánh giá lại", "",
                          "Chỉ bắt buộc khi mức xác nhận khác mức hệ thống gợi ý.");
    auto* XemLai = new QCheckBox("Yêu cầu nhân viên có kinh nghiệm đánh giá lại");
    K.Form->addRow(XemLai);
    const auto DocSinhHieu = [&] {
        bool HopLe = false; const double S = QString(Spo->text()).replace(',', '.').toDouble(&HopLe);
        if (!HopLe) BaoLoi("Nhập SpO₂ hợp lệ");
        const int Tim = DocSo(Mach), Ap = DocSo(Ha), NhipTho = DocSo(Tho), DiemGcs = DocSo(Gcs);
        // Ô trống giữ trạng thái chưa ghi nhận tâm trương.
        if (TamTruong->text().trimmed().isEmpty()) return VitalSigns(Tim, Ap, NhipTho, S, DiemGcs);
        return VitalSigns(Tim, Ap, NhipTho, S, DiemGcs, DocSo(TamTruong));
    };
    bool DaChonMuc = false;
    bool CanChonLai = false;
    const auto GhiNhanLuaChon = [&] {
        DaChonMuc = true;
        CanChonLai = false;
    };
    connect(ChonMuc, qOverload<int>(&QComboBox::currentIndexChanged), &K.Hop, GhiNhanLuaChon);
    connect(ChonMuc, qOverload<int>(&QComboBox::activated), &K.Hop, GhiNhanLuaChon);
    const auto CapNhatGoiY = [&] {
        bool CoGcs = false, CoSpo = false;
        const int Diem = Gcs->text().toInt(&CoGcs);
        const double Oxy = QString(Spo->text()).replace(',', '.').toDouble(&CoSpo);
        // Hiện dấu hiệu chung ngay khi nhập, kể cả lúc các ô khác còn trống.
        const bool NguyCap = (CoGcs && VitalSigns::GcsNguyCap(Diem)) || (CoSpo && VitalSigns::Spo2NguyCap(Oxy));
        QString TomTat;
        int Muc = 0;
        try {
            const auto A = TriageAssessment::DuKien(*P, DocSinhHieu(), std::time(nullptr), MaNguoiDung);
            TomTat = MoTaGoiY(A);
            if (!A.LayMucNhomThuHai()) Muc = A.LayMucDeXuat();
            const auto CanhBao = CanhBaoPhanLoai(A);
            if (!CanhBao.isEmpty()) TomTat += "\n" + CanhBao;
        } catch (const My_stdexcept&) {
            TomTat = "Nhập đủ sinh hiệu hợp lệ để xem gợi ý.";
        }
        // Tách thao tác tự điền khỏi mức mà nhân viên đã chủ động chọn.
        const QSignalBlocker ChanTuDien(ChonMuc);
        if (NguyCap) {
            ChonMuc->setCurrentIndex(1);
            TomTat.prepend("Cần xử trí ngay · Mức 1\n");
        } else {
            if (!ChonMuc->isEnabled()) {
                CanChonLai = true;
                DaChonMuc = false;
            }
            if (CanChonLai) {
                ChonMuc->setCurrentIndex(0);
                TomTat += "\nSố đo đã thay đổi, hãy chọn lại mức xác nhận.";
            } else if (!DaChonMuc) ChonMuc->setCurrentIndex(Muc);
        }
        GoiY->setText(TomTat);
        ChonMuc->setEnabled(!NguyCap);
    };
    for (auto* O : {Mach, Ha, TamTruong, Tho, Spo, Gcs}) connect(O, &QLineEdit::textChanged, &K.Hop, CapNhatGoiY);
    CapNhatGoiY();
    auto* Luu = K.Luu("Xác nhận mức");
    connect(Luu, &QPushButton::clicked, &K.Hop, [&] {
        try {
            const auto SoDo = DocSinhHieu();
            DichVu.XacNhanDanhGia(MaLanKham, SoDo, std::time(nullptr), MaNguoiDung,
                                 ChonMuc->currentIndex(), Doc(LyDo), XemLai->isChecked());
            DanhDauThayDoi();
            K.Hop.accept();
        } catch (const My_stdexcept &E) { K.BaoLoi(E); }
    });
    if (K.Hop.exec() == QDialog::Accepted) {
        LamMoi(); if (DaThayDoi) return;
        const auto& A = V->LayDanhGiaGanNhat();
        statusBar()->showMessage(QString("Đã xác nhận mức %1. ").arg(A.LayMuc()) + CanhBaoPhanLoai(A), 8000);
    }
}

void DemoWindow::MoLichSuNhanVien(const NhanVienYTe &NhanVien) {
    if (VaiTroHienTai != VaiTro::QuanLy) return;
    const bool LaBacSi = NhanVien.LayLoaiNhanVien() == StaffType::BacSi;
    const auto &Ma = NhanVien.LayMaDinhDanh();
    KhungHop K(this, LaBacSi ? "Lần khám đã tham gia" : "Lịch sử đánh giá sinh hiệu",
               Chu(NhanVien.LayHoTen()) + " · " + Chu(Ma), true);
    K.Hop.setObjectName("staffHistoryDialog");


    const auto TaoNutChiTiet = [&](const std::string& MaLanKham, const QString& Ten) {
        auto *Xem = Nut(Ten, "staffHistoryDetails");
        Xem->setAccessibleName("Xem chi tiết lần khám " + Chu(MaLanKham));
        connect(Xem, &QPushButton::clicked, &K.Hop, [this, MaLanKham] { MoChiTiet(MaLanKham, true); });
        return Xem;
    };

    if (LaBacSi) {
        const auto KetQua = TraCuu.TimTheoBacSi(Ma);
        if (KetQua.Rong()) K.VanBan("Chưa có lần khám nào ghi nhận bác sĩ này tham gia.");
        for (int I = 0; I < KetQua.KichThuoc(); ++I) {
            const auto& HoSo = KetQua[I];
            const auto &LanKham = *HoSo.LanKham;
            const auto& MaLanKham = LanKham.LayMaLanKham();
            auto *The = ThemThe(K.NoiDung);
            ThemThongTin(The, "Mã lần khám", Chu(MaLanKham), "staffHistoryVisit");
            ThemThongTin(The, "Bệnh nhân", Chu(HoSo.BenhNhan->LayHoTen()) + " · " + Chu(HoSo.BenhNhan->LayMaDinhDanh()));
            The->addWidget(TaoNutChiTiet(MaLanKham, "Xem chi tiết lần khám"));
            ThemThongTin(The, "Tiếp nhận", ThoiDiem(LanKham.LayThoiDiemTiepNhan()) + " (UTC+7)");
            ThemThongTin(The, "Trạng thái", TenTrangThai(LanKham));
        }
    } else {
        const auto KetQua = TraCuu.TimDanhGiaTheoDieuDuong(Ma);
        if (KetQua.Rong()) K.VanBan("Chưa có đánh giá sinh hiệu nào lưu mã điều dưỡng này.");
        HashTable<std::string, bool> DaHien;
        for (int I = 0; I < KetQua.KichThuoc(); ++I) {
            const auto& Kq = KetQua[I];
            const auto& MaLanKham = Kq.HoSo.LanKham->LayMaLanKham();
            // Kết quả của mỗi lượt xếp từ lần đo mới nhất đến cũ nhất.
            if (!DaHien.Them(MaLanKham, true)) continue;

            const auto& BenhNhan = *Kq.HoSo.BenhNhan;
            QString TomTat = Chu(MaLanKham) + " · " + Chu(BenhNhan.LayMaDinhDanh());
            if (!BenhNhan.LayHoTen().empty()) TomTat += " · " + Chu(BenhNhan.LayHoTen());
            auto* The = ThemThe(K.NoiDung);
            The->setContentsMargins(12, 8, 12, 8);
            auto* Hang = new QHBoxLayout;
            auto* ThongTin = new QVBoxLayout;
            ThongTin->setSpacing(2);
            ThemVanBan(ThongTin, TomTat, "staffHistoryVisit");
            ThemVanBan(ThongTin, "Đánh giá gần nhất: " + ThoiDiem(Kq.DanhGia->LayThoiDiemDanhGia()) + " (UTC+7)");
            Hang->addLayout(ThongTin, 1);
            Hang->addWidget(TaoNutChiTiet(MaLanKham, "Xem chi tiết"), 0, Qt::AlignVCenter);
            The->addLayout(Hang);
        }
    }
    K.Hop.exec();
}

void DemoWindow::MoChiTiet(const std::string &MaLanKham, bool ChiDoc) {
    if (VaiTroHienTai == VaiTro::ChuaChon) return;

    while (const Visit *V = Registry.TimLanKham(MaLanKham)) {
        const Patient *P = Registry.TimBenhNhan(V->LayMaBenhNhan());
        KhungHop K(this, "Chi tiết lần khám", "Thông tin tiếp nhận và diễn biến lần khám.", true);
        K.Hop.setObjectName("chiTietDialog");
        ThemThongTin(K.NoiDung,"Mã lần khám",Chu(MaLanKham),"chiTietMaLanKham");
        ThemThongTin(K.NoiDung,"Mã bệnh nhân",Chu(P->LayMaDinhDanh()),"chiTietMaBenhNhan");
        ThemThongTin(K.NoiDung,"Họ tên",Chu(P->LayHoTen()),"chiTietHoTen");
        ThemThongTin(K.NoiDung,"CCCD",Chu(P->LaySoCanCuoc()),"chiTietCanCuoc");
        ThemThongTin(K.NoiDung,"Trạng thái",TenTrangThai(*V),"chiTietTrangThai");
        ThemThongTin(K.NoiDung,"Triệu chứng",Chu(V->LayTrieuChungChinh()),"chiTietTrieuChung");
        ThemThongTin(K.NoiDung,"Tiếp nhận",ThoiDiem(V->LayThoiDiemTiepNhan())+" (UTC+7)","chiTietTiepNhan");
        if (Trang == TrangHangCho) {
            // Hàng quay lại có mốc vào hàng riêng sau khi ghi kết quả cận lâm sàng.
            const auto Hang = DichVu.LayTrangThaiHangCho();
            for (int I = 0; I < Hang.CacMuc.KichThuoc(); ++I) {
                const auto& Muc = Hang.CacMuc[I];
                if (Muc.MaLanKham == MaLanKham) {
                    ThemThongTin(K.NoiDung, "Thời điểm vào hàng", ThoiDiem(Muc.ThoiDiemVaoHang) + " (UTC+7)",
                                 "chiTietVaoHang");
                    break;
                }
            }
        }
        if (V->LayTrangThai() == VisitStatus::DaKetThuc) {
            const auto Luc = V->LayThoiDiemKetThuc();
            ThemThongTin(K.NoiDung, "Thời điểm kết thúc",
                         Luc ? ThoiDiem(Luc) + " (UTC+7)" : "Chưa ghi nhận", "chiTietKetThuc");
        }
        if (V->SoDanhGia()) {
            const auto Chuoi = CanhBaoHienTai(*V);
            if (!Chuoi.isEmpty()) ThemVanBan(K.NoiDung, Chuoi, "canhBaoDanhGia");
        }
        int HanhDong = 0;
        if (!ChiDoc) {
            K.NoiDung->addWidget(Nhan("Thao tác", "section"));
            const auto Them = [&](const QString &Ten, const char *Ma, int So) {
                auto *N = Nut(Ten, Ma); K.NoiDung->addWidget(N);
                connect(N, &QPushButton::clicked, &K.Hop, [&, So] { HanhDong = So; K.Hop.accept(); });
            };
            Them("Hồ sơ bệnh nhân", "suaHoSo", 1);
            const VisitStatus T = V->LayTrangThai();
            if (CoTheSuaLanKham(*V)) Them("Chỉnh sửa lần khám", "suaLanKham", 7);
            if (LaDieuDuongThaoTac() && (T == VisitStatus::ChoKhamLanDau || T == VisitStatus::ChoKhamQuayLai))
                Them(V->SoDanhGia() ? "Đánh giá lại" : "Đánh giá ban đầu", "danhGia", 2);
            if (VaiTroHienTai == VaiTro::BacSi && V->ChoPhepBacSiDanhGiaLai(MaNguoiDung))
                Them("Xác nhận mức phân loại", "bacSiDanhGiaLai", 2);
            if (LaBacSiPhuTrach(*V) && T == VisitStatus::DangKham) {
                Them("Chuyển cận lâm sàng", "chuyenCls", 3); Them("Kết thúc lần khám", "ketThuc", 5);
            }
            if (LaBacSiPhuTrach(*V) && T == VisitStatus::ChoCanLamSang)
                Them("Ghi kết quả & quay lại", "quayLai", 4);
            if (CoTheHuyLuot(*V)) Them("Hủy lần khám", "huyLuot", 6);
        }
        if (V->SoLanBacSiThamGiaKham()) K.NoiDung->addWidget(Nhan("Bác sĩ đã tham gia", "section"));
        for (int I = 0; I < V->SoLanBacSiThamGiaKham(); ++I)
            ThemThongTin(K.NoiDung,"Mã bác sĩ",Chu(V->LayBacSiThamGiaKhamTai(I)));
        if (V->SoLanCanLamSang()) K.NoiDung->addWidget(Nhan("Cận lâm sàng", "section"));
        for (int I = 0; I < V->SoLanCanLamSang(); ++I) {
            const auto &C = V->LayCanLamSangTai(I);
            auto* The=ThemThe(K.NoiDung);
            ThemThongTin(The,"Chỉ định",Chu(C.LayChiDinh()),"chiTietChiDinh");
            ThemThongTin(The,"Bác sĩ chỉ định",Chu(C.LayMaBacSiChiDinh()));
            ThemThongTin(The,"Kết quả",C.DaCoKetQua() ? Chu(C.LayKetQua()) : "");
        }
        if (V->SoDanhGia()) K.NoiDung->addWidget(Nhan("Lịch sử đánh giá", "section"));
        for (int I = V->SoDanhGia() - 1; I >= 0; --I) {
            const auto &D = V->LayDanhGiaTai(I); const auto &S = D.LaySinhHieu();
            auto* The=ThemThe(K.NoiDung);
            if (D.LaXacNhanMucDaDo()) {
                ThemThongTin(The,"Thời điểm bác sĩ xác nhận mức",ThoiDiem(D.LayThoiDiemDanhGia())+" (UTC+7)");
                ThemThongTin(The,"Sinh hiệu từ lần đo",ThoiDiem(D.LayThoiDiemDo())+" (UTC+7)");
            } else ThemThongTin(The,"Thời điểm đo",ThoiDiem(D.LayThoiDiemDo())+" (UTC+7)");
            ThemKetQuaDanhGia(The, D);
            ThemSinhHieu(The, S);
        }
        if (K.Hop.exec() != QDialog::Accepted) break;
        if (HanhDong == 1) MoHoSo(P->LayMaDinhDanh());
        else if (HanhDong == 2) MoDanhGia(MaLanKham);
        else if (HanhDong == 3 || HanhDong == 4) MoCanLamSang(MaLanKham, HanhDong == 4);
        else if (HanhDong == 5 || HanhDong == 6) XacNhanDong(MaLanKham, HanhDong == 6);
        else if (HanhDong == 7) MoSuaLanKham(MaLanKham);
        else break;
    }
}

bool DemoWindow::CoTheSuaLanKham(const Visit& LanKham) const {
    const auto TrangThai = LanKham.LayTrangThai();
    if (TrangThai == VisitStatus::ChoKhamLanDau || TrangThai == VisitStatus::ChoKhamQuayLai)
        return LaDieuDuongThaoTac() || VaiTroHienTai == VaiTro::BacSi;
    return (TrangThai == VisitStatus::DangKham || TrangThai == VisitStatus::ChoCanLamSang) &&
           LaBacSiPhuTrach(LanKham);
}

void DemoWindow::MoSuaLanKham(const std::string& MaLanKham) {
    auto* LanKham = Registry.TimLanKham(MaLanKham);
    if (!LanKham || !CoTheSuaLanKham(*LanKham) || !CoTheThayDoi()) return;

    KhungHop K(this, "Chỉnh sửa lần khám", "Mã lần khám: " + Chu(MaLanKham));
    auto* TrieuChung = K.Truong("TrieuChung", "Triệu chứng / lý do khám *", Chu(LanKham->LayTrieuChungChinh()));
    auto* Luu = K.Luu("Lưu thay đổi");
    K.Hop.findChild<QPushButton*>("dongHop")->setText("Hủy chỉnh sửa");
    connect(Luu, &QPushButton::clicked, &K.Hop, [&] {
        if (!CoTheSuaLanKham(*LanKham) || !CoTheThayDoi()) return;
        try {
            const auto NoiDungMoi = Doc(TrieuChung);
            if (NoiDungMoi != LanKham->LayTrieuChungChinh() || NoiDungMoi.empty()) {
                LanKham->CapNhatTrieuChungChinh(NoiDungMoi);
                const bool DaLuu = DanhDauThayDoi();
                LamMoi();
                if (DaLuu) statusBar()->showMessage("Đã cập nhật lần khám " + Chu(MaLanKham), 10000);
            }
            K.Hop.accept();
        } catch (const My_stdexcept& E) { K.BaoLoi(E); }
    });
    TrieuChung->setFocus();
    K.Hop.exec();
}

void DemoWindow::MoHoSo(const std::string &MaBenhNhan) {
    if (VaiTroHienTai == VaiTro::ChuaChon) return;
    const Patient *P = Registry.TimBenhNhan(MaBenhNhan); if (!P) return;
    KhungHop K(this, "Hồ sơ bệnh nhân", "Mã bệnh nhân: " + Chu(MaBenhNhan), true);
    K.Hop.setObjectName("hoSoDialog");
    auto *Ten = K.Truong("HoTen", "Họ tên", Chu(P->LayHoTen()));
    auto *Cccd = K.Truong("CanCuoc", "CCCD", Chu(P->LaySoCanCuoc()));
    auto *Sinh = K.Truong("NgaySinh", "Ngày sinh dd/MM/yyyy", NgaySinh(*P));
    auto* Nhom = TaoNhomTuoi(K, P->LayNhomTuoiDuKien());
    auto* ThuHai = TaoNhomThuHai(K, Nhom);
    auto *Gioi = TaoGioiTinh(K, P->LayGioiTinh());
    auto* PhanHoi=Nhan("", "notice"); PhanHoi->setObjectName("hoSoPhanHoi"); PhanHoi->setWordWrap(true);
    K.NoiDung->addWidget(PhanHoi); PhanHoi->hide();
    auto* Xem=new QWidget; Xem->setObjectName("hoSoTomTat");
    auto* CotXem=new QVBoxLayout(Xem); CotXem->setContentsMargins(0,0,0,0);
    CotXem->setSpacing(10); CotXem->setAlignment(Qt::AlignTop); K.NoiDung->addWidget(Xem);
    const char* GioiTinh[]={"Nam","Nữ","Khác",""};
    const char* CacNhomMau[]={"A","B","AB","O",""};
    auto* TenXem=ThemThongTin(CotXem,"Họ tên",Chu(P->LayHoTen()),"hoSoHoTen");
    auto* CccdXem=ThemThongTin(CotXem,"CCCD",Chu(P->LaySoCanCuoc()),"hoSoCanCuoc");
    auto* SinhXem=ThemThongTin(CotXem,"Ngày sinh",NgaySinh(*P),"hoSoNgaySinh");
    auto* GioiXem=ThemThongTin(CotXem,"Giới tính",GioiTinh[static_cast<int>(P->LayGioiTinh())],"hoSoGioiTinh");
    ThemThongTin(CotXem,"Nhóm máu",CacNhomMau[static_cast<int>(P->LayNhomMau())],"hoSoNhomMau");
    ThemThongTin(CotXem,"Dị ứng",Chu(P->LayThongTinDiUng()),"hoSoDiUng");
    ThemThongTin(CotXem,"Tiền sử bệnh",Chu(P->LayTienSuBenh()),"hoSoTienSu");
    auto* NhomXem = ThemThongTin(CotXem,"Nhóm tuổi dự kiến",MoTaNhom(*P),"hoSoNhomTuoi");
    NhomXem->setVisible(!P->CoNgaySinh());
    const auto CapNhatNhom = [&] {
        Nhom->setEnabled(!P->CoNgaySinh() && Sinh->text().trimmed().isEmpty());
        ThuHai->setEnabled(Nhom->isEnabled());
    };
    connect(Sinh, &QLineEdit::textChanged, &K.Hop, CapNhatNhom);
    std::string MoLuot;
    const auto CacLuot = static_cast<const PatientRegistry&>(Registry).LayLichSuLanKham(MaBenhNhan);
    if (!CacLuot.Rong()) CotXem->addWidget(Nhan("Lịch sử lần khám", "section"));
    for (int I = 0; I < CacLuot.KichThuoc(); ++I) {
        const std::string Ma = CacLuot[I]->LayMaLanKham();
        auto *N = Nut(Chu(Ma) + " · " + TenTrangThai(*CacLuot[I]), "hoSoLuot"); CotXem->addWidget(N);
        connect(N, &QPushButton::clicked, &K.Hop, [&, Ma] { MoLuot = Ma; K.Hop.accept(); });
    }
    auto* Sua=Nut("Bổ sung / cập nhật thông tin","suaThongTin",true); K.Chan->addWidget(Sua);
    auto* Luu=K.Luu("Lưu thay đổi"); Luu->hide();
    auto* Dong=K.Hop.findChild<QPushButton*>("dongHop");
    bool DangSua=false;
    const auto CheDoSua=[&](bool SuaThongTin) {
        DangSua=SuaThongTin;
        K.VungNhap->setVisible(DangSua); Xem->setVisible(!DangSua);
        Sua->setVisible(!DangSua && LaDieuDuongThaoTac()); Luu->setVisible(DangSua);
        Dong->setText(DangSua ? "Hủy chỉnh sửa" : "Đóng");
        K.Loi->clear(); K.Loi->hide(); PhanHoi->hide();
        if (DangSua) {
            Ten->setText(Chu(P->LayHoTen())); Cccd->setText(Chu(P->LaySoCanCuoc()));
            Sinh->setText(NgaySinh(*P)); Gioi->setCurrentIndex(static_cast<int>(P->LayGioiTinh()));
            Nhom->setCurrentIndex(Nhom->findData(static_cast<int>(P->LayNhomTuoiDuKien())));
            ThuHai->setCurrentIndex(ThuHai->findData(static_cast<int>(P->LayNhomTuoiThuHai())));
            CapNhatNhom();
            Ten->setFocus();
        }
        K.Hop.findChild<QScrollArea*>("dialogScroll")->verticalScrollBar()->setValue(0);
    };
    connect(Sua,&QPushButton::clicked,&K.Hop,[&] {
        if (LaDieuDuongThaoTac() && CoTheThayDoi()) CheDoSua(true);
    });
    disconnect(Dong,&QPushButton::clicked,&K.Hop,&QDialog::reject);
    connect(Dong,&QPushButton::clicked,&K.Hop,[&] { if (DangSua) CheDoSua(false); else K.Hop.reject(); });
    connect(Luu, &QPushButton::clicked, &K.Hop, [&] {
        if (!LaDieuDuongThaoTac() || !CoTheThayDoi()) return;
        try {
            Date NgaySinhMoi{0,0,0};
            const Date* Ngay = nullptr;
            if (!Doc(Sinh).empty() || P->CoNgaySinh()) {
                NgaySinhMoi = DocNgay(Sinh);
                Ngay = &NgaySinhMoi;
            }
            Registry.CapNhatHoSo(MaBenhNhan, Doc(Cccd), Doc(Ten), static_cast<Gender>(Gioi->currentIndex()),
                                 Ngay, static_cast<NhomTuoi>(Nhom->currentData().toInt()),
                                 static_cast<NhomTuoi>(ThuHai->currentData().toInt()));
            const bool DaLuu=DanhDauThayDoi();
            TenXem->setText("Họ tên: "+Chu(P->LayHoTen())); CccdXem->setText("CCCD: "+Chu(P->LaySoCanCuoc()));
            SinhXem->setText("Ngày sinh: "+NgaySinh(*P)); GioiXem->setText("Giới tính: "+QString(GioiTinh[static_cast<int>(P->LayGioiTinh())]));
            NhomXem->setText("Nhóm tuổi dự kiến: " + MoTaNhom(*P));
            NhomXem->setVisible(!P->CoNgaySinh());
            CheDoSua(false);
            PhanHoi->setText(DaLuu ? "Đã cập nhật thông tin." : "Đã cập nhật thông tin. Chương trình đang thử lưu lại.");
            PhanHoi->show();
        } catch (const My_stdexcept &E) { K.BaoLoi(E); }
    });
    CheDoSua(false);
    K.Hop.exec(); LamMoi();
    if (!MoLuot.empty()) MoChiTiet(MoLuot);
}

void DemoWindow::MoCanLamSang(const std::string &MaLanKham, bool QuayLai) {
    const auto* Luot = Registry.TimLanKham(MaLanKham);
    const auto TrangThaiCan = QuayLai ? VisitStatus::ChoCanLamSang : VisitStatus::DangKham;
    if (!Luot || !LaBacSiPhuTrach(*Luot) || Luot->LayTrangThai() != TrangThaiCan || !CoTheThayDoi()) return;
    KhungHop K(this, QuayLai ? "Ghi kết quả & quay lại" : "Chỉ định cận lâm sàng", Chu(MaLanKham));
    auto *NoiDung = K.Truong("NoiDung", QuayLai ? "Kết quả *" : "Chỉ định *");
    auto *Luu = K.Luu(QuayLai ? "Lưu & vào hàng quay lại" : "Chuyển cận lâm sàng");
    connect(Luu, &QPushButton::clicked, &K.Hop, [&] {
        try {
            if (QuayLai) DichVu.QuayLai(MaLanKham, Doc(NoiDung), std::time(nullptr));
            else DichVu.ChuyenCanLamSang(MaLanKham, Doc(NoiDung), MaNguoiDung);
            DanhDauThayDoi();
            K.Hop.accept();
        } catch (const My_stdexcept &E) { K.BaoLoi(E); }
    });
    K.Hop.exec(); LamMoi();
}

void DemoWindow::XacNhanDong(const std::string &MaLanKham, bool Huy) {
    const auto* Luot = Registry.TimLanKham(MaLanKham);
    if (!Luot || !CoTheThayDoi()) return;
    if (Huy ? !CoTheHuyLuot(*Luot) : !LaBacSiPhuTrach(*Luot) || Luot->LayTrangThai() != VisitStatus::DangKham)
        return;
    QMessageBox Hop(this);
    Hop.setWindowTitle(Huy ? "Hủy lần khám" : "Kết thúc lần khám");
    Hop.setTextFormat(Qt::PlainText); Hop.setText("Xác nhận đóng lần khám " + Chu(MaLanKham) + "?");
    auto *Dong = Hop.addButton("Xác nhận", QMessageBox::AcceptRole); Dong->setObjectName("xacNhanDong");
    auto *Quay = Hop.addButton("Quay lại", QMessageBox::RejectRole); Hop.setDefaultButton(Quay);
    Hop.exec(); if (Hop.clickedButton() != Dong) return;
    try {
        if (Huy) DichVu.Huy(MaLanKham); else DichVu.KetThuc(MaLanKham);
        DanhDauThayDoi();
        LamMoi();
    } catch (const My_stdexcept &E) { statusBar()->showMessage(QString::fromUtf8(E.LayThongBao()), 10000); }
}
