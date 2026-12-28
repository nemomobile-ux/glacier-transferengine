#include "bluetoothtransfer.h"

#include <QDBusArgument>
#include <QDBusConnection>
#include <QDBusInterface>
#include <QDBusMessage>
#include <QDBusPendingCall>
#include <QDBusPendingCallWatcher>
#include <QDBusPendingReply>
#include <QDBusReply>
#include <QDebug>
#include <QFileInfo>
#include <QVariantMap>

#include <mediaitem.h>

namespace {
const QString ObexService = QStringLiteral("org.bluez.obex");
const QString ObexRootPath = QStringLiteral("/org/bluez/obex");
const QString ClientInterface = QStringLiteral("org.bluez.obex.Client1");
const QString ObjectPushInterface = QStringLiteral("org.bluez.obex.ObjectPush1");
const QString TransferInterface = QStringLiteral("org.bluez.obex.Transfer1");
const QString PropertiesInterface = QStringLiteral("org.freedesktop.DBus.Properties");
}

BluetoothTransfer::BluetoothTransfer(QObject* parent)
    : MediaTransferInterface(parent)
{
}

BluetoothTransfer::~BluetoothTransfer()
{
    cleanupSession();
}

QString BluetoothTransfer::displayName() const
{
    return QStringLiteral("Bluetooth");
}

QUrl BluetoothTransfer::serviceIcon() const
{
    return QUrl(QStringLiteral("image://theme/icon-m-bluetooth"));
}

bool BluetoothTransfer::cancelEnabled() const
{
    return status() == MediaTransferInterface::TransferStarted;
}

bool BluetoothTransfer::restartEnabled() const
{
    return false;
}

QString BluetoothTransfer::localFilePath()
{
    if (!mediaItem()) {
        return {};
    }

    const QUrl url = mediaItem()->value(MediaItem::Url).toUrl();
    if (url.isLocalFile()) {
        return url.toLocalFile();
    }

    const QString raw = mediaItem()->value(MediaItem::Url).toString();
    if (raw.startsWith('/')) {
        return raw;
    }
    if (raw.startsWith(QStringLiteral("file://"))) {
        return QUrl(raw).toLocalFile();
    }

    return {};
}

QString BluetoothTransfer::targetAddress()
{
    if (!mediaItem()) {
        return {};
    }

    const QVariantMap userData = mediaItem()->value(MediaItem::UserData).toMap();
    const QString address = userData.value(QStringLiteral("deviceAddress")).toString();
    if (!address.isEmpty()) {
        return address;
    }
    return userData.value(QStringLiteral("address")).toString();
}

void BluetoothTransfer::start()
{
    if (status() == MediaTransferInterface::TransferStarted) {
        return;
    }

    m_cancelled = false;
    m_filePath = localFilePath();
    m_deviceAddress = targetAddress();

    if (m_filePath.isEmpty() || !QFileInfo::exists(m_filePath)) {
        fail(QStringLiteral("Source file not found"));
        return;
    }

    if (m_deviceAddress.isEmpty()) {
        fail(QStringLiteral("Bluetooth device address is missing"));
        return;
    }

    setStatus(MediaTransferInterface::TransferStarted);
    setProgress(0.0);
    notifyProgress(QFileInfo(m_filePath).fileName(), 0.0);

    QDBusInterface client(ObexService, ObexRootPath, ClientInterface, QDBusConnection::sessionBus());
    if (!client.isValid()) {
        fail(QStringLiteral("BlueZ OBEX service is not available"));
        return;
    }

    QVariantMap args;
    args.insert(QStringLiteral("Target"), QStringLiteral("opp"));

    QDBusPendingCall call = client.asyncCall(QStringLiteral("CreateSession"), m_deviceAddress, args);
    auto* watcher = new QDBusPendingCallWatcher(call, this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this, &BluetoothTransfer::onCreateSessionFinished);
}

void BluetoothTransfer::onCreateSessionFinished(QDBusPendingCallWatcher* watcher)
{
    watcher->deleteLater();

    if (m_cancelled) {
        return;
    }

    const QDBusPendingReply<QDBusObjectPath> reply = *watcher;
    if (reply.isError()) {
        fail(reply.error().message());
        return;
    }

    m_sessionPath = reply.value();

    QDBusInterface objectPush(ObexService, m_sessionPath.path(), ObjectPushInterface, QDBusConnection::sessionBus());
    if (!objectPush.isValid()) {
        fail(QStringLiteral("OBEX ObjectPush interface is not available"));
        return;
    }

    QDBusPendingCall call = objectPush.asyncCall(QStringLiteral("SendFile"), m_filePath);
    auto* sendWatcher = new QDBusPendingCallWatcher(call, this);
    connect(sendWatcher, &QDBusPendingCallWatcher::finished, this, &BluetoothTransfer::onSendFileFinished);
}

void BluetoothTransfer::onSendFileFinished(QDBusPendingCallWatcher* watcher)
{
    watcher->deleteLater();

    if (m_cancelled) {
        cleanupSession();
        return;
    }

    const QDBusMessage reply = watcher->reply();
    if (reply.type() == QDBusMessage::ErrorMessage) {
        fail(reply.errorMessage());
        return;
    }

    const QList<QVariant> args = reply.arguments();
    if (args.isEmpty()) {
        fail(QStringLiteral("Invalid OBEX SendFile reply"));
        return;
    }

    m_transferPath = qdbus_cast<QDBusObjectPath>(args.at(0));
    if (m_transferPath.path().isEmpty()) {
        fail(QStringLiteral("Invalid OBEX transfer path"));
        return;
    }

    QDBusConnection::sessionBus().connect(ObexService,
        m_transferPath.path(),
        PropertiesInterface,
        QStringLiteral("PropertiesChanged"),
        this,
        SLOT(onTransferPropertiesChanged(QString, QVariantMap, QStringList)));

    if (args.size() > 1) {
        const QDBusArgument propsArg = args.at(1).value<QDBusArgument>();
        QVariantMap initialProps;
        propsArg >> initialProps;
        if (!initialProps.isEmpty()) {
            onTransferPropertiesChanged(TransferInterface, initialProps, QStringList());
        }
    }

    QDBusInterface props(ObexService, m_transferPath.path(), PropertiesInterface, QDBusConnection::sessionBus());
    const QDBusReply<QVariantMap> all = props.call(QStringLiteral("GetAll"), TransferInterface);
    if (all.isValid()) {
        onTransferPropertiesChanged(TransferInterface, all.value(), QStringList());
    }
}

void BluetoothTransfer::onTransferPropertiesChanged(const QString& interface,
    const QVariantMap& changed,
    const QStringList& invalidated)
{
    Q_UNUSED(invalidated)

    if (interface != TransferInterface || m_cancelled) {
        return;
    }

    if (changed.contains(QStringLiteral("Size"))) {
        m_totalSize = changed.value(QStringLiteral("Size")).toULongLong();
    }
    if (changed.contains(QStringLiteral("Transferred"))) {
        m_transferred = changed.value(QStringLiteral("Transferred")).toULongLong();
    }

    if (m_totalSize > 0) {
        const qreal progress = static_cast<qreal>(m_transferred) / static_cast<qreal>(m_totalSize);
        setProgress(progress);
        notifyProgress(QFileInfo(m_filePath).fileName(), progress);
    }

    const QString transferStatus = changed.value(QStringLiteral("Status")).toString();
    if (transferStatus == QLatin1String("complete")) {
        setProgress(1.0);
        setStatus(MediaTransferInterface::TransferFinished);
        notifyProgress(QStringLiteral("Transfer complete"), 1.0, true);
        cleanupSession();
    } else if (transferStatus == QLatin1String("error")) {
        fail(QStringLiteral("Bluetooth transfer failed"));
    } else if (transferStatus == QLatin1String("queued")) {
        notifyProgress(QStringLiteral("Waiting for device approval..."), 0.0);
    }
}

void BluetoothTransfer::cancel()
{
    if (status() != MediaTransferInterface::TransferStarted) {
        return;
    }

    m_cancelled = true;

    if (!m_transferPath.path().isEmpty()) {
        QDBusInterface transfer(ObexService, m_transferPath.path(), TransferInterface, QDBusConnection::sessionBus());
        transfer.call(QStringLiteral("Cancel"));
    }

    setStatus(MediaTransferInterface::TransferCanceled);
    notifyProgress(QStringLiteral("Transfer canceled"), progress());
    cleanupSession();
}

void BluetoothTransfer::fail(const QString& reason)
{
    qWarning() << "Bluetooth transfer failed:" << reason;
    setStatus(MediaTransferInterface::TransferInterrupted);
    notifyProgress(QStringLiteral("Transfer failed"), progress());
    cleanupSession();
}

void BluetoothTransfer::notifyProgress(const QString& body, double progress, bool closed)
{
    QDBusInterface notifications(QStringLiteral("org.freedesktop.Notifications"),
        QStringLiteral("/org/freedesktop/Notifications"),
        QStringLiteral("org.freedesktop.Notifications"),
        QDBusConnection::sessionBus());

    if (!notifications.isValid()) {
        return;
    }

    QVariantMap hints;
    hints.insert(QStringLiteral("x-nemo-progress"), progress);
    hints.insert(QStringLiteral("x-nemo-item-count"), 1);
    hints.insert(QStringLiteral("category"), QStringLiteral("transfer"));

    if (closed) {
        if (m_notificationId != 0) {
            notifications.call(QStringLiteral("CloseNotification"), m_notificationId);
            m_notificationId = 0;
        }
        return;
    }

    const QVariantList args {
        QStringLiteral("File transfer"),
        m_notificationId,
        QStringLiteral("bluetooth"),
        QStringLiteral("Bluetooth transfer"),
        body,
        QStringList(),
        hints,
        -1
    };

    QDBusMessage reply = notifications.callWithArgumentList(QDBus::AutoDetect, QStringLiteral("Notify"), args);
    if (reply.type() == QDBusMessage::ReplyMessage && !reply.arguments().isEmpty()) {
        m_notificationId = reply.arguments().at(0).toUInt();
    }
}

void BluetoothTransfer::cleanupSession()
{
    if (!m_transferPath.path().isEmpty()) {
        QDBusConnection::sessionBus().disconnect(ObexService,
            m_transferPath.path(),
            PropertiesInterface,
            QStringLiteral("PropertiesChanged"),
            this,
            SLOT(onTransferPropertiesChanged(QString, QVariantMap, QStringList)));
        m_transferPath = QDBusObjectPath();
    }

    if (!m_sessionPath.path().isEmpty()) {
        QDBusInterface client(ObexService, ObexRootPath, ClientInterface, QDBusConnection::sessionBus());
        client.call(QStringLiteral("RemoveSession"), QVariant::fromValue(m_sessionPath));
        m_sessionPath = QDBusObjectPath();
    }
}
