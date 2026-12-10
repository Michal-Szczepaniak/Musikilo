#include "albumartfetcher.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QStringList>
#include <QUrl>
#include <QUrlQuery>

static QString quoted(QString value)
{
    return "\"" + value.replace('\\', "\\\\").replace('"', "\\\"") + "\"";
}

AlbumArtFetcher::AlbumArtFetcher(QObject *parent) : QObject(parent)
{
    connect(&_manager, &QNetworkAccessManager::finished, this, &AlbumArtFetcher::onSearchFinished);
}

void AlbumArtFetcher::searchAlbumArt(QString song, QString artist, QString album)
{
    song = song.trimmed();
    artist = artist.trimmed();
    album = album.trimmed();

    if (_cache[0] == song && _cache[1] == artist && _cache[2] == album) {
        return;
    } else {
        _cache[0] = song;
        _cache[1] = artist;
        _cache[2] = album;
    }

    QString entity;
    QStringList query;

    if (!album.isEmpty()) {
        entity = "release-group";
        query << "releasegroup:" + quoted(album);
    } else if (!song.isEmpty()) {
        entity = "recording";
        query << "recording:" + quoted(song);
    } else {
        emit gotAlbumArt(QString());
        return;
    }

    if (!artist.isEmpty())
        query << "artist:" + quoted(artist);

    QUrlQuery params;
    params.addQueryItem("query", query.join(" AND "));
    params.addQueryItem("limit", "1");
    params.addQueryItem("fmt", "json");

    QUrl url("https://musicbrainz.org/ws/2/" + entity + "/");
    url.setQuery(params);

    QNetworkRequest request(url);
    request.setHeader(QNetworkRequest::UserAgentHeader, "Musikilo ( https://github.com/Michal-Szczepaniak/Musikilo )");
    _manager.get(request);
}

void AlbumArtFetcher::onSearchFinished(QNetworkReply *reply)
{
    reply->deleteLater();

    if (reply->error() != QNetworkReply::NoError) {
        qDebug() << reply->errorString();
        emit gotAlbumArt(QString());
        return;
    }

    const QJsonObject root = QJsonDocument::fromJson(reply->readAll()).object();

    QString releaseGroupId = root["release-groups"].toArray().at(0).toObject()["id"].toString();
    if (releaseGroupId.isEmpty()) {
        const QJsonObject release = root["recordings"].toArray().at(0).toObject()["releases"].toArray().at(0).toObject();
        releaseGroupId = release["release-group"].toObject()["id"].toString();
    }

    if (releaseGroupId.isEmpty()) {
        emit gotAlbumArt(QString());
        return;
    }

    emit gotAlbumArt("https://coverartarchive.org/release-group/" + releaseGroupId + "/front-500");
}
