#ifndef SHAREMETHODSMODEL_H
#define SHAREMETHODSMODEL_H

#include <QAbstractListModel>
#include <sharingpluginloader.h>

class ShareMethodsModel : public QAbstractListModel {
    Q_OBJECT
    Q_PROPERTY(QString mimeType READ mimeType WRITE setMimeType NOTIFY mimeTypeChanged)
    Q_PROPERTY(bool ready READ ready NOTIFY readyChanged)
    Q_PROPERTY(int count READ count NOTIFY countChanged)

public:
    enum Roles {
        DisplayNameRole = Qt::UserRole + 1,
        SubtitleRole,
        MethodIdRole,
        MethodIconRole,
        ShareUIPathRole,
        AccountIdRole,
        SupportsMultipleFilesRole
    };
    Q_ENUM(Roles)

    explicit ShareMethodsModel(QObject* parent = nullptr);

    int rowCount(const QModelIndex& parent = QModelIndex()) const override;
    Q_INVOKABLE int count() const;
    QVariant data(const QModelIndex& index, int role = Qt::DisplayRole) const override;
    QHash<int, QByteArray> roleNames() const override;

    QString mimeType() const;
    void setMimeType(const QString& mimeType);
    bool ready() const;

    Q_INVOKABLE void refresh();

Q_SIGNALS:
    void mimeTypeChanged();
    void readyChanged();
    void countChanged();

private:
    void reload();

    SharingPluginLoader m_loader;
    QList<SharingMethodInfo> m_methods;
    QString m_mimeType = QStringLiteral("*");
    bool m_ready = false;
};

#endif // SHAREMETHODSMODEL_H
