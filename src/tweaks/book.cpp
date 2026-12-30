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
// SessionRPG -- the trick book. See book.h.
#define _CRT_SECURE_NO_WARNINGS
#include "tweaks_common.h"
#include "ui/menu_ext.h"
#include "book.h"
#include "goals.h"
#include "hud.h"
#include "skills.h"

enum { MOST = 400, NAME = 56, SOLID = 10, MASTERED = 40, SIGNATURE = 20 };
struct Entry { char name[NAME]; int n; };
static Entry g_e[MOST]; static volatile int g_n = 0; // only ever grows: the menu reads it from its own thread
static int g_total = 0; static volatile int g_sig = -1;

static bool plain(const char* t) { return strstr(t, "MANUAL") || !strcmp(t, "OLLIE") || !strcmp(t, "NOLLIE") || !strcmp(t, "FAKIE OLLIE") || !strcmp(t, "SWITCH OLLIE"); }
static void signature(int i, bool say) {             // the new one has to pass the old one, not to equal it
    if (i == g_sig || g_e[i].n < SIGNATURE || plain(g_e[i].name) || (g_sig >= 0 && g_e[i].n <= g_e[g_sig].n)) return;
    g_sig = i;
    if (say) { TwkLog("[book] signature: %s", g_e[i].name); Hud_Say("Signature trick: %s", g_e[i].name); }
}
bool Book_Landed(const Trick& t) {
    if (!Rpg_On(ON_SKILLS) || !t.listed) return false;
    int i = 0; while (i < g_n && strcmp(g_e[i].name, t.name)) i++;
    if (i == MOST) return false;
    if (i == g_n) { snprintf(g_e[i].name, NAME, "%s", t.name); g_e[i].n = 0; g_n = i + 1; }
    if (g_e[i].n < 999999) g_e[i].n++;
    const int n = g_e[i].n; const char* what = n == 1 ? "New trick" : n == SOLID ? "Solid" : n == MASTERED ? "Mastered" : nullptr;
    if (what) {
        const float xp = Skills_Gift(n == 1 ? 10.0f : n == SOLID ? 15.0f : 30.0f);
        Hud_Say("%s: %s, +%.0f XP", what, t.name, xp); TwkLog("[book] %s: %s, +%.0f XP (%d in the book)", what, t.name, xp, (int)g_n);
        if (n == 1) Goals_NewTrick();
        Rpg_MarkDirty();
    }
    signature(i, true);
    if (i == g_sig) Skills_Bonus(t.kind, t.kind == 0 ? t.drop : t.secs, 0.5f);
    return i == g_sig;
}
void Book_Total(int tricks) { g_total = tricks; }
int  Book_Left()            { return g_total > g_n ? g_total - g_n : 0; }
void Book_Reset()           { g_sig = -1; g_n = 0; }

void Book_Read(const char* b) {                      // Trick1=KICKFLIP,57
    Book_Reset();
    for (int k = 1; k <= MOST; k++) {
        char key[16], v[80]; snprintf(key, sizeof(key), "Trick%d", k); TwkIniStr(b, key, v, sizeof(v), "");
        char* c = (char*)strrchr(v, ','); if (!c) { if (!v[0]) break; continue; }
        *c = 0; const int n = atoi(c + 1); if (!v[0] || n < 1) continue;
        int i = 0; while (i < g_n && strcmp(g_e[i].name, v)) i++;
        if (i < g_n) continue;
        snprintf(g_e[i].name, NAME, "%.55s", v); g_e[i].n = n < 999999 ? n : 999999; g_n = i + 1;
        signature(i, false);
    }
}
void Book_Write(RpgIni& o) {
    if (g_n) o.Line("; the trick book: name, times landed");
    for (int i = 0; i < g_n; i++) o.Line("Trick%d=%s,%d", i + 1, g_e[i].name, g_e[i].n);
}
void Book_Menu(const OmpMenuApi* api) {
    char b[200]; int solid = 0, mastered = 0; const int n = g_n, sig = g_sig;
    for (int i = 0; i < n; i++) { solid += g_e[i].n >= SOLID && g_e[i].n < MASTERED; mastered += g_e[i].n >= MASTERED; }
    size_t l = (size_t)snprintf(b, sizeof(b), "%d", n);
    if (g_total) l += (size_t)snprintf(b + l, sizeof(b) - l, " of %d", g_total);
    snprintf(b + l, sizeof(b) - l, " tricks learned, %d solid, %d mastered", solid, mastered); api->Text(b);
    if (sig >= 0 && sig < n) snprintf(b, sizeof(b), "Signature: %s, +50%% XP", g_e[sig].name); else snprintf(b, sizeof(b), "Signature: the trick you land most, from %d times", (int)SIGNATURE);
    api->Text(b); api->TextDisabled("* solid: 10 times   ** mastered: 40 times");
    b[0] = 0; l = 0;
    for (int i = 0; i < n; i++) {                    // several to a row
        char t[80]; const int k = snprintf(t, sizeof(t), "%s %d%s", g_e[i].name, g_e[i].n, g_e[i].n >= MASTERED ? "**" : g_e[i].n >= SOLID ? "*" : "");
        if (l && l + (size_t)k + 3 > 96) { api->Text(b); l = 0; }
        l += (size_t)snprintf(b + l, sizeof(b) - l, "%s%s", l ? "   " : "", t);
    }
    if (l) api->Text(b);
}
