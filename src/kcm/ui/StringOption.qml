/*
 * SPDX-FileCopyrightText: 2020~2020 CSSlayer <wengxt@gmail.com>
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 *
 */
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import org.kde.kirigami as Kirigami
import "utils.js" as Utils

ColumnLayout {
    id: root
    property string typeName
    property string description
    property variant defaultValue
    property variant properties
    property string rawValue
    property alias hovered: textField.hovered
    property bool needsSave: textField.text !== rawValue

    function load(rawValue) {
        textField.text = rawValue;
    }
    function save() {
        rawValue = textField.text;
    }

    Component.onCompleted: {
        load(rawValue);
        save();
    }

    TextField {
        id: textField
        Layout.fillWidth: true
        validator: (root.properties && Utils.hasProperty(root.properties, "IsRegex") && root.properties.IsRegex === "True" && kcm) ? kcm.regexValidator : null
    }

    Kirigami.InlineMessage {
        Layout.fillWidth: true
        type: Kirigami.MessageType.Error
        text: i18n("Invalid regular expression")
        visible: !textField.acceptableInput
    }
}
