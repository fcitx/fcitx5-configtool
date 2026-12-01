/*
 * SPDX-FileCopyrightText: 2026 CSSlayer <wengxt@gmail.com>
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 *
 */
import QtQuick
import QtQuick.Shapes

Item {
    id: keyCap

    property var keyPoints: []
    property rect labelRect: Qt.rect(0, 0, 0, 0)
    property real cornerRadiusMm: 1.0
    property bool isModifier: false
    property bool pressed: false
    property string topLeft: ""
    property string topRight: ""
    property string bottomLeft: ""
    property string bottomRight: ""
    property string topLeftIcon: ""
    property string topRightIcon: ""
    property string bottomLeftIcon: ""
    property string bottomRightIcon: ""
    property real unitScale: 1.0

    required property SystemPalette keyPalette

    readonly property bool isPolygon: keyPoints && keyPoints.length >= 3
    readonly property color fillColor: pressed
        ? keyPalette.highlight
        : (isModifier ? keyPalette.button : keyPalette.base)
    readonly property color borderColor: pressed
        ? keyPalette.highlight
        : keyPalette.mid
    readonly property color primaryTextColor: pressed
        ? keyPalette.highlightedText
        : (isModifier ? keyPalette.buttonText : keyPalette.text)
    readonly property color secondaryTextColor: pressed
        ? keyPalette.highlightedText
        : Qt.alpha(primaryTextColor, 0.72)
    readonly property real cornerRadius: Math.max(1.5, cornerRadiusMm * unitScale)
    readonly property bool singleLabelMode: topLeft === "" && topLeftIcon === ""
        && topRight === "" && topRightIcon === ""
        && bottomRight === "" && bottomRightIcon === ""

    readonly property real labelBaseX: labelRect.width > 0 ? labelRect.x * unitScale : 0
    readonly property real labelBaseY: labelRect.height > 0 ? labelRect.y * unitScale : 0
    readonly property real labelBaseW: labelRect.width > 0 ? labelRect.width * unitScale : width
    readonly property real labelBaseH: labelRect.height > 0 ? labelRect.height * unitScale : height
    readonly property real padX: Math.max(1.5, Math.min(unitScale * 1.2, labelBaseW * 0.1))
    readonly property real padY: Math.max(1, Math.min(unitScale * 1.0, labelBaseH * 0.1))
    readonly property real colGap: Math.max(1, unitScale * 0.6)
    readonly property real singleFontPx: Math.max(6, Math.min(Math.round(unitScale * 4.4), Math.round(labelArea.height * 0.65)))
    readonly property real cornerFontPx: Math.max(6, Math.min(Math.round(unitScale * 4.0), Math.round(labelArea.height * 0.45)))

    component KeyIcon: Loader {
        id: iconLoader
        property string iconName: ""
        property color tintColor: "black"
        property real iconSize: 0

        active: visible && iconName !== "" && iconSize > 0
        width: iconSize
        height: iconSize

        sourceComponent: Image {
            anchors.fill: parent
            readonly property int bucketPx: Math.max(16, Math.ceil((iconLoader.iconSize * 2) / 16) * 16)
            source: iconLoader.iconName
                ? ("image://fcitx-keyicon/" + String(iconLoader.tintColor).replace("#", "") + "/" + iconLoader.iconName)
                : ""
            fillMode: Image.PreserveAspectFit
            smooth: true
            sourceSize.width: bucketPx
            sourceSize.height: bucketPx
        }
    }

    function roundedPolygonPath() {
        if (!keyPoints || keyPoints.length < 3 || unitScale <= 0) {
            return "";
        }
        const n = keyPoints.length;
        const s = unitScale;
        const parts = [];
        for (let i = 0; i < n; ++i) {
            const prev = (i + n - 1) % n;
            const next = (i + 1) % n;
            const px = keyPoints[i].x * s;
            const py = keyPoints[i].y * s;
            const d1x = keyPoints[prev].x * s - px;
            const d1y = keyPoints[prev].y * s - py;
            const d2x = keyPoints[next].x * s - px;
            const d2y = keyPoints[next].y * s - py;
            const len1 = Math.hypot(d1x, d1y);
            const len2 = Math.hypot(d2x, d2y);
            if (len1 <= 0 || len2 <= 0) {
                parts.push((i === 0 ? "M " : "L ") + px + " " + py);
                continue;
            }
            const r = Math.min(cornerRadius, len1 * 0.45, len2 * 0.45);
            const ax = px + (d1x / len1) * r;
            const ay = py + (d1y / len1) * r;
            const bx = px + (d2x / len2) * r;
            const by = py + (d2y / len2) * r;
            parts.push((i === 0 ? "M " : "L ") + ax + " " + ay);
            parts.push("Q " + px + " " + py + " " + bx + " " + by);
        }
        parts.push("Z");
        return parts.join(" ");
    }

    Rectangle {
        anchors.fill: parent
        visible: !keyCap.isPolygon
        radius: Math.min(keyCap.cornerRadius, width / 2, height / 2)
        color: keyCap.fillColor
        border.color: keyCap.borderColor
        border.width: 1
    }

    Loader {
        anchors.fill: parent
        active: keyCap.isPolygon && width > 0 && height > 0
        sourceComponent: Shape {
            antialiasing: true
            layer.enabled: true
            layer.samples: 4

            ShapePath {
                strokeWidth: 1
                strokeColor: keyCap.borderColor
                fillColor: keyCap.fillColor

                PathSvg {
                    path: keyCap.roundedPolygonPath()
                }
            }
        }
    }

    Item {
        id: labelArea
        clip: true
        x: keyCap.labelBaseX + keyCap.padX
        y: keyCap.labelBaseY + keyCap.padY
        width: Math.max(0, keyCap.labelBaseW - 2 * keyCap.padX)
        height: Math.max(0, keyCap.labelBaseH - 2 * keyCap.padY)

        readonly property bool topRowEmpty: keyCap.topLeft === "" && keyCap.topLeftIcon === ""
            && keyCap.topRight === "" && keyCap.topRightIcon === ""
        readonly property bool topRightEmpty: keyCap.topRight === "" && keyCap.topRightIcon === ""
        readonly property bool bottomRightEmpty: keyCap.bottomRight === "" && keyCap.bottomRightIcon === ""
        readonly property real halfWidth: Math.max(0, (width - keyCap.colGap) * 0.5)

        KeyIcon {
            anchors.centerIn: parent
            visible: keyCap.singleLabelMode && keyCap.bottomLeftIcon !== ""
            iconSize: Math.max(0, Math.min(Math.min(labelArea.width, labelArea.height) * 0.78, keyCap.unitScale * 8.5))
            iconName: keyCap.bottomLeftIcon
            tintColor: keyCap.primaryTextColor
        }

        Text {
            anchors.fill: parent
            visible: keyCap.singleLabelMode && keyCap.bottomLeftIcon === "" && keyCap.bottomLeft !== ""
            text: keyCap.bottomLeft
            color: keyCap.primaryTextColor
            horizontalAlignment: Text.AlignHCenter
            verticalAlignment: Text.AlignVCenter
            font.pixelSize: keyCap.singleFontPx
            fontSizeMode: Text.Fit
            minimumPixelSize: 6
            wrapMode: Text.WordWrap
            lineHeight: 0.92
            elide: Text.ElideRight
        }

        KeyIcon {
            visible: !keyCap.singleLabelMode && keyCap.topLeftIcon !== ""
            x: 0
            y: 0
            readonly property real slotW: labelArea.topRightEmpty ? labelArea.width : labelArea.halfWidth
            readonly property real slotH: labelArea.height * 0.5
            iconSize: Math.max(0, Math.min(Math.min(slotW, slotH) * 0.9, keyCap.unitScale * 5.2))
            iconName: keyCap.topLeftIcon
            tintColor: keyCap.primaryTextColor
        }

        Text {
            visible: !keyCap.singleLabelMode && keyCap.topLeftIcon === "" && keyCap.topLeft !== ""
            x: 0
            y: 0
            width: labelArea.topRightEmpty ? labelArea.width : labelArea.halfWidth
            height: labelArea.height * 0.5
            text: keyCap.topLeft
            color: keyCap.primaryTextColor
            horizontalAlignment: Text.AlignLeft
            verticalAlignment: Text.AlignTop
            font.pixelSize: keyCap.cornerFontPx
            fontSizeMode: Text.Fit
            minimumPixelSize: 6
            wrapMode: Text.NoWrap
            elide: Text.ElideRight
        }

        KeyIcon {
            visible: !keyCap.singleLabelMode && keyCap.topRightIcon !== ""
            readonly property real slotH: labelArea.height * 0.5
            iconSize: Math.max(0, Math.min(Math.min(labelArea.halfWidth, slotH) * 0.9, keyCap.unitScale * 5.2))
            x: labelArea.width - width
            y: 0
            iconName: keyCap.topRightIcon
            tintColor: keyCap.secondaryTextColor
        }

        Text {
            visible: !keyCap.singleLabelMode && keyCap.topRightIcon === "" && keyCap.topRight !== ""
            width: labelArea.halfWidth
            x: labelArea.width - width
            y: 0
            height: labelArea.height * 0.5
            text: keyCap.topRight
            color: keyCap.secondaryTextColor
            horizontalAlignment: Text.AlignRight
            verticalAlignment: Text.AlignTop
            font.pixelSize: keyCap.cornerFontPx
            fontSizeMode: Text.Fit
            minimumPixelSize: 6
            wrapMode: Text.NoWrap
            elide: Text.ElideRight
        }

        KeyIcon {
            visible: !keyCap.singleLabelMode && keyCap.bottomLeftIcon !== ""
            readonly property real slotW: labelArea.bottomRightEmpty ? labelArea.width : labelArea.halfWidth
            readonly property real slotH: labelArea.topRowEmpty ? labelArea.height : labelArea.height * 0.5
            iconSize: Math.max(0, Math.min(Math.min(slotW, slotH) * 0.9, keyCap.unitScale * 5.2))
            x: 0
            y: labelArea.height - height
            iconName: keyCap.bottomLeftIcon
            tintColor: keyCap.primaryTextColor
        }

        Text {
            visible: !keyCap.singleLabelMode && keyCap.bottomLeftIcon === "" && keyCap.bottomLeft !== ""
            x: 0
            y: labelArea.topRowEmpty ? 0 : labelArea.height * 0.5
            width: labelArea.bottomRightEmpty ? labelArea.width : labelArea.halfWidth
            height: labelArea.topRowEmpty ? labelArea.height : labelArea.height * 0.5
            text: keyCap.bottomLeft
            color: keyCap.primaryTextColor
            horizontalAlignment: Text.AlignLeft
            verticalAlignment: Text.AlignBottom
            font.pixelSize: keyCap.cornerFontPx
            fontSizeMode: Text.Fit
            minimumPixelSize: 6
            wrapMode: Text.NoWrap
            elide: Text.ElideRight
        }

        KeyIcon {
            visible: !keyCap.singleLabelMode && keyCap.bottomRightIcon !== ""
            readonly property real slotH: labelArea.topRightEmpty ? labelArea.height : labelArea.height * 0.5
            iconSize: Math.max(0, Math.min(Math.min(labelArea.halfWidth, slotH) * 0.9, keyCap.unitScale * 5.2))
            x: labelArea.width - width
            y: labelArea.height - height
            iconName: keyCap.bottomRightIcon
            tintColor: keyCap.secondaryTextColor
        }

        Text {
            visible: !keyCap.singleLabelMode && keyCap.bottomRightIcon === "" && keyCap.bottomRight !== ""
            width: labelArea.halfWidth
            x: labelArea.width - width
            y: labelArea.topRightEmpty ? 0 : labelArea.height * 0.5
            height: labelArea.topRightEmpty ? labelArea.height : labelArea.height * 0.5
            text: keyCap.bottomRight
            color: keyCap.secondaryTextColor
            horizontalAlignment: Text.AlignRight
            verticalAlignment: Text.AlignBottom
            font.pixelSize: keyCap.cornerFontPx
            fontSizeMode: Text.Fit
            minimumPixelSize: 6
            wrapMode: Text.NoWrap
            elide: Text.ElideRight
        }
    }
}
