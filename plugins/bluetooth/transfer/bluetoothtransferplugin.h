#ifndef BLUETOOTHTRANSFERPLUGIN_H
#define BLUETOOTHTRANSFERPLUGIN_H

#include <QObject>
#include <transferplugininterface.h>

class BluetoothTransferPlugin : public QObject, public TransferPluginInterface {
    Q_OBJECT
    Q_PLUGIN_METADATA(IID "org.glacier.transferengine.bluetooth.transfer")
    Q_INTERFACES(TransferPluginInterface)

public:
    BluetoothTransferPlugin();
    ~BluetoothTransferPlugin() override;

    MediaTransferInterface* transferObject() override;
    QString pluginId() const override;
};

#endif // BLUETOOTHTRANSFERPLUGIN_H
