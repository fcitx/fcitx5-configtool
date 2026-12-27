/*
 * SPDX-FileCopyrightText: 2026~2026 CSSlayer <wengxt@gmail.com>
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 *
 */
#ifndef _KCM_FCITX5_REGEXVALIDATOR_H_
#define _KCM_FCITX5_REGEXVALIDATOR_H_

#include <QValidator>

namespace fcitx::kcm {

class RegexValidator : public QValidator {
    Q_OBJECT
public:
    explicit RegexValidator(QObject *parent = nullptr);

    State validate(QString &input, int &pos) const override;
};

} // namespace fcitx::kcm

#endif // _KCM_FCITX5_REGEXVALIDATOR_H_
