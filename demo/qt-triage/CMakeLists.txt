
find_package(QT NAMES Qt6 Qt5 REQUIRED COMPONENTS Widgets)
find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Widgets)
message(STATUS "Native demo: Qt ${QT_VERSION_MAJOR}, Widgets only")

add_library(pbl2_demo_ui STATIC ui/DemoWindow.cpp ui/DemoDialogs.cpp ui/DemoRoles.cpp ui/DemoStyle.cpp ui/DemoStartup.cpp ui/AdminPanel.cpp ui/AdminStaff.cpp ui/StaffPresenter.cpp)
target_link_libraries(pbl2_demo_ui PUBLIC pbl2_core Qt${QT_VERSION_MAJOR}::Widgets)
target_include_directories(pbl2_demo_ui PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")
if(MSVC)
    target_compile_options(pbl2_demo_ui PUBLIC /utf-8)
endif()
add_executable(pbl2_qt_demo main.cpp)
target_link_libraries(pbl2_qt_demo PRIVATE pbl2_demo_ui)

target_compile_definitions(pbl2_qt_demo PRIVATE
    PBL2_SAMPLE_DATA_DIR="${PROJECT_SOURCE_DIR}/data")
