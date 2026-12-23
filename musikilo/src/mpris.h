#ifndef MPRIS_H
#define MPRIS_H

#include <QDBusAbstractAdaptor>
#include <QDBusObjectPath>
#include <QDBusVariant>
#include <QStringList>
#include <QVariantMap>

class FileModel;
class Player;
class PlaylistModel;
class SettingsManager;

class Mpris : public QObject
{
    Q_OBJECT
public:
    Mpris(SettingsManager *settingsManager, FileModel *fileModel, Player *player, PlaylistModel *playlistModel, QObject *parent = nullptr);

    QDBusObjectPath trackId(int index) const;
    int trackIndex(const QDBusObjectPath &trackId) const;
    QVariantMap trackMetadata(int index) const;

    static void notifyPropertiesChanged(QDBusAbstractAdaptor *adaptor, const QStringList &names);

signals:
    void raiseRequested();

private:
    void resetTrackIds();

    Player *_player;
    PlaylistModel *_playlistModel;
    QList<quint64> _trackIds;
    quint64 _nextTrackId = 0;
};

class MprisRootAdaptor : public QDBusAbstractAdaptor
{
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.mpris.MediaPlayer2")
    Q_PROPERTY(bool CanQuit READ canQuit)
    Q_PROPERTY(bool CanRaise READ canRaise)
    Q_PROPERTY(bool HasTrackList READ hasTrackList)
    Q_PROPERTY(QString Identity READ identity)
    Q_PROPERTY(QString DesktopEntry READ desktopEntry)
    Q_PROPERTY(QStringList SupportedUriSchemes READ supportedUriSchemes)
    Q_PROPERTY(QStringList SupportedMimeTypes READ supportedMimeTypes)
public:
    explicit MprisRootAdaptor(Mpris *mpris);

    bool canQuit() const { return true; }
    bool canRaise() const { return true; }
    bool hasTrackList() const { return true; }
    QString identity() const { return "Musikilo"; }
    QString desktopEntry() const { return "musikilo"; }
    QStringList supportedUriSchemes() const { return {}; }
    QStringList supportedMimeTypes() const { return {}; }

public slots:
    void Raise();
    void Quit();

private:
    Mpris *_mpris;
};

class MprisPlayerAdaptor : public QDBusAbstractAdaptor
{
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.mpris.MediaPlayer2.Player")
    Q_PROPERTY(QString PlaybackStatus READ playbackStatus)
    Q_PROPERTY(QString LoopStatus READ loopStatus WRITE setLoopStatus)
    Q_PROPERTY(bool Shuffle READ shuffle WRITE setShuffle)
    Q_PROPERTY(QVariantMap Metadata READ metadata)
    Q_PROPERTY(qlonglong Position READ position)
    Q_PROPERTY(double Rate READ rate)
    Q_PROPERTY(double MinimumRate READ rate)
    Q_PROPERTY(double MaximumRate READ rate)
    Q_PROPERTY(double Volume READ volume)
    Q_PROPERTY(bool CanGoNext READ hasTracks)
    Q_PROPERTY(bool CanGoPrevious READ hasTracks)
    Q_PROPERTY(bool CanPlay READ hasCurrentTrack)
    Q_PROPERTY(bool CanPause READ hasCurrentTrack)
    Q_PROPERTY(bool CanSeek READ canSeek)
    Q_PROPERTY(bool CanControl READ canControl)
public:
    MprisPlayerAdaptor(Mpris *mpris, Player *player, PlaylistModel *playlistModel);

    QString playbackStatus() const;
    QString loopStatus() const;
    void setLoopStatus(const QString &loopStatus);
    bool shuffle() const;
    void setShuffle(bool shuffle);
    QVariantMap metadata() const;
    qlonglong position() const;
    double rate() const { return 1.0; }
    double volume() const { return 1.0; }
    bool hasTracks() const;
    bool hasCurrentTrack() const;
    bool canSeek() const;
    bool canControl() const { return true; }

public slots:
    void Next();
    void Previous();
    void Pause();
    void PlayPause();
    void Stop();
    void Play();
    void Seek(qlonglong offset);
    void SetPosition(const QDBusObjectPath &trackId, qlonglong position);
    void OpenUri(const QString &uri);

signals:
    void Seeked(qlonglong position);

private:
    Mpris *_mpris;
    Player *_player;
    PlaylistModel *_playlistModel;
};

class MprisTrackListAdaptor : public QDBusAbstractAdaptor
{
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.mpris.MediaPlayer2.TrackList")
    Q_PROPERTY(QList<QDBusObjectPath> Tracks READ tracks)
    Q_PROPERTY(bool CanEditTracks READ canEditTracks)
public:
    MprisTrackListAdaptor(Mpris *mpris, PlaylistModel *playlistModel);

    QList<QDBusObjectPath> tracks() const;
    bool canEditTracks() const { return true; }

public slots:
    QList<QVariantMap> GetTracksMetadata(const QList<QDBusObjectPath> &trackIds);
    void AddTrack(const QString &uri, const QDBusObjectPath &afterTrack, bool setAsCurrent);
    void RemoveTrack(const QDBusObjectPath &trackId);
    void GoTo(const QDBusObjectPath &trackId);

signals:
    void TrackListReplaced(const QList<QDBusObjectPath> &tracks, const QDBusObjectPath &currentTrack);
    void TrackAdded(const QVariantMap &metadata, const QDBusObjectPath &afterTrack);
    void TrackRemoved(const QDBusObjectPath &trackId);
    void TrackMetadataChanged(const QDBusObjectPath &trackId, const QVariantMap &metadata);

private:
    Mpris *_mpris;
    PlaylistModel *_playlistModel;
    QList<QDBusObjectPath> _removedTracks;
    bool _setAddedAsCurrent = false;
};

class MusikiloAdaptor : public QDBusAbstractAdaptor
{
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "com.verdanditeam.Musikilo")
    Q_PROPERTY(QVariantMap Sources READ sources)
    Q_PROPERTY(QString CurrentSource READ currentSource WRITE setCurrentSource)
    Q_PROPERTY(bool Searchable READ searchable)
    Q_PROPERTY(bool Consume READ consume WRITE setConsume)
    Q_PROPERTY(QString Bitrate READ bitrate)
    Q_PROPERTY(QVariantMap PluginControls READ pluginControls)
public:
    MusikiloAdaptor(Mpris *mpris, SettingsManager *settingsManager, FileModel *fileModel, Player *player, PlaylistModel *playlistModel);

    QVariantMap sources() const;
    QString currentSource() const;
    void setCurrentSource(const QString &source);
    bool searchable() const;
    bool consume() const;
    void setConsume(bool consume);
    QString bitrate() const;
    QVariantMap pluginControls() const;

public slots:
    void ListFolder(const QString &path);
    void Search(const QString &query);
    void PlayPath(const QString &path);
    void SetPluginControl(const QString &key, const QDBusVariant &value);

signals:
    void FolderListed(const QList<QVariantMap> &entries);
    void ErrorOccurred(const QString &message);

private:
    SettingsManager *_settingsManager;
    FileModel *_fileModel;
    Player *_player;
    PlaylistModel *_playlistModel;
};

#endif // MPRIS_H
