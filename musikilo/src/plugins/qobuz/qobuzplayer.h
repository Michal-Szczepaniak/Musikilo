#ifndef QOBUZPLAYER_H
#define QOBUZPLAYER_H

#include "qobuzmanager.h"

#include <QObject>
#include <QSettings>

#include <src/audioplayer.h>
#include <src/playerinterface.h>

class QobuzPlayer : public PlayerInterface
{
    using Playlist = QobuzManager::Playlist;
    using PlaylistItem = QobuzManager::PlaylistItem;

    Q_OBJECT
public:
    explicit QobuzPlayer(QobuzManager *manager, QObject *parent = nullptr);

    PlaybackState getState();

    void play(const PlaylistItem &song);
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

public slots:
    void onGotStreamUrl(QString id, QUrl url);

private:
    void setStatus(QString status);
    QString favoriteId(const QString &type) const;
    QString playlistName(const QString &playlistId) const;

    QobuzManager *_manager;
    AudioPlayer _mediaPlayer;
    QSettings _settings;
    PlaylistItem _song;
    QList<Playlist> _playlists;
    QHash<QString, QSet<QString>> _favoriteIds;
    qint64 _favoritesUpdate = -1;
    qint64 _playlistsUpdate = -1;
    QString _status;
};

#endif // QOBUZPLAYER_H
