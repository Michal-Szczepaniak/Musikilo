#include "mpris.h"

#include <QCoreApplication>
#include <QDBusConnection>
#include <QDBusMessage>

#include <src/player.h>
#include <src/playlistmodel.h>

static const QString objectPath = "/org/mpris/MediaPlayer2";

Mpris::Mpris(Player *player, PlaylistModel *playlistModel, QObject *parent) : QObject(parent)
{
    new MprisRootAdaptor(this);
    new MprisPlayerAdaptor(this, player, playlistModel);

    QDBusConnection bus = QDBusConnection::sessionBus();
    bus.registerObject(objectPath, this);
    bus.registerService("org.mpris.MediaPlayer2.musikilo");
}

MprisRootAdaptor::MprisRootAdaptor(Mpris *mpris) : QDBusAbstractAdaptor(mpris), _mpris(mpris)
{
}

void MprisRootAdaptor::Raise()
{
    emit _mpris->raiseRequested();
}

void MprisRootAdaptor::Quit()
{
    QCoreApplication::quit();
}

MprisPlayerAdaptor::MprisPlayerAdaptor(Mpris *mpris, Player *player, PlaylistModel *playlistModel) :
    QDBusAbstractAdaptor(mpris), _player(player), _playlistModel(playlistModel)
{
    connect(player, &Player::stateChanged, this, [this]() { notifyPropertiesChanged({"PlaybackStatus"}); });
    connect(player, &Player::metadataChanged, this, [this]() { notifyPropertiesChanged({"Metadata"}); });
    connect(player, &Player::durationChanged, this, [this]() { notifyPropertiesChanged({"Metadata"}); });
    connect(playlistModel, &PlaylistModel::currentIndexChanged, this, [this]() { notifyPropertiesChanged({"Metadata"}); });
}

QString MprisPlayerAdaptor::playbackStatus() const
{
    switch (_player->getState()) {
    case QMediaPlayer::PlayingState:
        return "Playing";
    case QMediaPlayer::PausedState:
        return "Paused";
    default:
        return "Stopped";
    }
}

QVariantMap MprisPlayerAdaptor::metadata() const
{
    int index = _playlistModel->getCurrentIndex();
    QString trackId = index < 0 ? objectPath + "/TrackList/NoTrack" : "/org/musikilo/track/" + QString::number(index);

    QVariantMap metadata;
    metadata["mpris:trackid"] = QVariant::fromValue(QDBusObjectPath(trackId));
    metadata["mpris:length"] = qlonglong(_player->getDuration()) * 1000;
    metadata["xesam:title"] = _player->getTitle();
    metadata["xesam:artist"] = QStringList{_player->getArtist()};
    metadata["xesam:album"] = _player->getAlbum();
    return metadata;
}

qlonglong MprisPlayerAdaptor::position() const
{
    return qlonglong(_player->getPosition()) * 1000;
}

void MprisPlayerAdaptor::Next()
{
    _playlistModel->nextSong();
}

void MprisPlayerAdaptor::Previous()
{
    _playlistModel->prevSong();
}

void MprisPlayerAdaptor::Pause()
{
    _player->pause();
}

void MprisPlayerAdaptor::PlayPause()
{
    if (_player->getState() == QMediaPlayer::PlayingState)
        _player->pause();
    else
        _player->play();
}

void MprisPlayerAdaptor::Stop()
{
    _player->stop();
}

void MprisPlayerAdaptor::Play()
{
    _player->play();
}

void MprisPlayerAdaptor::Seek(qlonglong offset)
{
    _player->setPosition(_player->getPosition() + offset / 1000);
    emit Seeked(position());
}

void MprisPlayerAdaptor::SetPosition(const QDBusObjectPath &trackId, qlonglong position)
{
    Q_UNUSED(trackId)

    _player->setPosition(position / 1000);
    emit Seeked(this->position());
}

void MprisPlayerAdaptor::OpenUri(const QString &uri)
{
    Q_UNUSED(uri)
}

void MprisPlayerAdaptor::notifyPropertiesChanged(const QStringList &names)
{
    QVariantMap changed;
    for (const QString &name : names)
        changed[name] = property(name.toLatin1());

    QDBusMessage signal = QDBusMessage::createSignal(objectPath, "org.freedesktop.DBus.Properties", "PropertiesChanged");
    signal << "org.mpris.MediaPlayer2.Player" << changed << QStringList();
    QDBusConnection::sessionBus().send(signal);
}
