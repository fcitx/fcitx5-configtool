/*
 * SPDX-FileCopyrightText: 2026 CSSlayer <wengxt@gmail.com>
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 *
 * Offline tool to dump XKB geometry definitions into JSON files.
 * Build standalone (not part of the main CMake build):
 *   g++ -std=c++17 -O2 -fPIC layout/tools/dump_xkb_geometry.cpp \
 *       -o /tmp/dump_xkb_geometry \
 *       $(pkg-config --cflags --libs xkbfile x11 Qt6Core)
 *
 * Usage:
 *   /tmp/dump_xkb_geometry layout/geometries
 */

#include <QCommandLineParser>
#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QHash>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QProcess>
#include <QTemporaryFile>
#include <QTextStream>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <limits>
#include <vector>

#include <X11/XKBlib.h>
#include <X11/Xlib.h>
#include <X11/extensions/XKBfile.h>
#include <X11/extensions/XKBgeom.h>
#include <X11/extensions/XKMformat.h>

namespace {

constexpr double kMargin = 8.0;

double round2(double v) {
    double r = std::round(v * 100.0) / 100.0;
    return r == 0.0 ? 0.0 : r;
}

void rotatePoint(double originX, double originY, double x, double y,
                 int angleTenthsDeg, double &outX, double &outY) {
    if (angleTenthsDeg == 0) {
        outX = x;
        outY = y;
        return;
    }
    const double rad = M_PI * angleTenthsDeg / 1800.0;
    const double c = std::cos(rad);
    const double s = std::sin(rad);
    const double dx = x - originX;
    const double dy = y - originY;
    outX = originX + dx * c - dy * s;
    outY = originY + dx * s + dy * c;
}

int calcShapeOriginOffsetX(const XkbOutlineRec *outline) {
    int rv = 0;
    if (!outline || outline->num_points < 3) {
        return 0;
    }
    const XkbPointRec *point = outline->points;
    for (int i = outline->num_points; --i > 0;) {
        const int x1 = point->x;
        const int y1 = point++->y;
        const int x2 = point->x;
        const int y2 = point->y;
        if ((x1 == x2) && (y1 > y2) && (x1 > rv)) {
            rv = x1;
        }
    }
    return rv;
}

struct DumpedKey {
    QString name;
    double x = 0.0;
    double y = 0.0;
    double w = 0.0;
    double h = 0.0;
    double r = 1.0;
    double angle = 0.0;
    bool mod = false;
    std::vector<std::pair<double, double>> points;
    bool hasLabelRect = false;
    double labelX = 0.0;
    double labelY = 0.0;
    double labelW = 0.0;
    double labelH = 0.0;
};

struct GeometrySpec {
    const char *id;
    const char *includeExpr;
};

QString normalizeEvdevKeyName(const QString &name) {
    // Work around legacy xfree86 geometry key names missing from evdev
    // keycodes.
    if (name == QLatin1String("AE00")) {
        return QStringLiteral("TLDE");
    }
    if (name == QLatin1String("AD13")) {
        return QStringLiteral("BKSL");
    }
    if (name == QLatin1String("AB00")) {
        return QStringLiteral("LSGT");
    }
    if (name == QLatin1String("I6A")) {
        return QStringLiteral("I166");
    }
    if (name == QLatin1String("I69")) {
        return QStringLiteral("I167");
    }
    if (name == QLatin1String("I1F")) {
        return QStringLiteral("I156");
    }
    return name;
}

constexpr GeometrySpec kDefaultGeometries[] = {
    {"pc104", "pc(pc104)"},
    {"pc105", "pc(pc105)"},
    {"pc101", "pc(pc101)"},
    {"pc102", "pc(pc102)"},
    {"pc104alt", "pc(pc104alt)"},
    {"pc86", "pc(pc86)"},
    {"jp106", "pc(jp106)"},
    {"kr106", "pc(kr106)"},
    {"abnt2", "pc(abnt2)"},
    {"applealu_ansi", "macintosh(applealu_ansi)"},
    {"applealu_iso", "macintosh(applealu_iso)"},
    {"applealu_jis", "macintosh(applealu_jis)"},
    {"thinkpad", "thinkpad(intl)"},
    {"thinkpad60", "thinkpad(60)"},
    {"hhk", "hhk(win1)"},
    {"kinesis", "kinesis(model100)"},
    {"tm2030USB", "typematrix(tm2030USB)"},
    {"microsoft", "microsoft(natural)"},
};

bool dumpGeometry(const GeometrySpec &spec, const QString &outDir) {
    QTemporaryFile xkmFile;
    if (!xkmFile.open()) {
        qWarning("Failed to create temp file for %s", spec.id);
        return false;
    }
    const QString xkmPath = xkmFile.fileName();
    xkmFile.close();

    const QString keymapText =
        QStringLiteral("xkb_keymap {\n"
                       "    xkb_keycodes { include \"evdev\" };\n"
                       "    xkb_geometry { include \"%1\" };\n"
                       "};\n")
            .arg(QLatin1String(spec.includeExpr));

    QProcess proc;
    proc.start(QStringLiteral("xkbcomp"),
               {QStringLiteral("-xkm"), QStringLiteral("-"), xkmPath});
    if (!proc.waitForStarted()) {
        qWarning("Failed to start xkbcomp for %s", spec.id);
        return false;
    }
    proc.write(keymapText.toUtf8());
    proc.closeWriteChannel();
    if (!proc.waitForFinished(10000) || proc.exitCode() != 0) {
        qWarning("xkbcomp failed for %s: %s", spec.id,
                 proc.readAllStandardError().constData());
        return false;
    }

    FILE *fp = std::fopen(xkmPath.toLocal8Bit().constData(), "rb");
    if (!fp) {
        qWarning("Failed to open %s", qPrintable(xkmPath));
        return false;
    }

    XkbFileInfo result{};
    const unsigned missing = XkmReadFile(
        fp, XkmGeometryMask, XkmGeometryMask | XkmKeyNamesMask, &result);
    std::fclose(fp);

    if ((missing & XkmGeometryMask) || !result.xkb || !result.xkb->geom) {
        qWarning("XkmReadFile missing geometry for %s (missing=0x%x)", spec.id,
                 missing);
        if (result.xkb) {
            XkbFreeKeyboard(result.xkb, XkbAllComponentsMask, True);
        }
        return false;
    }

    XkbGeometryPtr geom = result.xkb->geom;

    QHash<int, int> colorCounts;
    for (int i = 0; i < geom->num_sections; ++i) {
        const XkbSectionRec *section = &geom->sections[i];
        for (int j = 0; j < section->num_rows; ++j) {
            const XkbRowRec *row = &section->rows[j];
            for (int k = 0; k < row->num_keys; ++k) {
                colorCounts[row->keys[k].color_ndx] += 1;
            }
        }
    }
    int majorityColor = 0;
    int bestCount = -1;
    for (auto it = colorCounts.constBegin(); it != colorCounts.constEnd();
         ++it) {
        if (it.value() > bestCount) {
            bestCount = it.value();
            majorityColor = it.key();
        }
    }

    std::vector<DumpedKey> keys;
    double minX = std::numeric_limits<double>::infinity();
    double minY = std::numeric_limits<double>::infinity();
    double maxX = -std::numeric_limits<double>::infinity();
    double maxY = -std::numeric_limits<double>::infinity();

    auto updateBounds = [&](double rx, double ry, double rw, double rh,
                            int angleTenthsDeg) {
        const double corners[4][2] = {
            {rx, ry},
            {rx + rw, ry},
            {rx + rw, ry + rh},
            {rx, ry + rh},
        };
        for (const auto &c : corners) {
            double px = 0.0;
            double py = 0.0;
            rotatePoint(rx, ry, c[0], c[1], angleTenthsDeg, px, py);
            minX = std::min(minX, px);
            minY = std::min(minY, py);
            maxX = std::max(maxX, px);
            maxY = std::max(maxY, py);
        }
    };

    for (int i = 0; i < geom->num_sections; ++i) {
        const XkbSectionRec *section = &geom->sections[i];
        for (int j = 0; j < section->num_rows; ++j) {
            const XkbRowRec *row = &section->rows[j];
            int x = section->left + row->left;
            int y = section->top + row->top;

            for (int k = 0; k < row->num_keys; ++k) {
                const XkbKeyRec *xkbkey = &row->keys[k];
                const XkbShapeRec *shape = &geom->shapes[xkbkey->shape_ndx];
                const XkbOutlineRec *outline =
                    shape->primary ? shape->primary : shape->outlines;

                if (row->vertical) {
                    y += xkbkey->gap;
                } else {
                    x += xkbkey->gap;
                }

                if (outline && outline->num_points >= 1) {
                    DumpedKey dk;
                    char keyNameBuf[XkbKeyNameLength + 1] = {};
                    std::memcpy(keyNameBuf, xkbkey->name.name,
                                XkbKeyNameLength);
                    dk.name =
                        normalizeEvdevKeyName(QString::fromLatin1(keyNameBuf));
                    dk.r = round2(outline->corner_radius / 10.0);
                    dk.angle = round2(section->angle / 10.0);
                    dk.mod = (xkbkey->color_ndx != majorityColor);

                    double ox = 0.0;
                    double oy = 0.0;

                    if (outline->num_points == 1) {
                        rotatePoint(section->left, section->top, x, y,
                                    section->angle, ox, oy);
                        dk.x = ox / 10.0;
                        dk.y = oy / 10.0;
                        dk.w = outline->points[0].x / 10.0;
                        dk.h = outline->points[0].y / 10.0;
                    } else if (outline->num_points == 2) {
                        const int p0x = outline->points[0].x;
                        const int p0y = outline->points[0].y;
                        const int p1x = outline->points[1].x;
                        const int p1y = outline->points[1].y;
                        rotatePoint(section->left, section->top, x + p0x,
                                    y + p0y, section->angle, ox, oy);
                        dk.x = ox / 10.0;
                        dk.y = oy / 10.0;
                        dk.w = p1x / 10.0;
                        dk.h = p1y / 10.0;
                    } else {
                        int minPx = outline->points[0].x;
                        int minPy = outline->points[0].y;
                        int maxPx = outline->points[0].x;
                        int maxPy = outline->points[0].y;
                        for (int p = 1; p < outline->num_points; ++p) {
                            minPx = std::min<int>(minPx, outline->points[p].x);
                            minPy = std::min<int>(minPy, outline->points[p].y);
                            maxPx = std::max<int>(maxPx, outline->points[p].x);
                            maxPy = std::max<int>(maxPy, outline->points[p].y);
                        }
                        rotatePoint(section->left, section->top, x + minPx,
                                    y + minPy, section->angle, ox, oy);
                        dk.x = ox / 10.0;
                        dk.y = oy / 10.0;
                        dk.w = (maxPx - minPx) / 10.0;
                        dk.h = (maxPy - minPy) / 10.0;

                        dk.points.reserve(outline->num_points);
                        for (int p = 0; p < outline->num_points; ++p) {
                            dk.points.emplace_back(
                                round2((outline->points[p].x - minPx) / 10.0),
                                round2((outline->points[p].y - minPy) / 10.0));
                        }

                        double lx = 0.0;
                        double ly = 0.0;
                        double lw = dk.w;
                        double lh = dk.h;
                        if (shape->approx && shape->approx->num_points == 2) {
                            const int ax0 = shape->approx->points[0].x - minPx;
                            const int ay0 = shape->approx->points[0].y - minPy;
                            const int ax1 = shape->approx->points[1].x - minPx;
                            const int ay1 = shape->approx->points[1].y - minPy;
                            lx = std::max(0.0, ax0 / 10.0);
                            ly = std::max(0.0, ay0 / 10.0);
                            lw = std::min(dk.w - lx, (ax1 - ax0) / 10.0);
                            lh = std::min(dk.h - ly, (ay1 - ay0) / 10.0);
                        } else if (shape->approx &&
                                   shape->approx->num_points == 1) {
                            lx = std::max(0.0, -minPx / 10.0);
                            ly = std::max(0.0, -minPy / 10.0);
                            lw = std::min(dk.w - lx,
                                          shape->approx->points[0].x / 10.0);
                            lh = std::min(dk.h - ly,
                                          shape->approx->points[0].y / 10.0);
                        } else {
                            const int offX = calcShapeOriginOffsetX(outline);
                            lx = std::max(0.0, (offX - minPx) / 10.0);
                            ly = 0.0;
                            lw = std::max(0.0, dk.w - lx);
                            lh = dk.h;
                        }
                        if (lw > 0.0 && lh > 0.0) {
                            dk.hasLabelRect = true;
                            dk.labelX = round2(lx);
                            dk.labelY = round2(ly);
                            dk.labelW = round2(lw);
                            dk.labelH = round2(lh);
                        }
                    }

                    if (dk.w > 0.0 && dk.h > 0.0 && !dk.name.isEmpty()) {
                        updateBounds(dk.x, dk.y, dk.w, dk.h, section->angle);
                        keys.push_back(std::move(dk));
                    }
                }

                if (row->vertical) {
                    y += shape->bounds.y2;
                } else {
                    x += shape->bounds.x2;
                }
            }
        }
    }

    if (keys.empty()) {
        qWarning("No keys dumped for %s", spec.id);
        XkbFreeKeyboard(result.xkb, XkbAllComponentsMask, True);
        return false;
    }

    const double shiftX = kMargin - minX;
    const double shiftY = kMargin - minY;
    const double boardW = round2((maxX - minX) + 2.0 * kMargin);
    const double boardH = round2((maxY - minY) + 2.0 * kMargin);

    QJsonArray keyArray;
    for (const auto &dk : keys) {
        QJsonObject obj;
        obj.insert(QStringLiteral("name"), dk.name);
        obj.insert(QStringLiteral("x"), round2(dk.x + shiftX));
        obj.insert(QStringLiteral("y"), round2(dk.y + shiftY));
        obj.insert(QStringLiteral("w"), round2(dk.w));
        obj.insert(QStringLiteral("h"), round2(dk.h));
        if (dk.r != 1.0) {
            obj.insert(QStringLiteral("r"), dk.r);
        }
        if (dk.angle != 0.0) {
            obj.insert(QStringLiteral("angle"), dk.angle);
        }
        if (dk.mod) {
            obj.insert(QStringLiteral("mod"), true);
        }
        if (!dk.points.empty()) {
            QJsonArray pts;
            for (const auto &p : dk.points) {
                pts.append(QJsonArray{p.first, p.second});
            }
            obj.insert(QStringLiteral("points"), pts);
        }
        if (dk.hasLabelRect) {
            obj.insert(QStringLiteral("labelRect"),
                       QJsonArray{dk.labelX, dk.labelY, dk.labelW, dk.labelH});
        }
        keyArray.append(obj);
    }

    QString description = QString::fromLatin1(spec.id);
    if (geom->name != None) {
        if (char *atomName = XkbAtomGetString(nullptr, geom->name)) {
            description = QString::fromUtf8(atomName);
            XFree(atomName);
        }
    }
    for (int p = 0; p < geom->num_properties; ++p) {
        if (geom->properties[p].name &&
            std::strcmp(geom->properties[p].name, "description") == 0 &&
            geom->properties[p].value) {
            description = QString::fromUtf8(geom->properties[p].value);
            break;
        }
    }

    QJsonObject root;
    root.insert(QStringLiteral("id"), QString::fromLatin1(spec.id));
    root.insert(QStringLiteral("description"), description);
    root.insert(QStringLiteral("width"), boardW);
    root.insert(QStringLiteral("height"), boardH);
    root.insert(QStringLiteral("keys"), keyArray);

    XkbFreeKeyboard(result.xkb, XkbAllComponentsMask, True);

    const QString outPath = QDir(outDir).filePath(
        QStringLiteral("%1.json").arg(QLatin1String(spec.id)));
    QFile outFile(outPath);
    if (!outFile.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        qWarning("Failed to write %s", qPrintable(outPath));
        return false;
    }
    outFile.write(QJsonDocument(root).toJson(QJsonDocument::Indented));
    return true;
}

} // namespace

int main(int argc, char *argv[]) {
    QCoreApplication app(argc, argv);
    QCommandLineParser parser;
    parser.setApplicationDescription(
        QStringLiteral("Dump XKB geometry definitions to JSON"));
    parser.addHelpOption();
    parser.addPositionalArgument(QStringLiteral("outputDir"),
                                 QStringLiteral("Directory for JSON output"));
    parser.process(app);

    const QStringList args = parser.positionalArguments();
    if (args.size() != 1) {
        parser.showHelp(1);
    }

    const QString outDir = args.first();
    if (!QDir().mkpath(outDir)) {
        qWarning("Failed to create output directory %s", qPrintable(outDir));
        return 1;
    }

    XkbInitAtoms(nullptr);

    for (const auto &spec : kDefaultGeometries) {
        if (!dumpGeometry(spec, outDir)) {
            return 1;
        }
        QTextStream(stdout)
            << "Dumped " << spec.id << " (" << spec.includeExpr << ")\n";
    }
    return 0;
}
