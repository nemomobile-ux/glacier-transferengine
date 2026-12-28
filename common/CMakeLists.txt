add_library(glaciertransferengineplugin MODULE
    src/plugin.cpp
    src/sharemethodsmodel.cpp
    src/transferwatcher.cpp
)

target_link_libraries(glaciertransferengineplugin
    PRIVATE
        Qt6::Core
        Qt6::DBus
        Qt6::Qml
        PkgConfig::NEMO_TRANSFERENGINE
)

install(TARGETS glaciertransferengineplugin
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}/qt6/qml/org/glacier/transferengine)

install(FILES
    qml/ShareSheet.qml
    qml/qmldir
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/qt6/qml/org/glacier/transferengine)
