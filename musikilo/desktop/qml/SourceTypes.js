.pragma library

var connectionType = { key: "connectionType", label: qsTr("Connection type"), type: "choice", options: ["HTTP", "HTTPS"] }
var hostname = { key: "hostname", label: qsTr("Hostname"), type: "text" }
var username = { key: "username", label: qsTr("Username"), type: "text" }
var password = { key: "password", label: qsTr("Password"), type: "password" }

function port(placeholder) {
    return { key: "port", label: qsTr("Port"), type: "text", placeholder: placeholder }
}

var all = [
    {
        code: "file",
        name: qsTr("Local files"),
        iconName: "folder-music-symbolic",
        fields: [
            { key: "path", label: qsTr("Music directory"), type: "folder" }
        ]
    },
    {
        code: "http",
        name: qsTr("Internet radio"),
        iconSource: "qrc:/images/icon-m-http.svg",
        fields: [
            { key: "path", label: qsTr("Stream URL"), type: "text" }
        ]
    },
    {
        code: "nextcloud",
        name: qsTr("Nextcloud"),
        iconSource: "qrc:/images/icon-m-nextcloud.svg",
        fields: [
            connectionType,
            hostname,
            { key: "rootPath", label: qsTr("Root path"), type: "text" },
            username,
            password,
            port("")
        ]
    },
    {
        code: "squeezebox",
        name: qsTr("SqueezeBox"),
        iconSource: "qrc:/images/icon-m-squeezebox.svg",
        fields: [
            hostname,
            port("9000"),
            { key: "startplayer", label: qsTr("Also start a player (squeezelite) on this computer"), type: "switch" },
            { key: "playername", label: qsTr("Player name"), type: "text", placeholder: "squeezelite", visibleWhen: "startplayer" }
        ]
    },
    {
        code: "mpd",
        name: qsTr("MPD"),
        iconSource: "qrc:/images/icon-m-mpd.svg",
        fields: [
            hostname,
            port("6600"),
            password
        ]
    },
    {
        code: "tauon",
        name: qsTr("Tauon"),
        iconSource: "qrc:/images/icon-m-tauon.svg",
        fields: [
            hostname,
            port("7814")
        ]
    },
    {
        code: "kodi",
        name: qsTr("Kodi"),
        iconSource: "qrc:/images/icon-m-kodi.svg",
        fields: [
            hostname,
            port("8080")
        ]
    },
    {
        code: "subsonic",
        name: qsTr("Subsonic"),
        iconSource: "qrc:/images/icon-m-subsonic.svg",
        fields: [
            connectionType,
            hostname,
            { key: "path", label: qsTr("Path"), type: "text" },
            username,
            password,
            port("")
        ]
    },
    {
        code: "qobuz",
        name: qsTr("Qobuz"),
        iconSource: "qrc:/images/icon-m-qobuz.svg",
        fields: [
            { key: "appId", label: qsTr("App ID"), type: "text" },
            { key: "appSecret", label: qsTr("App secret"), type: "password" },
            { key: "password", label: qsTr("User token"), type: "password" },
            { key: "quality", label: qsTr("Quality"), type: "choice", options: [qsTr("MP3 320 kbps"), qsTr("CD (16 bit, 44.1 kHz)"), qsTr("Hi-Res up to 96 kHz"), qsTr("Hi-Res up to 192 kHz")] }
        ]
    }
]

function find(code) {
    return all.find(type => type.code === code)
}

function defaultValue(field) {
    switch (field.type) {
    case "choice":
        return 0
    case "switch":
        return false
    default:
        return ""
    }
}
