#include "transferwatcher.h"

#include <QDBusArgument>
#include <QDBusConnection>
#include <QDBusInterface>
#include <QDBusMessage>
#include <QDBusReply>
#include <QTimer>

TransferWatcher::TransferWatcher(QObject* parent)
    : QObject(parent)
{
    QDBusConnection::sessionBus().connect(QStringLiteral("org.nemo.transferengine"),
        QStringLiteral("/org/nemo/transferengine"),
        QStringLiteral("org.nemo.transferengine"),
        QStringLiteral("progressChanged"),
        this,
        SLOT(handleProgressChanged(int, double)));

    QDBusConnection::sessionBus().connect(QStringLiteral("org.nemo.transferengine"),
        QStringLiteral("/org/nemo/transferengine"),
        QStringLiteral("org.nemo.transferengine"),
        QStringLiteral("statusChanged"),
        this,
        SLOT(handleStatusChanged(int, int)));

    QDBusConnection::sessionBus().connect(QString(),
        QStringLiteral("/org/glacier/transferengine"),
        QStringLiteral("org.glacier.transferengine"),
        QStringLiteral("bluetoothTransferProgress"),
        this,
        SLOT(handleBluetoothTransferProgress(int, double, int)));

    auto* timer = new QTimer(this);
    timer->setInterval(1000);
    connect(timer, &QTimer::timeout, this, &TransferWatcher::refresh);
    timer->start();
}

int TransferWatcher::transferId() const
{
    return m_transferId;
}

void TransferWatcher::setTransferId(int transferId)
{
    if (m_transferId == transferId) {
        return;
    }
    m_transferId = transferId;
    emit transferIdChanged();
    refresh();
}

double TransferWatcher::progress() const
{
    return m_progress;
}

int TransferWatcher::status() const
{
    return m_status;
}

void TransferWatcher::handleProgressChanged(int transferId, double progress)
{
    if (transferId != m_transferId) {
        return;
    }
    if (qFuzzyCompare(m_progress, progress)) {
        return;
    }
    m_progress = progress;
    emit progressChanged();
}

void TransferWatcher::handleStatusChanged(int transferId, int status)
{
    if (transferId != m_transferId) {
        return;
    }
    if (m_status == status) {
        return;
    }
    m_status = status;
    emit statusChanged();
}

void TransferWatcher::handleBluetoothTransferProgress(int transferId, double progress, int status)
{
    if (transferId != m_transferId) {
        return;
    }
    if (!qFuzzyCompare(m_progress, progress)) {
        m_progress = progress;
        emit progressChanged();
    }
    if (m_status != status) {
        m_status = status;
        emit statusChanged();
    }
}

static bool readTransferRecord(const QDBusArgument& arg, int wantedId, int& status, double& progress, bool& found)
{
    found = false;
    arg.beginArray();
    while (!arg.atEnd()) {
        arg.beginStructure();
        int transferId = 0;
        int transferType = 0;
        int st = 0;
        qint64 size = 0;
        double prog = 0.0;
        QString pluginId;
        QString url;
        QString timestamp;
        QString displayName;
        QString resourceName;
        QString mimeType;
        QString serviceIcon;
        QString applicationIcon;
        QString thumbnailIcon;
        bool cancelSupported = false;
        bool restartSupported = false;

        arg >> transferId
            >> transferType
            >> st
            >> size
            >> prog
            >> pluginId
            >> url
            >> timestamp
            >> displayName
            >> resourceName
            >> mimeType
            >> serviceIcon
            >> applicationIcon
            >> thumbnailIcon
            >> cancelSupported
            >> restartSupported;
        arg.endStructure();

        if (transferId == wantedId) {
            status = st;
            progress = prog;
            found = true;
        }
    }
    arg.endArray();
    return true;
}

void TransferWatcher::refresh()
{
    if (m_transferId < 0) {
        return;
    }

    QDBusInterface iface(QStringLiteral("org.nemo.transferengine"),
        QStringLiteral("/org/nemo/transferengine"),
        QStringLiteral("org.nemo.transferengine"),
        QDBusConnection::sessionBus());

    const auto parseReply = [this](const QDBusMessage& reply) -> bool {
        if (reply.type() != QDBusMessage::ReplyMessage || reply.arguments().isEmpty()) {
            qWarning() << "TransferWatcher: bad reply" << reply.type() << reply.errorName() << reply.errorMessage();
            return false;
        }
        const QDBusArgument arg = reply.arguments().at(0).value<QDBusArgument>();
        int status = m_status;
        double progress = m_progress;
        bool found = false;
        readTransferRecord(arg, m_transferId, status, progress, found);
        if (!found) {
            return false;
        }
        if (!qFuzzyCompare(m_progress, progress)) {
            m_progress = progress;
            emit progressChanged();
        }
        if (m_status != status) {
            m_status = status;
            emit statusChanged();
        }
        return true;
    };

    QDBusMessage active = iface.call(QStringLiteral("activeTransfers"));
    if (parseReply(active)) {
        return;
    }

    QDBusMessage all = iface.call(QStringLiteral("transfers"));
    parseReply(all);
}
