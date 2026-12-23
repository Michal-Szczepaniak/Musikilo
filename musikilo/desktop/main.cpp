#include <QApplication>
#include <QIcon>
#include <QLocale>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickWindow>
#include <QTranslator>
#include <cstdlib>
#include <ctime>

#include <src/albumartfetcher.h>
#include <src/filemodel.h>
#include <src/mpris.h>
#include <src/player.h>
#include <src/playlistmodel.h>
#include <src/settingsmanager.h>

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    app.setOrganizationName("musikilo");
    app.setApplicationName("musikilo");
    app.setApplicationDisplayName("Musikilo");
    app.setApplicationVersion(APP_VERSION);
    app.setDesktopFileName("musikilo");
    app.setWindowIcon(QIcon::fromTheme("musikilo", QIcon(":/desktop/musikilo.png")));

    QTranslator translator;
    if (translator.load(QLocale(), "musikilo", "-", ":/i18n"))
        app.installTranslator(&translator);

    std::srand(std::time(nullptr));

    SettingsManager settingsManager;
    FileModel fileModel(&settingsManager);
    Player player(&settingsManager);
    PlaylistModel playlistModel(&settingsManager, &player);
    Mpris mpris(&settingsManager, &fileModel, &player, &playlistModel);

    qmlRegisterType<AlbumArtFetcher>("com.verdanditeam.musikilo", 1, 0, "AlbumArtFetcher");

    QQmlApplicationEngine engine;
    engine.rootContext()->setContextProperty("settingsManager", &settingsManager);
    engine.rootContext()->setContextProperty("fileModel", &fileModel);
    engine.rootContext()->setContextProperty("playlistModel", &playlistModel);
    engine.rootContext()->setContextProperty("player", &player);
    engine.load(QUrl("qrc:/desktop/qml/Main.qml"));

    if (engine.rootObjects().isEmpty())
        return EXIT_FAILURE;

    auto window = qobject_cast<QQuickWindow*>(engine.rootObjects().first());
    QObject::connect(&mpris, &Mpris::raiseRequested, window, [window]() {
        window->show();
        window->raise();
        window->requestActivate();
    });

    return app.exec();
}
