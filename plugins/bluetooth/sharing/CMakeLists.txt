add_library(glaciersharebluetoothplugin MODULE
    bluetoothsharingplugin.cpp
    bluetoothplugininfo.cpp
)

target_link_libraries(glaciersharebluetoothplugin
    PRIVATE
        Qt6::Core
        PkgConfig::NEMO_TRANSFERENGINE
)

install(TARGETS glaciersharebluetoothplugin
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}/nemo-transferengine/plugins/sharing)
