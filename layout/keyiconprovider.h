/*
 * SPDX-FileCopyrightText: 2026 CSSlayer <wengxt@gmail.com>
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 *
 */
#ifndef _LAYOUT_KEYICONPROVIDER_H_
#define _LAYOUT_KEYICONPROVIDER_H_

#include <QPixmap>
#include <QQuickImageProvider>
#include <QSize>
#include <QString>
#include <xkbcommon/xkbcommon.h>

class QQmlEngine;

namespace fcitx::kcm {

QString iconNameForKeySym(xkb_keysym_t keysym);

void ensureKeyIconProvider(QQmlEngine *engine);

class KeyIconProvider : public QQuickImageProvider {
public:
    KeyIconProvider();

    QPixmap requestPixmap(const QString &id, QSize *size,
                          const QSize &requestedSize) override;
};

} // namespace fcitx::kcm

#endif // _LAYOUT_KEYICONPROVIDER_H_
