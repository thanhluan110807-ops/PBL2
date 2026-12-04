#include <QString>
#include <QWidget>
#include "ui/DemoStartup.h"
#include "repository/PatientRegistry.h"
#include "util/CsvFile.h"
#include <QApplication>
#include <QDialog>
#include <QDir>
#include <QFile>
#include <QFileDialog>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QTemporaryDir>
#include <QTemporaryFile>
#include <QTimer>
#include <cassert>
#include <sstream>

static void KiemTraChuyenLienKetMauCu() {
    QTemporaryDir Goc;
    assert(Goc.isValid());
    const QDir Kho(Goc.path());
    const QString Cu = Kho.filePath("demo/qt-triage/data/demo-day-du");
    const QString Moi = Kho.filePath("data");
    const QString Khac = Kho.filePath("du-lieu-rieng");
    for (const auto& ThuMuc : {Cu, Moi, Khac}) {
        assert(Kho.mkpath(ThuMuc));
        for (const auto* Ten : {"patient.csv", "visit.csv", "nhan-su.csv", "trang-thai-nhan-su.csv", "lich-truc.csv"}) {
            QFile Tep(QDir(ThuMuc).filePath(Ten));
            assert(Tep.open(QIODevice::WriteOnly));
            assert(Tep.write("mau") == 3);
        }
    }

    const auto KiemTra = [&](const QString& NguonPatient, const QString& NguonVisit, const QString& DichPatient,
                             const QString& DichVisit, bool CauHinhCu) {
        const auto P = QDir(NguonPatient).filePath("patient.csv").toStdString();
        const auto V = QDir(NguonVisit).filePath("visit.csv").toStdString();
        if (CauHinhCu) {
            Vector<std::string> Cot;
            for (const auto& GiaTri : {std::string("PBL2_FILES"), std::string("1"), P, V})
                Cot.ThemCuoi(GiaTri);
            std::ostringstream Dong;
            CsvFile::GhiBanGhi(Dong, Cot);
            CsvFile::GhiFileAnToan(Kho.filePath("bo-file.csv").toStdString(), Dong.str());
        } else {
            DemoUi::NhoBoFileDaChon(Goc.path().toStdString(), P, V);
        }
        std::string DocP, DocV;
        assert(DemoUi::DocBoFileGanNhat(Goc.path().toStdString(), DocP, DocV, Moi.toStdString()));
        assert(DocP == QDir(DichPatient).filePath("patient.csv").toStdString());
        assert(DocV == QDir(DichVisit).filePath("visit.csv").toStdString());
    };
    KiemTra(Cu, Cu, Moi, Moi, true);
    KiemTra(Khac, Khac, Khac, Khac, true);
    KiemTra(Cu, Khac, Cu, Khac, true);
    KiemTra(Cu, Cu, Cu, Cu, false);
    assert(QFile::remove(QDir(Moi).filePath("lich-truc.csv")));
    KiemTra(Cu, Cu, Cu, Cu, true);
}

QWidget *HopKhoiDong() { auto *W = QApplication::activeModalWidget(); assert(W); return W; }
void BamKhoiDong(const char *Ma) {
    auto *N = HopKhoiDong()->findChild<QPushButton*>(Ma); assert(N); N->click();
}
int main(int SoThamSo, char **ThamSo) {
    QApplication U(SoThamSo, ThamSo);
    KiemTraChuyenLienKetMauCu();
    QTimer::singleShot(0, [] { BamKhoiDong("batDauRong"); });
    PatientRegistry *R = DemoUi::ChonDuLieu(); assert(R && R->SoBenhNhan() == 0); delete R;
    QTemporaryFile Tep; assert(Tep.open());
    Tep.write("MaBenhNhan,HoTen,GioiTinh,NgaySinh,SoCanCuoc,NhomMau,ThongTinDiUng,TienSuBenh,TuoiUocLuong\nBN1,An,Nam,,,O,,,30\n");
    Tep.flush();
    QTimer::singleShot(0, [&] {
        auto *E = HopKhoiDong()->findChild<QLineEdit*>("duongDanCsv"); assert(E);
        E->setText(Tep.fileName() + ".missing"); BamKhoiDong("docCsv");
        assert(!HopKhoiDong()->findChild<QLabel*>("loiCsv")->text().isEmpty());
        E->setText(Tep.fileName());
        QTimer::singleShot(0, [] { static_cast<QFileDialog*>(HopKhoiDong())->reject(); });
        BamKhoiDong("chonCsv");
        assert(E->text() == Tep.fileName());
        BamKhoiDong("docCsv");
    });
    R = DemoUi::ChonDuLieu(); assert(R && R->SoBenhNhan() == 1 && R->SoLanKham() == 0); delete R;
    QTimer::singleShot(0, [] { static_cast<QDialog*>(HopKhoiDong())->reject(); });
    assert(DemoUi::ChonDuLieu() == nullptr);
}
