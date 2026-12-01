/*
 * SPDX-FileCopyrightText: 2026 CSSlayer <wengxt@gmail.com>
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 *
 */
#include "platformkeymap.h"
#include <QtCore/qtconfigmacros.h>
#include <QtGui/qtguiglobal.h>
#include <memory>
#include <xkbcommon/xkbcommon.h>

namespace fcitx::kcm {

std::unique_ptr<PlatformKeymapWatcher>
createPlatformKeymapWatcher(const QGuiApplication *app,
                            struct xkb_context *context,
                            const PlatformKeymapWatcher::Callback &callback) {
    if (!app || !context || !callback) {
        return {};
    }
#if defined(QT_FEATURE_wayland) && QT_CONFIG(wayland)
    if (auto watcher =
            detail::createWaylandKeymapWatcher(app, context, callback)) {
        return watcher;
    }
#endif
#if defined(QT_FEATURE_xcb) && QT_CONFIG(xcb)
    if (auto watcher = detail::createX11KeymapWatcher(app, context, callback)) {
        return watcher;
    }
#endif
    return {};
}

} // namespace fcitx::kcm
