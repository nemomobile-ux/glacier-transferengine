#ifndef BLUETOOTHTRANSFER_H
#define BLUETOOTHTRANSFER_H

#include <QDBusObjectPath>
#include <QObject>
#include <QUrl>
#include <mediatransferinterface.h>

class QDBusPendingCallWatcher;

class BluetoothTransfer : public MediaTransferInterface {
    Q_OBJECT

public:
    explicit BluetoothTransfer(QObject* parent = nullptr);
    ~BluetoothTransfer() override;

    QString displayName() const override;
    QUrl serviceIcon() const override;
    bool cancelEnabled() const override;
    bool restartEnabled() const override;

public Q_SLOTS:
    void start() override;
    void cancel() override;

private Q_SLOTS:
    void onCreateSessionFinished(QDBusPendingCallWatcher* watcher);
    void onSendFileFinished(QDBusPendingCallWatcher* watcher);
    void onTransferPropertiesChanged(const QString& interface,
        const QVariantMap& changed,
        const QStringList& invalidated);

private:
    void fail(const QString& reason);
    void cleanupSession();
    QString localFilePath();
    QString targetAddress();
    void notifyProgress(const QString& body, double progress, bool closed = false);

    QString m_deviceAddress;
    QString m_filePath;
    QDBusObjectPath m_sessionPath;
    QDBusObjectPath m_transferPath;
    bool m_cancelled = false;
    quint32 m_notificationId = 0;
    quint64 m_totalSize = 0;
    quint64 m_transferred = 0;
};

#endif // BLUETOOTHTRANSFER_H
