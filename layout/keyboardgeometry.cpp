/*
 * SPDX-FileCopyrightText: 2026 CSSlayer <wengxt@gmail.com>
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 *
 */
#include "keyboardgeometry.h"
#include <QDebug>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonParseError>
#include <QLatin1String>
#include <QPointF>
#include <QString>
#include <QtLogging>
#include <cstddef>
#include <utility>
#include <vector>

namespace fcitx::kcm {

namespace {

constexpr const char *kGeometryIds[] = {
    "pc104",        "pc105",        "pc101",     "pc102",      "pc104alt",
    "pc86",         "jp106",        "kr106",     "abnt2",      "applealu_ansi",
    "applealu_iso", "applealu_jis", "thinkpad",  "thinkpad60", "hhk",
    "kinesis",      "tm2030USB",    "microsoft",
};

KeyboardGeometry loadGeometryFromResource(const QString &id) {
    KeyboardGeometry geom;
    geom.id = id;

    const QString path =
        QStringLiteral(":/qt/qml/org/fcitx/fcitx5/layout/geometries/%1.json")
            .arg(id);
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        qWarning() << "Failed to open geometry resource:" << path;
        return geom;
    }

    QJsonParseError err;
    const QJsonDocument doc = QJsonDocument::fromJson(file.readAll(), &err);
    if (err.error != QJsonParseError::NoError || !doc.isObject()) {
        qWarning() << "Failed to parse geometry JSON" << path << ":"
                   << err.errorString();
        return geom;
    }

    const QJsonObject root = doc.object();
    geom.id = root.value(QStringLiteral("id")).toString(id);
    geom.description =
        root.value(QStringLiteral("description")).toString(geom.id);
    geom.width = root.value(QStringLiteral("width")).toDouble();
    geom.height = root.value(QStringLiteral("height")).toDouble();

    const QJsonArray keyArray = root.value(QStringLiteral("keys")).toArray();
    geom.keys.reserve(static_cast<size_t>(keyArray.size()));
    for (const auto &val : keyArray) {
        const QJsonObject obj = val.toObject();
        KeyGeometry key;
        key.name = obj.value(QStringLiteral("name")).toString();
        key.x = obj.value(QStringLiteral("x")).toDouble();
        key.y = obj.value(QStringLiteral("y")).toDouble();
        key.width = obj.value(QStringLiteral("w")).toDouble();
        key.height = obj.value(QStringLiteral("h")).toDouble();
        key.cornerRadius = obj.value(QStringLiteral("r")).toDouble(1.0);
        key.angle = obj.value(QStringLiteral("angle")).toDouble(0.0);
        key.isModifier = obj.value(QStringLiteral("mod")).toBool(false);

        const QJsonArray pts = obj.value(QStringLiteral("points")).toArray();
        key.points.reserve(pts.size());
        for (const auto &ptVal : pts) {
            const QJsonArray pt = ptVal.toArray();
            if (pt.size() == 2) {
                key.points.append(QPointF(pt[0].toDouble(), pt[1].toDouble()));
            }
        }

        const QJsonArray lr = obj.value(QStringLiteral("labelRect")).toArray();
        if (lr.size() == 4) {
            key.labelRect = QRectF(lr[0].toDouble(), lr[1].toDouble(),
                                   lr[2].toDouble(), lr[3].toDouble());
        } else {
            key.labelRect = QRectF(0.0, 0.0, key.width, key.height);
        }

        geom.keys.push_back(std::move(key));
    }
    return geom;
}

} // namespace

const std::vector<KeyboardGeometry> &availableGeometries() {
    static const std::vector<KeyboardGeometry> geometries = []() {
        std::vector<KeyboardGeometry> result;
        result.reserve(sizeof(kGeometryIds) / sizeof(kGeometryIds[0]));
        for (const char *id : kGeometryIds) {
            KeyboardGeometry geom =
                loadGeometryFromResource(QString::fromLatin1(id));
            if (!geom.keys.empty()) {
                result.push_back(std::move(geom));
            }
        }
        return result;
    }();
    return geometries;
}

const KeyboardGeometry &findGeometry(const QString &model) {
    QString target = model.trimmed().toLower();
    if (target == QLatin1String("thinkpadz60")) {
        target = QStringLiteral("thinkpad60");
    } else if (target.startsWith(QLatin1String("tm2030"))) {
        target = QStringLiteral("tm2030usb");
    } else if (target.startsWith(QLatin1String("microsoft"))) {
        target = QStringLiteral("microsoft");
    }

    const auto &geometries = availableGeometries();
    for (const auto &geom : geometries) {
        if (geom.id.compare(target, Qt::CaseInsensitive) == 0) {
            return geom;
        }
    }
    if (!geometries.empty()) {
        return geometries.front();
    }
    static const KeyboardGeometry emptyGeometry;
    return emptyGeometry;
}

} // namespace fcitx::kcm
