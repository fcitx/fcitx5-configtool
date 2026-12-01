/*
 * SPDX-FileCopyrightText: 2026 CSSlayer <wengxt@gmail.com>
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 *
 */
#include "layoutviewerapp.h"
#include "config.h"
#include "keyboardlayoutmodel.h"
#include "keyiconprovider.h"
#include "platformkeymap.h"
#include <QApplication>
#include <QByteArray>
#include <QCommandLineParser>
#include <QIcon>
#include <QQmlContext>
#include <QString>
#include <QUrl>
#include <algorithm>
#include <fcitx-utils/i18n.h>
#include <memory>
#include <utility>

namespace fcitx::kcm {

LayoutViewerApp::LayoutViewerApp(int &argc, char **argv)
    : QApplication(argc, argv),
      settings_(QStringLiteral("fcitx"), QStringLiteral("kbd-layout-viewer")) {
    setOrganizationName(QStringLiteral("fcitx"));
    setOrganizationDomain(QStringLiteral("fcitx.org"));
    setApplicationName(QStringLiteral("kbd-layout-viewer"));
    setApplicationVersion(QStringLiteral(PROJECT_VERSION));
    setWindowIcon(QIcon::fromTheme(QStringLiteral("input-keyboard")));
}

LayoutViewerApp::~LayoutViewerApp() = default;

bool LayoutViewerApp::init() {
    QCommandLineParser parser;
    parser.setApplicationDescription(_("A general keyboard layout viewer"));
    parser.addHelpOption();
    parser.addOptions({
        {{"g", "group"}, _("Keyboard layout <group> (0-3)"), _("group")},
        {{"l", "layout"}, _("Keyboard <layout>"), _("layout")},
        {{"v", "variant"}, _("Keyboard layout <variant>"), _("variant")},
        {{"m", "model"}, _("Keyboard <model>"), _("model")},
    });

    parser.process(*this);

    KeyboardLayoutModel::InitOptions initOpts;
    if (parser.isSet(QStringLiteral("model"))) {
        initOpts.model = parser.value(QStringLiteral("model"));
    } else {
        initOpts.model = settings_.value(QStringLiteral("model")).toString();
    }
    if (parser.isSet(QStringLiteral("layout"))) {
        initOpts.layout = parser.value(QStringLiteral("layout"));
    }
    if (parser.isSet(QStringLiteral("variant"))) {
        initOpts.variant = parser.value(QStringLiteral("variant"));
    }
    if (parser.isSet(QStringLiteral("group"))) {
        initOpts.group =
            std::max(parser.value(QStringLiteral("group")).toInt(), 0);
    }

    model_ = std::make_unique<KeyboardLayoutModel>(initOpts);

    if (initOpts.layout.isEmpty() && initOpts.variant.isEmpty() &&
        initOpts.options.isEmpty()) {
        platformWatcher_ = createPlatformKeymapWatcher(
            this, model_->xkbContext(), [this](ScopedXKBKeymap keymap) {
                model_->setKeymap(std::move(keymap));
            });
    }

    connect(model_.get(), &KeyboardLayoutModel::modelChanged, this, [this]() {
        settings_.setValue(QStringLiteral("model"), model_->model());
    });

    ensureKeyIconProvider(&engine_);
    engine_.rootContext()->setContextProperty(QStringLiteral("app"), this);
    engine_.load(QUrl(QStringLiteral("qrc:/org/fcitx/layout/MainWindow.qml")));
    return !engine_.rootObjects().isEmpty();
}

QString LayoutViewerApp::i18n(const QString &text) const {
    if (text.isEmpty()) {
        return {};
    }
    const QByteArray utf8 = text.toUtf8();
    return QString::fromUtf8(_(utf8.constData()));
}

QString LayoutViewerApp::i18nc(const QString &context,
                               const QString &text) const {
    if (text.isEmpty()) {
        return {};
    }
    const QByteArray ctxUtf8 = context.toUtf8();
    const QByteArray textUtf8 = text.toUtf8();
    return QString::fromUtf8(C_(ctxUtf8.constData(), textUtf8.constData()));
}

} // namespace fcitx::kcm
