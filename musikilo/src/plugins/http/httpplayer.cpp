#include "httpplayer.h"

#include <QFileInfo>

HttpPlayer::HttpPlayer(QObject *parent) : PlayerInterface(parent)
{
    connect(&_mediaPlayer, &AudioPlayer::stateChanged, this, &PlayerInterface::stateChanged);
    connect(&_mediaPlayer, &AudioPlayer::durationChanged, this, &PlayerInterface::durationChanged);
    connect(&_mediaPlayer, &AudioPlayer::positionChanged, this, &PlayerInterface::positionChanged);
    connect(&_mediaPlayer, &AudioPlayer::metadataChanged, this, &PlayerInterface::metadataChanged);
    connect(&_mediaPlayer, &AudioPlayer::controlsChanged, this, &PlayerInterface::controlsChanged);
}

PlaybackState HttpPlayer::getState()
{
    return _mediaPlayer.state();
}

void HttpPlayer::setPath(QString path)
{
    _path = path;

    _mediaPlayer.setSource(QUrl(path));
}

void HttpPlayer::play()
{
    _mediaPlayer.play();
}

void HttpPlayer::pause()
{
    _mediaPlayer.pause();
}

void HttpPlayer::stop()
{
    _mediaPlayer.stop();
}

qint64 HttpPlayer::getDuration() const
{
    return _mediaPlayer.duration();
}

qint64 HttpPlayer::getPosition() const
{
    return _mediaPlayer.position();
}

void HttpPlayer::setPosition(qint64 position)
{
    Q_UNUSED(position)

    return;
}

QString HttpPlayer::getTitle()
{
    if (_mediaPlayer.title().isEmpty() && _mediaPlayer.hasSource()) {
        QFileInfo path(_mediaPlayer.source().toString());
        return path.baseName();
    }

    return _mediaPlayer.title();
}

QString HttpPlayer::getArtist()
{
    return _mediaPlayer.artist();
}

QString HttpPlayer::getAlbum()
{
    return _mediaPlayer.album();
}

QString HttpPlayer::getBitrate()
{
    return QString::number(_mediaPlayer.bitrate() / 1000);
}

bool HttpPlayer::getRepeat() const
{
    return false;
}

void HttpPlayer::setRepeat(bool repeat)
{
    Q_UNUSED(repeat)
}

bool HttpPlayer::getSingle() const
{
    return false;
}

void HttpPlayer::setSingle(bool single)
{
    Q_UNUSED(single)
}

bool HttpPlayer::getShuffle() const
{
    return false;
}

void HttpPlayer::setShuffle(bool shuffle)
{
    Q_UNUSED(shuffle)
}

bool HttpPlayer::getConsume() const
{
    return false;
}

void HttpPlayer::setConsume(bool consume)
{
    Q_UNUSED(consume)
}

QVariantMap HttpPlayer::getControls()
{
    return _mediaPlayer.controls();
}

void HttpPlayer::setControls(QVariantMap controls)
{
    _mediaPlayer.setControls(controls);
}
