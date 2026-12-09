/*
    Copyright (C) 2026 Michał Szczepaniak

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

#ifndef SQUEEZELITEPROCESS_H
#define SQUEEZELITEPROCESS_H

#include <QObject>
#include <QProcess>

class SqueezeLiteProcess : public QObject
{
    Q_OBJECT
public:
    explicit SqueezeLiteProcess(QObject *parent = nullptr);
    ~SqueezeLiteProcess();

    void setServer(QString host);
    void setPlayerName(QString name);

    void start();
    void stop();
    bool isRunning() const;

    QString playerId() const;

signals:
    void errorOccured(QString error);

private slots:
    void onReadyRead();
    void onFinished(int exitCode, QProcess::ExitStatus status);
    void onError(QProcess::ProcessError error);

private:
    static QString generateMac();

    QProcess _process;
    QString _host;
    QString _name;
    QString _mac;
    bool _stopping = false;
};

#endif // SQUEEZELITEPROCESS_H
