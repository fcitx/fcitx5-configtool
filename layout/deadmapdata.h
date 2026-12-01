/*
 * SPDX-FileCopyrightText: 2011~2011 CSSlayer <wengxt@gmail.com>
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 *
 */
#ifndef _LAYOUT_DEADMAPDATA_H_
#define _LAYOUT_DEADMAPDATA_H_

#include <xkbcommon/xkbcommon-keysyms.h>
#include <xkbcommon/xkbcommon.h>

struct DeadMap {
    xkb_keysym_t dead;
    char32_t nondead;
};

inline constexpr DeadMap deadMapData[] = {
    {.dead = XKB_KEY_dead_grave, .nondead = 0x0060},
    {.dead = XKB_KEY_dead_acute, .nondead = 0x00b4},
    {.dead = XKB_KEY_dead_circumflex, .nondead = 0x02c6},
    {.dead = XKB_KEY_dead_tilde, .nondead = 0x02dc},
    {.dead = XKB_KEY_dead_macron, .nondead = 0x00af},
    {.dead = XKB_KEY_dead_breve, .nondead = 0x02D8},
    {.dead = XKB_KEY_dead_abovedot, .nondead = 0x02D9},
    {.dead = XKB_KEY_dead_diaeresis, .nondead = 0x00A8},
    {.dead = XKB_KEY_dead_abovering, .nondead = 0x02DA},
    {.dead = XKB_KEY_dead_doubleacute, .nondead = 0x02DD},
    {.dead = XKB_KEY_dead_caron, .nondead = 0x02C7},
    {.dead = XKB_KEY_dead_cedilla, .nondead = 0x00B8},
    {.dead = XKB_KEY_dead_ogonek, .nondead = 0x02DB},
    {.dead = XKB_KEY_dead_iota, .nondead = 0x0269},
    {.dead = XKB_KEY_dead_voiced_sound, .nondead = 0x309B},
    {.dead = XKB_KEY_dead_semivoiced_sound, .nondead = 0x309A},
    {.dead = XKB_KEY_dead_belowdot, .nondead = 0x0323},
    {.dead = XKB_KEY_dead_hook, .nondead = 0x0309},
    {.dead = XKB_KEY_dead_horn, .nondead = 0x031b},
    {.dead = XKB_KEY_dead_stroke, .nondead = 0x0335},
    {.dead = XKB_KEY_dead_abovecomma, .nondead = 0x0312},
    {.dead = XKB_KEY_dead_abovereversedcomma, .nondead = 0x0314},
    {.dead = XKB_KEY_dead_doublegrave, .nondead = 0x030f},
    {.dead = XKB_KEY_dead_belowring, .nondead = 0x0325},
    {.dead = XKB_KEY_dead_belowmacron, .nondead = 0x0331},
    {.dead = XKB_KEY_dead_belowcircumflex, .nondead = 0x032D},
    {.dead = XKB_KEY_dead_belowtilde, .nondead = 0x0330},
    {.dead = XKB_KEY_dead_belowbreve, .nondead = 0x032e},
    {.dead = XKB_KEY_dead_belowdiaeresis, .nondead = 0x0324},
    {.dead = XKB_KEY_dead_invertedbreve, .nondead = 0x0311},
    {.dead = XKB_KEY_dead_belowcomma, .nondead = 0x0326},
    {.dead = XKB_KEY_dead_currency, .nondead = 0x00A4},

    /* dead vowels for universal syllable entry */
    {.dead = XKB_KEY_dead_a, .nondead = 0x0061},
    {.dead = XKB_KEY_dead_A, .nondead = 0x0041},
    {.dead = XKB_KEY_dead_e, .nondead = 0x0065},
    {.dead = XKB_KEY_dead_E, .nondead = 0x0045},
    {.dead = XKB_KEY_dead_i, .nondead = 0x0069},
    {.dead = XKB_KEY_dead_I, .nondead = 0x0049},
    {.dead = XKB_KEY_dead_o, .nondead = 0x006f},
    {.dead = XKB_KEY_dead_O, .nondead = 0x004f},
    {.dead = XKB_KEY_dead_u, .nondead = 0x0075},
    {.dead = XKB_KEY_dead_U, .nondead = 0x0055},
    {.dead = XKB_KEY_dead_small_schwa, .nondead = 0x0259},
    {.dead = XKB_KEY_dead_capital_schwa, .nondead = 0x018F},
};

#endif // _LAYOUT_DEADMAPDATA_H_
