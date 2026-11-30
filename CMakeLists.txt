cmake_minimum_required(VERSION 3.16...3.28)

project(YJDragGrid VERSION 0.5.0 LANGUAGES CXX)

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

find_package(QT NAMES Qt6 Qt5 REQUIRED COMPONENTS Widgets)
find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Widgets)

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
        $<INSTALL_INTERFACE:include>
)
target_link_libraries(YJDragGrid PUBLIC Qt${QT_VERSION_MAJOR}::Widgets)
target_compile_definitions(YJDragGrid PRIVATE YJDRAGGRID_LIBRARY)
if(NOT YJDRAGGRID_BUILD_SHARED)
    target_compile_definitions(YJDragGrid PUBLIC YJDRAGGRID_STATIC)
endif()
yjdraggrid_apply_warnings(YJDragGrid)

set_target_properties(YJDragGrid PROPERTIES
    OUTPUT_NAME YJDragGrid
    VERSION ${PROJECT_VERSION}
    SOVERSION ${PROJECT_VERSION_MAJOR}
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

if(YJDRAGGRID_INSTALL)
    include(GNUInstallDirs)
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

    write_basic_package_version_file(
        "${CMAKE_CURRENT_BINARY_DIR}/YJDragGridConfigVersion.cmake"
        VERSION ${PROJECT_VERSION}
        COMPATIBILITY SameMajorVersion
    )

    install(FILES
        "${CMAKE_CURRENT_BINARY_DIR}/YJDragGridConfig.cmake"
        "${CMAKE_CURRENT_BINARY_DIR}/YJDragGridConfigVersion.cmake"
        DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/YJDragGrid
    )
endif()
