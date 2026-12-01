/*
 * SPDX-FileCopyrightText: 2026 CSSlayer <wengxt@gmail.com>
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 *
 */
import QtQuick

FocusScope {
    id: root
    focus: true

    property var layoutModel: null
    property bool fillBackground: true
    property bool captureEscape: true

    readonly property real unitScale: {
        if (!layoutModel || layoutModel.geometryWidth <= 0 || layoutModel.geometryHeight <= 0) {
            return 1.0;
        }
        return Math.min(width / layoutModel.geometryWidth,
                        height / layoutModel.geometryHeight);
    }

    SystemPalette {
        id: sysPalette
        colorGroup: SystemPalette.Active
    }

    Rectangle {
        anchors.fill: parent
        visible: root.fillBackground
        color: sysPalette.window
    }

    TapHandler {
        onTapped: root.forceActiveFocus()
    }

    Keys.onPressed: (event) => {
        if (root.layoutModel) {
            root.layoutModel.setKeyPressed(event.nativeScanCode, true);
            if (event.key !== Qt.Key_Escape || root.captureEscape) {
                event.accepted = true;
            }
        }
    }

    Keys.onReleased: (event) => {
        if (root.layoutModel) {
            root.layoutModel.setKeyPressed(event.nativeScanCode, false);
            if (event.key !== Qt.Key_Escape || root.captureEscape) {
                event.accepted = true;
            }
        }
    }

    onActiveFocusChanged: {
        if (!activeFocus && root.layoutModel) {
            root.layoutModel.releaseAllKeys();
        }
    }

    Item {
        id: board
        width: root.layoutModel ? root.layoutModel.geometryWidth * root.unitScale : 0
        height: root.layoutModel ? root.layoutModel.geometryHeight * root.unitScale : 0
        anchors.centerIn: parent

        Repeater {
            model: root.layoutModel
            delegate: Item {
                id: keyDelegate

                required property double keyX
                required property double keyY
                required property double keyWidth
                required property double keyHeight
                required property double cornerRadius
                required property double keyAngle
                required property var keyPoints
                required property rect labelRect
                required property bool isModifier
                required property bool pressed
                required property string topLeft
                required property string topRight
                required property string bottomLeft
                required property string bottomRight
                required property string topLeftIcon
                required property string topRightIcon
                required property string bottomLeftIcon
                required property string bottomRightIcon

                x: keyX * root.unitScale
                y: keyY * root.unitScale
                width: keyWidth * root.unitScale
                height: keyHeight * root.unitScale
                rotation: keyAngle
                transformOrigin: Item.TopLeft

                KeyCap {
                    anchors.fill: parent
                    keyPalette: sysPalette
                    keyPoints: keyDelegate.keyPoints
                    labelRect: keyDelegate.labelRect
                    cornerRadiusMm: keyDelegate.cornerRadius
                    isModifier: keyDelegate.isModifier
                    pressed: keyDelegate.pressed
                    topLeft: keyDelegate.topLeft
                    topRight: keyDelegate.topRight
                    bottomLeft: keyDelegate.bottomLeft
                    bottomRight: keyDelegate.bottomRight
                    topLeftIcon: keyDelegate.topLeftIcon
                    topRightIcon: keyDelegate.topRightIcon
                    bottomLeftIcon: keyDelegate.bottomLeftIcon
                    bottomRightIcon: keyDelegate.bottomRightIcon
                    unitScale: root.unitScale
                }
            }
        }
    }
}
