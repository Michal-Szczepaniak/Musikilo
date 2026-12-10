#ifndef FILEPLAYER_H
#define FILEPLAYER_H

#include <src/playerinterface.h>

#include <src/audioplayer.h>
#include <QSettings>

class FilePlayer : public PlayerInterface
{
    Q_OBJECT
public:
    FilePlayer(QObject *parent = nullptr);

    PlaybackState getState();

    void play(QString path);
    void play();
    void pause();
    void stop();

    qint64 getDuration() const;
    qint64 getPosition() const;
    void setPosition(qint64 position);

    QString getTitle();
    QString getArtist();
    QString getAlbum();
    QString getBitrate();

    bool getRepeat() const;
    void setRepeat(bool repeat);
    bool getSingle() const;
    void setSingle(bool single);
    bool getShuffle() const;
    void setShuffle(bool shuffle);
    bool getConsume() const;
    void setConsume(bool consume);

    QVariantMap getControls();
    void setControls(QVariantMap controls);

private:
    AudioPlayer _mediaPlayer;
    QSettings _settings;
};

#endif // FILEPLAYER_H
