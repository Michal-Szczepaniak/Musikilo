#include "qobuzfilemodel.h"

QobuzFileModel::QobuzFileModel(QobuzManager *manager, QObject *parent) : FileModelInterface(parent), _manager(manager)
{
    connect(_manager, &QobuzManager::gotFileList, this, &QobuzFileModel::onGotFileList);
}

int QobuzFileModel::rowCount(const QModelIndex &parent) const
{
    Q_UNUSED(parent)

    return _entries.size();
}

QVariant QobuzFileModel::data(const QModelIndex &index, int role) const
{
    if (index.row() < 0 || index.row() >= rowCount())
        return QVariant();

    const QobuzManager::File &file = _entries[index.row()];
    if (role == Name)
        return file.name;
    else if (role == Path)
        return file.path;
    else if (role == isDir)
        return file.type == QobuzManager::Folder;

    return QVariant();
}

void QobuzFileModel::getFilesList(QString path)
{
    _manager->getFilesList(path);
}

void QobuzFileModel::search(QString query)
{
    _manager->search(query);
}

QHash<int, QByteArray> QobuzFileModel::roleNames() const
{
    QHash<int, QByteArray> roles;
    roles[Name] = "name";
    roles[Path] = "path";
    roles[isDir] = "isDir";
    return roles;
}

void QobuzFileModel::onGotFileList(QVector<QobuzManager::File> files)
{
    beginResetModel();
    _entries = files;
    endResetModel();
}
