#include "mpris.h"

#include <QCoreApplication>
#include <algorithm>
#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusMetaType>
#include <QMetaClassInfo>

#include <src/filemodel.h>
#include <src/player.h>
#include <src/playlistmodel.h>
#include <src/settingsmanager.h>

static const QString objectPath = "/org/mpris/MediaPlayer2";
static const QString noTrack = "/org/mpris/MediaPlayer2/TrackList/NoTrack";
static const QString trackPathPrefix = "/com/verdanditeam/musikilo/track/";

Mpris::Mpris(SettingsManager *settingsManager, FileModel *fileModel, Player *player, PlaylistModel *playlistModel, QObject *parent) :
    QObject(parent), _player(player), _playlistModel(playlistModel)
{
    qDBusRegisterMetaType<QList<QVariantMap>>();

    resetTrackIds();
    connect(playlistModel, &PlaylistModel::modelReset, this, &Mpris::resetTrackIds);
    connect(playlistModel, &PlaylistModel::rowsInserted, this, [this](const QModelIndex &, int first, int last) {
        for (int i = first; i <= last; i++) _trackIds.insert(i, _nextTrackId++);
    });
    connect(playlistModel, &PlaylistModel::rowsRemoved, this, [this](const QModelIndex &, int first, int last) {
        _trackIds.erase(_trackIds.begin() + first, _trackIds.begin() + last + 1);
    });

    new MprisRootAdaptor(this);
    new MprisPlayerAdaptor(this, player, playlistModel);
    new MprisTrackListAdaptor(this, playlistModel);
    new MusikiloAdaptor(this, settingsManager, fileModel, player, playlistModel);

    QDBusConnection bus = QDBusConnection::sessionBus();
    bus.registerObject(objectPath, this);
    bus.registerService("org.mpris.MediaPlayer2.musikilo");
}

QDBusObjectPath Mpris::trackId(int index) const
{
    if (index < 0 || index >= _trackIds.size()) return QDBusObjectPath(noTrack);

    return QDBusObjectPath(trackPathPrefix + QString::number(_trackIds[index]));
}

int Mpris::trackIndex(const QDBusObjectPath &trackId) const
{
    QString path = trackId.path();
    if (!path.startsWith(trackPathPrefix)) return -1;

    bool ok;
    quint64 id = path.mid(trackPathPrefix.size()).toULongLong(&ok);

    return ok ? _trackIds.indexOf(id) : -1;
}

QVariantMap Mpris::trackMetadata(int index) const
{
    QVariantMap metadata;
    metadata["mpris:trackid"] = QVariant::fromValue(trackId(index));
    if (index < 0 || index >= _trackIds.size()) return metadata;

    QModelIndex modelIndex = _playlistModel->index(index);
    metadata["xesam:title"] = _playlistModel->data(modelIndex, PlaylistModel::Name).toString();
    metadata["musikilo:path"] = _playlistModel->data(modelIndex, PlaylistModel::Path).toString();

    if (index != _playlistModel->getCurrentIndex()) return metadata;

    if (!_player->getTitle().isEmpty()) metadata["xesam:title"] = _player->getTitle();
    metadata["mpris:length"] = qlonglong(_player->getDuration()) * 1000;
    metadata["xesam:artist"] = QStringList{_player->getArtist()};
    metadata["xesam:album"] = _player->getAlbum();

    return metadata;
}

void Mpris::notifyPropertiesChanged(QDBusAbstractAdaptor *adaptor, const QStringList &names)
{
    const QMetaObject *meta = adaptor->metaObject();
    QString interface = meta->classInfo(meta->indexOfClassInfo("D-Bus Interface")).value();

    QVariantMap changed;
    for (const QString &name : names)
        changed[name] = adaptor->property(name.toLatin1());

    QDBusMessage signal = QDBusMessage::createSignal(objectPath, "org.freedesktop.DBus.Properties", "PropertiesChanged");
    signal << interface << changed << QStringList();
    QDBusConnection::sessionBus().send(signal);
}

void Mpris::resetTrackIds()
{
    _trackIds.clear();
    for (int i = 0; i < _playlistModel->rowCount(); i++) _trackIds.append(_nextTrackId++);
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
    QDBusAbstractAdaptor(mpris), _mpris(mpris), _player(player), _playlistModel(playlistModel)
{
    auto notify = [this](const QStringList &names) { return [this, names]() { Mpris::notifyPropertiesChanged(this, names); }; };

    connect(player, &Player::stateChanged, this, notify({"PlaybackStatus"}));
    connect(player, &Player::metadataChanged, this, notify({"Metadata"}));
    connect(player, &Player::durationChanged, this, notify({"Metadata", "CanSeek"}));
    connect(player, &Player::repeatChanged, this, notify({"LoopStatus"}));
    connect(player, &Player::singleChanged, this, notify({"LoopStatus"}));
    connect(player, &Player::shuffleChanged, this, notify({"Shuffle"}));
    connect(playlistModel, &PlaylistModel::currentIndexChanged, this, notify({"Metadata", "CanPlay", "CanPause"}));
    connect(playlistModel, &PlaylistModel::rowsInserted, this, notify({"CanGoNext", "CanGoPrevious"}));
    connect(playlistModel, &PlaylistModel::rowsRemoved, this, notify({"CanGoNext", "CanGoPrevious"}));
    connect(playlistModel, &PlaylistModel::modelReset, this, notify({"Metadata", "CanGoNext", "CanGoPrevious", "CanPlay", "CanPause"}));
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

QString MprisPlayerAdaptor::loopStatus() const
{
    if (_player->getSingle()) return "Track";
    if (_player->getRepeat()) return "Playlist";

    return "None";
}

void MprisPlayerAdaptor::setLoopStatus(const QString &loopStatus)
{
    _player->setSingle(loopStatus == "Track");
    _player->setRepeat(loopStatus == "Playlist");
}

bool MprisPlayerAdaptor::shuffle() const
{
    return _player->getShuffle();
}

void MprisPlayerAdaptor::setShuffle(bool shuffle)
{
    _player->setShuffle(shuffle);
}

QVariantMap MprisPlayerAdaptor::metadata() const
{
    return _mpris->trackMetadata(_playlistModel->getCurrentIndex());
}

qlonglong MprisPlayerAdaptor::position() const
{
    return qlonglong(_player->getPosition()) * 1000;
}

bool MprisPlayerAdaptor::hasTracks() const
{
    return _playlistModel->rowCount() > 0;
}

bool MprisPlayerAdaptor::hasCurrentTrack() const
{
    return _playlistModel->getCurrentIndex() >= 0;
}

bool MprisPlayerAdaptor::canSeek() const
{
    return _player->getDuration() > 0;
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
    qint64 position = std::max<qint64>(0, _player->getPosition() + offset / 1000);

    if (_player->getDuration() > 0 && position > _player->getDuration()) {
        Next();
        return;
    }

    _player->setPosition(position);
    emit Seeked(this->position());
}

void MprisPlayerAdaptor::SetPosition(const QDBusObjectPath &trackId, qlonglong position)
{
    if (trackId != _mpris->trackId(_playlistModel->getCurrentIndex())) return;
    if (position < 0 || position / 1000 > _player->getDuration()) return;

    _player->setPosition(position / 1000);
    emit Seeked(this->position());
}

void MprisPlayerAdaptor::OpenUri(const QString &uri)
{
    Q_UNUSED(uri)
}

MprisTrackListAdaptor::MprisTrackListAdaptor(Mpris *mpris, PlaylistModel *playlistModel) :
    QDBusAbstractAdaptor(mpris), _mpris(mpris), _playlistModel(playlistModel)
{
    connect(playlistModel, &PlaylistModel::modelReset, this, [this]() {
        emit TrackListReplaced(tracks(), _mpris->trackId(_playlistModel->getCurrentIndex()));
    });
    connect(playlistModel, &PlaylistModel::rowsInserted, this, [this](const QModelIndex &, int first, int last) {
        for (int i = first; i <= last; i++) emit TrackAdded(_mpris->trackMetadata(i), _mpris->trackId(i - 1));

        if (!_setAddedAsCurrent) return;

        _setAddedAsCurrent = false;
        _playlistModel->setCurrentIndex(first);
    });
    connect(playlistModel, &PlaylistModel::rowsAboutToBeRemoved, this, [this](const QModelIndex &, int first, int last) {
        for (int i = first; i <= last; i++) _removedTracks.append(_mpris->trackId(i));
    });
    connect(playlistModel, &PlaylistModel::rowsRemoved, this, [this]() {
        for (const QDBusObjectPath &trackId : _removedTracks) emit TrackRemoved(trackId);
        _removedTracks.clear();
    });
    connect(playlistModel, &PlaylistModel::currentIndexChanged, this, [this](int index) {
        if (index >= 0) emit TrackMetadataChanged(_mpris->trackId(index), _mpris->trackMetadata(index));
    });
}

QList<QDBusObjectPath> MprisTrackListAdaptor::tracks() const
{
    QList<QDBusObjectPath> tracks;
    for (int i = 0; i < _playlistModel->rowCount(); i++) tracks.append(_mpris->trackId(i));

    return tracks;
}

QList<QVariantMap> MprisTrackListAdaptor::GetTracksMetadata(const QList<QDBusObjectPath> &trackIds)
{
    QList<QVariantMap> metadata;
    for (const QDBusObjectPath &trackId : trackIds) {
        int index = _mpris->trackIndex(trackId);
        if (index >= 0) metadata.append(_mpris->trackMetadata(index));
    }

    return metadata;
}

void MprisTrackListAdaptor::AddTrack(const QString &uri, const QDBusObjectPath &afterTrack, bool setAsCurrent)
{
    Q_UNUSED(afterTrack)

    _setAddedAsCurrent = setAsCurrent && _playlistModel->rowCount() > 0;
    _playlistModel->addSong(uri);
}

void MprisTrackListAdaptor::RemoveTrack(const QDBusObjectPath &trackId)
{
    int index = _mpris->trackIndex(trackId);
    if (index >= 0) _playlistModel->remove(index);
}

void MprisTrackListAdaptor::GoTo(const QDBusObjectPath &trackId)
{
    int index = _mpris->trackIndex(trackId);
    if (index >= 0) _playlistModel->setCurrentIndex(index);
}

MusikiloAdaptor::MusikiloAdaptor(Mpris *mpris, SettingsManager *settingsManager, FileModel *fileModel, Player *player, PlaylistModel *playlistModel) :
    QDBusAbstractAdaptor(mpris), _settingsManager(settingsManager), _fileModel(fileModel), _player(player), _playlistModel(playlistModel)
{
    auto notify = [this](const QStringList &names) { return [this, names]() { Mpris::notifyPropertiesChanged(this, names); }; };

    connect(settingsManager, &SettingsManager::pluginsChanged, this, notify({"Sources"}));
    connect(settingsManager, &SettingsManager::currentPluginChanged, this, notify({"CurrentSource"}));
    connect(fileModel, &FileModel::searchableChanged, this, notify({"Searchable"}));
    connect(player, &Player::consumeChanged, this, notify({"Consume"}));
    connect(player, &Player::metadataChanged, this, notify({"Bitrate"}));
    connect(player, &Player::pluginControlsChanged, this, notify({"PluginControls"}));

    connect(fileModel, &FileModel::modelReset, this, [this]() {
        QList<QVariantMap> entries;
        for (int i = 0; i < _fileModel->rowCount(); i++) {
            QModelIndex index = _fileModel->index(i);
            QVariantMap entry;
            entry["name"] = _fileModel->data(index, FileModel::Name).toString();
            entry["path"] = _fileModel->data(index, FileModel::Path).toString();
            entry["isDir"] = _fileModel->data(index, FileModel::IsDir).toBool();
            entries.append(entry);
        }

        emit FolderListed(entries);
    });

    connect(fileModel, &FileModel::errorOccured, this, &MusikiloAdaptor::ErrorOccurred);
    connect(player, &Player::errorOccured, this, &MusikiloAdaptor::ErrorOccurred);
    connect(playlistModel, &PlaylistModel::errorOccured, this, &MusikiloAdaptor::ErrorOccurred);
}

QVariantMap MusikiloAdaptor::sources() const
{
    QVariantMap sources;
    for (const QString &source : _settingsManager->getPlugins()) {
        sources[source] = _settingsManager->getPluginSettings(source).value("plugin").toString();
    }

    return sources;
}

QString MusikiloAdaptor::currentSource() const
{
    return _settingsManager->getCurrentPluginName();
}

void MusikiloAdaptor::setCurrentSource(const QString &source)
{
    _settingsManager->setCurrentPlugin(source);
}

bool MusikiloAdaptor::searchable() const
{
    return _fileModel->isSearchable();
}

bool MusikiloAdaptor::consume() const
{
    return _player->getConsume();
}

void MusikiloAdaptor::setConsume(bool consume)
{
    _player->setConsume(consume);
}

QString MusikiloAdaptor::bitrate() const
{
    return _player->getBitrate();
}

QVariantMap MusikiloAdaptor::pluginControls() const
{
    return _player->getPluginControls();
}

void MusikiloAdaptor::ListFolder(const QString &path)
{
    _fileModel->getFilesList(path);
}

void MusikiloAdaptor::Search(const QString &query)
{
    _fileModel->search(query);
}

void MusikiloAdaptor::PlayPath(const QString &path)
{
    _playlistModel->playSong(path);
}

void MusikiloAdaptor::SetPluginControl(const QString &key, const QDBusVariant &value)
{
    QVariantMap controls = _player->getPluginControls();
    controls[key] = value.variant();
    _player->setPluginControls(controls);
}
