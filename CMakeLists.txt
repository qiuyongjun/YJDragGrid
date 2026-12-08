cmake_minimum_required(VERSION 3.16...3.28)

project(YJDragGrid VERSION 0.7.0 LANGUAGES CXX)

# 安装目录变量要在声明目标导出接口之前就可用：INSTALL_INTERFACE 与
# install(DESTINATION) 必须用同一个变量，否则自定义安装目录时两处失配。
include(GNUInstallDirs)

set(YJDRAGGRID_IS_TOP_LEVEL OFF)
if(CMAKE_SOURCE_DIR STREQUAL PROJECT_SOURCE_DIR)
    set(YJDRAGGRID_IS_TOP_LEVEL ON)
endif()

set(YJDRAGGRID_DEFAULT_BUILD_EXAMPLES ${YJDRAGGRID_IS_TOP_LEVEL})
if(DEFINED ENV{CI})
    set(YJDRAGGRID_DEFAULT_BUILD_EXAMPLES OFF)
endif()

set(YJDRAGGRID_BUILD_EXAMPLES_WAS_DEFINED OFF)
if(DEFINED YJDRAGGRID_BUILD_EXAMPLES)
    set(YJDRAGGRID_BUILD_EXAMPLES_WAS_DEFINED ON)
endif()
set(YJDRAGGRID_BUILD_DEMO_WAS_DEFINED OFF)
if(DEFINED YJDRAGGRID_BUILD_DEMO)
    set(YJDRAGGRID_BUILD_DEMO_WAS_DEFINED ON)
endif()

option(YJDRAGGRID_BUILD_SHARED "Build YJDragGrid as a shared library" OFF)
option(YJDRAGGRID_BUILD_EXAMPLES "Build YJDragGrid example applications" ${YJDRAGGRID_DEFAULT_BUILD_EXAMPLES})
option(YJDRAGGRID_BUILD_DEMO "Compatibility alias for YJDRAGGRID_BUILD_EXAMPLES" ${YJDRAGGRID_BUILD_EXAMPLES})
option(YJDRAGGRID_BUILD_TESTS "Build YJDragGrid tests" ${YJDRAGGRID_IS_TOP_LEVEL})
option(YJDRAGGRID_BUILD_BENCHMARKS "Build YJDragGrid performance baseline executables" OFF)
# 作为子目录被宿主工程引入时默认不安装：否则宿主执行 install 会把本库的头文件与
# 导出文件一并塞进它的安装树，而宿主通常并不想分发这个依赖。顶层构建仍默认安装。
option(YJDRAGGRID_INSTALL "Install YJDragGrid targets and headers" ${YJDRAGGRID_IS_TOP_LEVEL})
option(YJDRAGGRID_INSTALL_EXAMPLES "Install YJDragGrid example applications" OFF)
option(YJDRAGGRID_ENABLE_WARNINGS "Enable GCC/Clang warnings for YJDragGrid targets" ON)
option(YJDRAGGRID_WARNINGS_AS_ERRORS "Treat GCC/Clang warnings as errors" OFF)

# 库的严格度靠编译器兜底：默认开启告警但不致命，CI 用
# -DYJDRAGGRID_WARNINGS_AS_ERRORS=ON 收紧。用函数而不是全局变量，
# 避免把告警选项泄漏给宿主工程的其他 target。
function(yjdraggrid_apply_warnings target)
    if(NOT YJDRAGGRID_ENABLE_WARNINGS)
        return()
    endif()

    # MSVC 的 /W4 会把 Qt 头文件的告警一并抛出来，必须配合 /external 才只剩
    # 本库自身的诊断。/external: 直到 CMake 3.24 才有可移植写法；更早的 CMake
    # 上保持沉默，而不是用满屏第三方告警换覆盖率。
    if(MSVC)
        if(CMAKE_VERSION VERSION_LESS 3.24)
            return()
        endif()

        target_compile_options(${target} PRIVATE /W4 /external:anglebrackets /external:W0)
        if(YJDRAGGRID_WARNINGS_AS_ERRORS)
            target_compile_options(${target} PRIVATE /WX)
        endif()
        return()
    endif()

    target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic)
    if(YJDRAGGRID_WARNINGS_AS_ERRORS)
        target_compile_options(${target} PRIVATE -Werror)
    endif()
endfunction()

# Prefer the new option when both switches exist so stale demo cache cannot reopen examples.
set(YJDRAGGRID_ENABLE_EXAMPLES ${YJDRAGGRID_BUILD_EXAMPLES})
if(YJDRAGGRID_BUILD_EXAMPLES_WAS_DEFINED)
    set(YJDRAGGRID_ENABLE_EXAMPLES ${YJDRAGGRID_BUILD_EXAMPLES})
elseif(YJDRAGGRID_BUILD_DEMO_WAS_DEFINED)
    set(YJDRAGGRID_ENABLE_EXAMPLES ${YJDRAGGRID_BUILD_DEMO})
endif()
set(YJDRAGGRID_BUILD_EXAMPLES ${YJDRAGGRID_ENABLE_EXAMPLES} CACHE BOOL "Build YJDragGrid example applications" FORCE)
set(YJDRAGGRID_BUILD_DEMO ${YJDRAGGRID_ENABLE_EXAMPLES} CACHE BOOL "Compatibility alias for YJDRAGGRID_BUILD_EXAMPLES" FORCE)

set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

# 跟着宿主已经选定的 Qt 走，只有宿主没表过态时才自己挑最新的。
# 无条件 find_package(QT NAMES Qt6 Qt5) 会在宿主用 Qt5、机器又装了 Qt6 时把本库
# 链到 Qt6::Widgets：两套 Qt 进同一个可执行文件，Windows 上是重复符号，Linux 上
# 是两套运行时互相顶替符号，症状都不指向真正的原因。
# 判据用宿主已建出的目标而不是 QT_VERSION_MAJOR：直接写 find_package(Qt5 ...) 的
# 宿主不会定义该变量，但一定会留下 Qt5::Widgets。
if(TARGET Qt5::Widgets AND NOT TARGET Qt6::Widgets)
    set(QT_VERSION_MAJOR 5)
elseif(TARGET Qt6::Widgets AND NOT TARGET Qt5::Widgets)
    set(QT_VERSION_MAJOR 6)
elseif(NOT DEFINED QT_VERSION_MAJOR)
    find_package(QT NAMES Qt6 Qt5 REQUIRED COMPONENTS Widgets)
endif()
find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Widgets)

# 宿主直接 find_package(Qt6 ...) / find_package(Qt5 ...) 时不会定义 QT_VERSION
# （那是 QT 分发包的变量），而示例工程用它判断 Qt 版本。按已选定的主版本兜底，
# 避免子目录构建里未定义变量展开成 `if(VERSION_LESS 6.1.0)` 的语法错误。
if(NOT DEFINED QT_VERSION AND DEFINED Qt${QT_VERSION_MAJOR}_VERSION)
    set(QT_VERSION ${Qt${QT_VERSION_MAJOR}_VERSION})
endif()

if(YJDRAGGRID_BUILD_TESTS)
    find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Test)
endif()

set(YJDRAGGRID_LIBRARY_TYPE STATIC)
if(YJDRAGGRID_BUILD_SHARED)
    set(YJDRAGGRID_LIBRARY_TYPE SHARED)
endif()

set(YJDRAGGRID_PUBLIC_HEADERS
    include/YJDragGrid/YJDragGridGlobal.h
    include/YJDragGrid/DragGridLayout.h
    include/YJDragGrid/DragGridWidget.h
)

set(YJDRAGGRID_COMPAT_HEADERS
    include/DragGridLayout.h
    include/DragGridWidget.h
)

set(YJDRAGGRID_SOURCES
    src/DragGridLayout.cpp
    src/DragGridWidget.cpp
)

add_library(YJDragGrid ${YJDRAGGRID_LIBRARY_TYPE}
    ${YJDRAGGRID_PUBLIC_HEADERS}
    ${YJDRAGGRID_COMPAT_HEADERS}
    ${YJDRAGGRID_SOURCES}
)

add_library(YJDragGrid::YJDragGrid ALIAS YJDragGrid)
add_library(DragGrid ALIAS YJDragGrid)

target_compile_features(YJDragGrid PUBLIC cxx_std_17)
target_include_directories(YJDragGrid
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>
)
target_link_libraries(YJDragGrid PUBLIC Qt${QT_VERSION_MAJOR}::Widgets)
target_compile_definitions(YJDragGrid PRIVATE YJDRAGGRID_LIBRARY)
if(NOT YJDRAGGRID_BUILD_SHARED)
    target_compile_definitions(YJDragGrid PUBLIC YJDRAGGRID_STATIC)
endif()
yjdraggrid_apply_warnings(YJDragGrid)

# 0.x 期间每次次版本都可能改公共 API 或类布局（见 CHANGELOG），旧程序加载
# 新库会直接踩到 ABI 不兼容；SOVERSION 固定为 0 会让 Linux 动态加载器把任意
# 0.x 视为同一接口。0.x 期间带上次版本，1.0 之后回到按主版本兼容。
if(PROJECT_VERSION_MAJOR EQUAL 0)
    set(YJDRAGGRID_SOVERSION "0.${PROJECT_VERSION_MINOR}")
else()
    set(YJDRAGGRID_SOVERSION "${PROJECT_VERSION_MAJOR}")
endif()

set_target_properties(YJDragGrid PROPERTIES
    OUTPUT_NAME YJDragGrid
    VERSION ${PROJECT_VERSION}
    SOVERSION ${YJDRAGGRID_SOVERSION}
    EXPORT_NAME YJDragGrid
)

if(YJDRAGGRID_ENABLE_EXAMPLES)
    add_subdirectory(examples/basic)
endif()

if(YJDRAGGRID_BUILD_TESTS)
    enable_testing()

    set(TEST_FILES
        tests/TestDragGridLayout.cpp
        tests/TestDragGridWidget.cpp
    )

    foreach(test_file ${TEST_FILES})
        get_filename_component(test_name ${test_file} NAME_WE)
        add_executable(${test_name} ${test_file})
        target_link_libraries(${test_name} PRIVATE YJDragGrid::YJDragGrid Qt${QT_VERSION_MAJOR}::Test)
        yjdraggrid_apply_warnings(${test_name})
        add_test(NAME ${test_name} COMMAND ${test_name})
    endforeach()
endif()

# 性能基线工具：不默认构建，也不进 CI；本地用 -DYJDRAGGRID_BUILD_BENCHMARKS=ON
# 打开，输出耗时数据用于决策，不设阈值。
if(YJDRAGGRID_BUILD_BENCHMARKS)
    add_executable(BenchDragGrid benchmarks/BenchDragGrid.cpp)
    target_link_libraries(BenchDragGrid PRIVATE YJDragGrid::YJDragGrid)
    yjdraggrid_apply_warnings(BenchDragGrid)
endif()

if(YJDRAGGRID_INSTALL)
    include(CMakePackageConfigHelpers)

    install(TARGETS YJDragGrid
        EXPORT YJDragGridTargets
        LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
        ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
        RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    )

    install(DIRECTORY include/YJDragGrid
        DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}
        FILES_MATCHING PATTERN "*.h"
    )

    install(FILES ${YJDRAGGRID_COMPAT_HEADERS}
        DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}
    )

    install(EXPORT YJDragGridTargets
        FILE YJDragGridTargets.cmake
        NAMESPACE YJDragGrid::
        DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/YJDragGrid
    )

    configure_package_config_file(
        "${CMAKE_CURRENT_SOURCE_DIR}/cmake/YJDragGridConfig.cmake.in"
        "${CMAKE_CURRENT_BINARY_DIR}/YJDragGridConfig.cmake"
        INSTALL_DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/YJDragGrid
    )

    # 0.x 线上每次次版本都可能改公共 API（0.4 改过 insertWidget 索引语义、
    # 0.5 改过类布局），SameMajorVersion 会把任意 0.x 都判为兼容，让
    # find_package(YJDragGrid 0.4) 静默拿到 0.5。1.0 之后才回到按主版本兼容。
    if(PROJECT_VERSION_MAJOR EQUAL 0)
        set(YJDRAGGRID_PACKAGE_COMPATIBILITY SameMinorVersion)
    else()
        set(YJDRAGGRID_PACKAGE_COMPATIBILITY SameMajorVersion)
    endif()

    write_basic_package_version_file(
        "${CMAKE_CURRENT_BINARY_DIR}/YJDragGridConfigVersion.cmake"
        VERSION ${PROJECT_VERSION}
        COMPATIBILITY ${YJDRAGGRID_PACKAGE_COMPATIBILITY}
    )

    # MIT 要求在分发时附带许可证全文；vcpkg/Conan 端口也会按这个路径检查。
    install(FILES LICENSE README.md
        DESTINATION ${CMAKE_INSTALL_DATADIR}/YJDragGrid
    )

    install(FILES
        "${CMAKE_CURRENT_BINARY_DIR}/YJDragGridConfig.cmake"
        "${CMAKE_CURRENT_BINARY_DIR}/YJDragGridConfigVersion.cmake"
        DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/YJDragGrid
    )
endif()
