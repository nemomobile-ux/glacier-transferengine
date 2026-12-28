#ifndef BLUETOOTHPLUGININFO_H
#define BLUETOOTHPLUGININFO_H

#include <sharingplugininfo.h>

class BluetoothPluginInfo : public SharingPluginInfo {
    Q_OBJECT

public:
    BluetoothPluginInfo();
    ~BluetoothPluginInfo() override;

    QList<SharingMethodInfo> info() const override;
    void query() override;

private:
    QList<SharingMethodInfo> m_infoList;
};

#endif // BLUETOOTHPLUGININFO_H
