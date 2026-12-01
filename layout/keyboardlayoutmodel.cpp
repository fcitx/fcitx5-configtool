/*
 * SPDX-FileCopyrightText: 2026 CSSlayer <wengxt@gmail.com>
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 *
 */
#include "keyboardlayoutmodel.h"
#include "deadmapdata.h"
#include "keyboardgeometry.h"
#include "keyiconprovider.h"
#include <QAbstractListModel>
#include <QByteArray>
#include <QChar>
#include <QDebug>
#include <QHash>
#include <QLatin1String>
#include <QModelIndex>
#include <QObject>
#include <QPointF>
#include <QQmlContext>
#include <QQmlEngine>
#include <QString>
#include <QVariant>
#include <QtContainerFwd>
#include <QtLogging>
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <fcitx-utils/i18n.h>
#include <fcitx-utils/key.h>
#include <qtmetamacros.h>
#include <utility>
#include <xkbcommon/xkbcommon-keysyms.h>
#include <xkbcommon/xkbcommon-names.h>
#include <xkbcommon/xkbcommon.h>

namespace fcitx::kcm {

namespace {

xkb_mod_mask_t modMaskForName(struct xkb_keymap *keymap, const char *name) {
    const xkb_mod_index_t idx = xkb_keymap_mod_get_index(keymap, name);
    if (idx == XKB_MOD_INVALID || idx >= 32) {
        return 0;
    }
    return static_cast<xkb_mod_mask_t>(1U) << idx;
}

bool isLevelAllowed(struct xkb_keymap *keymap, xkb_keycode_t keycode,
                    xkb_layout_index_t layout, xkb_level_index_t level,
                    xkb_mod_mask_t allowedMask) {
    xkb_mod_mask_t masks[16];
    const size_t numMasks =
        xkb_keymap_key_get_mods_for_level(keymap, keycode, layout, level, masks,
                                          sizeof(masks) / sizeof(masks[0]));
    if (numMasks == 0) {
        return false;
    }
    if (level == 0) {
        return true;
    }
    for (size_t i = 0; i < numMasks; ++i) {
        if ((masks[i] & ~allowedMask) == 0) {
            return true;
        }
    }
    return false;
}

xkb_keysym_t mapKeypadNavKeysym(xkb_keysym_t keysym) {
    switch (keysym) {
    case XKB_KEY_KP_Enter:
        return XKB_KEY_Return;
    case XKB_KEY_KP_Home:
        return XKB_KEY_Home;
    case XKB_KEY_KP_Left:
        return XKB_KEY_Left;
    case XKB_KEY_KP_Up:
        return XKB_KEY_Up;
    case XKB_KEY_KP_Right:
        return XKB_KEY_Right;
    case XKB_KEY_KP_Down:
        return XKB_KEY_Down;
    case XKB_KEY_KP_Prior:
        return XKB_KEY_Prior;
    case XKB_KEY_KP_Next:
        return XKB_KEY_Next;
    case XKB_KEY_KP_End:
        return XKB_KEY_End;
    case XKB_KEY_KP_Begin:
        return XKB_KEY_Begin;
    case XKB_KEY_KP_Insert:
        return XKB_KEY_Insert;
    case XKB_KEY_KP_Delete:
        return XKB_KEY_Delete;
    default:
        return keysym;
    }
}

QString specialKeyLabel(xkb_keysym_t keysym) {
    switch (keysym) {
    case XKB_KEY_Control_L:
    case XKB_KEY_Control_R:
        return QString::fromUtf8(C_("Keycap label", "Ctrl"));
    case XKB_KEY_Shift_L:
    case XKB_KEY_Shift_R:
        return QString::fromUtf8(C_("Keycap label", "Shift"));
    case XKB_KEY_Alt_L:
    case XKB_KEY_Alt_R:
        return QString::fromUtf8(C_("Keycap label", "Alt"));
    case XKB_KEY_Super_L:
    case XKB_KEY_Super_R:
        return QString::fromUtf8(C_("Keycap label", "Super"));
    case XKB_KEY_Hyper_L:
    case XKB_KEY_Hyper_R:
        return QString::fromUtf8(C_("Keycap label", "Hyper"));
    case XKB_KEY_Meta_L:
    case XKB_KEY_Meta_R:
        return QString::fromUtf8(C_("Keycap label", "Meta"));
    case XKB_KEY_ISO_Level3_Shift:
        return QString::fromUtf8(C_("Keycap label", "AltGr"));
    case XKB_KEY_ISO_Level5_Shift:
        return QString::fromUtf8(C_("Keycap label", "Level 5"));
    case XKB_KEY_Multi_key:
        return QString::fromUtf8(C_("Keycap label", "Compose"));
    case XKB_KEY_Escape:
        return QString::fromUtf8(C_("Keycap label", "Esc"));
    default:
        return {};
    }
}

const QHash<xkb_keysym_t, char32_t> &deadKeyMap() {
    static const QHash<xkb_keysym_t, char32_t> map = []() {
        QHash<xkb_keysym_t, char32_t> result;
        for (const auto &entry : deadMapData) {
            result.insert(entry.dead, entry.nondead);
        }
        return result;
    }();
    return map;
}

} // namespace

KeyboardLayoutModel::KeyboardLayoutModel(QObject *parent)
    : KeyboardLayoutModel(InitOptions{}, parent) {}

KeyboardLayoutModel::KeyboardLayoutModel(const InitOptions &init,
                                         QObject *parent)
    : QAbstractListModel(parent),
      xkbContext_(xkb_context_new(XKB_CONTEXT_NO_FLAGS)), layout_(init.layout),
      variant_(init.variant), options_(init.options),
      group_(std::max(init.group, 0)) {
    model_ = findGeometry(init.model).id;
    reloadKeymap();
}

KeyboardLayoutModel::~KeyboardLayoutModel() = default;

void KeyboardLayoutModel::classBegin() {
    if (auto *context = QQmlEngine::contextForObject(this)) {
        ensureKeyIconProvider(context->engine());
    }
}

void KeyboardLayoutModel::componentComplete() {}

int KeyboardLayoutModel::rowCount(const QModelIndex &parent) const {
    if (parent.isValid()) {
        return 0;
    }
    return static_cast<int>(keys_.size());
}

QVariant KeyboardLayoutModel::data(const QModelIndex &index, int role) const {
    if (!index.isValid() || index.row() < 0 ||
        index.row() >= static_cast<int>(keys_.size())) {
        return {};
    }
    const auto &key = keys_[static_cast<size_t>(index.row())];
    switch (role) {
    case KeyNameRole:
        return key.keyName;
    case KeyCodeRole:
        return key.keyCode;
    case XRole:
        return key.x;
    case YRole:
        return key.y;
    case WidthRole:
        return key.width;
    case HeightRole:
        return key.height;
    case CornerRadiusRole:
        return key.cornerRadius;
    case AngleRole:
        return key.angle;
    case PointsRole:
        return key.points;
    case LabelRectRole:
        return key.labelRect;
    case IsModifierRole:
        return key.isModifier;
    case PressedRole:
        return key.pressed;
    case TopLeftRole:
        return key.topLeft.text;
    case TopRightRole:
        return key.topRight.text;
    case BottomLeftRole:
        return key.bottomLeft.text;
    case BottomRightRole:
        return key.bottomRight.text;
    case TopLeftIconRole:
        return key.topLeft.icon;
    case TopRightIconRole:
        return key.topRight.icon;
    case BottomLeftIconRole:
        return key.bottomLeft.icon;
    case BottomRightIconRole:
        return key.bottomRight.icon;
    default:
        return {};
    }
}

QHash<int, QByteArray> KeyboardLayoutModel::roleNames() const {
    return {
        {KeyNameRole, "keyName"},
        {KeyCodeRole, "keyCode"},
        {XRole, "keyX"},
        {YRole, "keyY"},
        {WidthRole, "keyWidth"},
        {HeightRole, "keyHeight"},
        {CornerRadiusRole, "cornerRadius"},
        {AngleRole, "keyAngle"},
        {PointsRole, "keyPoints"},
        {LabelRectRole, "labelRect"},
        {IsModifierRole, "isModifier"},
        {PressedRole, "pressed"},
        {TopLeftRole, "topLeft"},
        {TopRightRole, "topRight"},
        {BottomLeftRole, "bottomLeft"},
        {BottomRightRole, "bottomRight"},
        {TopLeftIconRole, "topLeftIcon"},
        {TopRightIconRole, "topRightIcon"},
        {BottomLeftIconRole, "bottomLeftIcon"},
        {BottomRightIconRole, "bottomRightIcon"},
    };
}

void KeyboardLayoutModel::setModel(const QString &model) {
    const QString resolved = findGeometry(model).id;
    if (model_ == resolved) {
        return;
    }
    model_ = resolved;
    Q_EMIT modelChanged();
    if (layout_.isEmpty() && variant_.isEmpty() && options_.isEmpty() &&
        xkbKeymap_) {
        rebuildKeys();
    } else {
        reloadKeymap();
    }
}

void KeyboardLayoutModel::setLayout(const QString &layout) {
    if (layout_ == layout) {
        return;
    }
    layout_ = layout;
    Q_EMIT layoutChanged();
    reloadKeymap();
}

void KeyboardLayoutModel::setVariant(const QString &variant) {
    if (variant_ == variant) {
        return;
    }
    variant_ = variant;
    Q_EMIT variantChanged();
    reloadKeymap();
}

void KeyboardLayoutModel::setOptions(const QString &options) {
    if (options_ == options) {
        return;
    }
    options_ = options;
    Q_EMIT optionsChanged();
    reloadKeymap();
}

void KeyboardLayoutModel::setGroup(int group) {
    if (group_ == group) {
        return;
    }
    group_ = group;
    Q_EMIT groupChanged();
    rebuildKeys();
}

QVariantList KeyboardLayoutModel::availableModels() const {
    QVariantList result;
    for (const auto &geom : availableGeometries()) {
        QVariantMap item;
        item.insert(QStringLiteral("id"), geom.id);
        item.insert(QStringLiteral("label"),
                    QStringLiteral("%1 (%2)").arg(geom.description, geom.id));
        result.append(item);
    }
    return result;
}

void KeyboardLayoutModel::setKeyboardLayout(const QString &layout,
                                            const QString &variant) {
    const bool layoutUpdated = (layout_ != layout);
    const bool variantUpdated = (variant_ != variant);
    const bool groupUpdated = (group_ != 0);

    layout_ = layout;
    variant_ = variant;
    group_ = 0;

    if (layoutUpdated) {
        Q_EMIT layoutChanged();
    }
    if (variantUpdated) {
        Q_EMIT variantChanged();
    }
    if (groupUpdated) {
        Q_EMIT groupChanged();
    }
    if (layoutUpdated || variantUpdated) {
        reloadKeymap();
    } else if (groupUpdated) {
        rebuildKeys();
    }
}

void KeyboardLayoutModel::setKeyPressed(uint32_t keycode, bool pressed) {
    auto it = keycodeToIndices_.constFind(keycode);
    if (it == keycodeToIndices_.constEnd()) {
        return;
    }
    for (int idx : *it) {
        auto &entry = keys_[static_cast<size_t>(idx)];
        if (entry.pressed != pressed) {
            entry.pressed = pressed;
            const QModelIndex modelIdx = index(idx);
            Q_EMIT dataChanged(modelIdx, modelIdx, {PressedRole});
        }
    }
}

void KeyboardLayoutModel::releaseAllKeys() {
    for (size_t i = 0; i < keys_.size(); ++i) {
        if (keys_[i].pressed) {
            keys_[i].pressed = false;
            const QModelIndex modelIdx = index(static_cast<int>(i));
            Q_EMIT dataChanged(modelIdx, modelIdx, {PressedRole});
        }
    }
}

void KeyboardLayoutModel::setKeymap(ScopedXKBKeymap keymap) {
    if (!keymap) {
        return;
    }
    xkbKeymap_ = std::move(keymap);
    rebuildKeys();
}

void KeyboardLayoutModel::reloadKeymap() {
    xkbKeymap_.reset();

    const auto &geom = findGeometry(model_);
    if (xkbContext_) {
        const QByteArray modelBytes = geom.id.toUtf8();
        const QByteArray layoutBytes = layout_.toUtf8();
        const QByteArray variantBytes = variant_.toUtf8();
        const QByteArray optionsBytes = options_.toUtf8();

        struct xkb_rule_names names = {
            .rules = "evdev",
            .model = modelBytes.constData(),
            .layout = layout_.isEmpty() ? nullptr : layoutBytes.constData(),
            .variant = variant_.isEmpty() ? nullptr : variantBytes.constData(),
            .options = options_.isEmpty() ? nullptr : optionsBytes.constData(),
        };

        xkbKeymap_.reset(xkb_keymap_new_from_names(
            xkbContext_.get(), &names, XKB_KEYMAP_COMPILE_NO_FLAGS));
        if (!xkbKeymap_ && layout_.isEmpty()) {
            names.layout = "us";
            names.variant = nullptr;
            xkbKeymap_.reset(xkb_keymap_new_from_names(
                xkbContext_.get(), &names, XKB_KEYMAP_COMPILE_NO_FLAGS));
        }
        if (!xkbKeymap_) {
            qWarning() << "Failed to compile xkb keymap for model" << geom.id
                       << "layout" << layout_ << "variant" << variant_;
        }
    }

    rebuildKeys();
}

void KeyboardLayoutModel::rebuildKeys() {
    const auto &geom = findGeometry(model_);
    const bool geomChanged =
        (geometryWidth_ != geom.width || geometryHeight_ != geom.height);
    const bool newValid = (xkbKeymap_ != nullptr);
    QString newLayoutName;
    if (xkbKeymap_) {
        const xkb_layout_index_t totalLayouts =
            xkb_keymap_num_layouts(xkbKeymap_.get());
        if (totalLayouts > 0) {
            const xkb_layout_index_t effectiveGroup =
                group_ >= 0
                    ? static_cast<xkb_layout_index_t>(group_) % totalLayouts
                    : 0;
            if (const char *name = xkb_keymap_layout_get_name(xkbKeymap_.get(),
                                                              effectiveGroup);
                name != nullptr && name[0] != '\0') {
                newLayoutName = QString::fromUtf8(D_("xkeyboard-config", name));
            }
        }
    }

    xkb_mod_mask_t allowedMask = 0;
    if (xkbKeymap_) {
        allowedMask |= modMaskForName(xkbKeymap_.get(), XKB_MOD_NAME_SHIFT);
        allowedMask |= modMaskForName(xkbKeymap_.get(), XKB_MOD_NAME_MOD5);
        allowedMask |= modMaskForName(xkbKeymap_.get(), XKB_MOD_NAME_MOD2);
    }

    beginResetModel();
    keys_.clear();
    keys_.reserve(geom.keys.size());
    keycodeToIndices_.clear();
    geometryWidth_ = geom.width;
    geometryHeight_ = geom.height;

    for (const auto &keyGeom : geom.keys) {
        KeyEntry entry;
        entry.keyName = keyGeom.name;
        entry.x = keyGeom.x;
        entry.y = keyGeom.y;
        entry.width = keyGeom.width;
        entry.height = keyGeom.height;
        entry.cornerRadius = keyGeom.cornerRadius;
        entry.angle = keyGeom.angle;
        entry.labelRect = keyGeom.labelRect;
        entry.isModifier = keyGeom.isModifier;
        entry.points.reserve(keyGeom.points.size());
        for (const QPointF &pt : keyGeom.points) {
            entry.points.append(QVariant::fromValue(pt));
        }

        if (xkbKeymap_) {
            const QByteArray nameBytes = keyGeom.name.toUtf8();
            const xkb_keycode_t kc =
                xkb_keymap_key_by_name(xkbKeymap_.get(), nameBytes.constData());
            if (kc != XKB_KEYCODE_INVALID) {
                entry.keyCode = kc;
                keycodeToIndices_[kc].push_back(static_cast<int>(keys_.size()));

                const xkb_layout_index_t numLayouts =
                    xkb_keymap_num_layouts_for_key(xkbKeymap_.get(), kc);
                if (numLayouts > 0) {
                    const xkb_layout_index_t effectiveGroup =
                        group_ >= 0 ? static_cast<xkb_layout_index_t>(group_) %
                                          numLayouts
                                    : 0;
                    const xkb_level_index_t numLevels =
                        xkb_keymap_num_levels_for_key(xkbKeymap_.get(), kc,
                                                      effectiveGroup);

                    KeyLabel levels[4];
                    for (xkb_level_index_t level = 0;
                         level < 4 && level < numLevels; ++level) {
                        if (!isLevelAllowed(xkbKeymap_.get(), kc,
                                            effectiveGroup, level,
                                            allowedMask)) {
                            continue;
                        }
                        const xkb_keysym_t *syms = nullptr;
                        const int numSyms = xkb_keymap_key_get_syms_by_level(
                            xkbKeymap_.get(), kc, effectiveGroup, level, &syms);
                        if (numSyms > 0 && syms != nullptr) {
                            if (level > 0 && syms[0] == XKB_KEY_ISO_Left_Tab) {
                                continue;
                            }
                            QString text = keySymToString(syms[0]);
                            QString icon = text.isEmpty()
                                               ? QString()
                                               : iconNameForKeySym(syms[0]);
                            levels[level] = KeyLabel{
                                .text = std::move(text),
                                .icon = std::move(icon),
                            };
                        }
                    }

                    entry.bottomLeft = levels[0];
                    entry.topLeft = levels[1];
                    entry.bottomRight = levels[2];
                    entry.topRight = levels[3];

                    if (entry.bottomRight == entry.bottomLeft) {
                        entry.bottomRight.clear();
                    }
                    if (entry.topRight == entry.topLeft) {
                        entry.topRight.clear();
                    }
                    if (entry.topLeft == entry.bottomLeft &&
                        entry.topRight.isEmpty() ==
                            entry.bottomRight.isEmpty()) {
                        entry.topLeft.clear();
                    }
                    if (!entry.bottomRight.isEmpty() &&
                        entry.topRight == entry.bottomRight) {
                        entry.topRight.clear();
                    }
                    if (entry.bottomLeft.isEmpty() &&
                        !entry.topLeft.isEmpty() &&
                        entry.bottomRight.isEmpty() &&
                        entry.topRight.isEmpty()) {
                        entry.bottomLeft = std::move(entry.topLeft);
                        entry.topLeft.clear();
                    }
                }
            }
        }

        keys_.push_back(std::move(entry));
    }

    const bool validChangedFlag = (valid_ != newValid);
    const bool layoutNameChangedFlag = (layoutName_ != newLayoutName);
    valid_ = newValid;
    layoutName_ = std::move(newLayoutName);
    endResetModel();

    if (geomChanged) {
        Q_EMIT geometryChanged();
    }
    if (validChangedFlag) {
        Q_EMIT validChanged();
    }
    if (layoutNameChangedFlag) {
        Q_EMIT layoutNameChanged();
    }
}

QString KeyboardLayoutModel::keySymToString(xkb_keysym_t keysym) {
    if (keysym == XKB_KEY_NoSymbol || keysym == XKB_KEY_VoidSymbol ||
        (keysym >= XKB_KEY_XF86Switch_VT_1 &&
         keysym <= XKB_KEY_XF86Switch_VT_12)) {
        return {};
    }

    char32_t unicode = 0;
    const auto &dead = deadKeyMap();
    if (auto it = dead.constFind(keysym); it != dead.constEnd()) {
        unicode = it.value();
    } else {
        const auto normSym =
            fcitx::Key(static_cast<fcitx::KeySym>(keysym)).normalize().sym();
        unicode = fcitx::Key::keySymToUnicode(normSym);
        if (unicode == 0) {
            unicode = xkb_keysym_to_utf32(keysym);
        }
    }

    if (unicode != 0 && QChar::category(unicode) != QChar::Other_Control &&
        !QChar::isSpace(unicode)) {
        return QString::fromUcs4(&unicode, 1);
    }

    if (QString special = specialKeyLabel(keysym); !special.isEmpty()) {
        return special;
    }

    const xkb_keysym_t displaySym = mapKeypadNavKeysym(keysym);
    QString text = QString::fromStdString(
        fcitx::Key::keySymToString(static_cast<fcitx::KeySym>(displaySym),
                                   fcitx::KeyStringFormat::Localized));
    if (text.isEmpty()) {
        char buf[64];
        const int len = xkb_keysym_get_name(displaySym, buf, sizeof(buf));
        if (len > 0) {
            text = QString::fromUtf8(buf, len);
        }
    }

    if (text != QLatin1String("_")) {
        text.replace(QLatin1Char('_'), QLatin1Char(' '));
    }

    return text;
}

} // namespace fcitx::kcm
