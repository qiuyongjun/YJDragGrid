cmake_minimum_required(VERSION 3.16)

project(YJDragGridConsumer LANGUAGES CXX)

# 不写版本号：包版本文件按 SameMinorVersion 校验（0.x 次版本可能改公共 API），
# 把 0.5 写死在这里会在升级到 0.6 时让本测试误报失败。版本文件的行为见
# CMakeLists.txt 里 write_basic_package_version_file 处的说明。
find_package(YJDragGrid CONFIG REQUIRED)
find_package(QT NAMES Qt6 Qt5 REQUIRED COMPONENTS Widgets)
find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Widgets)

add_executable(YJDragGridConsumer main.cpp)
target_link_libraries(YJDragGridConsumer PRIVATE YJDragGrid::YJDragGrid Qt${QT_VERSION_MAJOR}::Widgets)
