#include "qobuzplugin.h"

QobuzPlugin::QobuzPlugin(QObject *parent) : PluginInterface(parent)
{
    connect(&_manager, &QobuzManager::gotUser, [&](){
        if (_testPending) {
            emit testSucceeded();
            _testPending = false;
        }
    });

    connect(&_manager, &QobuzManager::errorOccured, [&](QString message){
        if (_testPending) {
            emit testFailed(message);
            _testPending = false;
        }
    });
}

void QobuzPlugin::initialize(QVariantMap settings)
{
    updateConig(settings);

    _fileModel = std::make_unique<QobuzFileModel>(&_manager, this);
    _player = std::make_unique<QobuzPlayer>(&_manager, this);
    _playlistModel = std::make_unique<QobuzPlaylistModel>(&_manager, _player.get(), this);
}

void QobuzPlugin::updateConig(QVariantMap settings)
{
    QString appId = settings.value("appId").toString().trimmed();
    QString appSecret = settings.value("appSecret").toString().trimmed();
    QString token = settings.value("password").toString().trimmed();
    int quality = settings.value("quality").toInt();

    _manager.setConnectionSettings(appId, appSecret, token, quality);
}

PlaylistModelInterface *QobuzPlugin::getPlaylistModel()
{
    return _playlistModel.get();
}

FileModelInterface *QobuzPlugin::getFileModel()
{
    return _fileModel.get();
}

PlayerInterface *QobuzPlugin::getPlayer()
{
    return _player.get();
}

void QobuzPlugin::testConfig()
{
    _testPending = true;

    _manager.getUser();
}

void QobuzPlugin::activate()
{
    _manager.getUser();
    QMetaObject::invokeMethod(this, "pluginReady", Qt::QueuedConnection);
}

void QobuzPlugin::deactivate()
{
}
