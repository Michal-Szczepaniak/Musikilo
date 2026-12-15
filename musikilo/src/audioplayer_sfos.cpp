#include "audioplayer.h"

AudioPlayer::AudioPlayer(QObject *parent) : QObject(parent)
{
    connect(&_player, &QMediaPlayer::stateChanged, this, &AudioPlayer::stateChanged);
    connect(&_player, &QMediaPlayer::durationChanged, this, &AudioPlayer::durationChanged);
    connect(&_player, &QMediaPlayer::positionChanged, this, &AudioPlayer::positionChanged);
    connect(&_player, static_cast<void (QMediaPlayer::*)()>(&QMediaPlayer::metaDataChanged), this, &AudioPlayer::metadataChanged);
}

void AudioPlayer::setSource(const QUrl &url)
{
    _player.setMedia(url);
}

void AudioPlayer::setSource(const QNetworkRequest &request)
{
    _player.setMedia(request);
}

QUrl AudioPlayer::source() const
{
    return _player.currentMedia().canonicalUrl();
}

PlaybackState AudioPlayer::state() const
{
    return _player.state();
}

QString AudioPlayer::title() const
{
    return _player.metaData("Title").toString();
}

QString AudioPlayer::artist() const
{
    if (_player.availableMetaData().contains("AlbumArtist"))
        return _player.metaData("AlbumArtist").toString();

    return _player.metaData("ContributingArtist").toString();
}

QString AudioPlayer::album() const
{
    return _player.metaData("AlbumTitle").toString();
}

int AudioPlayer::bitrate() const
{
    return _player.metaData("AudioBitRate").toInt();
}

void AudioPlayer::play()
{
    _player.play();
}

QVariantMap AudioPlayer::controls() const
{
    return QVariantMap();
}

void AudioPlayer::setControls(const QVariantMap &controls)
{
    Q_UNUSED(controls)
}
