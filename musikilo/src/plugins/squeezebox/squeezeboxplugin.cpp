#include "squeezeboxplugin.h"

SqueezeBoxPlugin::SqueezeBoxPlugin(QObject *parent) : PluginInterface(parent), _manager(parent)
{
    _readyTimer.setInterval(10);
    _readyTimer.setSingleShot(true);
    connect(&_readyTimer, &QTimer::timeout, [&](){ emit pluginReady(); });

    connect(&_manager, &SqueezeBoxManager::gotVersion, [&](){
        if (_testPending) {
            emit testSucceeded();
            _testPending = false;

            return;
        }

        emit pluginReady();
    });

    connect(&_manager, &SqueezeBoxManager::errorOccured, [&](QString message){
        if (_testPending) {
            emit testFailed(message);
            _testPending = false;
        }

        _updateTimer.stop();
    });

    _updateTimer.setInterval(1000);
    connect(&_updateTimer, &QTimer::timeout, &_manager, &SqueezeBoxManager::update);
}

void SqueezeBoxPlugin::initialize(QVariantMap settings)
{
    updateConig(settings);

    _fileModel = std::make_unique<SqueezeBoxFileModel>(&_manager, this);
    _player = std::make_unique<SqueezeBoxPlayer>(&_manager, this);
    _playlistModel = std::make_unique<SqueezeBoxPlaylistModel>(&_manager, _player.get(), this);
    _player->setPreferredPlayerId(_startPlayer ? _squeezelite.playerId() : QString());
    connect(&_squeezelite, &SqueezeLiteProcess::errorOccured, _player.get(), &PlayerInterface::errorOccured);
}

void SqueezeBoxPlugin::updateConig(QVariantMap settings)
{
    QString host = settings.value("hostname").toString();
    int port = settings.value("port").toString().toInt();

    _manager.setConnectionSettings(host, port);

    _startPlayer = settings.value("startplayer").toBool();
    _squeezelite.setServer(host);
    _squeezelite.setPlayerName(settings.value("playername").toString());

    if (_player) _player->setPreferredPlayerId(_startPlayer ? _squeezelite.playerId() : QString());
    if (_squeezelite.isRunning()) {
        // arguments are fixed at launch: restart with the new server/name (or stop if disabled)
        _squeezelite.stop();
        if (_startPlayer) _squeezelite.start();
    }
}

PlaylistModelInterface *SqueezeBoxPlugin::getPlaylistModel()
{
    return _playlistModel.get();
}

FileModelInterface *SqueezeBoxPlugin::getFileModel()
{
    return _fileModel.get();
}

PlayerInterface *SqueezeBoxPlugin::getPlayer()
{
    return _player.get();
}

void SqueezeBoxPlugin::testConfig()
{
    _testPending = true;

    _manager.getVersion();
}

void SqueezeBoxPlugin::activate()
{
    if (_startPlayer) _squeezelite.start();

    _manager.getVersion();
    _updateTimer.start();
}

void SqueezeBoxPlugin::deactivate()
{
    _updateTimer.stop();
    _squeezelite.stop();
}
