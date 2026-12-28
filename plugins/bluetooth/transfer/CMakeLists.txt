add_library(glaciertransferbluetoothplugin MODULE
    bluetoothtransferplugin.cpp
    bluetoothtransfer.cpp
)

target_link_libraries(glaciertransferbluetoothplugin
    PRIVATE
        Qt6::Core
        Qt6::DBus
        PkgConfig::NEMO_TRANSFERENGINE
)

install(TARGETS glaciertransferbluetoothplugin
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}/nemo-transferengine/plugins/transfer)
