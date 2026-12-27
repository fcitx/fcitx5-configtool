/*
 * SPDX-FileCopyrightText: 2026~2026 CSSlayer <wengxt@gmail.com>
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 *
 */
#include "regexvalidator.h"
#include <fcitx-config/option.h>

namespace fcitx::kcm {

RegexValidator::RegexValidator(QObject *parent) : QValidator(parent) {}

QValidator::State RegexValidator::validate(QString &input,
                                           int & /*pos*/) const {
    return RegexConstrain().check(input.toStdString()) ? Acceptable
                                                       : Intermediate;
}

} // namespace fcitx::kcm
