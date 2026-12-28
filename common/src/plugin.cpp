#include <QQmlExtensionPlugin>
#include <QtQml>

#include "sharemethodsmodel.h"
#include "transferwatcher.h"

class GlacierTransferEnginePlugin : public QQmlExtensionPlugin {
    Q_OBJECT
    Q_PLUGIN_METADATA(IID QQmlExtensionInterface_iid)

public:
    void registerTypes(const char* uri) override
    {
        Q_ASSERT(QLatin1String(uri) == QLatin1String("org.glacier.transferengine"));
        qmlRegisterType<ShareMethodsModel>(uri, 1, 0, "ShareMethodsModel");
        qmlRegisterType<TransferWatcher>(uri, 1, 0, "TransferWatcher");
    }
};

#include "plugin.moc"
