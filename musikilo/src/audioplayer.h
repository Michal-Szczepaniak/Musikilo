#ifndef AUDIOPLAYER_H
#define AUDIOPLAYER_H

#include "playbackstate.h"

#include <QNetworkRequest>
#include <QObject>
#include <QUrl>
#include <QVariantMap>

#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
#include <QAudioOutput>
#include <QSettings>
#include <memory>
#include "networkstream.h"
#endif

class AudioPlayer : public QObject
{
    Q_OBJECT
public:
    explicit AudioPlayer(QObject *parent = nullptr);
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
    ~AudioPlayer();
#endif

    void setSource(const QUrl &url);
    void setSource(const QNetworkRequest &request);
    bool hasSource() const;
    QUrl source() const;

    PlaybackState state() const;
    void play();
    void pause();
    void stop();

    qint64 duration() const;
    qint64 position() const;
    void setPosition(qint64 position);

    QString title() const;
    QString artist() const;
    QString album() const;
    int bitrate() const;

    QVariantMap controls() const;
    void setControls(const QVariantMap &controls);

signals:
    void stateChanged();
    void durationChanged();
    void positionChanged();
    void metadataChanged();
    void controlsChanged();

private:
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
    int volume() const;
    void applyVolume();
    std::unique_ptr<NetworkStream> takeStream();

    QAudioOutput _audioOutput;
    QSettings _settings;
    std::unique_ptr<NetworkStream> _stream;
#endif
    QMediaPlayer _player;
};

#endif // AUDIOPLAYER_H
