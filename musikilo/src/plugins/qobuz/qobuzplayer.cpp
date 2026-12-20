#include "qobuzplayer.h"

#include <algorithm>

QobuzPlayer::QobuzPlayer(QobuzManager *manager, QObject *parent) : PlayerInterface(parent), _manager(manager)
{
    connect(manager, &QobuzManager::errorOccured, this, &PlayerInterface::errorOccured);
    connect(&_mediaPlayer, &AudioPlayer::stateChanged, this, &PlayerInterface::stateChanged);
    connect(&_mediaPlayer, &AudioPlayer::durationChanged, this, &PlayerInterface::durationChanged);
    connect(&_mediaPlayer, &AudioPlayer::positionChanged, this, &PlayerInterface::positionChanged);
    connect(&_mediaPlayer, &AudioPlayer::metadataChanged, this, &PlayerInterface::metadataChanged);
    connect(&_mediaPlayer, &AudioPlayer::controlsChanged, this, &PlayerInterface::controlsChanged);
    connect(manager, &QobuzManager::gotStreamUrl, this, &QobuzPlayer::onGotStreamUrl);
    connect(manager, &QobuzManager::gotUser, manager, &QobuzManager::getLastUpdate);
    connect(manager, &QobuzManager::gotLastUpdate, this, [this](qint64 favorites, qint64 playlists) {
        if (favorites != _favoritesUpdate) {
            _favoritesUpdate = favorites;
            _manager->getFavoriteIds();
        }

        if (playlists != _playlistsUpdate) {
            _playlistsUpdate = playlists;
            _manager->getEditablePlaylists();
        }
    });
    connect(manager, &QobuzManager::gotEditablePlaylists, this, [this](QList<Playlist> playlists) {
        _playlists = playlists;
        emit controlsChanged();
    });
    connect(manager, &QobuzManager::gotFavoriteIds, this, [this](QHash<QString, QSet<QString>> ids) {
        _favoriteIds = ids;
        emit controlsChanged();
    });
    connect(manager, &QobuzManager::favoriteAdded, this, [this](QString type, QString id) {
        _favoriteIds[type].insert(id);
        emit controlsChanged();
    });
    connect(manager, &QobuzManager::favoriteRemoved, this, [this](QString type, QString id) {
        _favoriteIds[type].remove(id);
        emit controlsChanged();
    });
    connect(manager, &QobuzManager::playlistCreated, this, [this](Playlist playlist) {
        auto sameId = [&](const Playlist &existing) { return existing.id == playlist.id; };
        if (std::none_of(_playlists.begin(), _playlists.end(), sameId)) _playlists.prepend(playlist);

        setStatus(tr("Created %1").arg(playlist.name));
    });
    connect(manager, &QobuzManager::playlistDeleted, this, [this](QString playlistId) {
        for (int i = 0; i < _playlists.size(); i++) {
            if (_playlists[i].id != playlistId) continue;

            setStatus(tr("Deleted %1").arg(_playlists.takeAt(i).name));
            return;
        }
    });
    connect(manager, &QobuzManager::addedToPlaylist, this, [this](QString playlistId) {
        setStatus(tr("Added to %1").arg(playlistName(playlistId)));
    });
    connect(manager, &QobuzManager::removedFromPlaylist, this, [this](QString playlistId) {
        setStatus(tr("Removed from %1").arg(playlistName(playlistId)));
    });
    connect(manager, &QobuzManager::notInPlaylist, this, [this](QString playlistId) {
        setStatus(tr("The track isn't in %1").arg(playlistName(playlistId)));
    });
}

PlaybackState QobuzPlayer::getState()
{
    return _mediaPlayer.state();
}

void QobuzPlayer::play(const PlaylistItem &song)
{
    _song = song;
    setStatus({});
    _manager->getLastUpdate();

    _mediaPlayer.stop();
    _mediaPlayer.setSource(QUrl());
    _manager->getStreamUrl(song.id);

    emit metadataChanged();
}

void QobuzPlayer::play()
{
    _mediaPlayer.play();
}

void QobuzPlayer::pause()
{
    _mediaPlayer.pause();
}

void QobuzPlayer::stop()
{
    _song = {};
    _mediaPlayer.stop();
}

qint64 QobuzPlayer::getDuration() const
{
    return _mediaPlayer.duration();
}

qint64 QobuzPlayer::getPosition() const
{
    return _mediaPlayer.position();
}

void QobuzPlayer::setPosition(qint64 position)
{
    _mediaPlayer.setPosition(position);
}

QString QobuzPlayer::getTitle()
{
    return _song.title;
}

QString QobuzPlayer::getArtist()
{
    return _song.artist;
}

QString QobuzPlayer::getAlbum()
{
    return _song.album;
}

QString QobuzPlayer::getBitrate()
{
    return QString::number(_mediaPlayer.bitrate() / 1000);
}

bool QobuzPlayer::getRepeat() const
{
    return _settings.value("qz-repeat", false).toBool();
}

void QobuzPlayer::setRepeat(bool repeat)
{
    _settings.setValue("qz-repeat", repeat);

    emit repeatChanged();
}

bool QobuzPlayer::getSingle() const
{
    return _settings.value("qz-single", false).toBool();
}

void QobuzPlayer::setSingle(bool single)
{
    _settings.setValue("qz-single", single);

    emit singleChanged();
}

bool QobuzPlayer::getShuffle() const
{
    return _settings.value("qz-shuffle", false).toBool();
}

void QobuzPlayer::setShuffle(bool shuffle)
{
    _settings.setValue("qz-shuffle", shuffle);

    emit shuffleChanged();
}

bool QobuzPlayer::getConsume() const
{
    return _settings.value("qz-consume", false).toBool();
}

void QobuzPlayer::setConsume(bool consume)
{
    _settings.setValue("qz-consume", consume);

    emit consumeChanged();
}

QVariantMap QobuzPlayer::getControls()
{
    QVariantMap controls = _mediaPlayer.controls();

    QStringList playlistNames;
    QStringList playlistIds;
    for (const Playlist &playlist : _playlists) {
        playlistNames << playlist.name;
        playlistIds << playlist.id;
    }

    controls["playlists"] = playlistNames;
    controls["playlist_ids"] = playlistIds;
    controls["status"] = _status;
    for (const QString &type : {"track", "album", "artist"}) {
        controls["has_" + type] = !favoriteId(type).isEmpty();
        controls["favorite_" + type] = _favoriteIds.value(type).contains(favoriteId(type));
    }
    controls["add_to_playlist"] = -1;
    controls["remove_from_playlist"] = -1;
    controls["create_playlist"] = QString();
    controls["delete_playlist"] = QString();

    return controls;
}

void QobuzPlayer::setControls(QVariantMap controls)
{
    if (!_song.id.isEmpty()) {
        for (const QString &type : {"track", "album", "artist"}) {
            QString id = favoriteId(type);
            bool favorite = controls["favorite_" + type].toBool();
            if (id.isEmpty() || favorite == _favoriteIds.value(type).contains(id)) continue;

            favorite ? _manager->addFavorite(type, id) : _manager->removeFavorite(type, id);
        }

        int playlist = controls.value("add_to_playlist", -1).toInt();
        if (playlist >= 0 && playlist < _playlists.size()) _manager->addToPlaylist(_playlists[playlist].id, _song.id);

        int removed = controls.value("remove_from_playlist", -1).toInt();
        if (removed >= 0 && removed < _playlists.size()) _manager->removeFromPlaylist(_playlists[removed].id, _song.id);
    }

    QString name = controls["create_playlist"].toString().trimmed();
    if (!name.isEmpty()) _manager->createPlaylist(name);

    QString deleted = controls["delete_playlist"].toString();
    if (!deleted.isEmpty()) _manager->deletePlaylist(deleted);

    _mediaPlayer.setControls(controls);
}

QString QobuzPlayer::favoriteId(const QString &type) const
{
    if (type == "album") return _song.albumId;
    if (type == "artist") return _song.artistId;

    return _song.id;
}

QString QobuzPlayer::playlistName(const QString &playlistId) const
{
    for (const Playlist &playlist : _playlists) {
        if (playlist.id == playlistId) return playlist.name;
    }

    return {};
}

void QobuzPlayer::setStatus(QString status)
{
    _status = status;

    emit controlsChanged();
}

void QobuzPlayer::onGotStreamUrl(QString id, QUrl url)
{
    if (id != _song.id) return;

    _mediaPlayer.setSource(QNetworkRequest(url));
    _mediaPlayer.play();
}
