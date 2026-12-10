#include "fileplayer.h"

#include <QFileInfo>

FilePlayer::FilePlayer(QObject *parent) : PlayerInterface(parent)
{
    connect(&_mediaPlayer, &AudioPlayer::stateChanged, this, &PlayerInterface::stateChanged);
    connect(&_mediaPlayer, &AudioPlayer::durationChanged, this, &PlayerInterface::durationChanged);
    connect(&_mediaPlayer, &AudioPlayer::positionChanged, this, &PlayerInterface::positionChanged);
    connect(&_mediaPlayer, &AudioPlayer::metadataChanged, this, &PlayerInterface::metadataChanged);
    connect(&_mediaPlayer, &AudioPlayer::controlsChanged, this, &PlayerInterface::controlsChanged);
}

PlaybackState FilePlayer::getState()
{
    return _mediaPlayer.state();
}

void FilePlayer::play(QString path)
{
    _mediaPlayer.stop();
    _mediaPlayer.setSource(QUrl::fromLocalFile(path));
    _mediaPlayer.play();
}

void FilePlayer::play()
{
    _mediaPlayer.play();
}

void FilePlayer::pause()
{
    _mediaPlayer.pause();
}

void FilePlayer::stop()
{
    _mediaPlayer.stop();
}

qint64 FilePlayer::getDuration() const
{
    return _mediaPlayer.duration();
}

qint64 FilePlayer::getPosition() const
{
    return _mediaPlayer.position();
}

void FilePlayer::setPosition(qint64 position)
{
    _mediaPlayer.setPosition(position);
}

QString FilePlayer::getTitle()
{
    if (_mediaPlayer.title().isEmpty() && _mediaPlayer.hasSource()) {
        QFileInfo path(_mediaPlayer.source().toString());
        return path.baseName();
    }

    return _mediaPlayer.title();
}

QString FilePlayer::getArtist()
{
    return _mediaPlayer.artist();
}

QString FilePlayer::getAlbum()
{
    return _mediaPlayer.album();
}

QString FilePlayer::getBitrate()
{
    return QString::number(_mediaPlayer.bitrate() / 1000);
}

bool FilePlayer::getRepeat() const
{
    return _settings.value("nc-repeat", false).toBool();
}

void FilePlayer::setRepeat(bool repeat)
{
    _settings.setValue("nc-repeat", repeat);

    emit repeatChanged();
}

bool FilePlayer::getSingle() const
{
    return _settings.value("nc-single", false).toBool();
}

void FilePlayer::setSingle(bool single)
{
    _settings.setValue("nc-single", single);

    emit singleChanged();
}

bool FilePlayer::getShuffle() const
{
    return _settings.value("nc-shuffle", false).toBool();
}

void FilePlayer::setShuffle(bool shuffle)
{
    _settings.setValue("nc-shuffle", shuffle);

    emit shuffleChanged();
}

bool FilePlayer::getConsume() const
{
    return _settings.value("nc-consume", false).toBool();
}

void FilePlayer::setConsume(bool consume)
{
    _settings.setValue("nc-consume", consume);

    emit consumeChanged();
}

QVariantMap FilePlayer::getControls()
{
    return _mediaPlayer.controls();
}

void FilePlayer::setControls(QVariantMap controls)
{
    _mediaPlayer.setControls(controls);
}
