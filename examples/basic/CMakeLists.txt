set(YJDRAGGRID_BASIC_EXAMPLE_SOURCES
    main.cpp
    MainWindow.cpp
    MainWindow.h
    MainWindow.ui
    CardWidget.cpp
    CardWidget.h
    CardWidget.ui
)

if(${QT_VERSION_MAJOR} GREATER_EQUAL 6)
    qt_add_executable(YJDragGridDemo
        MANUAL_FINALIZATION
        ${YJDRAGGRID_BASIC_EXAMPLE_SOURCES}
    )
else()
    if(ANDROID)
        add_library(YJDragGridDemo SHARED ${YJDRAGGRID_BASIC_EXAMPLE_SOURCES})
    else()
        add_executable(YJDragGridDemo ${YJDRAGGRID_BASIC_EXAMPLE_SOURCES})
    endif()
endif()

target_link_libraries(YJDragGridDemo PRIVATE YJDragGrid::YJDragGrid Qt${QT_VERSION_MAJOR}::Widgets)
yjdraggrid_apply_warnings(YJDragGridDemo)

set(QSS_FILE "${CMAKE_CURRENT_SOURCE_DIR}/style.qss")

# style.qss 必须与可执行文件同目录。POST_BUILD 只在示例被构建（重链）时执行：
# 单独修改 QSS 不会让目标变脏，副本会一直停在旧内容。改成独立构建目标，
# 内容不同才覆盖（copy_if_different），不会引起无关的重链。目录用生成器
# 表达式解析，多配置生成器的 Release/ 子目录也能落在 exe 旁边。
add_custom_target(YJDragGridDemoStyle ALL
    # 先建目录：首次构建时示例的输出目录可能还不存在（多配置生成器尤甚）。
    COMMAND ${CMAKE_COMMAND} -E make_directory "$<TARGET_FILE_DIR:YJDragGridDemo>"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${QSS_FILE}" "$<TARGET_FILE_DIR:YJDragGridDemo>/style.qss"
    DEPENDS "${QSS_FILE}"
    COMMENT "Copying style.qss next to YJDragGridDemo"
    VERBATIM
)
# 样式准备是示例目标的依赖（而不是反过来）：单独构建 YJDragGridDemo
# （含 IDE 里只构建该目标）也会先同步副本；作为 ALL 成员，默认构建即使
# 示例已是最新也会校对一次。
add_dependencies(YJDragGridDemo YJDragGridDemoStyle)

if(${QT_VERSION} VERSION_LESS 6.1.0)
    set(BUNDLE_ID_OPTION MACOSX_BUNDLE_GUI_IDENTIFIER com.example.YJDragGridDemo)
endif()

set_target_properties(YJDragGridDemo PROPERTIES
    ${BUNDLE_ID_OPTION}
    MACOSX_BUNDLE_BUNDLE_VERSION ${PROJECT_VERSION}
    MACOSX_BUNDLE_SHORT_VERSION_STRING ${PROJECT_VERSION_MAJOR}.${PROJECT_VERSION_MINOR}
    MACOSX_BUNDLE TRUE
    WIN32_EXECUTABLE TRUE
)

if(QT_VERSION_MAJOR EQUAL 6)
    qt_finalize_executable(YJDragGridDemo)
endif()

if(YJDRAGGRID_INSTALL AND YJDRAGGRID_INSTALL_EXAMPLES)
    install(TARGETS YJDragGridDemo
        RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
        BUNDLE DESTINATION .
    )

    install(FILES "${QSS_FILE}"
        DESTINATION ${CMAKE_INSTALL_BINDIR}
    )
endif()
