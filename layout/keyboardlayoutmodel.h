/*
 * SPDX-FileCopyrightText: 2026 CSSlayer <wengxt@gmail.com>
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 *
 */
#ifndef _LAYOUT_KEYBOARDLAYOUTMODEL_H_
#define _LAYOUT_KEYBOARDLAYOUTMODEL_H_

#include <QAbstractListModel>
#include <QHash>
#include <QObject>
#include <QQmlParserStatus>
#include <QRectF>
#include <QString>
#include <QVariant>
#include <Qt>
#include <QtContainerFwd>
#include <QtQmlIntegration/qqmlintegration.h>
#include <cstdint>
#include <memory>
#include <qtmetamacros.h>
#include <vector>
#include <xkbcommon/xkbcommon.h>

namespace fcitx::kcm {

struct XKBKeymapDeleter {
    void operator()(struct xkb_keymap *keymap) const {
        xkb_keymap_unref(keymap);
    }
};

using ScopedXKBKeymap = std::unique_ptr<struct xkb_keymap, XKBKeymapDeleter>;

class KeyboardLayoutModel : public QAbstractListModel, public QQmlParserStatus {
    Q_OBJECT
    QML_ELEMENT
    Q_INTERFACES(QQmlParserStatus)
    Q_PROPERTY(QString model READ model WRITE setModel NOTIFY modelChanged)
    Q_PROPERTY(QString layout READ layout WRITE setLayout NOTIFY layoutChanged)
    Q_PROPERTY(QString layoutName READ layoutName NOTIFY layoutNameChanged)
    Q_PROPERTY(
        QString variant READ variant WRITE setVariant NOTIFY variantChanged)
    Q_PROPERTY(
        QString options READ options WRITE setOptions NOTIFY optionsChanged)
    Q_PROPERTY(int group READ group WRITE setGroup NOTIFY groupChanged)
    Q_PROPERTY(double geometryWidth READ geometryWidth NOTIFY geometryChanged)
    Q_PROPERTY(double geometryHeight READ geometryHeight NOTIFY geometryChanged)
    Q_PROPERTY(QVariantList availableModels READ availableModels CONSTANT)
    Q_PROPERTY(bool valid READ valid NOTIFY validChanged)

public:
    enum Roles {
        KeyNameRole = Qt::UserRole + 1,
        KeyCodeRole,
        XRole,
        YRole,
        WidthRole,
        HeightRole,
        CornerRadiusRole,
        AngleRole,
        PointsRole,
        LabelRectRole,
        IsModifierRole,
        PressedRole,
        TopLeftRole,
        TopRightRole,
        BottomLeftRole,
        BottomRightRole,
        TopLeftIconRole,
        TopRightIconRole,
        BottomLeftIconRole,
        BottomRightIconRole,
    };

    struct InitOptions {
        QString model;
        QString layout;
        QString variant;
        QString options;
        int group = 0;
    };

    explicit KeyboardLayoutModel(QObject *parent = nullptr);
    explicit KeyboardLayoutModel(const InitOptions &init,
                                 QObject *parent = nullptr);
    ~KeyboardLayoutModel() override;

    void classBegin() override;
    void componentComplete() override;

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index,
                  int role = Qt::DisplayRole) const override;
    QHash<int, QByteArray> roleNames() const override;

    QString model() const { return model_; }
    void setModel(const QString &model);

    QString layout() const { return layout_; }
    void setLayout(const QString &layout);

    QString layoutName() const { return layoutName_; }

    QString variant() const { return variant_; }
    void setVariant(const QString &variant);

    QString options() const { return options_; }
    void setOptions(const QString &options);

    int group() const { return group_; }
    void setGroup(int group);

    double geometryWidth() const { return geometryWidth_; }
    double geometryHeight() const { return geometryHeight_; }

    QVariantList availableModels() const;
    bool valid() const { return valid_; }

    struct xkb_context *xkbContext() const { return xkbContext_.get(); }
    void setKeymap(ScopedXKBKeymap keymap);

    Q_INVOKABLE void setKeyboardLayout(const QString &layout,
                                       const QString &variant = QString());
    Q_INVOKABLE void setKeyPressed(uint32_t keycode, bool pressed);
    Q_INVOKABLE void releaseAllKeys();

Q_SIGNALS:
    void modelChanged();
    void layoutChanged();
    void layoutNameChanged();
    void variantChanged();
    void optionsChanged();
    void groupChanged();
    void geometryChanged();
    void validChanged();

private:
    struct KeyLabel {
        QString text;
        QString icon;

        bool isEmpty() const { return text.isEmpty() && icon.isEmpty(); }
        bool operator==(const KeyLabel &other) const {
            return text == other.text && icon == other.icon;
        }
        void clear() {
            text.clear();
            icon.clear();
        }
    };

    struct KeyEntry {
        QString keyName;
        uint32_t keyCode = 0;
        double x = 0.0;
        double y = 0.0;
        double width = 0.0;
        double height = 0.0;
        double cornerRadius = 1.0;
        double angle = 0.0;
        QVariantList points;
        QRectF labelRect;
        bool isModifier = false;
        bool pressed = false;
        KeyLabel topLeft;
        KeyLabel topRight;
        KeyLabel bottomLeft;
        KeyLabel bottomRight;
    };

    struct XKBContextDeleter {
        void operator()(struct xkb_context *context) const {
            xkb_context_unref(context);
        }
    };

    void reloadKeymap();
    void rebuildKeys();
    static QString keySymToString(xkb_keysym_t keysym);

    std::unique_ptr<struct xkb_context, XKBContextDeleter> xkbContext_;
    ScopedXKBKeymap xkbKeymap_;

    QString model_ = QStringLiteral("pc104");
    QString layout_;
    QString layoutName_;
    QString variant_;
    QString options_;
    int group_ = 0;
    double geometryWidth_ = 0.0;
    double geometryHeight_ = 0.0;
    bool valid_ = false;

    std::vector<KeyEntry> keys_;
    QHash<uint32_t, std::vector<int>> keycodeToIndices_;
};

} // namespace fcitx::kcm

#endif // _LAYOUT_KEYBOARDLAYOUTMODEL_H_
