#include "bluetoothplugininfo.h"

BluetoothPluginInfo::BluetoothPluginInfo() = default;

BluetoothPluginInfo::~BluetoothPluginInfo() = default;

QList<SharingMethodInfo> BluetoothPluginInfo::info() const
{
    return m_infoList;
}

void BluetoothPluginInfo::query()
{
    SharingMethodInfo info;
    info.setDisplayName(QStringLiteral("Bluetooth"));
    info.setMethodId(QStringLiteral("Glacier-Bluetooth-Share-Method-ID"));
    info.setShareUIPath(QStringLiteral("/usr/share/nemo-transferengine/plugins/sharing/BluetoothShareUI.qml"));
    info.setMethodIcon(QStringLiteral("image://theme/bluetooth"));
    info.setCapabilities(QStringList { QStringLiteral("*") });
    info.setSupportsMultipleFiles(false);

    m_infoList << info;
    emit infoReady();
}
