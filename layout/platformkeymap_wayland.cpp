/*
 * SPDX-FileCopyrightText: 2026 CSSlayer <wengxt@gmail.com>
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 *
 */
#include "platformkeymap.h"
#include <QCoreApplication>
#include <QGuiApplication>
#include <QMetaObject>
#include <QtGui/qguiapplication_platform.h>
#include <algorithm>
#include <cstdint>
#include <cstring>
#include <memory>
#include <sys/mman.h>
#include <unistd.h>
#include <utility>
#include <vector>
#include <wayland-client-core.h>
#include <wayland-client-protocol.h>
#include <wayland-util.h>
#include <xkbcommon/xkbcommon.h>

namespace fcitx::kcm::detail {

namespace {

constexpr uint32_t kMaxSeatVersion = 11;

void releaseKeyboard(wl_keyboard *kbd) {
    if (!kbd) {
        return;
    }
    if (wl_keyboard_get_version(kbd) >= WL_KEYBOARD_RELEASE_SINCE_VERSION) {
        wl_keyboard_release(kbd);
    } else {
        wl_keyboard_destroy(kbd);
    }
}

void releaseSeat(wl_seat *seat) {
    if (!seat) {
        return;
    }
    if (wl_seat_get_version(seat) >= WL_SEAT_RELEASE_SINCE_VERSION) {
        wl_seat_release(seat);
    } else {
        wl_seat_destroy(seat);
    }
}

class WaylandKeymapWatcher final : public PlatformKeymapWatcher {
public:
    struct SeatEntry {
        WaylandKeymapWatcher *watcher = nullptr;
        uint32_t name = 0;
        wl_seat *seat = nullptr;
        wl_keyboard *keyboard = nullptr;
    };

    WaylandKeymapWatcher(const QGuiApplication *app, wl_display *display,
                         wl_registry *registry, struct xkb_context *context,
                         Callback callback)
        : display_(display), registry_(registry),
          context_(xkb_context_ref(context)), callback_(std::move(callback)) {
        wl_registry_add_listener(registry_, &kRegistryListener, this);
        wl_display_flush(display_);
        quitConn_ = QObject::connect(app, &QCoreApplication::aboutToQuit,
                                     [this]() { cleanup(); });
    }

    ~WaylandKeymapWatcher() override {
        QObject::disconnect(quitConn_);
        cleanup();
        xkb_context_unref(context_);
    }

private:
    void cleanup() {
        for (auto &entry : seats_) {
            releaseKeyboard(entry->keyboard);
            entry->keyboard = nullptr;
            releaseSeat(entry->seat);
            entry->seat = nullptr;
        }
        seats_.clear();
        if (registry_) {
            wl_registry_destroy(registry_);
            registry_ = nullptr;
        }
        if (display_) {
            wl_display_flush(display_);
            display_ = nullptr;
        }
    }

    static void onGlobal(void *data, struct wl_registry *registry,
                         uint32_t name, const char *interface,
                         uint32_t version) {
        auto *self = static_cast<WaylandKeymapWatcher *>(data);
        if (std::strcmp(interface, wl_seat_interface.name) != 0) {
            return;
        }
        const uint32_t interfaceVersion =
            wl_seat_interface.version > 0
                ? static_cast<uint32_t>(wl_seat_interface.version)
                : 1U;
        const uint32_t bindVersion =
            std::min({version, kMaxSeatVersion, interfaceVersion});
        auto *seat = static_cast<wl_seat *>(
            wl_registry_bind(registry, name, &wl_seat_interface, bindVersion));
        if (!seat) {
            return;
        }
        auto entry = std::make_unique<SeatEntry>();
        entry->watcher = self;
        entry->name = name;
        entry->seat = seat;
        wl_seat_add_listener(seat, &kSeatListener, entry.get());
        self->seats_.push_back(std::move(entry));
        if (self->display_) {
            wl_display_flush(self->display_);
        }
    }

    static void onGlobalRemove(void *data, struct wl_registry * /*registry*/,
                               uint32_t name) {
        auto *self = static_cast<WaylandKeymapWatcher *>(data);
        auto it = std::ranges::find_if(
            self->seats_, [name](const auto &e) { return e->name == name; });
        if (it != self->seats_.end()) {
            releaseKeyboard((*it)->keyboard);
            releaseSeat((*it)->seat);
            self->seats_.erase(it);
            if (self->display_) {
                wl_display_flush(self->display_);
            }
        }
    }

    static void onSeatCapabilities(void *data, struct wl_seat * /*seat*/,
                                   uint32_t caps) {
        auto *entry = static_cast<SeatEntry *>(data);
        const bool hasKeyboard = (caps & WL_SEAT_CAPABILITY_KEYBOARD) != 0;
        bool changed = false;
        if (hasKeyboard && !entry->keyboard) {
            entry->keyboard = wl_seat_get_keyboard(entry->seat);
            if (entry->keyboard) {
                wl_keyboard_add_listener(entry->keyboard, &kKeyboardListener,
                                         entry->watcher);
            }
            changed = true;
        } else if (!hasKeyboard && entry->keyboard) {
            releaseKeyboard(entry->keyboard);
            entry->keyboard = nullptr;
            changed = true;
        }
        if (changed && entry->watcher->display_) {
            wl_display_flush(entry->watcher->display_);
        }
    }

    static void onSeatName(void * /*data*/, struct wl_seat * /*seat*/,
                           const char * /*name*/) {}

    static void onKeymap(void *data, struct wl_keyboard * /*keyboard*/,
                         uint32_t format, int32_t fd, uint32_t size) {
        auto *self = static_cast<WaylandKeymapWatcher *>(data);
        ScopedXKBKeymap keymap;
        if (fd >= 0 && format == WL_KEYBOARD_KEYMAP_FORMAT_XKB_V1 && size > 0) {
            void *mapped = ::mmap(nullptr, size, PROT_READ, MAP_PRIVATE, fd, 0);
            if (mapped != MAP_FAILED) {
                const auto *buf = static_cast<const char *>(mapped);
                size_t len = size;
                while (len > 0 && buf[len - 1] == '\0') {
                    --len;
                }
                if (len > 0) {
                    keymap.reset(xkb_keymap_new_from_buffer(
                        self->context_, buf, len, XKB_KEYMAP_FORMAT_TEXT_V1,
                        XKB_KEYMAP_COMPILE_NO_FLAGS));
                }
                ::munmap(mapped, size);
            }
        }
        if (fd >= 0) {
            ::close(fd);
        }
        if (keymap && self->callback_) {
            self->callback_(std::move(keymap));
        }
    }

    static void onEnter(void * /*data*/, struct wl_keyboard * /*keyboard*/,
                        uint32_t /*serial*/, struct wl_surface * /*surface*/,
                        struct wl_array * /*keys*/) {}
    static void onLeave(void * /*data*/, struct wl_keyboard * /*keyboard*/,
                        uint32_t /*serial*/, struct wl_surface * /*surface*/) {}
    static void onKey(void * /*data*/, struct wl_keyboard * /*keyboard*/,
                      uint32_t /*serial*/, uint32_t /*time*/, uint32_t /*key*/,
                      uint32_t /*state*/) {}
    static void onModifiers(void * /*data*/, struct wl_keyboard * /*keyboard*/,
                            uint32_t /*serial*/, uint32_t /*modsDepressed*/,
                            uint32_t /*modsLatched*/, uint32_t /*modsLocked*/,
                            uint32_t /*group*/) {}
    static void onRepeatInfo(void * /*data*/, struct wl_keyboard * /*keyboard*/,
                             int32_t /*rate*/, int32_t /*delay*/) {}

    static constexpr struct wl_registry_listener kRegistryListener = {
        .global = onGlobal,
        .global_remove = onGlobalRemove,
    };

    static constexpr struct wl_seat_listener kSeatListener = {
        .capabilities = onSeatCapabilities,
        .name = onSeatName,
    };

    static constexpr struct wl_keyboard_listener kKeyboardListener = {
        .keymap = onKeymap,
        .enter = onEnter,
        .leave = onLeave,
        .key = onKey,
        .modifiers = onModifiers,
        .repeat_info = onRepeatInfo,
    };

    wl_display *display_ = nullptr;
    wl_registry *registry_ = nullptr;
    std::vector<std::unique_ptr<SeatEntry>> seats_;
    struct xkb_context *context_ = nullptr;
    Callback callback_;
    QMetaObject::Connection quitConn_;
};

} // namespace

std::unique_ptr<PlatformKeymapWatcher>
createWaylandKeymapWatcher(const QGuiApplication *app,
                           struct xkb_context *context,
                           const PlatformKeymapWatcher::Callback &callback) {
    auto *waylandApp =
        app->nativeInterface<QNativeInterface::QWaylandApplication>();
    if (!waylandApp) {
        return {};
    }
    wl_display *display = waylandApp->display();
    if (!display) {
        return {};
    }
    wl_registry *registry = wl_display_get_registry(display);
    if (!registry) {
        return {};
    }
    return std::make_unique<WaylandKeymapWatcher>(app, display, registry,
                                                  context, callback);
}

} // namespace fcitx::kcm::detail
