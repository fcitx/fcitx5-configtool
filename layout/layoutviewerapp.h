/*
 * SPDX-FileCopyrightText: 2026 CSSlayer <wengxt@gmail.com>
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 *
 */
#ifndef _LAYOUT_LAYOUTVIEWERAPP_H_
#define _LAYOUT_LAYOUTVIEWERAPP_H_

#include "keyboardlayoutmodel.h"
#include "platformkeymap.h"
#include <QApplication>
#include <QQmlApplicationEngine>
#include <QSettings>
#include <QString>
#include <memory>
#include <qtmetamacros.h>

namespace fcitx::kcm {

class LayoutViewerApp : public QApplication {
    Q_OBJECT
    Q_PROPERTY(fcitx::kcm::KeyboardLayoutModel *keyboardModel READ keyboardModel
                   CONSTANT)

public:
    LayoutViewerApp(int &argc, char **argv);
    ~LayoutViewerApp() override;

    bool init();

    KeyboardLayoutModel *keyboardModel() const { return model_.get(); }

    Q_INVOKABLE QString i18n(const QString &text) const;
    Q_INVOKABLE QString i18nc(const QString &context,
                              const QString &text) const;

private:
    QSettings settings_;
    std::unique_ptr<KeyboardLayoutModel> model_;
    std::unique_ptr<PlatformKeymapWatcher> platformWatcher_;
    QQmlApplicationEngine engine_;
};

} // namespace fcitx::kcm

#endif // _LAYOUT_LAYOUTVIEWERAPP_H_
