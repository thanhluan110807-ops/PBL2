#pragma once

#include <string>

// Năm khoảng tuổi dùng chung cho hồ sơ, đánh giá và giao diện.
enum class NhomTuoi { ChuaXacDinh, Duoi1, Tu1Den5, Tu6Den12, Tu13Den64, Tu65TroLen };

void KiemTraCapNhomTuoi(NhomTuoi Chinh, NhomTuoi ThuHai);
NhomTuoi NhomTuoiTheoTuoi(int Tuoi);
const char* LayTenNhomTuoi(NhomTuoi Nhom);
const char* LayMaNhomTuoi(NhomTuoi Nhom);
NhomTuoi DocNhomTuoi(const std::string& Ma);
