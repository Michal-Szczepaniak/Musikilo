#include "mpdfilemodel.h"

MPDFileModel::MPDFileModel(NetworkAccess *mpd, QObject *parent) : FileModelInterface(parent), _mpd(mpd)
{
    connect(_mpd, &NetworkAccess::filesReady, this, &MPDFileModel::onFilesReady);
    connect(_mpd, &NetworkAccess::trackListReady, this, &MPDFileModel::onSearchReady);
    connect(this, &MPDFileModel::getMPDFilesList, _mpd, &NetworkAccess::getDirectory);
    connect(this, &MPDFileModel::searchMPDTracks, _mpd, &NetworkAccess::searchTracks);
}

int MPDFileModel::rowCount(const QModelIndex &parent) const
{
    Q_UNUSED(parent);
    return _filesList.length();
}

QVariant MPDFileModel::data(const QModelIndex &index, int role) const
{
    if (index.row() < 0 || index.row() >= rowCount())
        return QVariant();

    const MpdFileEntry *file = _filesList[index.row()];
    if (role == Name) {
        return file->getName();
    } else if (role == Path) {
        if (file->getName() == "..") {
            return file->getPrePath();
        } else {
            return (file->getPrePath() == "/" ? "" : file->getPrePath() + "/") + file->getName();
        }
    } else if (role == isDir) {
        return file->isDirectory();
    }

    return QVariant();
}

void MPDFileModel::getFilesList(QString path)
{
    emit getMPDFilesList(path);
}

void MPDFileModel::search(QString query)
{
    _searchQuery = query;

    QString escaped = query;
    escaped.replace("\\", "\\\\").replace("\"", "\\\"");

    emit searchMPDTracks(QStringList({"any", escaped}));
}

QHash<int, QByteArray> MPDFileModel::roleNames() const
{
    QHash<int, QByteArray> roles;
    roles[Name] = "name";
    roles[Path] = "path";
    roles[isDir] = "isDir";
    return roles;
}

void MPDFileModel::onFilesReady(QList<QObject *> *filesList)
{
    if (filesList->length() == 0) return;

    auto files = (QList<MpdFileEntry*>*)filesList;

    MpdFileEntry *file;
    foreach (file, _filesList) {
        delete file;
    }

    _filesList.clear();

    beginResetModel();

    QString previousPath = getPreviousPath(files->first());
    MpdFileEntry *backDirectoryStart = new MpdFileEntry(previousPath, "..", MpdFileEntry::MpdFileType_Directory);
    MpdFileEntry *backDirectoryEnd = new MpdFileEntry(previousPath, "..", MpdFileEntry::MpdFileType_Directory);

    _filesList.append(backDirectoryStart);

    foreach (file, *files) {
        if (file->isDirectory()) {
            _filesList.append(file);
        }
    }

    foreach (file, *files) {
        if (file->isFile()) {
            _filesList.append(file);
        }
    }

    _filesList.append(backDirectoryEnd);

    endResetModel();
    delete filesList;
}

void MPDFileModel::onSearchReady(QList<MpdTrack *> *tracks)
{
    QStringList directories;
    QList<MpdFileEntry*> files;

    for (MpdTrack *track : *tracks) {
        QString uri = track->getFileUri();
        QString directory = uri.section('/', 0, -2);

        if (track->getAlbum().contains(_searchQuery, Qt::CaseInsensitive) && !directory.isEmpty()) {
            if (!directories.contains(directory)) directories.append(directory);

            if (!track->getTitle().contains(_searchQuery, Qt::CaseInsensitive)) {
                delete track;
                continue;
            }
        }

        files.append(new MpdFileEntry(directory.isEmpty() ? "/" : directory, uri.section('/', -1), MpdFileEntry::MpdFileType_File, track));
    }

    delete tracks;

    beginResetModel();
    qDeleteAll(_filesList);
    _filesList.clear();

    _filesList.append(new MpdFileEntry("/", "..", MpdFileEntry::MpdFileType_Directory));

    for (const QString &directory : directories) {
        QString parent = directory.section('/', 0, -2);
        _filesList.append(new MpdFileEntry(parent.isEmpty() ? "/" : parent, directory.section('/', -1), MpdFileEntry::MpdFileType_Directory));
    }

    _filesList.append(files);
    endResetModel();
}

QString MPDFileModel::getPreviousPath(MpdFileEntry *file)
{

    QString path = file->getPrePath();

    int lastIndex = path.lastIndexOf(QChar('/'));

    if (lastIndex <= 0) return "/";

    path = path.left(lastIndex);

    return path;
}
