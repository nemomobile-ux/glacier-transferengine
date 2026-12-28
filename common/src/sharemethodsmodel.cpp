#include "sharemethodsmodel.h"

#include <sharingcontenthints.h>

ShareMethodsModel::ShareMethodsModel(QObject* parent)
    : QAbstractListModel(parent)
{
    connect(&m_loader, &SharingPluginLoader::sharingMethodsInfoReady, this, [this]() {
        beginResetModel();
        m_methods = m_loader.sharingMethods();
        endResetModel();
        m_ready = true;
        emit countChanged();
        emit readyChanged();
    });

    connect(&m_loader, &SharingPluginLoader::pluginsChanged, this, &ShareMethodsModel::refresh);

    refresh();
}

int ShareMethodsModel::rowCount(const QModelIndex& parent) const
{
    if (parent.isValid()) {
        return 0;
    }
    return m_methods.count();
}

int ShareMethodsModel::count() const
{
    return m_methods.count();
}

QVariant ShareMethodsModel::data(const QModelIndex& index, int role) const
{
    if (!index.isValid() || index.row() < 0 || index.row() >= m_methods.count()) {
        return {};
    }

    const SharingMethodInfo& method = m_methods.at(index.row());
    switch (role) {
    case DisplayNameRole:
    case Qt::DisplayRole:
        return method.displayName();
    case SubtitleRole:
        return method.subtitle();
    case MethodIdRole:
        return method.methodId();
    case MethodIconRole:
        return method.methodIcon();
    case ShareUIPathRole:
        return method.shareUIPath();
    case AccountIdRole:
        return method.accountId();
    case SupportsMultipleFilesRole:
        return method.supportsMultipleFiles();
    default:
        return {};
    }
}

QHash<int, QByteArray> ShareMethodsModel::roleNames() const
{
    return {
        { DisplayNameRole, "displayName" },
        { SubtitleRole, "subtitle" },
        { MethodIdRole, "methodId" },
        { MethodIconRole, "methodIcon" },
        { ShareUIPathRole, "shareUIPath" },
        { AccountIdRole, "accountId" },
        { SupportsMultipleFilesRole, "supportsMultipleFiles" }
    };
}

QString ShareMethodsModel::mimeType() const
{
    return m_mimeType;
}

void ShareMethodsModel::setMimeType(const QString& mimeType)
{
    if (m_mimeType == mimeType) {
        return;
    }
    m_mimeType = mimeType;
    emit mimeTypeChanged();
    refresh();
}

bool ShareMethodsModel::ready() const
{
    return m_ready;
}

void ShareMethodsModel::refresh()
{
    m_ready = false;
    emit readyChanged();

    SharingContentHints hints;
    hints.setMimeType(m_mimeType);
    m_loader.querySharingMethods(hints);
}
