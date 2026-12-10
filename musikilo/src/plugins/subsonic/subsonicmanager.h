#ifndef SUBSONICMANAGER_H
#define SUBSONICMANAGER_H

#include <QObject>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QJsonDocument>
#include <QJsonObject>
#include <QTimer>
#include <QUrlQuery>

class SubsonicManager : public QObject
{
    Q_OBJECT
public:
    enum Command {
        PING,
        INDEXES,
        MUSIC_DIRECTORY,
        LIST_DIRECTORY,
        SONG,
        FILE,
        ARTIST,
        ALBUM,
        LIST_ARTIST,
        LIST_ALBUM,
        SEARCH,
    };

    enum FileType {
        Folder,
        Track,
        Unknown,
    };

    struct File {
        QString name;
        QString path;
        FileType type;
    };

    struct PlaylistItem {
        QString id;
        QString title;
        QString album;
        QString artist;
        QString track;
    };

    explicit SubsonicManager(QObject *parent = nullptr);

    void setConnectionSettings(QString host, QString path, int port, QString username, QString password, int connectionType);

    void getFilesList(QString path);
    void listDirectory(QString path);
    void search(QString query);
    QNetworkRequest getStreamRequest(QString id);
    void getSong(QString id);
    void ping();

signals:
    void errorOccured(QString error);
    void gotPing();
    void gotFileList(QVector<File> folder);
    void gotTrackList(QList<PlaylistItem> list);
    void gotSong(PlaylistItem song);

protected slots:
    void onRequestFinished(QNetworkReply *reply);

private:
    int _requestId = 1;
    QString _host;
    QString _path;
    int _port;
    QString _username;
    QString _password;
    int _connectionType;
    QNetworkAccessManager _manager;
    QVector<File> _filesCache;
    bool _hasDirectories = true;

    void makeRequest(Command command, QUrlQuery parameters = {});
    QString getCommandPath(Command command);
    FileType fileTypeFromString(QString type);
    QString fileTypeName(FileType type);

    PlaylistItem playlistItemFromJson(const QJsonObject &song);
    QUrl makeUrl(QString path, QUrlQuery parameters);

    void onGotIndexes(QJsonObject result);
    void onGotMusicDirectory(QJsonObject result);
    void onListDirectory(QJsonObject result);
    void onGotSong(QJsonObject result);
    void onGotFile(QJsonObject result);
    void onGotArtist(QJsonObject result);
    void onGotAlbum(QJsonObject result);
    void onListArtist(QJsonObject result);
    void onListAlbum(QJsonObject result);
    void onGotSearch(QJsonObject result);
    bool isArtist(QString id) const;
};

#endif // SUBSONICMANAGER_H
