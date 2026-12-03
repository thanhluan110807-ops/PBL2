#include "ui/StaffPresenter.h"

QString StaffPresenter::TenCapBac(CapBac Cap) {
    switch (Cap) {
    case CapBac::DieuDuongTre: return "Điều dưỡng trẻ";
    case CapBac::DieuDuongChinh: return "Điều dưỡng chính";
    case CapBac::BacSiNoiTru: return "Bác sĩ nội trú";
    case CapBac::BacSiChinh: return "Bác sĩ chính";
    case CapBac::TruongKhoa: return "Trưởng khoa";
    }
    return {};
}
