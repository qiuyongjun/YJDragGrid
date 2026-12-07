cmake_minimum_required(VERSION 3.16)

project(YJDragGridConsumer LANGUAGES CXX)

# 不写版本号：包版本文件按 SameMinorVersion 校验（0.x 次版本可能改公共 API），
# 把 0.6 写死在这里会在升级到 0.7 时让本测试误报失败。版本文件的行为见
# CMakeLists.txt 里 write_basic_package_version_file 处的说明。
# 只链接库导出的目标，不在这里重新选 Qt：包配置已按构建时的主版本
# find_dependency(Qt<major>)，这里再用 NAMES Qt6 Qt5 优先选 Qt6，会让
# 使用 Qt5 安装包且机器同时装有 Qt6 时把两套 Qt 同时拉进链接。
find_package(YJDragGrid CONFIG REQUIRED)

add_executable(YJDragGridConsumer main.cpp)
target_link_libraries(YJDragGridConsumer PRIVATE YJDragGrid::YJDragGrid)
