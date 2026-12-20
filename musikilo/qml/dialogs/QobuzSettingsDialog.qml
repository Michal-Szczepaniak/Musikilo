/*
    Copyright (C) 2019 Michał Szczepaniak

    This file is part of Musikilo.

    Musikilo is free software: you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation, either version 3 of the License, or
    (at your option) any later version.

    Musikilo is distributed in the hope that it will be useful,
    but WITHOUT ANY WARRANTY; without even the implied warranty of
    MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
    GNU General Public License for more details.

    You should have received a copy of the GNU General Public License
    along with Musikilo. If not, see <http://www.gnu.org/licenses/>.
*/

import QtQuick 2.0
import Sailfish.Silica 1.0

Column {
    width: parent.width

    function setData(data) {
        appIdValue.text = data.appId;
        appSecretValue.text = data.appSecret;
        tokenValue.text = data.password;
        quality.currentIndex = data.quality;
    }

    function collectSettings() {
        return {
            plugin: "qobuz",
            appId: appIdValue.text,
            appSecret: appSecretValue.text,
            password: tokenValue.text,
            quality: quality.currentIndex
        }
    }

    TextField {
       id: appIdValue
       label: qsTr("App ID")
       labelVisible: true
       placeholderText: label
       width: parent.width
       inputMethodHints: Qt.ImhNoAutoUppercase | Qt.ImhNoPredictiveText
    }

    PasswordField {
       id: appSecretValue
       label: qsTr("App secret")
       labelVisible: true
       placeholderText: label
       width: parent.width
    }

    PasswordField {
       id: tokenValue
       label: qsTr("User token")
       labelVisible: true
       placeholderText: label
       width: parent.width
    }

    ComboBox {
        id: quality
        width: parent.width
        label: qsTr("Quality")

        menu: ContextMenu {
            MenuItem { text: qsTr("MP3 320 kbps") }
            MenuItem { text: qsTr("CD (16 bit, 44.1 kHz)") }
            MenuItem { text: qsTr("Hi-Res up to 96 kHz") }
            MenuItem { text: qsTr("Hi-Res up to 192 kHz") }
        }
    }
}
