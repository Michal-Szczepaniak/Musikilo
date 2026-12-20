#include "qobuzmanager.h"

#include <QCryptographicHash>
#include <QDateTime>
#include <QDebug>
#include <QJsonDocument>

static const int PAGE_SIZE = 500;

QobuzManager::QobuzManager(QObject *parent) : QObject(parent), _manager(this)
{
    connect(&_manager, &QNetworkAccessManager::finished, this, &QobuzManager::onRequestFinished);
}

void QobuzManager::setConnectionSettings(QString appId, QString appSecret, QString token, int quality)
{
    static const QVector<int> formatIds = {5, 6, 7, 27};

    _appId = appId;
    _appSecret = appSecret;
    _token = token;
    _formatId = formatIds.value(quality, 5);
}

void QobuzManager::getUser()
{
    makeRequest(USER);
}

void QobuzManager::getFilesList(QString path)
{
    QString type = path.section('/', 0, 0);
    QString id = path.section('/', 1);

    if (type == "search") {
        search(id);
        return;
    }

    _browsePath = path;
    _files.clear();

    if (type == "favorites") {
        browse(BROWSE_FAVORITES, pagedQuery(idQuery("type", id)));
    } else if (type == "playlists") {
        browse(BROWSE_PLAYLISTS, pagedQuery({}));
    } else if (type == "artist") {
        browse(BROWSE_ARTIST, pagedQuery(idQuery("artist_id", id)));
    } else if (type == "album") {
        browse(BROWSE_ALBUM, idQuery("album_id", id));
    } else if (type == "playlist") {
        browse(BROWSE_PLAYLIST, pagedQuery(idQuery("playlist_id", id)));
    } else {
        _browseReply = nullptr;
        _browsePath = "/";
        _files = {
            {tr("Favorite albums"), "favorites/albums", FileType::Folder},
            {tr("Favorite artists"), "favorites/artists", FileType::Folder},
            {tr("Favorite tracks"), "favorites/tracks", FileType::Folder},
            {tr("Playlists"), "playlists", FileType::Folder},
        };
        emit gotFileList(_files);
    }
}

void QobuzManager::listDirectory(QString path)
{
    QString type = path.section('/', 0, 0);
    QString id = path.section('/', 1);

    if (type == "track") {
        makeRequest(LIST_TRACK, idQuery("track_id", id));
    } else if (type == "album") {
        makeRequest(LIST_ALBUM, idQuery("album_id", id));
    } else if (type == "playlist") {
        makeRequest(LIST_PLAYLIST, pagedQuery(idQuery("playlist_id", id)));
    } else if (type == "artist") {
        makeRequest(LIST_ARTIST, pagedQuery(idQuery("artist_id", id)));
    } else if (path == "favorites/albums" || path == "favorites/tracks") {
        makeRequest(LIST_FAVORITES, pagedQuery(idQuery("type", id)));
    } else {
        emit errorOccured(tr("Open this folder and pick something from it"));
    }
}

void QobuzManager::search(QString query)
{
    _browsePath = "search/" + query;
    _files.clear();

    QUrlQuery parameters;
    parameters.addQueryItem("query", QString::fromLatin1(QUrl::toPercentEncoding(query)));
    parameters.addQueryItem("limit", "50");
    browse(SEARCH, parameters);
}

void QobuzManager::getStreamUrl(QString id)
{
    QString formatId = QString::number(_formatId);
    QString timestamp = QString::number(QDateTime::currentMSecsSinceEpoch() / 1000);
    QString signature = "trackgetFileUrlformat_id" + formatId + "intentstreamtrack_id" + id + timestamp + _appSecret;

    QUrlQuery parameters;
    parameters.addQueryItem("track_id", id);
    parameters.addQueryItem("format_id", formatId);
    parameters.addQueryItem("intent", "stream");
    parameters.addQueryItem("request_ts", timestamp);
    parameters.addQueryItem("request_sig", QCryptographicHash::hash(signature.toUtf8(), QCryptographicHash::Md5).toHex());
    makeRequest(STREAM_URL, parameters);
}

void QobuzManager::getLastUpdate()
{
    makeRequest(LAST_UPDATE);
}

void QobuzManager::getFavoriteIds()
{
    makeRequest(LIST_FAVORITE_IDS);
}

void QobuzManager::addFavorite(QString type, QString id)
{
    makeRequest(ADD_FAVORITE, idQuery(type + "_ids", id));
}

void QobuzManager::removeFavorite(QString type, QString id)
{
    makeRequest(REMOVE_FAVORITE, idQuery(type + "_ids", id));
}

void QobuzManager::getEditablePlaylists()
{
    makeRequest(LIST_EDITABLE_PLAYLISTS, pagedQuery({}));
}

void QobuzManager::addToPlaylist(QString playlistId, QString trackId)
{
    QUrlQuery parameters;
    parameters.addQueryItem("playlist_id", playlistId);
    parameters.addQueryItem("track_ids", trackId);
    makeRequest(ADD_TO_PLAYLIST, parameters);
}

void QobuzManager::removeFromPlaylist(QString playlistId, QString trackId)
{
    _pendingRemovals[playlistId] = trackId;
    _removalEntries.remove(playlistId);
    makeRequest(FIND_IN_PLAYLIST, pagedQuery(idQuery("playlist_id", playlistId)));
}

void QobuzManager::createPlaylist(QString name)
{
    QUrlQuery parameters;
    parameters.addQueryItem("is_public", "false");
    parameters.addQueryItem("is_collaborative", "false");
    parameters.addQueryItem("name", QString::fromLatin1(QUrl::toPercentEncoding(name)));
    parameters.addQueryItem("description", "");
    makeRequest(CREATE_PLAYLIST, parameters);
}

void QobuzManager::deletePlaylist(QString playlistId)
{
    QUrlQuery parameters;
    parameters.addQueryItem("playlist_id", playlistId);
    makeRequest(DELETE_PLAYLIST, parameters);
}

void QobuzManager::onRequestFinished(QNetworkReply *reply)
{
    reply->deleteLater();

    Request request = _requests.take(reply);
    if (isBrowsing(request.command) && reply != _browseReply) return;

    QJsonObject result = QJsonDocument::fromJson(reply->readAll()).object();

    if (reply->error() != QNetworkReply::NoError) {
        int status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        QString message = result["message"].toString();
        qWarning() << "Qobuz error:" << status << reply->errorString() << message;

        if (status == 401) {
            message = tr("Qobuz didn't accept the user token, it may have expired");
        } else if (message.isEmpty()) {
            message = reply->errorString();
        }

        emit errorOccured(message);
        return;
    }

    switch (request.command) {
    case USER:
        _userId = result["id"].toVariant().toString();
        emit gotUser();
        break;
    case SEARCH:
    case BROWSE_FAVORITES:
    case BROWSE_PLAYLISTS:
    case BROWSE_ARTIST:
    case BROWSE_ALBUM:
    case BROWSE_PLAYLIST:
        onBrowsed(request, result);
        break;
    case LIST_FAVORITES:
    case LIST_ARTIST:
    case LIST_ALBUM:
    case LIST_PLAYLIST:
    case LIST_TRACK:
        onListed(request, result);
        break;
    case STREAM_URL:
        onGotStreamUrl(request, result);
        break;
    case LAST_UPDATE: {
        QJsonObject lastUpdate = result["last_update"].toObject();
        emit gotLastUpdate(lastUpdate["favorite"].toVariant().toLongLong(), lastUpdate["playlist"].toVariant().toLongLong());
        break;
    }
    case LIST_FAVORITE_IDS: {
        QHash<QString, QSet<QString>> ids;
        for (const QString &type : favoriteTypes()) {
            for (const QJsonValue &id : result[type + "s"].toArray()) {
                ids[type].insert(id.toVariant().toString());
            }
        }
        emit gotFavoriteIds(ids);
        break;
    }
    case ADD_FAVORITE: {
        QString type = favoriteType(request.parameters);
        emit favoriteAdded(type, request.parameters.queryItemValue(type + "_ids"));
        break;
    }
    case REMOVE_FAVORITE: {
        QString type = favoriteType(request.parameters);
        emit favoriteRemoved(type, request.parameters.queryItemValue(type + "_ids"));
        break;
    }
    case LIST_EDITABLE_PLAYLISTS:
        onGotEditablePlaylists(result);
        break;
    case ADD_TO_PLAYLIST:
        emit addedToPlaylist(request.parameters.queryItemValue("playlist_id"));
        break;
    case FIND_IN_PLAYLIST:
        onFoundInPlaylist(request, result);
        break;
    case REMOVE_FROM_PLAYLIST:
        emit removedFromPlaylist(request.parameters.queryItemValue("playlist_id"));
        break;
    case CREATE_PLAYLIST:
        emit playlistCreated({result["id"].toVariant().toString(), result["name"].toString()});
        break;
    case DELETE_PLAYLIST:
        emit playlistDeleted(request.parameters.queryItemValue("playlist_id"));
        break;
    }
}

QNetworkReply *QobuzManager::makeRequest(Command command, QUrlQuery parameters, QStringList queuedAlbums)
{
    QUrl url("https://www.qobuz.com/api.json/0.2/" + getCommandPath(command));
    if (!isPost(command)) url.setQuery(parameters);

    qDebug() << "Request: " << url << (isPost(command) ? parameters.query() : QString());

    QNetworkRequest request(url);
    request.setRawHeader("X-App-Id", _appId.toUtf8());
    request.setRawHeader("X-User-Auth-Token", _token.toUtf8());

    QNetworkReply *reply;
    if (isPost(command)) {
        request.setHeader(QNetworkRequest::ContentTypeHeader, "application/x-www-form-urlencoded");
        reply = _manager.post(request, parameters.query(QUrl::FullyEncoded).toUtf8());
    } else {
        reply = _manager.get(request);
    }
    _requests[reply] = {command, parameters, queuedAlbums};

    return reply;
}

void QobuzManager::browse(Command command, QUrlQuery parameters)
{
    _browseReply = makeRequest(command, parameters);
}

bool QobuzManager::requestNextPage(const Request &request, const QJsonObject &page)
{
    int count = page["items"].toArray().size();
    int nextOffset = page["offset"].toInt() + count;
    if (count == 0 || nextOffset >= page["total"].toInt()) return false;

    QUrlQuery parameters = request.parameters;
    parameters.removeQueryItem("offset");
    parameters.addQueryItem("offset", QString::number(nextOffset));

    if (isBrowsing(request.command)) {
        browse(request.command, parameters);
    } else {
        makeRequest(request.command, parameters, request.queuedAlbums);
    }

    return true;
}

void QobuzManager::listNextAlbum(QStringList albums)
{
    if (albums.isEmpty()) return;

    QString id = albums.takeFirst();
    makeRequest(LIST_ALBUM, idQuery("album_id", id), albums);
}

void QobuzManager::onBrowsed(const Request &request, const QJsonObject &result)
{
    if (request.command == SEARCH) {
        appendFolders(result["albums"].toObject(), "album/");
        appendTracks(result["tracks"].toObject(), true);
        emitFiles();
        return;
    }

    QString key = getPageKey(request);
    QJsonObject page = result[key].toObject();

    if (key == "tracks") {
        appendTracks(page, request.command != BROWSE_ALBUM);
    } else {
        appendFolders(page, key == "albums" ? "album/" : key == "artists" ? "artist/" : "playlist/");
    }

    if (request.command != BROWSE_ALBUM && requestNextPage(request, page)) return;

    emitFiles();
}

void QobuzManager::onListed(const Request &request, const QJsonObject &result)
{
    if (request.command == LIST_TRACK) {
        if (!result["streamable"].toBool(true)) {
            emit errorOccured(tr("This track can't be streamed"));
            return;
        }

        emit gotTrackList({playlistItemFromJson(result, result["album"].toObject())});
        return;
    }

    QString key = getPageKey(request);
    QJsonObject page = result[key].toObject();

    if (key == "albums") {
        Request nextRequest = request;
        for (const QJsonValue &album : page["items"].toArray()) {
            nextRequest.queuedAlbums.append(album.toObject()["id"].toVariant().toString());
        }

        if (!requestNextPage(nextRequest, page)) listNextAlbum(nextRequest.queuedAlbums);
        return;
    }

    QList<PlaylistItem> playlist;
    for (const QJsonValue &value : page["items"].toArray()) {
        QJsonObject track = value.toObject();
        if (!track["streamable"].toBool(true)) continue;

        playlist.append(playlistItemFromJson(track, request.command == LIST_ALBUM ? result : track["album"].toObject()));
    }

    emit gotTrackList(playlist);

    if (request.command == LIST_ALBUM) {
        listNextAlbum(request.queuedAlbums);
    } else {
        requestNextPage(request, page);
    }
}

void QobuzManager::onGotStreamUrl(const Request &request, const QJsonObject &result)
{
    QUrl url(result["url"].toString());

    if (url.isEmpty() || result["sample"].toBool()) {
        qWarning() << "Qobuz track not playable:" << result["restrictions"];
        emit errorOccured(tr("Qobuz doesn't allow streaming this track with your subscription"));
        return;
    }

    emit gotStreamUrl(request.parameters.queryItemValue("track_id"), url);
}

void QobuzManager::onGotEditablePlaylists(const QJsonObject &result)
{
    QList<Playlist> playlists;
    for (const QJsonValue &value : result["playlists"].toObject()["items"].toArray()) {
        QJsonObject playlist = value.toObject();
        if (playlist["owner"].toObject()["id"].toVariant().toString() != _userId) continue;

        playlists.append({playlist["id"].toVariant().toString(), playlist["name"].toString()});
    }

    emit gotEditablePlaylists(playlists);
}

void QobuzManager::onFoundInPlaylist(const Request &request, const QJsonObject &result)
{
    QString playlistId = request.parameters.queryItemValue("playlist_id");
    QString trackId = _pendingRemovals.value(playlistId);
    QJsonObject page = result["tracks"].toObject();

    for (const QJsonValue &value : page["items"].toArray()) {
        QJsonObject track = value.toObject();
        if (track["id"].toVariant().toString() == trackId) {
            _removalEntries[playlistId].append(track["playlist_track_id"].toVariant().toString());
        }
    }

    if (requestNextPage(request, page)) return;

    _pendingRemovals.remove(playlistId);
    QStringList entries = _removalEntries.take(playlistId);
    if (entries.isEmpty()) {
        emit notInPlaylist(playlistId);
        return;
    }

    QUrlQuery parameters;
    parameters.addQueryItem("playlist_id", playlistId);
    parameters.addQueryItem("playlist_track_ids", entries.join(','));
    makeRequest(REMOVE_FROM_PLAYLIST, parameters);
}

void QobuzManager::appendFolders(const QJsonObject &page, const QString &prefix)
{
    for (const QJsonValue &value : page["items"].toArray()) {
        QJsonObject item = value.toObject();
        QString artist = item["artist"].toObject()["name"].toString();
        QString name = item.contains("title") ? titleFromJson(item) : item["name"].toString();

        _files.append({
            .name = artist.isEmpty() ? name : name + " - " + artist,
            .path = prefix + item["id"].toVariant().toString(),
            .type = FileType::Folder,
        });
    }
}

void QobuzManager::appendTracks(const QJsonObject &page, bool withArtist)
{
    for (const QJsonValue &value : page["items"].toArray()) {
        PlaylistItem track = playlistItemFromJson(value.toObject(), value.toObject()["album"].toObject());

        _files.append({
            .name = withArtist && !track.artist.isEmpty() ? track.title + " - " + track.artist : track.title,
            .path = "track/" + track.id,
            .type = FileType::Track,
        });
    }
}

void QobuzManager::emitFiles()
{
    for (const File &file : _files) {
        if (file.type == FileType::Folder) _parentPaths[file.path] = _browsePath;
    }

    _files.prepend({
        .name = "..",
        .path = _parentPaths.value(_browsePath, "/"),
        .type = FileType::Folder,
    });

    emit gotFileList(_files);
}

bool QobuzManager::isBrowsing(Command command)
{
    switch (command) {
    case SEARCH:
    case BROWSE_FAVORITES:
    case BROWSE_PLAYLISTS:
    case BROWSE_ARTIST:
    case BROWSE_ALBUM:
    case BROWSE_PLAYLIST:
        return true;
    default:
        return false;
    }
}

bool QobuzManager::isPost(Command command)
{
    switch (command) {
    case ADD_TO_PLAYLIST:
    case REMOVE_FROM_PLAYLIST:
    case CREATE_PLAYLIST:
    case DELETE_PLAYLIST:
        return true;
    default:
        return false;
    }
}

QString QobuzManager::getCommandPath(Command command)
{
    switch (command) {
    case USER:
        return "user/get";
    case SEARCH:
        return "catalog/search";
    case BROWSE_FAVORITES:
    case LIST_FAVORITES:
        return "favorite/getUserFavorites";
    case BROWSE_PLAYLISTS:
        return "playlist/getUserPlaylists";
    case BROWSE_ARTIST:
    case LIST_ARTIST:
        return "artist/get";
    case BROWSE_ALBUM:
    case LIST_ALBUM:
        return "album/get";
    case BROWSE_PLAYLIST:
    case LIST_PLAYLIST:
        return "playlist/get";
    case LIST_TRACK:
        return "track/get";
    case STREAM_URL:
        return "track/getFileUrl";
    case LAST_UPDATE:
        return "user/lastUpdate";
    case LIST_FAVORITE_IDS:
        return "favorite/getUserFavoriteIds";
    case ADD_FAVORITE:
        return "favorite/create";
    case REMOVE_FAVORITE:
        return "favorite/delete";
    case LIST_EDITABLE_PLAYLISTS:
        return "playlist/getUserPlaylists";
    case ADD_TO_PLAYLIST:
        return "playlist/addTracks";
    case FIND_IN_PLAYLIST:
        return "playlist/get";
    case REMOVE_FROM_PLAYLIST:
        return "playlist/deleteTracks";
    case CREATE_PLAYLIST:
        return "playlist/create";
    case DELETE_PLAYLIST:
        return "playlist/delete";
    }

    return {};
}

QString QobuzManager::getPageKey(const Request &request)
{
    switch (request.command) {
    case BROWSE_FAVORITES:
    case LIST_FAVORITES:
        return request.parameters.queryItemValue("type");
    case BROWSE_PLAYLISTS:
        return "playlists";
    case BROWSE_ARTIST:
    case LIST_ARTIST:
        return "albums";
    default:
        return "tracks";
    }
}

QUrlQuery QobuzManager::idQuery(const QString &key, const QString &id)
{
    QUrlQuery parameters;
    parameters.addQueryItem(key, id);

    if (key == "artist_id") parameters.addQueryItem("extra", "albums");
    if (key == "playlist_id") parameters.addQueryItem("extra", "tracks");

    return parameters;
}

QUrlQuery QobuzManager::pagedQuery(QUrlQuery parameters)
{
    parameters.addQueryItem("limit", QString::number(PAGE_SIZE));
    parameters.addQueryItem("offset", "0");

    return parameters;
}

QStringList QobuzManager::favoriteTypes()
{
    return {"track", "album", "artist"};
}

QString QobuzManager::favoriteType(const QUrlQuery &parameters)
{
    for (const QString &type : favoriteTypes()) {
        if (parameters.hasQueryItem(type + "_ids")) return type;
    }

    return {};
}

QString QobuzManager::titleFromJson(const QJsonObject &item)
{
    QString title = item["title"].toString();
    QString version = item["version"].toString();

    return version.isEmpty() ? title : title + " (" + version + ")";
}

QobuzManager::PlaylistItem QobuzManager::playlistItemFromJson(const QJsonObject &track, const QJsonObject &album)
{
    QString artist = track["performer"].toObject()["name"].toString();
    QString artistId = album["artist"].toObject()["id"].toVariant().toString();

    return {
        .id = track["id"].toVariant().toString(),
        .title = titleFromJson(track),
        .album = album["title"].toString(),
        .artist = artist.isEmpty() ? album["artist"].toObject()["name"].toString() : artist,
        .track = track["track_number"].toVariant().toString(),
        .albumId = album["id"].toVariant().toString(),
        .artistId = artistId.isEmpty() ? track["performer"].toObject()["id"].toVariant().toString() : artistId,
    };
}
