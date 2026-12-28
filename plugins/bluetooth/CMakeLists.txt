add_subdirectory(sharing)
add_subdirectory(transfer)

install(FILES qml/BluetoothShareUI.qml
    DESTINATION ${CMAKE_INSTALL_DATADIR}/nemo-transferengine/plugins/sharing)
