#ifndef QOBUZPLUGIN_H
#define QOBUZPLUGIN_H

#include "qobuzfilemodel.h"
#include "qobuzmanager.h"
#include "qobuzplayer.h"
#include "qobuzplaylistmodel.h"

#include <QObject>
#include <QSettings>
#include <memory>

#include <src/plugininterface.h>

class QobuzPlugin : public PluginInterface
{
    Q_OBJECT
public:
    explicit QobuzPlugin(QObject *parent = nullptr);

    void initialize(QVariantMap settings);
    void updateConig(QVariantMap settings);
    PlaylistModelInterface* getPlaylistModel();
    FileModelInterface* getFileModel();
    PlayerInterface* getPlayer();
    void testConfig();

    void activate();
    void deactivate();

private:
    QobuzManager _manager;
    bool _testPending = false;
    std::unique_ptr<QobuzFileModel> _fileModel;
    std::unique_ptr<QobuzPlaylistModel> _playlistModel;
    std::unique_ptr<QobuzPlayer> _player;
};

#endif // QOBUZPLUGIN_H
