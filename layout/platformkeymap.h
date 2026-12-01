/*
 * SPDX-FileCopyrightText: 2026 CSSlayer <wengxt@gmail.com>
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 *
 */
#ifndef _LAYOUT_PLATFORMKEYMAP_H_
#define _LAYOUT_PLATFORMKEYMAP_H_

#include "keyboardlayoutmodel.h"
#include <functional>
#include <memory>
#include <xkbcommon/xkbcommon.h>

class QGuiApplication;

namespace fcitx::kcm {

class PlatformKeymapWatcher {
public:
    using Callback = std::function<void(ScopedXKBKeymap)>;
    virtual ~PlatformKeymapWatcher() = default;
};

std::unique_ptr<PlatformKeymapWatcher>
createPlatformKeymapWatcher(const QGuiApplication *app,
                            struct xkb_context *context,
                            const PlatformKeymapWatcher::Callback &callback);

namespace detail {

std::unique_ptr<PlatformKeymapWatcher>
createWaylandKeymapWatcher(const QGuiApplication *app,
                           struct xkb_context *context,
                           const PlatformKeymapWatcher::Callback &callback);
std::unique_ptr<PlatformKeymapWatcher>
createX11KeymapWatcher(const QGuiApplication *app, struct xkb_context *context,
                       const PlatformKeymapWatcher::Callback &callback);

} // namespace detail

} // namespace fcitx::kcm

#endif // _LAYOUT_PLATFORMKEYMAP_H_
