#include "bluetoothtransferplugin.h"
#include "bluetoothtransfer.h"

BluetoothTransferPlugin::BluetoothTransferPlugin() = default;

BluetoothTransferPlugin::~BluetoothTransferPlugin() = default;

QString BluetoothTransferPlugin::pluginId() const
{
    return QStringLiteral("Glacier-Bluetooth-Share-Method-ID");
}

MediaTransferInterface* BluetoothTransferPlugin::transferObject()
{
    return new BluetoothTransfer;
}
