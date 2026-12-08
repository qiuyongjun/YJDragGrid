cmake_minimum_required(VERSION 3.16)

project(YJDragGridConsumer LANGUAGES CXX)

# 1.0 起包版本按主版本兼容（SameMajorVersion），这里固定 1.0 顺带验证版本
# 文件；后续 1.x 仍满足该约束，升级次版本时不用改本文件。
# 只链接库导出的目标，不在这里重新选 Qt：包配置已按构建时的主版本
# find_dependency(Qt<major>)，这里再用 NAMES Qt6 Qt5 优先选 Qt6，会让
# 使用 Qt5 安装包且机器同时装有 Qt6 时把两套 Qt 同时拉进链接。
find_package(YJDragGrid 1.0 CONFIG REQUIRED)

add_executable(YJDragGridConsumer main.cpp)
target_link_libraries(YJDragGridConsumer PRIVATE YJDragGrid::YJDragGrid)
