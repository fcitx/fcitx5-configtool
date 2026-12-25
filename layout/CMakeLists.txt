qt_add_qml_module(layoutqml
    URI org.fcitx.fcitx5.layout
    VERSION 1.0
    STATIC
    PLUGIN_TARGET layoutqml
    OUTPUT_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/org/fcitx/fcitx5/layout"
    RESOURCE_PREFIX /qt/qml
    QML_FILES
        KeyCap.qml
        KeyboardLayoutView.qml
    RESOURCES
        geometries/abnt2.json
        geometries/applealu_ansi.json
        geometries/applealu_iso.json
        geometries/applealu_jis.json
        geometries/hhk.json
        geometries/jp106.json
        geometries/kinesis.json
        geometries/kr106.json
        geometries/microsoft.json
        geometries/pc101.json
        geometries/pc102.json
        geometries/pc104.json
        geometries/pc104alt.json
        geometries/pc105.json
        geometries/pc86.json
        geometries/thinkpad.json
        geometries/thinkpad60.json
        geometries/tm2030USB.json
    SOURCES
        keyboardgeometry.h
        keyboardgeometry.cpp
        keyboardlayoutmodel.h
        keyboardlayoutmodel.cpp
        keyiconprovider.h
        keyiconprovider.cpp
)
set_target_properties(layoutqml PROPERTIES
    POSITION_INDEPENDENT_CODE TRUE
    AUTOMOC TRUE
)
target_link_libraries(layoutqml
    PUBLIC
        Qt${QT_MAJOR_VERSION}::Qml
        Qt${QT_MAJOR_VERSION}::Quick
        XKBCommon::XKBCommon
    PRIVATE
        Fcitx5::Utils
)
target_include_directories(layoutqml INTERFACE ${CMAKE_CURRENT_SOURCE_DIR})

set(kbd_layout_viewer_SOURCES
    layoutviewerapp.cpp
    main.cpp
    platformkeymap.cpp
)

add_executable(kbd-layout-viewer5 ${kbd_layout_viewer_SOURCES})
qt_add_resources(kbd-layout-viewer5 "kbd_layout_viewer_qml"
    PREFIX "/org/fcitx/layout"
    FILES
        MainWindow.qml
)
target_link_libraries(kbd-layout-viewer5
    PRIVATE
        Fcitx5::Utils
        Qt${QT_MAJOR_VERSION}::Widgets
        Qt${QT_MAJOR_VERSION}::Qml
        Qt${QT_MAJOR_VERSION}::Quick
        Qt${QT_MAJOR_VERSION}::QuickControls2
        XKBCommon::XKBCommon
        layoutqml
)
if (HAVE_QT_WAYLAND)
    target_sources(kbd-layout-viewer5 PRIVATE platformkeymap_wayland.cpp)
    target_compile_definitions(kbd-layout-viewer5 PRIVATE FCITX_LAYOUT_HAVE_WAYLAND)
    target_link_libraries(kbd-layout-viewer5 PRIVATE PkgConfig::WaylandClient)
endif()
if (QT_FEATURE_xcb)
    target_sources(kbd-layout-viewer5 PRIVATE platformkeymap_x11.cpp)
    target_compile_definitions(kbd-layout-viewer5 PRIVATE FCITX_LAYOUT_HAVE_X11)
    target_link_libraries(kbd-layout-viewer5 PRIVATE XKBCommon::X11 PkgConfig::Xcb)
endif()

install(TARGETS kbd-layout-viewer5 DESTINATION ${KDE_INSTALL_BINDIR})
fcitx5_translate_desktop_file(
    kbd-layout-viewer5.desktop.in
    kbd-layout-viewer5.desktop PO_DIRECTORY ${PROJECT_SOURCE_DIR}/po/fcitx5-configtool)
install(FILES "${CMAKE_CURRENT_BINARY_DIR}/kbd-layout-viewer5.desktop"
    DESTINATION ${KDE_INSTALL_APPDIR})
