#include "subsonicplayer.h"

#include <QFileInfo>

SubsonicPlayer::SubsonicPlayer(SubsonicManager *manager, QObject *parent) : PlayerInterface(parent), _manager(manager)
{
    connect(manager, &SubsonicManager::errorOccured, this, &PlayerInterface::errorOccured);
    connect(&_mediaPlayer, &AudioPlayer::stateChanged, this, &PlayerInterface::stateChanged);
    connect(&_mediaPlayer, &AudioPlayer::durationChanged, this, &PlayerInterface::durationChanged);
    connect(&_mediaPlayer, &AudioPlayer::positionChanged, this, &PlayerInterface::positionChanged);
    connect(&_mediaPlayer, &AudioPlayer::metadataChanged, this, &PlayerInterface::metadataChanged);
    connect(&_mediaPlayer, &AudioPlayer::controlsChanged, this, &PlayerInterface::controlsChanged);
    connect(manager, &SubsonicManager::gotSong, this, &SubsonicPlayer::gotSong);
}

PlaybackState SubsonicPlayer::getState()
{
    return _mediaPlayer.state();
}

void SubsonicPlayer::play(QString id)
{
    QNetworkRequest r = _manager->getStreamRequest(id);
    _manager->getSong(id);

    _mediaPlayer.stop();
    _mediaPlayer.setSource(r);
    _mediaPlayer.play();
}

void SubsonicPlayer::play()
{
    _mediaPlayer.play();
}

void SubsonicPlayer::pause()
{
    _mediaPlayer.pause();
}

void SubsonicPlayer::stop()
{
    _mediaPlayer.stop();
}

qint64 SubsonicPlayer::getDuration() const
{
    return _mediaPlayer.duration();
}

qint64 SubsonicPlayer::getPosition() const
{
    return _mediaPlayer.position();
}

void SubsonicPlayer::setPosition(qint64 position)
{
    _mediaPlayer.setPosition(position);
}

QString SubsonicPlayer::getTitle()
{
    if (_mediaPlayer.title().isEmpty() && _mediaPlayer.hasSource()) {
        return _song.title;
    }

    return _mediaPlayer.title();
}

QString SubsonicPlayer::getArtist()
{
    QString artist = _mediaPlayer.artist();

    return artist.isEmpty() ? _song.artist : artist;
}

QString SubsonicPlayer::getAlbum()
{
    QString album = _mediaPlayer.album();

    return album.isEmpty() ? _song.album : album;
}

QString SubsonicPlayer::getBitrate()
{
    return QString::number(_mediaPlayer.bitrate() / 1000);
}

bool SubsonicPlayer::getRepeat() const
{
    return _settings.value("ss-repeat", false).toBool();
}

void SubsonicPlayer::setRepeat(bool repeat)
{
    _settings.setValue("ss-repeat", repeat);

    emit repeatChanged();
}

bool SubsonicPlayer::getSingle() const
{
    return _settings.value("ss-single", false).toBool();
}

void SubsonicPlayer::setSingle(bool single)
{
    _settings.setValue("ss-single", single);

    emit singleChanged();
}

bool SubsonicPlayer::getShuffle() const
{
    return _settings.value("ss-shuffle", false).toBool();
}

void SubsonicPlayer::setShuffle(bool shuffle)
{
    _settings.setValue("ss-shuffle", shuffle);

    emit shuffleChanged();
}

bool SubsonicPlayer::getConsume() const
{
    return _settings.value("ss-consume", false).toBool();
}

void SubsonicPlayer::setConsume(bool consume)
{
    _settings.setValue("ss-consume", consume);

    emit consumeChanged();
}

QVariantMap SubsonicPlayer::getControls()
{
    return _mediaPlayer.controls();
}

void SubsonicPlayer::setControls(QVariantMap controls)
{
    _mediaPlayer.setControls(controls);
}

void SubsonicPlayer::gotSong(PlaylistItem song)
{
    _song = song;

    emit metadataChanged();
}
