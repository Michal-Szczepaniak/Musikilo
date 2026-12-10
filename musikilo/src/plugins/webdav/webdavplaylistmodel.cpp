/*
    Copyright (C) 2019 Michał Szczepaniak

    This file is part of Musikilo.

    Musikilo is free software: you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation, either version 3 of the License, or
    (at your option) any later version.

    Musikilo is distributed in the hope that it will be useful,
    but WITHOUT ANY WARRANTY; without even the implied warranty of
    MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
    GNU General Public License for more details.

    You should have received a copy of the GNU General Public License
    along with Musikilo. If not, see <http://www.gnu.org/licenses/>.
*/

#include "webdavplaylistmodel.h"

#include <cstdlib>

WebDavPlaylistModel::WebDavPlaylistModel(QWebdav *webdav, WebDavPlayer *player, QObject *parent) : PlaylistModelInterface(parent), _webdav(webdav), _player(player)
{
    connect(&_addScan.parser, &QWebdavDirParser::finished, this, &WebDavPlaylistModel::addFilesToPlaylist);
    connect(&_playScan.parser, &QWebdavDirParser::finished, this, &WebDavPlaylistModel::playFiles);

    for (Scan *scan : {&_addScan, &_playScan}) {
        connect(&scan->parser, &QWebdavDirParser::errorChanged, this, [this, scan](const QString &error) {
            scan->failed = true;
            emit errorOccured(error);
        });
    }

    connect(_player, &WebDavPlayer::stateChanged, this, &WebDavPlaylistModel::onStateChanged);
}

void WebDavPlaylistModel::reset()
{
    beginResetModel();
    _entries.clear();
    endResetModel();
}

void WebDavPlaylistModel::play(int index)
{
    if (index < 0 || index >= rowCount()) return;

    QString path = _entries.at(index).path();

    _player->play(path);

    _lastIndex = index;

    emit currentIndexChanged(index);
}

void WebDavPlaylistModel::addSong(QString song)
{
    startScan(_addScan, song);
}

void WebDavPlaylistModel::playSong(QString song)
{
    startScan(_playScan, song);
}

void WebDavPlaylistModel::nextSong()
{
    if (_player->getConsume()) {
        beginRemoveRows(QModelIndex(), _lastIndex, _lastIndex);
        _entries.removeAt(_lastIndex);
        endRemoveRows();
    }

    if (_player->getShuffle()) {
        play(std::rand() % rowCount());
    } else if (_player->getConsume() && _lastIndex < rowCount()) {
        play(_lastIndex);
    } else if (_lastIndex+1 < rowCount()) {
        play(_lastIndex+1);
    } else if (_player->getRepeat()) {
        play(0);
    }
}

void WebDavPlaylistModel::prevSong()
{
    if (_player->getConsume()) {
        beginRemoveRows(QModelIndex(), _lastIndex, _lastIndex);
        _entries.removeAt(_lastIndex);
        endRemoveRows();
    }

    if (_player->getShuffle()) {
        play(std::rand() % rowCount());
    } else if (_lastIndex - 1 >= 0) {
        play(_lastIndex - 1);
    }
}

void WebDavPlaylistModel::remove(int index)
{
    beginRemoveRows(QModelIndex(), index, index);
    _entries.removeAt(index);
    endRemoveRows();

    if (_lastIndex == index) {
        if (_lastIndex < rowCount()) {
            play(_lastIndex);
        } else {
            _player->stop();
        }
    } else if (_lastIndex > index) {
        _lastIndex--;

        emit currentIndexChanged(_lastIndex);
    }
}

int WebDavPlaylistModel::rowCount(const QModelIndex &parent) const
{
    Q_UNUSED(parent);
    return _entries.length();
}

QVariant WebDavPlaylistModel::data(const QModelIndex &index, int role) const
{
    if (index.row() < 0 || index.row() >= rowCount())
        return QVariant();

    const QWebdavItem &file = _entries[index.row()];
    if (role == Name)
        return file.name();
    else if (role == Path)
        return file.path();

    return QVariant();
}

QHash<int, QByteArray> WebDavPlaylistModel::roleNames() const
{
    QHash<int, QByteArray> roles;
    roles[Name] = "name";
    roles[Path] = "path";
    return roles;
}

void WebDavPlaylistModel::startScan(Scan &scan, const QString &path)
{
    if (scan.parser.isBusy()) return;

    scan.directories.clear();
    scan.files.clear();
    scan.failed = false;

    if (path.endsWith('/')) {
        scan.parser.listDirectory(_webdav, path, 1);
    } else {
        scan.parser.listItem(_webdav, path);
    }
}

bool WebDavPlaylistModel::continueScan(Scan &scan)
{
    const QList<QWebdavItem> items = scan.parser.getList();
    for (const QWebdavItem &item : items) {
        if (item.isDir()) {
            if (item.path() != scan.parser.path()) scan.directories << item.path();
        } else if (item.mimeType().startsWith("audio")) {
            scan.files << item;
        }
    }

    while (!scan.directories.isEmpty()) {
        if (scan.parser.listDirectory(_webdav, scan.directories.takeFirst(), 1)) return false;
    }

    std::sort(scan.files.begin(), scan.files.end(), &WebDavPlaylistModel::sortFiles);

    if (scan.files.isEmpty() && !scan.failed) emit errorOccured(tr("No audio files found"));

    return true;
}

void WebDavPlaylistModel::appendFiles(const QList<QWebdavItem> &files)
{
    if (files.isEmpty()) return;

    beginInsertRows(QModelIndex(), rowCount(), rowCount() + files.count() - 1);
    _entries.append(files);
    endInsertRows();
}

void WebDavPlaylistModel::addFilesToPlaylist()
{
    if (!continueScan(_addScan)) return;

    appendFiles(_addScan.files);
}

void WebDavPlaylistModel::playFiles()
{
    if (!continueScan(_playScan)) return;

    appendFiles(_playScan.files);
    play(0);
}

void WebDavPlaylistModel::onStateChanged()
{
    if ((_player->getState() == QMediaPlayer::StoppedState) && (_player->getPosition() >= _player->getDuration()-10) && (_player->getDuration() > 0)) {
        if (_player->getConsume()) {
            beginRemoveRows(QModelIndex(), _lastIndex, _lastIndex);
            _entries.removeAt(_lastIndex);
            endRemoveRows();
        } else if (_player->getSingle()) {
            _player->play();
            return;
        }

        if (_player->getShuffle()) {
            play(std::rand() % rowCount());
        } else if (_player->getConsume() && _lastIndex < rowCount()) {
            play(_lastIndex);
        } else if (_lastIndex+1 < rowCount()) {
            play(_lastIndex+1);
        } else if (_player->getRepeat()) {
            play(0);
        }
    }
}

bool WebDavPlaylistModel::sortFiles(const QWebdavItem &a, const QWebdavItem &b)
{
    QStringList pa = a.path().split('/');
    QStringList pb = b.path().split('/');
    pa.removeAll(QString());
    pb.removeAll(QString());
    QString aName = pa.back();
    QString bName = pb.back();
    pa.pop_back();
    pb.pop_back();


    int n = qMin(pa.size(), pb.size());

    for (int i = 0; i < n; ++i) {
        int cmp = QString::localeAwareCompare(pa[i], pb[i]);

        if (cmp < 0)
            return true;

        if (cmp > 0)
            return false;
    }

    if (pa.size() != pb.size()) {
        return pa.size() > pb.size();
    } else {
        return QString::localeAwareCompare(aName, bName) < 0;
    }
}
