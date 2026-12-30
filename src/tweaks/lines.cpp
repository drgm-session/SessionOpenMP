// SessionOpenMP -- co-op multiplayer for Session, as an overlay on N solo games.
// Copyright (C) 2026 matsix
//
// This program is free software: you can redistribute it and/or modify it under the
// terms of the GNU General Public License as published by the Free Software Foundation,
// either version 3 of the License, or (at your option) any later version. It is
// distributed WITHOUT ANY WARRANTY; see the GNU GPL (LICENSE) for details.
//
// Additional permission under GNU GPL version 3 section 7: you may link and convey this
// work combined with the Epic Online Services SDK and the proprietary game runtime it
// loads into. See LICENSE-EXCEPTION.txt.
//
// SessionRPG -- lines. See lines.h.
#include "tweaks_common.h"
#include "lines.h"
#include "career.h"
#include "challenges.h"
#include "goals.h"
#include "hud.h"
#include "skills.h"

enum { MOST = 32 };
static const float kQuiet = 8.0f;
static char  g_seen[MOST][56]; static int g_n = 0;   // the different tricks of the line
static float g_quiet = 0.0f;                         // seconds of rolling since the last one

static float times(int n) { static const float k[6] = { 1.0f, 1.0f, 1.2f, 1.5f, 1.75f, 2.0f }; return k[n < 5 ? n : 5]; }
void Lines_Reset() { g_n = 0; g_quiet = 0.0f; }

void Lines_Landed(const Trick& t) {
    if (!Rpg_On(ON_LINES)) return;
    int i = 0; while (i < g_n && strcmp(g_seen[i], t.name)) i++;
    if (i == g_n && g_n < MOST) snprintf(g_seen[g_n++], sizeof(g_seen[0]), "%s", t.name);
    g_quiet = 0.0f;
    if (g_n > 1) Skills_Bonus(t.kind, t.kind == 0 ? t.drop : t.secs, times(g_n) - 1.0f);
}
static void finish() {
    const int n = g_n; Lines_Reset();
    if (n < 3) return;
    long pay = n - 2 < 8 ? 5 * (n - 2) : 40; const long full = pay;
    Goals_Line(n);
    if (!Rpg_On(ON_MONEY)) { TwkLog("[line] %d different tricks", n); Hud_Say("Line of %d", n); return; }
    pay = Goals_ExtraMoney(pay); Career_Earn(pay);
    TwkLog("[line] %d different tricks: +$%ld of $%ld", n, pay, full);
    if (pay > 0) Hud_Say("Line of %d: +$%ld", n, pay); else Hud_Say("Line of %d (no more extra money today)", n);
}
void Lines_Tick(const Skater& s) {
    static int before = 0; const int was = before; before = s.sk ? s.mode : 0;
    if (!g_n) return;
    if (!s.sk || !Rpg_On(ON_LINES)) { Lines_Reset(); return; }
    if (s.moved && was == 1 && !s.ragdoll) { finish(); return; }                    // back to a marker while rolling: the line is over, and paid
    if (s.fell || s.ragdoll || s.moved || s.mode < 1 || s.mode > 3) {              // on the board is riding, grinding or in the air
        if (g_n >= 3) { TwkLog("[line] lost, %d different tricks", g_n); Hud_Say("Line of %d lost", g_n); }
        Lines_Reset(); return;
    }
    if (s.mode == 1 && !s.hold && !s.seated) g_quiet += s.dt;                       // the clock stops in the air, in a grind and in a manual
    if (g_quiet >= kQuiet && !Challenges_Judging()) finish();
}
void Lines_Hud() { if (Rpg_On(ON_LINES) && g_n > 1) Hud_Right("Line x%.3g - %d tricks", times(g_n), g_n); }
