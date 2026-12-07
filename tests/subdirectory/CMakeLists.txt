cmake_minimum_required(VERSION 3.16)

project(YJDragGridSubdirectoryHost LANGUAGES CXX)

# 模拟宿主工程：宿主先选定 Qt 主版本，再以子目录方式引入本库。
# 库内的分支必须跟随这里已建出的 Qt 目标，而不是自己再 find_package(QT NAMES ...)。
#
# YJDRAGGRID_SUBDIRECTORY_QT 让宿主显式选择主版本（写法与直接写
# find_package(Qt5 ...) 的手工宿主一致，不会定义 QT_VERSION_MAJOR）。
# CI 用它验证机器同时装有 Qt6 时，库仍跟随宿主选定的 Qt5：
# find_package(QT NAMES Qt6 Qt5) 会按最新优先改链 Qt6，两套 Qt 进同一个
# 可执行文件，而这个场景下单 Qt 安装的矩阵永远碰不到。
set(YJDRAGGRID_SUBDIRECTORY_QT "" CACHE STRING
    "Host-selected Qt major version (5, 6, or empty to prefer the newest available)")

if(YJDRAGGRID_SUBDIRECTORY_QT)
    find_package(Qt${YJDRAGGRID_SUBDIRECTORY_QT} REQUIRED COMPONENTS Widgets)
    set(YJD_SUBDIRECTORY_QT_MAJOR ${YJDRAGGRID_SUBDIRECTORY_QT})
else()
    find_package(QT NAMES Qt6 Qt5 REQUIRED COMPONENTS Widgets)
    find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Widgets)
    set(YJD_SUBDIRECTORY_QT_MAJOR ${QT_VERSION_MAJOR})
endif()

# 作为子目录引入时默认即关闭；显式固定下来，避免今后默认值变化让本测试
# 顺带构建示例或把安装规则塞进宿主。
set(YJDRAGGRID_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(YJDRAGGRID_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(YJDRAGGRID_INSTALL OFF CACHE BOOL "" FORCE)

add_subdirectory(../.. yjdraggrid)

add_executable(YJDragGridSubdirectoryConsumer main.cpp)
target_compile_definitions(YJDragGridSubdirectoryConsumer PRIVATE
    YJDRAGGRID_EXPECTED_QT_MAJOR=${YJD_SUBDIRECTORY_QT_MAJOR}
)
target_link_libraries(YJDragGridSubdirectoryConsumer PRIVATE YJDragGrid::YJDragGrid)
