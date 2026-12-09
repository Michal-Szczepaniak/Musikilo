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

#include "squeezeliteprocess.h"

#include <QCryptographicHash>
#include <QDebug>
#include <QFile>
#include <QStandardPaths>

SqueezeLiteProcess::SqueezeLiteProcess(QObject *parent) : QObject(parent), _mac(generateMac())
{
    _process.setProcessChannelMode(QProcess::MergedChannels);
    connect(&_process, &QProcess::readyRead, this, &SqueezeLiteProcess::onReadyRead);
    connect(&_process, static_cast<void (QProcess::*)(int, QProcess::ExitStatus)>(&QProcess::finished),
            this, &SqueezeLiteProcess::onFinished);
    connect(&_process, &QProcess::errorOccurred, this, &SqueezeLiteProcess::onError);
}

SqueezeLiteProcess::~SqueezeLiteProcess()
{
    stop();
}

void SqueezeLiteProcess::setServer(QString host)
{
    _host = host;
}

void SqueezeLiteProcess::setPlayerName(QString name)
{
    _name = name;
}

void SqueezeLiteProcess::start()
{
    if (isRunning()) return;

    const QString program = QStandardPaths::findExecutable("squeezelite");
    if (program.isEmpty()) {
        qWarning() << "squeezelite: executable not found in PATH";
        emit errorOccured(tr("squeezelite is not installed"));
        return;
    }

    QStringList args;
    args << "-m" << _mac;
    if (!_name.isEmpty()) args << "-n" << _name;
    if (!_host.isEmpty()) args << "-s" << _host;

    QProcessEnvironment env = QProcessEnvironment::systemEnvironment();
    env.insert("PULSE_PROP", "media.role=x-maemo");
    _process.setProcessEnvironment(env);

    qDebug() << "squeezelite: starting" << program << args;
    _stopping = false;
    _process.start(program, args);
}

void SqueezeLiteProcess::stop()
{
    if (_process.state() == QProcess::NotRunning) return;

    _stopping = true;
    _process.terminate();
    if (!_process.waitForFinished(3000)) {
        qWarning() << "squeezelite: did not exit after SIGTERM, killing";
        _process.kill();
        _process.waitForFinished(1000);
    }
}

bool SqueezeLiteProcess::isRunning() const
{
    return _process.state() != QProcess::NotRunning;
}

QString SqueezeLiteProcess::playerId() const
{
    return _mac;
}

void SqueezeLiteProcess::onReadyRead()
{
    while (_process.canReadLine()) {
        qDebug().noquote() << "squeezelite:" << QString::fromLocal8Bit(_process.readLine()).trimmed();
    }
}

void SqueezeLiteProcess::onFinished(int exitCode, QProcess::ExitStatus status)
{
    onReadyRead();
    const QString rest = QString::fromLocal8Bit(_process.readAll()).trimmed();
    if (!rest.isEmpty()) qDebug().noquote() << "squeezelite:" << rest;

    qDebug() << "squeezelite: exited, code" << exitCode << "status" << status;
    if (!_stopping) {
        emit errorOccured(tr("squeezelite exited (code %1)").arg(exitCode));
    }
}

void SqueezeLiteProcess::onError(QProcess::ProcessError error)
{
    if (_stopping) return;
    qWarning() << "squeezelite: process error" << error << _process.errorString();
    if (error == QProcess::FailedToStart) {
        emit errorOccured(tr("Could not start squeezelite: %1").arg(_process.errorString()));
    }
}

QString SqueezeLiteProcess::generateMac()
{
    QByteArray seed;
    QFile machineId("/etc/machine-id");
    if (machineId.open(QIODevice::ReadOnly)) seed = machineId.readAll().trimmed();
    seed.append("musikilo-squeezelite");

    QByteArray mac = QCryptographicHash::hash(seed, QCryptographicHash::Sha1).left(6);
    mac[0] = char((quint8(mac[0]) & 0xfe) | 0x02);

    QStringList parts;
    for (char byte : mac) parts << QString("%1").arg(quint8(byte), 2, 16, QChar('0'));
    return parts.join(':');
}
