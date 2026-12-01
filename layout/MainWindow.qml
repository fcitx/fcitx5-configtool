/*
 * SPDX-FileCopyrightText: 2026 CSSlayer <wengxt@gmail.com>
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 *
 */
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import org.fcitx.fcitx5.layout

ApplicationWindow {
    id: root

    visible: true
    width: 960
    height: 380
    minimumWidth: 640
    minimumHeight: 280
    title: app.i18n("Keyboard Layout viewer")

    onActiveChanged: {
        if (!active && app.keyboardModel) {
            app.keyboardModel.releaseAllKeys();
        }
    }

    SystemPalette {
        id: sysPalette
        colorGroup: SystemPalette.Active
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 8
        spacing: 8

        RowLayout {
            Layout.fillWidth: true
            spacing: 8

            Label {
                text: {
                    if (!app.keyboardModel) {
                        return "";
                    }
                    if (app.keyboardModel.layoutName.length > 0) {
                        return app.keyboardModel.layoutName;
                    }
                    if (app.keyboardModel.layout.length > 0) {
                        if (app.keyboardModel.variant.length > 0) {
                            return app.keyboardModel.layout + " (" + app.keyboardModel.variant + ")";
                        }
                        return app.keyboardModel.layout;
                    }
                    return app.i18n("Group %1").arg(app.keyboardModel.group);
                }
                font.bold: true
            }

            Item {
                Layout.fillWidth: true
            }

            Label {
                text: app.i18n("Keyboard Model:")
            }

            ComboBox {
                id: modelComboBox
                implicitContentWidthPolicy: ComboBox.WidestText
                model: app.keyboardModel ? app.keyboardModel.availableModels : []
                textRole: "label"
                valueRole: "id"

                function syncCurrentIndex() {
                    if (!app.keyboardModel || !app.keyboardModel.availableModels) {
                        currentIndex = -1;
                        return;
                    }
                    const models = app.keyboardModel.availableModels;
                    const idx = models.findIndex(item => item.id === app.keyboardModel.model);
                    currentIndex = idx >= 0 ? idx : (models.length > 0 ? 0 : -1);
                }

                Component.onCompleted: syncCurrentIndex()

                Connections {
                    target: app.keyboardModel
                    function onModelChanged() {
                        modelComboBox.syncCurrentIndex();
                    }
                }

                onActivated: (idx) => {
                    if (app.keyboardModel && idx >= 0 && idx < app.keyboardModel.availableModels.length) {
                        app.keyboardModel.model = app.keyboardModel.availableModels[idx].id;
                    }
                    keyboardView.forceActiveFocus();
                }
            }
        }

        Rectangle {
            Layout.fillWidth: true
            Layout.fillHeight: true
            radius: 4
            color: "transparent"
            border.width: keyboardView.activeFocus ? 2 : 1
            border.color: keyboardView.activeFocus
                ? sysPalette.highlight
                : (previewHover.hovered
                    ? Qt.alpha(sysPalette.highlight, 0.5)
                    : sysPalette.mid)

            HoverHandler {
                id: previewHover
                cursorShape: keyboardView.activeFocus ? Qt.ArrowCursor : Qt.PointingHandCursor
            }

            KeyboardLayoutView {
                id: keyboardView
                anchors.fill: parent
                anchors.margins: 6
                layoutModel: app.keyboardModel
                fillBackground: false
                focus: true
            }
        }

        Label {
            Layout.fillWidth: true
            horizontalAlignment: Text.AlignHCenter
            wrapMode: Text.Wrap
            opacity: 0.7
            text: keyboardView.activeFocus
                ? app.i18n("Press keys to test the layout.")
                : app.i18n("Click the keyboard preview to test keys.")
        }
    }
}
