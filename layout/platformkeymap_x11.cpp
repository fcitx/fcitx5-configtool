/*
 * SPDX-FileCopyrightText: 2026 CSSlayer <wengxt@gmail.com>
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 *
 */
#include "platformkeymap.h"
#include <QGuiApplication>
#include <QtGui/qguiapplication_platform.h>
#include <cstdint>
#include <memory>
#include <utility>
#include <xcb/xcb.h>
#include <xkbcommon/xkbcommon-x11.h>
#include <xkbcommon/xkbcommon.h>

namespace fcitx::kcm::detail {

std::unique_ptr<PlatformKeymapWatcher>
createX11KeymapWatcher(const QGuiApplication *app, struct xkb_context *context,
                       const PlatformKeymapWatcher::Callback &callback) {
    auto *x11App = app->nativeInterface<QNativeInterface::QX11Application>();
    if (!x11App) {
        return {};
    }
    xcb_connection_t *conn = x11App->connection();
    if (!conn) {
        return {};
    }
    if (!xkb_x11_setup_xkb_extension(conn, XKB_X11_MIN_MAJOR_XKB_VERSION,
                                     XKB_X11_MIN_MINOR_XKB_VERSION,
                                     XKB_X11_SETUP_XKB_EXTENSION_NO_FLAGS,
                                     nullptr, nullptr, nullptr, nullptr)) {
        return {};
    }
    const int32_t deviceId = xkb_x11_get_core_keyboard_device_id(conn);
    if (deviceId == -1) {
        return {};
    }
    ScopedXKBKeymap keymap(xkb_x11_keymap_new_from_device(
        context, conn, deviceId, XKB_KEYMAP_COMPILE_NO_FLAGS));
    if (!keymap) {
        return {};
    }
    callback(std::move(keymap));
    return std::make_unique<PlatformKeymapWatcher>();
}

} // namespace fcitx::kcm::detail
