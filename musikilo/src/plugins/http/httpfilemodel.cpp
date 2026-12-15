/*
    Copyright (C) 2019 Michał Szczepaniak

    This file is part of Musikilo.

    Musikilo is free software: you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation, either version 3 of the License, or
    (at your option) any later version.

    Musikilo is distributed in the hope that it will be useful,
    but WITHOUT ANY WARRANTY; without even the implied warranty of
    MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
    GNU General Public License for more details.

    You should have received a copy of the GNU General Public License
    along with Musikilo. If not, see <http://www.gnu.org/licenses/>.
*/

#include "httpfilemodel.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkRequest>
#include <algorithm>

static const QString API_URL = "https://all.api.radio-browser.info/json/";

HttpFileModel::HttpFileModel(QObject *parent) : FileModelInterface(parent)
{
    connect(&_manager, &QNetworkAccessManager::finished, this, &HttpFileModel::onReplyFinished);
}

void HttpFileModel::setPath(QString path)
{
    _path = path;

    getFilesList("/");
}

int HttpFileModel::rowCount(const QModelIndex &parent) const
{
    Q_UNUSED(parent)

    return _entries.size();
}

QVariant HttpFileModel::data(const QModelIndex &index, int role) const
{
    if (index.row() < 0 || index.row() >= _entries.size())
        return QVariant();

    const Entry &entry = _entries[index.row()];

    if (role == Name)
        return entry.name;
    else if (role == Path)
        return entry.path;
    else if (role == isDir)
        return entry.isDir;

    return QVariant();
}

void HttpFileModel::getFilesList(QString path)
{
    _currentPath = path;

    if (!isSearchable()) {
        setEntries({});
        return;
    }

    if (path == "/") {
        setEntries({
            {tr("Top voted"), "/topvote", true},
            {tr("Most popular"), "/topclick", true},
            {tr("Countries"), "/countries", true},
            {tr("Tags"), "/tags", true},
        });

        return;
    }

    QUrl url;
    QUrlQuery query;

    if (path == "/countries" || path == "/tags") {
        url = QUrl(API_URL + path.mid(1));
        query.addQueryItem("order", "stationcount");
        query.addQueryItem("reverse", "true");
        query.addQueryItem("hidebroken", "true");

        if (path == "/tags")
            query.addQueryItem("limit", "300");
    } else {
        url = QUrl(API_URL + "stations/search");
        query = stationsQuery(path);
    }

    url.setQuery(query);

    QNetworkRequest request(url);
    request.setHeader(QNetworkRequest::UserAgentHeader, "Musikilo ( https://github.com/Michal-Szczepaniak/Musikilo )");

    QNetworkReply *reply = _manager.get(request);
    reply->setProperty("path", path);
}

void HttpFileModel::search(QString query)
{
    getFilesList("/search/" + query);
}

QHash<int, QByteArray> HttpFileModel::roleNames() const
{
    QHash<int, QByteArray> roles;
    roles[Name] = "name";
    roles[Path] = "path";
    roles[isDir] = "isDir";

    return roles;
}

void HttpFileModel::onReplyFinished(QNetworkReply *reply)
{
    reply->deleteLater();

    QString path = reply->property("path").toString();

    if (path != _currentPath)
        return;

    if (reply->error() != QNetworkReply::NoError) {
        emit errorOccured(reply->errorString());
        return;
    }

    QVector<Entry> entries{{"..", parentPath(path), true}};

    for (const QJsonValue &value : QJsonDocument::fromJson(reply->readAll()).array()) {
        QJsonObject item = value.toObject();

        if (path == "/countries") {
            QString code = item["iso_3166_1"].toString();

            if (!code.isEmpty())
                entries << Entry{QString("%1 (%2)").arg(item["name"].toString()).arg(item["stationcount"].toInt()), "/countries/" + code, true};
        } else if (path == "/tags") {
            QString tag = item["name"].toString();

            entries << Entry{QString("%1 (%2)").arg(tag).arg(item["stationcount"].toInt()), "/tags/" + tag, true};
        } else {
            entries << Entry{item["name"].toString().trimmed(), item["url_resolved"].toString(), false};
        }
    }

    if (path != "/tags") {
        std::sort(entries.begin() + 1, entries.end(), [](const Entry &a, const Entry &b) {
            return QString::localeAwareCompare(a.name, b.name) < 0;
        });
    }

    setEntries(entries);
}

void HttpFileModel::setEntries(QVector<Entry> entries)
{
    beginResetModel();
    _entries = entries;
    endResetModel();
}

QUrlQuery HttpFileModel::stationsQuery(QString path) const
{
    QString section = path.section('/', 1, 1);
    QString value = path.section('/', 2);

    QUrlQuery query;

    query.addQueryItem("hidebroken", "true");
    query.addQueryItem("reverse", "true");
    query.addQueryItem("limit", "300");
    query.addQueryItem("order", section == "topvote" ? "votes" : "clickcount");

    if (section == "countries") {
        query.addQueryItem("countrycode", value);
    } else if (section == "tags") {
        query.addQueryItem("tag", value);
        query.addQueryItem("tagExact", "true");
    } else if (section == "search") {
        query.addQueryItem("name", value);
    }

    return query;
}

QString HttpFileModel::parentPath(QString path) const
{
    QString section = path.section('/', 1, 1);

    if ((section == "countries" || section == "tags") && !path.section('/', 2).isEmpty())
        return "/" + section;

    return "/";
}
