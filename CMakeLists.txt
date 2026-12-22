cmake_minimum_required(VERSION 3.20)
project(PBL2 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

option(PBL2_ENABLE_SANITIZERS "Bat AddressSanitizer va UndefinedBehaviorSanitizer" OFF)


add_library(pbl2_build_options INTERFACE)
target_compile_features(pbl2_build_options INTERFACE cxx_std_17)
if(MSVC)
    target_compile_options(pbl2_build_options INTERFACE /W4 /WX /utf-8)
elseif(CMAKE_CXX_COMPILER_ID MATCHES "^(GNU|Clang|AppleClang)$")
    target_compile_options(pbl2_build_options INTERFACE -Wall -Wextra -Wpedantic -Werror)
endif()

if(PBL2_ENABLE_SANITIZERS)
    if(MSVC OR NOT CMAKE_CXX_COMPILER_ID MATCHES "^(GNU|Clang|AppleClang)$")
        message(FATAL_ERROR "Sanitizer can compiler GCC/Clang ho tro AddressSanitizer va UndefinedBehaviorSanitizer")
    endif()
    target_compile_options(pbl2_build_options INTERFACE
        -fsanitize=address,undefined -fno-omit-frame-pointer)
    target_link_options(pbl2_build_options INTERFACE -fsanitize=address,undefined)
endif()


add_library(pbl2_core STATIC
    src/model/Person.cpp
    src/model/Patient.cpp
    src/model/NhomTuoi.cpp
    src/model/Visit.cpp
    src/model/DoctorParticipation.cpp
    src/model/ShiftAssignment.cpp
    src/model/QuanLy.cpp
    src/repository/ScheduleRegistry.cpp
    src/repository/ScheduleFileManager.cpp
    src/model/CapBac.cpp
    src/model/CaTrucMongMuon.cpp
    src/model/NhanVienYTe.cpp
    src/model/BacSi.cpp
    src/model/DieuDuong.cpp
    src/model/Shift.cpp
    src/repository/StaffRegistry.cpp
    src/service/SchedulerService.cpp
    src/service/FatigueService.cpp
    src/repository/AdminFileManager.cpp
    src/repository/StaffFileManager.cpp
    src/repository/PatientRegistry.cpp
    src/repository/PatientFileManager.cpp
    src/repository/VisitFileManager.cpp
    src/repository/SessionFileManager.cpp
    src/util/CsvFile.cpp
    src/service/TriageService.cpp
    src/service/VisitSearchService.cpp)
target_include_directories(pbl2_core PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include")
target_link_libraries(pbl2_core PUBLIC pbl2_build_options)

option(PBL2_BUILD_QT_APP "Build ung dung An Tam bang Qt Widgets" ON)
if(PBL2_BUILD_QT_APP)
    find_package(QT NAMES Qt6 Qt5 REQUIRED COMPONENTS Widgets)
    find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Widgets)

    add_executable(pbl2
        src/main.cpp
        src/ui/AdminPanel.cpp
        src/ui/AdminStaff.cpp
        src/ui/DemoDialogs.cpp
        src/ui/DemoRoles.cpp
        src/ui/DemoStartup.cpp
        src/ui/DemoStyle.cpp
        src/ui/DemoWindow.cpp
        src/ui/StaffPresenter.cpp)
    target_link_libraries(pbl2 PRIVATE pbl2_core Qt${QT_VERSION_MAJOR}::Widgets)
    target_compile_definitions(pbl2 PRIVATE
        PBL2_SAMPLE_DATA_DIR="${PROJECT_SOURCE_DIR}/data")
endif()
