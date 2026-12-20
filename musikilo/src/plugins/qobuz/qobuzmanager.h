#ifndef QOBUZMANAGER_H
#define QOBUZMANAGER_H

#include <QHash>
#include <QJsonArray>
#include <QJsonObject>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QObject>
#include <QSet>
#include <QStringList>
#include <QUrlQuery>
#include <QVector>

class QobuzManager : public QObject
{
    Q_OBJECT
public:
    enum Command {
        USER,
        SEARCH,
        BROWSE_FAVORITES,
        BROWSE_PLAYLISTS,
        BROWSE_ARTIST,
        BROWSE_ALBUM,
        BROWSE_PLAYLIST,
        LIST_FAVORITES,
        LIST_ARTIST,
        LIST_ALBUM,
        LIST_PLAYLIST,
        LIST_TRACK,
        STREAM_URL,
        LAST_UPDATE,
        LIST_FAVORITE_IDS,
        ADD_FAVORITE,
        REMOVE_FAVORITE,
        LIST_EDITABLE_PLAYLISTS,
        ADD_TO_PLAYLIST,
        FIND_IN_PLAYLIST,
        REMOVE_FROM_PLAYLIST,
        CREATE_PLAYLIST,
        DELETE_PLAYLIST,
    };

    enum FileType {
        Folder,
        Track,
    };

    struct File {
        QString name;
        QString path;
        FileType type;
    };

    struct Playlist {
        QString id;
        QString name;
    };

    struct PlaylistItem {
        QString id;
        QString title;
        QString album;
        QString artist;
        QString track;
        QString albumId;
        QString artistId;
    };

    explicit QobuzManager(QObject *parent = nullptr);

    void setConnectionSettings(QString appId, QString appSecret, QString token, int quality);

    void getUser();
    void getFilesList(QString path);
    void listDirectory(QString path);
    void search(QString query);
    void getStreamUrl(QString id);
    void getLastUpdate();
    void getFavoriteIds();
    void addFavorite(QString type, QString id);
    void removeFavorite(QString type, QString id);
    void getEditablePlaylists();
    void addToPlaylist(QString playlistId, QString trackId);
    void removeFromPlaylist(QString playlistId, QString trackId);
    void createPlaylist(QString name);
    void deletePlaylist(QString playlistId);

signals:
    void errorOccured(QString error);
    void gotUser();
    void gotFileList(QVector<File> files);
    void gotTrackList(QList<PlaylistItem> list);
    void gotStreamUrl(QString id, QUrl url);
    void gotLastUpdate(qint64 favorites, qint64 playlists);
    void gotFavoriteIds(QHash<QString, QSet<QString>> ids);
    void favoriteAdded(QString type, QString id);
    void favoriteRemoved(QString type, QString id);
    void gotEditablePlaylists(QList<Playlist> playlists);
    void addedToPlaylist(QString playlistId);
    void removedFromPlaylist(QString playlistId);
    void notInPlaylist(QString playlistId);
    void playlistCreated(Playlist playlist);
    void playlistDeleted(QString playlistId);

protected slots:
    void onRequestFinished(QNetworkReply *reply);

private:
    struct Request {
        Command command;
        QUrlQuery parameters;
        QStringList queuedAlbums;
    };

    QString _appId;
    QString _appSecret;
    QString _token;
    int _formatId = 5;
    QString _userId;
    QNetworkAccessManager _manager;
    QHash<QNetworkReply*, Request> _requests;

    QNetworkReply *_browseReply = nullptr;
    QString _browsePath;
    QVector<File> _files;
    QHash<QString, QString> _parentPaths;
    QHash<QString, QString> _pendingRemovals;
    QHash<QString, QStringList> _removalEntries;

    QNetworkReply *makeRequest(Command command, QUrlQuery parameters = {}, QStringList queuedAlbums = {});
    void browse(Command command, QUrlQuery parameters);
    bool requestNextPage(const Request &request, const QJsonObject &page);
    void listNextAlbum(QStringList albums);

    void onBrowsed(const Request &request, const QJsonObject &result);
    void onListed(const Request &request, const QJsonObject &result);
    void onGotStreamUrl(const Request &request, const QJsonObject &result);
    void onGotEditablePlaylists(const QJsonObject &result);
    void onFoundInPlaylist(const Request &request, const QJsonObject &result);

    void appendFolders(const QJsonObject &page, const QString &prefix);
    void appendTracks(const QJsonObject &page, bool withArtist);
    void emitFiles();

    static bool isBrowsing(Command command);
    static bool isPost(Command command);
    static QString getCommandPath(Command command);
    static QString getPageKey(const Request &request);
    static QUrlQuery idQuery(const QString &key, const QString &id);
    static QUrlQuery pagedQuery(QUrlQuery parameters);
    static QStringList favoriteTypes();
    static QString favoriteType(const QUrlQuery &parameters);
    static QString titleFromJson(const QJsonObject &item);
    static PlaylistItem playlistItemFromJson(const QJsonObject &track, const QJsonObject &album);
};

#endif // QOBUZMANAGER_H
