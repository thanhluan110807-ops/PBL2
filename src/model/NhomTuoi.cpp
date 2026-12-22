#include "model/NhomTuoi.h"
#include "util/My_stdexcept.h"
#include <string>

namespace {
void BaoLoiNhomTuoi() {
    throw My_stdexcept(My_stdexcept::LoaiLoi::DoiSoKhongHopLe, "Nhom tuoi khong hop le");
}
}

void KiemTraCapNhomTuoi(NhomTuoi Chinh, NhomTuoi ThuHai) {
    LayMaNhomTuoi(Chinh);
    LayMaNhomTuoi(ThuHai);
    if (ThuHai == NhomTuoi::ChuaXacDinh) return;
    const int Cach = static_cast<int>(Chinh) - static_cast<int>(ThuHai);
    if (Chinh == NhomTuoi::ChuaXacDinh || (Cach != 1 && Cach != -1))
        throw My_stdexcept(My_stdexcept::LoaiLoi::DoiSoKhongHopLe, "Chọn hai nhóm tuổi liền kề");
}

NhomTuoi NhomTuoiTheoTuoi(int Tuoi) {
    if (Tuoi < 0 || Tuoi > 150) BaoLoiNhomTuoi();
    if (Tuoi < 1) return NhomTuoi::Duoi1;
    if (Tuoi <= 5) return NhomTuoi::Tu1Den5;
    if (Tuoi <= 12) return NhomTuoi::Tu6Den12;
    if (Tuoi < 65) return NhomTuoi::Tu13Den64;
    return NhomTuoi::Tu65TroLen;
}

const char* LayTenNhomTuoi(NhomTuoi Nhom) {
    switch (Nhom) {
    case NhomTuoi::ChuaXacDinh: return "Chưa xác định";
    case NhomTuoi::Duoi1: return "Trẻ nhũ nhi (dưới 1 tuổi)";
    case NhomTuoi::Tu1Den5: return "Trẻ nhỏ (1–5 tuổi)";
    case NhomTuoi::Tu6Den12: return "Trẻ em tuổi đi học (6–12 tuổi)";
    case NhomTuoi::Tu13Den64: return "Thanh thiếu niên và người trưởng thành (13–64 tuổi)";
    case NhomTuoi::Tu65TroLen: return "Người cao tuổi (từ 65 tuổi)";
    }
    BaoLoiNhomTuoi(); return "";
}

const char* LayMaNhomTuoi(NhomTuoi Nhom) {
    switch (Nhom) {
    case NhomTuoi::ChuaXacDinh: return "";
    case NhomTuoi::Duoi1: return "Duoi1";
    case NhomTuoi::Tu1Den5: return "Tu1Den5";
    case NhomTuoi::Tu6Den12: return "Tu6Den12";
    case NhomTuoi::Tu13Den64: return "Tu13Den64";
    case NhomTuoi::Tu65TroLen: return "Tu65TroLen";
    }
    BaoLoiNhomTuoi(); return "";
}

NhomTuoi DocNhomTuoi(const std::string& Ma) {
    const NhomTuoi CacNhom[] = {NhomTuoi::ChuaXacDinh, NhomTuoi::Duoi1, NhomTuoi::Tu1Den5,
        NhomTuoi::Tu6Den12, NhomTuoi::Tu13Den64, NhomTuoi::Tu65TroLen};
    for (NhomTuoi Nhom : CacNhom)
        if (Ma == LayMaNhomTuoi(Nhom)) return Nhom;
    BaoLoiNhomTuoi(); return NhomTuoi::ChuaXacDinh;
}
