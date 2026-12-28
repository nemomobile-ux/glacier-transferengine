#ifndef BLUETOOTHSHARINGPLUGIN_H
#define BLUETOOTHSHARINGPLUGIN_H

#include <QObject>
#include <sharingplugininterface.h>

class BluetoothSharingPlugin : public QObject, public SharingPluginInterface {
    Q_OBJECT
    Q_PLUGIN_METADATA(IID "org.glacier.transferengine.bluetooth.sharing")
    Q_INTERFACES(SharingPluginInterface)

public:
    BluetoothSharingPlugin();
    ~BluetoothSharingPlugin() override;

    SharingPluginInfo* infoObject() override;
    QString pluginId() const override;
};

#endif // BLUETOOTHSHARINGPLUGIN_H
