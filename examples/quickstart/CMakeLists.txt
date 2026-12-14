add_executable(YJDragGridQuickStart main.cpp)
target_link_libraries(YJDragGridQuickStart
    PRIVATE YJDragGrid::YJDragGrid Qt${QT_VERSION_MAJOR}::Widgets
)
yjdraggrid_apply_warnings(YJDragGridQuickStart)

if(YJDRAGGRID_INSTALL AND YJDRAGGRID_INSTALL_EXAMPLES)
    install(TARGETS YJDragGridQuickStart
        RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
        BUNDLE DESTINATION .
    )
endif()
