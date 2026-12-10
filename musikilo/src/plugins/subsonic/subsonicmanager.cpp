#include "subsonicmanager.h"

#include <QFileInfo>
#include <QJsonArray>
#include <QTime>
#include <QUuid>
#include <QVector>

SubsonicManager::SubsonicManager(QObject *parent) : QObject(parent), _manager(this)
{
    connect(&_manager, &QNetworkAccessManager::finished, this, &SubsonicManager::onRequestFinished);
}

void SubsonicManager::setConnectionSettings(QString host, QString path, int port, QString username, QString password, int connectionType)
{
    _host = host;
    _path = path;
    _port = port;
    _username = username;
    _password = password;
    _connectionType = connectionType;
}

void SubsonicManager::getFilesList(QString path)
{
    if (path == "/") {
        makeRequest(INDEXES);
        return;
    }

    QUrlQuery q;
    q.addQueryItem("id", path);

    if (_hasDirectories) {
        makeRequest(MUSIC_DIRECTORY, q);
    } else {
        makeRequest(isArtist(path) ? ARTIST : ALBUM, q);
    }
}

void SubsonicManager::listDirectory(QString path)
{
    QUrlQuery q;
    q.addQueryItem("id", path);

    for (const File &file : _filesCache) {
        if (file.path == path) {
            makeRequest(FILE, q);
            return;
        }
    }

    if (_hasDirectories) {
        makeRequest(LIST_DIRECTORY, q);
    } else {
        makeRequest(isArtist(path) ? LIST_ARTIST : LIST_ALBUM, q);
    }
}

void SubsonicManager::search(QString query)
{
    QUrlQuery q;
    q.addQueryItem("query", QString::fromLatin1(QUrl::toPercentEncoding(query)));
    q.addQueryItem("artistCount", "50");
    q.addQueryItem("albumCount", "50");
    q.addQueryItem("songCount", "100");
    makeRequest(SEARCH, q);
}

QNetworkRequest SubsonicManager::getStreamRequest(QString id)
{
    QUrlQuery parameters;
    parameters.addQueryItem("id", id);

    return QNetworkRequest(makeUrl(_path + "/rest/stream", parameters));
}

void SubsonicManager::getSong(QString id)
{
    QUrlQuery q;
    q.addQueryItem("id", id);
    makeRequest(SONG, q);
}

void SubsonicManager::ping()
{
    makeRequest(PING);
}

void SubsonicManager::onRequestFinished(QNetworkReply *reply)
{
    if (reply->error() != QNetworkReply::NoError) {
        qDebug() << "Reply error: " << reply->errorString();
        emit errorOccured(reply->errorString());
        return;
    }

    QJsonParseError error;
    QByteArray data = reply->readAll();
    QJsonObject result = QJsonDocument::fromJson(data, &error).object()["subsonic-response"].toObject();
    if (error.error != QJsonParseError::NoError) {
        emit errorOccured(error.errorString());
        qDebug() << "Error: " << error.errorString();
        qDebug() << data;
        return;
    }

    if (result["status"].toString() != "ok") {
        QString message = result["error"].toObject()["message"].toString();
        if (message.isEmpty()) message = tr("Unexpected server response");
        qDebug() << "Error: " << message << data;
        emit errorOccured(message);
        return;
    }

    qDebug() << data;

    int command = QUrlQuery(reply->url().query()).queryItemValue("cid").toInt();
    QString prefix = "/rest/";

    switch (command) {
    case PING:
        emit gotPing();
        return;
    case INDEXES:
        emit onGotIndexes(result);
        return;
    case MUSIC_DIRECTORY:
        emit onGotMusicDirectory(result);
        return;
    case LIST_DIRECTORY:
        emit onListDirectory(result);
        return;
    case SONG:
        emit onGotSong(result);
        return;
    case FILE:
        emit onGotFile(result);
        return;
    case ARTIST:
        onGotArtist(result);
        return;
    case ALBUM:
        onGotAlbum(result);
        return;
    case LIST_ARTIST:
        onListArtist(result);
        return;
    case LIST_ALBUM:
        onListAlbum(result);
        return;
    case SEARCH:
        onGotSearch(result);
        return;
    }
}

void SubsonicManager::makeRequest(Command command, QUrlQuery parameters)
{
    parameters.addQueryItem("f", "json");
    parameters.addQueryItem("cid", QString::number(command));

    QUrl url = makeUrl(_path + "/rest/" + getCommandPath(command), parameters);

    qDebug() << "Request: " << url;

    _manager.get(QNetworkRequest(url));
}

QUrl SubsonicManager::makeUrl(QString path, QUrlQuery parameters)
{
    parameters.addQueryItem("u", _username);
    QString salt = QUuid::createUuid().toString().remove('{').remove('}').left(8);
    parameters.addQueryItem("s", salt);
    parameters.addQueryItem("t", QCryptographicHash::hash((_password + salt).toLatin1(), QCryptographicHash::Md5).toHex());
    parameters.addQueryItem("v", "1.13.0");
    parameters.addQueryItem("c", "Musikilo");

    QUrl url;
    url.setHost(_host);
    if (_port > 0) url.setPort(_port);
    url.setPath(path);
    url.setQuery(parameters);
    url.setScheme(_connectionType == 1 ? "https" : "http");

    return url;
}

QString SubsonicManager::getCommandPath(Command command)
{
    switch (command) {
    case PING:
        return "ping.view";
    case INDEXES:
        return "getIndexes";
    case MUSIC_DIRECTORY:
    case LIST_DIRECTORY:
        return "getMusicDirectory";
    case SONG:
    case FILE:
        return "getSong";
    case ARTIST:
    case LIST_ARTIST:
        return "getArtist.view";
    case ALBUM:
    case LIST_ALBUM:
        return "getAlbum.view";
    case SEARCH:
        return _hasDirectories ? "search2.view" : "search3.view";
    }

    return {};
}

SubsonicManager::FileType SubsonicManager::fileTypeFromString(QString type)
{
    if (type == "folder") {
        return FileType::Folder;
    } else if (type == "track") {
        return FileType::Track;
    }

    return FileType::Unknown;
}

QString SubsonicManager::fileTypeName(FileType type)
{
    switch (type) {
    case FileType::Folder:
        return "folder";
    case FileType::Track:
        return "track";
    case FileType::Unknown:
        return "unknown";
    }
}

SubsonicManager::PlaylistItem SubsonicManager::playlistItemFromJson(const QJsonObject &song)
{
    return {
        .id = song["id"].toVariant().toString(),
        .title = song["title"].toString(),
        .album = song["album"].toString(),
        .artist = song["artist"].toString(),
        .track = song["track"].toVariant().toString(),
    };
}

void SubsonicManager::onGotIndexes(QJsonObject result)
{
    QVector<File> filesList;

    // Bandcamp implements neither getMusicDirectory nor the standard "indexes" key
    _hasDirectories = result["type"].toString() != "BandcampServer";

    QJsonObject indexes = result[_hasDirectories ? "indexes" : "index"].toObject();
    for (const QJsonValue &index : indexes["index"].toArray()) {
        for (const QJsonValue &artist : index.toObject()["artist"].toArray()) {
            QJsonObject el = artist.toObject();

            filesList.append({
                .name = el["name"].toString(),
                .path = el["id"].toVariant().toString(),
                .type = FileType::Folder,
            });
        }
    }

    _filesCache.clear();
    for (const QJsonValue &child : indexes["child"].toArray()) {
        QJsonObject el = child.toObject();
        File file = {
            .name = el["title"].toString(),
            .path = el["id"].toVariant().toString(),
            .type = FileType::Track,
        };

        filesList.append(file);
        _filesCache.append(file);
    }

    emit gotFileList(filesList);
}

void SubsonicManager::onGotMusicDirectory(QJsonObject result)
{
    QVector<File> filesList;

    QJsonObject dir = result["directory"].toObject();
    File parent = {
        .name = "..",
        .path = dir.contains("parent") ? dir["parent"].toVariant().toString() : "/",
        .type = FileType::Folder,
    };
    filesList.append(parent);

    _filesCache.clear();
    for (const QJsonValue &child : dir["child"].toArray()) {
        QJsonObject el = child.toObject();
        File file = {
            .name = el["title"].toString(),
            .path = el["id"].toVariant().toString(),
            .type = el["isDir"].toBool() ? FileType::Folder : FileType::Track,
        };

        filesList.append(file);
        _filesCache.append(file);
    }

    filesList.append(parent);

    emit gotFileList(filesList);
}

void SubsonicManager::onListDirectory(QJsonObject result)
{
    QList<PlaylistItem> playlist;

    for (const QJsonValue &child : result["directory"].toObject()["child"].toArray()) {
        QJsonObject el = child.toObject();

        if (el["isDir"].toBool()) {
            listDirectory(el["id"].toVariant().toString());
            continue;
        }

        playlist.append(playlistItemFromJson(el));
    }

    emit gotTrackList(playlist);
}

void SubsonicManager::onGotSong(QJsonObject result)
{
    emit gotSong(playlistItemFromJson(result["song"].toObject()));
}

void SubsonicManager::onGotFile(QJsonObject result)
{
    emit gotTrackList({playlistItemFromJson(result["song"].toObject())});
}

bool SubsonicManager::isArtist(QString id) const
{
    return id.startsWith("b:");
}

void SubsonicManager::onGotArtist(QJsonObject result)
{
    File parent = {
        .name = "..",
        .path = "/",
        .type = FileType::Folder,
    };
    QVector<File> filesList{parent};

    _filesCache.clear();
    for (const QJsonValue &value : result["artist"].toObject()["album"].toArray()) {
        QJsonObject album = value.toObject();

        filesList.append({
            .name = album["name"].toString(),
            .path = album["id"].toString(),
            .type = FileType::Folder,
        });
    }

    filesList.append(parent);

    emit gotFileList(filesList);
}

void SubsonicManager::onGotAlbum(QJsonObject result)
{
    QJsonObject album = result["album"].toObject();
    File parent = {
        .name = "..",
        .path = album["artistId"].toString("/"),
        .type = FileType::Folder,
    };
    QVector<File> filesList{parent};

    _filesCache.clear();
    for (const QJsonValue &value : album["song"].toArray()) {
        QJsonObject song = value.toObject();
        File file = {
            .name = song["title"].toString(),
            .path = song["id"].toString(),
            .type = FileType::Track,
        };

        filesList.append(file);
        _filesCache.append(file);
    }

    filesList.append(parent);

    emit gotFileList(filesList);
}

void SubsonicManager::onGotSearch(QJsonObject result)
{
    QVector<File> filesList;
    filesList.append({
        .name = "..",
        .path = "/",
        .type = FileType::Folder,
    });

    QJsonObject searchResult = result[_hasDirectories ? "searchResult2" : "searchResult3"].toObject();
    for (const QJsonValue &value : searchResult["artist"].toArray()) {
        QJsonObject artist = value.toObject();

        filesList.append({
            .name = artist["name"].toString(),
            .path = artist["id"].toVariant().toString(),
            .type = FileType::Folder,
        });
    }

    for (const QJsonValue &value : searchResult["album"].toArray()) {
        QJsonObject album = value.toObject();
        QString name = album[_hasDirectories ? "title" : "name"].toString();
        QString artist = album["artist"].toString();

        filesList.append({
            .name = artist.isEmpty() ? name : name + " - " + artist,
            .path = album["id"].toVariant().toString(),
            .type = FileType::Folder,
        });
    }

    _filesCache.clear();
    for (const QJsonValue &value : searchResult["song"].toArray()) {
        QJsonObject song = value.toObject();
        QString name = song["title"].toString();
        QString artist = song["artist"].toString();
        File file = {
            .name = artist.isEmpty() ? name : name + " - " + artist,
            .path = song["id"].toVariant().toString(),
            .type = FileType::Track,
        };

        filesList.append(file);
        _filesCache.append(file);
    }

    emit gotFileList(filesList);
}

void SubsonicManager::onListArtist(QJsonObject result)
{
    for (const QJsonValue &album : result["artist"].toObject()["album"].toArray()) {
        listDirectory(album.toObject()["id"].toString());
    }
}

void SubsonicManager::onListAlbum(QJsonObject result)
{
    QList<PlaylistItem> playlist;

    for (const QJsonValue &song : result["album"].toObject()["song"].toArray()) {
        playlist.append(playlistItemFromJson(song.toObject()));
    }

    if (!playlist.isEmpty()) emit gotTrackList(playlist);
}
