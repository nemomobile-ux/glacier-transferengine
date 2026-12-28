#ifndef TRANSFERWATCHER_H
#define TRANSFERWATCHER_H

#include <QObject>

class TransferWatcher : public QObject {
    Q_OBJECT
    Q_PROPERTY(int transferId READ transferId WRITE setTransferId NOTIFY transferIdChanged)
    Q_PROPERTY(double progress READ progress NOTIFY progressChanged)
    Q_PROPERTY(int status READ status NOTIFY statusChanged)

public:
    explicit TransferWatcher(QObject* parent = nullptr);

    int transferId() const;
    void setTransferId(int transferId);
    double progress() const;
    int status() const;

Q_SIGNALS:
    void transferIdChanged();
    void progressChanged();
    void statusChanged();

private Q_SLOTS:
    void handleProgressChanged(int transferId, double progress);
    void handleStatusChanged(int transferId, int status);
    void handleBluetoothTransferProgress(int transferId, double progress, int status);

private:
    void refresh();

    int m_transferId = -1;
    double m_progress = 0.0;
    int m_status = -1;
};

#endif // TRANSFERWATCHER_H
