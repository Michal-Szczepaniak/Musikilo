#include "settingsmanager.h"
#include <QDebug>
#include <src/plugins/file/fileplugin.h>
#include <src/plugins/http/httpplugin.h>
#include <src/plugins/kodi/kodiplugin.h>
#include <src/plugins/mpd/mpdplugin.h>
#include <src/plugins/qobuz/qobuzplugin.h>
#include <src/plugins/squeezebox/squeezeboxplugin.h>
#include <src/plugins/subsonic/subsonicplugin.h>
#include <src/plugins/tauon/tauonplugin.h>
#include <src/plugins/webdav/webdavplugin.h>

SettingsManager::SettingsManager(QObject *parent) : QObject(parent)
{
    _pluginList = _settings.value("plugins").toStringList();

    encryptSavedPasswords();
    createPlugins();
}

SettingsManager::~SettingsManager()
{
    for (PluginInterface* plugin : _plugins) {
        delete plugin;
    }

    _plugins.clear();
}

QStringList SettingsManager::getPlugins() const
{
    return _pluginList;
}

QVariantMap SettingsManager::getPluginSettings(QString pluginCode)
{
    bool passwordReadable;
    return loadPluginSettings(pluginCode, &passwordReadable);
}

QVariantMap SettingsManager::loadPluginSettings(QString pluginCode, bool *passwordReadable)
{
    QVariantMap settings = _settings.value("plugin-" + pluginCode).toMap();
    *passwordReadable = true;

    if (settings.contains("encryptedPassword")) {
        settings["password"] = _cipher.decrypt(settings.take("encryptedPassword").toString(), passwordReadable);
    }

    return settings;
}

bool SettingsManager::savePluginSettings(QString pluginCode, QVariantMap settings)
{
    QString password = settings.value("password").toString();

    if (!password.isEmpty()) {
        QString encrypted = _cipher.encrypt(password);
        if (encrypted.isEmpty()) {
            qWarning() << "Couldn't encrypt password for plugin:" << pluginCode;
            return false;
        }

        settings.remove("password");
        settings["encryptedPassword"] = encrypted;
    }

    _settings.setValue("plugin-" + pluginCode, settings);

    return true;
}

void SettingsManager::encryptSavedPasswords()
{
    for (const QString &pluginCode : _pluginList) {
        QVariantMap settings = _settings.value("plugin-" + pluginCode).toMap();
        if (!settings.value("password").toString().isEmpty()) {
            savePluginSettings(pluginCode, settings);
        }
    }
}

void SettingsManager::setPluginSettings(QString pluginCode, QVariantMap settings)
{
    if (!savePluginSettings(pluginCode, settings)) {
        settings["password"] = QString();
        savePluginSettings(pluginCode, settings);
    }

    bool newPlugin = false;
    if (!_pluginList.contains(pluginCode)) {
        _pluginList.append(pluginCode);
        newPlugin = true;
    }

    _settings.setValue("plugins", _pluginList);

    if (newPlugin) {
        createPlugin(pluginCode);
    } else {
        getPlugin(pluginCode)->updateConig(settings);
    }

    if (pluginCode == _currentPlugin) {
        emit currentPluginChanged();
    }

    emit pluginsChanged();
}

bool SettingsManager::hasPlugin(QString pluginCode)
{
    return _settings.contains("plugin-" + pluginCode);
}

void SettingsManager::testPlugin(QString pluginCode)
{
    auto plugin = getPlugin(pluginCode);
    if (plugin == nullptr) return;

    bool passwordReadable;
    loadPluginSettings(pluginCode, &passwordReadable);
    if (!passwordReadable) {
        emit testFailed(tr("The saved password was encrypted on another device, enter it again"));
        return;
    }

    plugin->testConfig();
}

void SettingsManager::removePlugin(QString pluginCode)
{
    PluginInterface* plugin = _plugins.take(pluginCode);

    if (_currentPlugin == pluginCode) {
        if (plugin != nullptr) plugin->deactivate();
        _currentPlugin = "";
        emit currentPluginChanged();
    }

    delete plugin;

    _pluginList.removeAll(pluginCode);
    _settings.remove("plugin-" + pluginCode);
    _settings.setValue("plugins", _pluginList);

    emit pluginsChanged();
}

QString SettingsManager::getCurrentPluginName()
{
    return _currentPlugin;
}

QString SettingsManager::getCurrentPluginType()
{
    if (!hasPlugin(_currentPlugin)) return QString();

    return getPluginSettings(_currentPlugin)["plugin"].toString();
}

void SettingsManager::setCurrentPlugin(QString pluginCode)
{
    if (!_plugins.contains(pluginCode)) return;
    if (_currentPlugin != "") {
        getPlugin(_currentPlugin)->deactivate();
    }

    _currentPlugin = pluginCode;

    getPlugin(_currentPlugin)->activate();

    emit currentPluginChanged();
}

PluginInterface *SettingsManager::getCurrentPlugin()
{
    return getPlugin(_currentPlugin);
}

void SettingsManager::createPlugins()
{
    for (QString pluginCode : _pluginList) {
        createPlugin(pluginCode);
    }

    emit currentPluginChanged();
}

void SettingsManager::createPlugin(QString code)
{
    QVariantMap settings = getPluginSettings(code);
    if (settings.empty()) {
        qWarning() << "Empty pluin settings for plugin: " << code;
        return;
    }

    auto type = settings.value("plugin").toString();
    PluginInterface* plugin = nullptr;
    if (type == "nextcloud") {
        plugin = new WebDavPlugin;
    } else if (type == "spotify") {

    } else if (type == "squeezebox") {
        plugin = new SqueezeBoxPlugin;
    } else if (type == "mpd") {
        plugin = new MPDPlugin;
    } else if (type == "tauon") {
        plugin = new TauonPlugin;
    } else if (type == "kodi") {
        plugin = new KodiPlugin;
    } else if (type == "subsonic") {
        plugin = new SubsonicPlugin;
    } else if (type == "qobuz") {
        plugin = new QobuzPlugin;
    } else if (type == "file") {
        plugin = new FilePlugin;
    } else if (type == "http") {
        plugin = new HttpPlugin;
    }

    if (plugin == nullptr) {
        return;
    }

    connect(plugin, &PluginInterface::testSucceeded, this, &SettingsManager::testSucceeded);
    connect(plugin, &PluginInterface::testFailed, this, &SettingsManager::testFailed);
    connect(plugin, &PluginInterface::pluginReady, this, &SettingsManager::pluginReady);

    plugin->initialize(settings);

    _plugins[code] = plugin;
}

PluginInterface *SettingsManager::getPlugin(QString code)
{
    if (!_plugins.contains(code)) return nullptr;

    return _plugins[code];
}
