/*
 * SPDX-FileCopyrightText: 2026 CSSlayer <wengxt@gmail.com>
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 *
 */
#ifndef _LAYOUT_KEYBOARDGEOMETRY_H_
#define _LAYOUT_KEYBOARDGEOMETRY_H_

#include <QList>
#include <QPointF>
#include <QRectF>
#include <QString>
#include <vector>

namespace fcitx::kcm {

struct KeyGeometry {
    QString name;
    double x = 0.0;
    double y = 0.0;
    double width = 0.0;
    double height = 0.0;
    double cornerRadius = 1.0;
    double angle = 0.0;
    bool isModifier = false;
    QList<QPointF> points;
    QRectF labelRect;
};

struct KeyboardGeometry {
    QString id;
    QString description;
    double width = 0.0;
    double height = 0.0;
    std::vector<KeyGeometry> keys;
};

const std::vector<KeyboardGeometry> &availableGeometries();
const KeyboardGeometry &findGeometry(const QString &model);

} // namespace fcitx::kcm

#endif // _LAYOUT_KEYBOARDGEOMETRY_H_
