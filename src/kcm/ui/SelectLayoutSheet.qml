/*
 * SPDX-FileCopyrightText: 2020~2026 CSSlayer <wengxt@gmail.com>
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 *
 */
import QtQuick
import QtQuick.Layouts
import QtQuick.Controls
import org.kde.kirigami as Kirigami
import org.fcitx.fcitx5.layout

Kirigami.OverlaySheet {
    id: selectLayoutSheet
    property string im: ""

    function selectLayout(title, im, layout) {
        heading.text = title;
        languageComboBox.currentIndex = 0;
        selectLayoutSheet.im = im;
        var layoutIndex = kcm.layoutProvider.layoutIndex(layout);
        layoutComboBox.currentIndex = layoutIndex;
        var variantIndex = kcm.layoutProvider.variantIndex(layout);
        variantComboBox.currentIndex = variantIndex;
        open();
    }

    function updatePreview() {
        if (!previewLoader.item) {
            return;
        }
        var previewModel = previewLoader.item.model;
        if (layoutComboBox.currentIndex < 0 || variantComboBox.currentIndex < 0) {
            previewModel.setKeyboardLayout("", "");
            return;
        }
        var layoutString = kcm.layoutProvider.layout(layoutComboBox.currentIndex, variantComboBox.currentIndex);
        if (layoutString.length === 0) {
            previewModel.setKeyboardLayout("", "");
            return;
        }
        var dashPos = layoutString.indexOf("-");
        var layoutName = dashPos >= 0 ? layoutString.slice(0, dashPos) : layoutString;
        var variantName = dashPos >= 0 ? layoutString.slice(dashPos + 1) : "";
        previewModel.setKeyboardLayout(layoutName, variantName);
    }

    onOpened: updatePreview()

    ColumnLayout {
        Layout.preferredWidth: Kirigami.Units.gridUnit * 48
        spacing: Kirigami.Units.largeSpacing

        Kirigami.FormLayout {
            Layout.fillWidth: true

            ComboBox {
                id: languageComboBox
                Kirigami.FormData.label: i18n("Language:")
                implicitWidth: Kirigami.Units.gridUnit * 15
                model: kcm.layoutProvider.languageModel
                textRole: "name"

                onCurrentIndexChanged: {
                    kcm.layoutProvider.layoutModel.language = model.language(currentIndex);
                    layoutComboBox.currentIndex = 0;
                    kcm.layoutProvider.setVariantInfo(kcm.layoutProvider.layoutModel.layoutInfo(layoutComboBox.currentIndex));
                    variantComboBox.currentIndex = 0;
                    selectLayoutSheet.updatePreview();
                }
            }
            ComboBox {
                id: layoutComboBox
                Kirigami.FormData.label: i18n("Layout:")
                implicitWidth: Kirigami.Units.gridUnit * 15
                model: kcm.layoutProvider.layoutModel
                textRole: "name"

                onCurrentIndexChanged: {
                    if (currentIndex < 0) {
                        selectLayoutSheet.updatePreview();
                        return;
                    }
                    kcm.layoutProvider.setVariantInfo(model.layoutInfo(currentIndex));
                    variantComboBox.currentIndex = 0;
                    selectLayoutSheet.updatePreview();
                }
            }
            ComboBox {
                id: variantComboBox
                Kirigami.FormData.label: i18n("Variant:")
                implicitWidth: Kirigami.Units.gridUnit * 15
                model: kcm.layoutProvider.variantModel
                textRole: "name"

                onCurrentIndexChanged: selectLayoutSheet.updatePreview()
            }
        }

        Loader {
            id: previewLoader
            active: selectLayoutSheet.opened
            visible: item !== null
                && item.model.layout.length > 0
                && item.model.valid
            Layout.fillWidth: true
            onLoaded: selectLayoutSheet.updatePreview()

            sourceComponent: ColumnLayout {
                readonly property KeyboardLayoutModel model: previewModel
                spacing: Kirigami.Units.smallSpacing

                Rectangle {
                    id: previewFrame
                    Layout.fillWidth: true
                    Layout.minimumHeight: Kirigami.Units.gridUnit * 12
                    Layout.preferredHeight: {
                        if (previewModel.geometryWidth <= 0 || previewModel.geometryHeight <= 0) {
                            return Kirigami.Units.gridUnit * 14;
                        }
                        return Math.max(Kirigami.Units.gridUnit * 12,
                                        Math.round(width * previewModel.geometryHeight / previewModel.geometryWidth));
                    }
                    radius: Kirigami.Units.cornerRadius
                    color: Kirigami.Theme.backgroundColor
                    border.width: keyboardView.activeFocus ? 2 : 1
                    border.color: keyboardView.activeFocus
                        ? Kirigami.Theme.highlightColor
                        : (previewHover.hovered
                            ? Kirigami.Theme.hoverColor
                            : Qt.alpha(Kirigami.Theme.textColor, 0.25))

                    HoverHandler {
                        id: previewHover
                        cursorShape: keyboardView.activeFocus ? Qt.ArrowCursor : Qt.PointingHandCursor
                    }

                    KeyboardLayoutView {
                        id: keyboardView
                        anchors.fill: parent
                        anchors.margins: Kirigami.Units.smallSpacing
                        layoutModel: previewModel
                        fillBackground: false
                        focus: false
                        activeFocusOnTab: false
                        captureEscape: true

                        KeyboardLayoutModel {
                            id: previewModel
                            model: kcm.keyboardModel()
                        }
                    }
                }

                Label {
                    Layout.fillWidth: true
                    horizontalAlignment: Text.AlignHCenter
                    wrapMode: Text.Wrap
                    font: Kirigami.Theme.smallFont
                    color: Kirigami.Theme.disabledTextColor
                    text: keyboardView.activeFocus
                        ? i18n("Press keys to test the layout.")
                        : i18n("Click the keyboard preview to test keys.")
                }
            }
        }
    }

    footer: RowLayout {
        Item {
            Layout.fillWidth: true
        }
        Button {
            text: i18n("Clear")
            visible: im !== ""

            onClicked: {
                kcm.imConfig.setLayout(im, "");
                selectLayoutSheet.close();
            }
        }
        Button {
            text: i18n("Ok")

            onClicked: {
                if (layoutComboBox.currentIndex >= 0 && variantComboBox.currentIndex >= 0) {
                    var layout = kcm.layoutProvider.layout(layoutComboBox.currentIndex, variantComboBox.currentIndex);
                    if (im.length === 0) {
                        kcm.imConfig.defaultLayout = layout;
                        if (kcm.imConfig.currentIMModel.count > 0 && "keyboard-%0".arg(layout) != kcm.imConfig.currentIMModel.imAt(0)) {
                            layoutNotMatchWarning.visible = false;
                            inputMethodNotMatchWarning.visible = true;
                        }
                    } else {
                        kcm.imConfig.setLayout(im, layout);
                    }
                    selectLayoutSheet.close();
                }
            }
        }
    }
    header: Kirigami.Heading {
        id: heading
    }
}
