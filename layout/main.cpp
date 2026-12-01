/*
 * SPDX-FileCopyrightText: 2011~2026 CSSlayer <wengxt@gmail.com>
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 *
 */

#include "layoutviewerapp.h"

int main(int argc, char *argv[]) {
    fcitx::kcm::LayoutViewerApp app(argc, argv);
    if (!app.init()) {
        return 1;
    }

    return fcitx::kcm::LayoutViewerApp::exec();
}
