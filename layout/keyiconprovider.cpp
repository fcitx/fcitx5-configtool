/*
 * SPDX-FileCopyrightText: 2026 CSSlayer <wengxt@gmail.com>
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 *
 */
#include "keyiconprovider.h"
#include <QChar>
#include <QColor>
#include <QIcon>
#include <QLatin1String>
#include <QPainter>
#include <QPixmap>
#include <QPoint>
#include <QPointF>
#include <QQmlEngine>
#include <QQuickImageProvider>
#include <QRectF>
#include <QSize>
#include <QString>
#include <Qt>
#include <algorithm>
#include <utility>
#include <xkbcommon/xkbcommon-keysyms.h>
#include <xkbcommon/xkbcommon.h>

namespace fcitx::kcm {

namespace {

struct KeySymIconEntry {
    xkb_keysym_t keysym;
    const char *iconName;
};

constexpr KeySymIconEntry kKeySymIconTable[] = {
    // Audio & media
    {
        .keysym = XKB_KEY_XF86AudioRaiseVolume,
        .iconName = "audio-volume-high-symbolic",
    },
    {
        .keysym = XKB_KEY_XF86AudioLowerVolume,
        .iconName = "audio-volume-low-symbolic",
    },
    {
        .keysym = XKB_KEY_XF86AudioMute,
        .iconName = "audio-volume-muted-symbolic",
    },
    {
        .keysym = XKB_KEY_XF86AudioMicMute,
        .iconName = "microphone-sensitivity-muted-symbolic",
    },
    {
        .keysym = XKB_KEY_XF86AudioPlay,
        .iconName = "media-playback-start-symbolic",
    },
    {
        .keysym = XKB_KEY_XF86AudioPause,
        .iconName = "media-playback-pause-symbolic",
    },
    {
        .keysym = XKB_KEY_XF86AudioStop,
        .iconName = "media-playback-stop-symbolic",
    },
    {
        .keysym = XKB_KEY_XF86AudioPrev,
        .iconName = "media-skip-backward-symbolic",
    },
    {
        .keysym = XKB_KEY_XF86AudioNext,
        .iconName = "media-skip-forward-symbolic",
    },
    {
        .keysym = XKB_KEY_XF86AudioRewind,
        .iconName = "media-seek-backward-symbolic",
    },
    {
        .keysym = XKB_KEY_XF86AudioForward,
        .iconName = "media-seek-forward-symbolic",
    },
    {.keysym = XKB_KEY_XF86AudioRecord, .iconName = "media-record-symbolic"},
    {.keysym = XKB_KEY_XF86Eject, .iconName = "media-eject-symbolic"},

    // System / hardware / productivity
    {.keysym = XKB_KEY_XF86Tools, .iconName = "preferences-system-symbolic"},
    {.keysym = XKB_KEY_XF86Search, .iconName = "system-search-symbolic"},
    {.keysym = XKB_KEY_XF86PowerOff, .iconName = "system-shutdown-symbolic"},
    {
        .keysym = XKB_KEY_XF86ScreenSaver,
        .iconName = "system-lock-screen-symbolic",
    },
    {.keysym = XKB_KEY_XF86Mail, .iconName = "mail-unread-symbolic"},
    {.keysym = XKB_KEY_XF86HomePage, .iconName = "go-home-symbolic"},
    {.keysym = XKB_KEY_XF86Refresh, .iconName = "view-refresh-symbolic"},
    {.keysym = XKB_KEY_XF86Reload, .iconName = "view-refresh-symbolic"},
    {.keysym = XKB_KEY_XF86Back, .iconName = "go-previous-symbolic"},
    {.keysym = XKB_KEY_XF86Forward, .iconName = "go-next-symbolic"},
    {
        .keysym = XKB_KEY_XF86TouchpadToggle,
        .iconName = "input-touchpad-symbolic",
    },
    {.keysym = XKB_KEY_XF86WLAN, .iconName = "network-wireless-symbolic"},
    {.keysym = XKB_KEY_XF86WebCam, .iconName = "camera-web-symbolic"},
    {.keysym = XKB_KEY_XF86Copy, .iconName = "edit-copy-symbolic"},
    {.keysym = XKB_KEY_XF86Cut, .iconName = "edit-cut-symbolic"},
    {.keysym = XKB_KEY_XF86Paste, .iconName = "edit-paste-symbolic"},
    {.keysym = XKB_KEY_Undo, .iconName = "edit-undo-symbolic"},
    {.keysym = XKB_KEY_Redo, .iconName = "edit-redo-symbolic"},

    // Arrows & common action keys
    {.keysym = XKB_KEY_Up, .iconName = "go-up-symbolic"},
    {.keysym = XKB_KEY_KP_Up, .iconName = "go-up-symbolic"},
    {.keysym = XKB_KEY_Down, .iconName = "go-down-symbolic"},
    {.keysym = XKB_KEY_KP_Down, .iconName = "go-down-symbolic"},
    {.keysym = XKB_KEY_Left, .iconName = "go-previous-symbolic"},
    {.keysym = XKB_KEY_KP_Left, .iconName = "go-previous-symbolic"},
    {.keysym = XKB_KEY_Right, .iconName = "go-next-symbolic"},
    {.keysym = XKB_KEY_KP_Right, .iconName = "go-next-symbolic"},
    {.keysym = XKB_KEY_BackSpace, .iconName = "edit-clear-symbolic"},
    {.keysym = XKB_KEY_Menu, .iconName = "open-menu-symbolic"},
};

} // namespace

QString iconNameForKeySym(xkb_keysym_t keysym) {
    for (const auto &entry : kKeySymIconTable) {
        if (entry.keysym != keysym) {
            continue;
        }
        const QString name = QString::fromLatin1(entry.iconName);
        if (QIcon::hasThemeIcon(name)) {
            return name;
        }
        break;
    }
    return {};
}

void ensureKeyIconProvider(QQmlEngine *engine) {
    if (engine && !engine->imageProvider(QStringLiteral("fcitx-keyicon"))) {
        engine->addImageProvider(QStringLiteral("fcitx-keyicon"),
                                 new KeyIconProvider());
    }
}

KeyIconProvider::KeyIconProvider()
    : QQuickImageProvider(QQuickImageProvider::Pixmap) {}

QPixmap KeyIconProvider::requestPixmap(const QString &id, QSize *size,
                                       const QSize &requestedSize) {
    const auto slash = id.indexOf(QLatin1Char('/'));
    QColor tintColor;
    QString iconName = id;
    if (slash > 0) {
        tintColor = QColor(QLatin1Char('#') + id.left(slash));
        iconName = id.mid(slash + 1);
    }

    const QIcon icon = QIcon::fromTheme(iconName);
    if (icon.isNull()) {
        return {};
    }

    QSize targetSize = requestedSize.isValid() && !requestedSize.isEmpty()
                           ? requestedSize
                           : QSize(24, 24);
    targetSize.setWidth(std::max(8, targetSize.width()));
    targetSize.setHeight(std::max(8, targetSize.height()));

    QPixmap pixmap = icon.pixmap(targetSize);
    if (pixmap.isNull()) {
        return {};
    }

    if (tintColor.isValid() && iconName.endsWith(QLatin1String("-symbolic"))) {
        QPixmap tinted(pixmap.size());
        tinted.setDevicePixelRatio(pixmap.devicePixelRatio());
        tinted.fill(Qt::transparent);
        QPainter painter(&tinted);
        painter.drawPixmap(QPoint(0, 0), pixmap);
        painter.setCompositionMode(QPainter::CompositionMode_SourceIn);
        painter.fillRect(QRectF(QPointF(0, 0), pixmap.deviceIndependentSize()),
                         tintColor);
        painter.end();
        pixmap = std::move(tinted);
    }

    if (size) {
        *size = pixmap.size();
    }
    return pixmap;
}

} // namespace fcitx::kcm
