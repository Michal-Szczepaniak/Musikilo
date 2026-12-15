QT += widgets quick quickcontrols2

DEFINES += APP_VERSION=\\\"$$VERSION\\\"

SOURCES += \
    $$PWD/main.cpp \
    $$PWD/mpris.cpp

HEADERS += \
    $$PWD/mpris.h

RESOURCES += \
    $$PWD/desktop.qrc

TRANSLATIONS = $$files($$PWD/../translations/musikilo-*.ts)
CONFIG += lrelease embed_translations
QM_FILES_RESOURCE_PREFIX = /i18n

isEmpty(PREFIX): PREFIX = /usr

target.path = $$PREFIX/bin

desktopfile.files = $$PWD/musikilo.desktop
desktopfile.path = $$PREFIX/share/applications

icon.files = $$PWD/../icons/128x128/musikilo.png
icon.path = $$PREFIX/share/icons/hicolor/128x128/apps

INSTALLS += target desktopfile icon
