#include "bluetoothsharingplugin.h"
#include "bluetoothplugininfo.h"

BluetoothSharingPlugin::BluetoothSharingPlugin() = default;

BluetoothSharingPlugin::~BluetoothSharingPlugin() = default;

QString BluetoothSharingPlugin::pluginId() const
{
    return QStringLiteral("Glacier-Bluetooth-Share-Method-ID");
}

SharingPluginInfo* BluetoothSharingPlugin::infoObject()
{
    return new BluetoothPluginInfo;
}
