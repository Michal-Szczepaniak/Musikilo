#include "audioplayer.h"

#include <QAudio>
#include <QMediaMetaData>

AudioPlayer::AudioPlayer(QObject *parent) : QObject(parent)
{
    _player.setAudioOutput(&_audioOutput);

    connect(&_player, &QMediaPlayer::playbackStateChanged, this, &AudioPlayer::stateChanged);
    connect(&_player, &QMediaPlayer::durationChanged, this, &AudioPlayer::durationChanged);
    connect(&_player, &QMediaPlayer::positionChanged, this, &AudioPlayer::positionChanged);
    connect(&_player, &QMediaPlayer::metaDataChanged, this, &AudioPlayer::metadataChanged);
}

AudioPlayer::~AudioPlayer()
{
    if (_stream) _stream->abort();
}

void AudioPlayer::setSource(const QUrl &url)
{
    std::unique_ptr<NetworkStream> previous = takeStream();
    _player.setSource(url);
}

void AudioPlayer::setSource(const QNetworkRequest &request)
{
    std::unique_ptr<NetworkStream> previous = takeStream();
    _stream = std::make_unique<NetworkStream>(request);
    _player.setSourceDevice(_stream.get(), request.url());
}

std::unique_ptr<NetworkStream> AudioPlayer::takeStream()
{
    if (_stream) _stream->abort();

    return std::move(_stream);
}

QUrl AudioPlayer::source() const
{
    return _player.source();
}

PlaybackState AudioPlayer::state() const
{
    return _player.playbackState();
}

QString AudioPlayer::title() const
{
    return _player.metaData().stringValue(QMediaMetaData::Title);
}

QString AudioPlayer::artist() const
{
    QString albumArtist = _player.metaData().stringValue(QMediaMetaData::AlbumArtist);
    if (!albumArtist.isEmpty()) return albumArtist;

    return _player.metaData().stringValue(QMediaMetaData::ContributingArtist);
}

QString AudioPlayer::album() const
{
    return _player.metaData().stringValue(QMediaMetaData::AlbumTitle);
}

int AudioPlayer::bitrate() const
{
    return _player.metaData().value(QMediaMetaData::AudioBitRate).toInt();
}

void AudioPlayer::play()
{
    applyVolume();
    _player.play();
}

QVariantMap AudioPlayer::controls() const
{
    return {{"volume", volume()}};
}

void AudioPlayer::setControls(const QVariantMap &controls)
{
    if (!controls.contains("volume")) return;

    _settings.setValue("volume", qBound(0, controls["volume"].toInt(), 100));
    applyVolume();

    emit controlsChanged();
}

int AudioPlayer::volume() const
{
    return _settings.value("volume", 100).toInt();
}

void AudioPlayer::applyVolume()
{
    _audioOutput.setVolume(QAudio::convertVolume(volume() / 100.0f, QAudio::LogarithmicVolumeScale, QAudio::LinearVolumeScale));
}
