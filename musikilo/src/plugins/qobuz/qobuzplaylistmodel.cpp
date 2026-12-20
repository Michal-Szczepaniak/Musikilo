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

#include "qobuzplaylistmodel.h"

#include <cstdlib>

QobuzPlaylistModel::QobuzPlaylistModel(QobuzManager *manager, QobuzPlayer *player, QObject *parent) : PlaylistModelInterface(parent), _manager(manager), _player(player)
{
    connect(_player, &QobuzPlayer::stateChanged, this, &QobuzPlaylistModel::onStateChanged);
    connect(_manager, &QobuzManager::gotTrackList, this, &QobuzPlaylistModel::onGotTrackList);
}

void QobuzPlaylistModel::reset()
{
    beginResetModel();
    _entries.clear();
    _lastIndex = -1;
    endResetModel();
}

void QobuzPlaylistModel::play(int index)
{
    if (index < 0 || index >= rowCount()) return;

    _lastIndex = index;
    _player->play(_entries.at(index));

    emit currentIndexChanged(index);
}

void QobuzPlaylistModel::addSong(QString song)
{
    _manager->listDirectory(song);
}

void QobuzPlaylistModel::playSong(QString song)
{
    reset();
    _manager->listDirectory(song);
}

void QobuzPlaylistModel::nextSong()
{
    bool consume = _player->getConsume();
    if (consume) removeRow(_lastIndex);

    playNext(consume);
}

void QobuzPlaylistModel::prevSong()
{
    if (_player->getConsume()) removeRow(_lastIndex);

    if (_player->getShuffle() && rowCount() > 0) {
        play(std::rand() % rowCount());
    } else {
        play(_lastIndex - 1);
    }
}

void QobuzPlaylistModel::remove(int index)
{
    if (index < 0 || index >= rowCount()) return;

    removeRow(index);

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

void QobuzPlaylistModel::removeRow(int index)
{
    if (index < 0 || index >= rowCount()) return;

    beginRemoveRows(QModelIndex(), index, index);
    _entries.removeAt(index);
    endRemoveRows();
}

void QobuzPlaylistModel::playNext(bool currentRemoved)
{
    if (rowCount() == 0) return;

    int next = currentRemoved ? _lastIndex : _lastIndex + 1;

    if (_player->getShuffle()) {
        play(std::rand() % rowCount());
    } else if (next < rowCount()) {
        play(next);
    } else if (_player->getRepeat()) {
        play(0);
    }
}

int QobuzPlaylistModel::rowCount(const QModelIndex &parent) const
{
    Q_UNUSED(parent);
    return _entries.length();
}

QVariant QobuzPlaylistModel::data(const QModelIndex &index, int role) const
{
    if (index.row() < 0 || index.row() >= rowCount())
        return QVariant();

    const PlaylistItem &item = _entries[index.row()];
    if (role == Name) {
        QString title = !item.artist.isEmpty() ? item.title + " - " + item.artist : item.title;

        return (item.track.toInt() > 0 ? item.track.rightJustified(2, '0') + ". " : QString()) + title;
    } else if (role == Path) {
        return item.id;
    }

    return QVariant();
}

QHash<int, QByteArray> QobuzPlaylistModel::roleNames() const
{
    QHash<int, QByteArray> roles;
    roles[Name] = "name";
    roles[Path] = "path";
    return roles;
}

void QobuzPlaylistModel::onGotTrackList(QList<PlaylistItem> list)
{
    if (list.isEmpty()) return;

    bool wasEmpty = rowCount() == 0;

    beginInsertRows(QModelIndex(), rowCount(), rowCount()+list.count()-1);
    _entries.append(list);
    endInsertRows();

    if (wasEmpty) play(0);
}

void QobuzPlaylistModel::onStateChanged()
{
    if (_player->getState() != QMediaPlayer::StoppedState || _player->getDuration() <= 0 || _player->getPosition() < _player->getDuration()-10) return;

    bool consume = _player->getConsume();
    if (consume) {
        removeRow(_lastIndex);
    } else if (_player->getSingle()) {
        play(_lastIndex);
        return;
    }

    playNext(consume);
}
