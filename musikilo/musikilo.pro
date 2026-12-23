TARGET = musikilo

QT += core network xml multimedia dbus qml

CONFIG += link_pkgconfig

SOURCES += \
    src/filemodel.cpp \
    src/filemodelinterface.cpp \
    src/player.cpp \
    src/playerinterface.cpp \
    src/playlistmodel.cpp \
    src/playlistmodelinterface.cpp \
    src/plugins/mpd/mpdfilemodel.cpp \
    src/plugins/mpd/mpdplayer.cpp \
    src/plugins/mpd/mpdplaylistmodel.cpp \
    src/plugins/mpd/mpdplugin.cpp \
    src/plugins/squeezebox/squeezeboxfilemodel.cpp \
    src/plugins/squeezebox/squeezeboxmanager.cpp \
    src/plugins/squeezebox/squeezeboxplayer.cpp \
    src/plugins/squeezebox/squeezeboxplaylistmodel.cpp \
    src/plugins/squeezebox/squeezeboxplugin.cpp \
    src/plugins/squeezebox/squeezeliteprocess.cpp \
    src/plugins/webdav/webdavfilemodel.cpp \
    src/plugins/webdav/webdavplayer.cpp \
    src/plugins/webdav/webdavplaylistmodel.cpp \
    src/plugins/webdav/webdavplugin.cpp \
    src/plugins/tauon/tauonfilemodel.cpp \
    src/plugins/tauon/tauonmanager.cpp \
    src/plugins/tauon/tauonplayer.cpp \
    src/plugins/tauon/tauonplaylistmodel.cpp \
    src/plugins/tauon/tauonplugin.cpp \
    src/plugins/kodi/kodifilemodel.cpp \
    src/plugins/kodi/kodimanager.cpp \
    src/plugins/kodi/kodiplayer.cpp \
    src/plugins/kodi/kodiplaylistmodel.cpp \
    src/plugins/kodi/kodiplugin.cpp \
    src/plugins/subsonic/subsonicfilemodel.cpp \
    src/plugins/subsonic/subsonicmanager.cpp \
    src/plugins/subsonic/subsonicplayer.cpp \
    src/plugins/subsonic/subsonicplaylistmodel.cpp \
    src/plugins/subsonic/subsonicplugin.cpp \
    src/plugins/qobuz/qobuzfilemodel.cpp \
    src/plugins/qobuz/qobuzmanager.cpp \
    src/plugins/qobuz/qobuzplayer.cpp \
    src/plugins/qobuz/qobuzplaylistmodel.cpp \
    src/plugins/qobuz/qobuzplugin.cpp \
    src/plugins/file/filefilemodel.cpp \
    src/plugins/file/fileplayer.cpp \
    src/plugins/file/fileplaylistmodel.cpp \
    src/plugins/file/fileplugin.cpp \
    src/plugins/http/httpfilemodel.cpp \
    src/plugins/http/httpplayer.cpp \
    src/plugins/http/httpplaylistmodel.cpp \
    src/plugins/http/httpplugin.cpp \
    src/albumartfetcher.cpp \
    src/audioplayer.cpp \
    src/mpris.cpp \
    src/passwordcipher.cpp \
    src/settingsmanager.cpp

HEADERS += \
    src/filemodel.h \
    src/filemodelinterface.h \
    src/player.h \
    src/playerinterface.h \
    src/playlistmodel.h \
    src/playlistmodelinterface.h \
    src/plugininterface.h \
    src/plugins/mpd/mpdfilemodel.h \
    src/plugins/mpd/mpdplayer.h \
    src/plugins/mpd/mpdplaylistmodel.h \
    src/plugins/mpd/mpdplugin.h \
    src/plugins/squeezebox/squeezeboxfilemodel.h \
    src/plugins/squeezebox/squeezeboxmanager.h \
    src/plugins/squeezebox/squeezeboxplayer.h \
    src/plugins/squeezebox/squeezeboxplaylistmodel.h \
    src/plugins/squeezebox/squeezeboxplugin.h \
    src/plugins/squeezebox/squeezeliteprocess.h \
    src/plugins/webdav/webdavfilemodel.h \
    src/plugins/webdav/webdavplayer.h \
    src/plugins/webdav/webdavplaylistmodel.h \
    src/plugins/webdav/webdavplugin.h \
    src/plugins/tauon/tauonfilemodel.h \
    src/plugins/tauon/tauonmanager.h \
    src/plugins/tauon/tauonplayer.h \
    src/plugins/tauon/tauonplaylistmodel.h \
    src/plugins/tauon/tauonplugin.h \
    src/plugins/kodi/kodifilemodel.h \
    src/plugins/kodi/kodimanager.h \
    src/plugins/kodi/kodiplayer.h \
    src/plugins/kodi/kodiplaylistmodel.h \
    src/plugins/kodi/kodiplugin.h \
    src/plugins/subsonic/subsonicfilemodel.h \
    src/plugins/subsonic/subsonicmanager.h \
    src/plugins/subsonic/subsonicplayer.h \
    src/plugins/subsonic/subsonicplaylistmodel.h \
    src/plugins/subsonic/subsonicplugin.h \
    src/plugins/qobuz/qobuzfilemodel.h \
    src/plugins/qobuz/qobuzmanager.h \
    src/plugins/qobuz/qobuzplayer.h \
    src/plugins/qobuz/qobuzplaylistmodel.h \
    src/plugins/qobuz/qobuzplugin.h \
    src/plugins/file/filefilemodel.h \
    src/plugins/file/fileplayer.h \
    src/plugins/file/fileplaylistmodel.h \
    src/plugins/file/fileplugin.h \
    src/plugins/http/httpfilemodel.h \
    src/plugins/http/httpplayer.h \
    src/plugins/http/httpplaylistmodel.h \
    src/plugins/http/httpplugin.h \
    src/albumartfetcher.h \
    src/audioplayer.h \
    src/mpris.h \
    src/passwordcipher.h \
    src/playbackstate.h \
    src/settingsmanager.h

RESOURCES += \
    qml/resources/resources.qrc

greaterThan(QT_MAJOR_VERSION, 5) {
    include(desktop/desktop.pri)

    SOURCES += \
        src/audioplayer_desktop.cpp \
        src/networkstream.cpp

    HEADERS += \
        src/networkstream.h
} else {
    CONFIG += sailfishapp

    SOURCES += \
        src/audioplayer_sfos.cpp \
        src/musikilo.cpp

    DISTFILES += \
        qml/Musikilo.qml \
        musikilo.desktop \
        qml/components/TabHeader.qml \
        qml/cover/CoverPage.qml \
        qml/pages/FilesList.qml \
        qml/pages/Main.qml \
        qml/pages/SongDetails.qml \
        qml/pages/Settings.qml \
        qml/pages/SongsList.qml \
        qml/pages/About.qml \
        qml/pages/NewPluginDialog.qml \
        qml/pages/EditPluginDialog.qml \
        qml/pages/plugins/MPDControls.qml \
        qml/pages/plugins/SqueezeBoxControls.qml \
        qml/pages/plugins/TauonControls.qml \
        qml/pages/plugins/KodiControls.qml \
        qml/pages/plugins/QobuzControls.qml \
        qml/pages/plugins/SubsonicControls.qml \
        qml/dialogs/NextcloudSettingsDialog.qml \
        qml/dialogs/MPDSettingsDialog.qml \
        qml/dialogs/SqueezeBoxSettingsDialog.qml \
        qml/dialogs/TauonSettingsDialog.qml \
        qml/dialogs/KodiSettingsDialog.qml \
        qml/dialogs/SubsonicSettingsDialog.qml \
        qml/dialogs/QobuzSettingsDialog.qml \
        qml/dialogs/FileSettingsDialog.qml \
        qml/dialogs/HttpSettingsDialog.qml \
        translations/*.ts

    SAILFISHAPP_ICONS = 86x86 108x108 128x128 172x172

    sailjailpermission.files = sailjail/Musikilo.permission sailjail/MusikiloSqueezelite.permission
    sailjailpermission.path = /etc/sailjail/permissions
    INSTALLS += sailjailpermission

    # to disable building translations every time, comment out the
    # following CONFIG line
    CONFIG += sailfishapp_i18n

    TRANSLATIONS += translations/musikilo-*.ts
}

# qwebdavlib
DEFINES += QWEBDAVITEM_EXTENDED_PROPERTIES
PRE_TARGETDEPS += $$OUT_PWD/../qwebdavlib/qwebdavlib/libqwebdav.a
INCLUDEPATH += ../qwebdavlib/qwebdavlib/
LIBS += -L$$OUT_PWD/../qwebdavlib/qwebdavlib/ -lqwebdav

# smpc
PRE_TARGETDEPS += $$OUT_PWD/../smpc/libsmpc.a
INCLUDEPATH += ../smpc/src
LIBS += -L$$OUT_PWD/../smpc/ -lsmpc
