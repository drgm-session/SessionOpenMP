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
// SessionRPG -- the day and its goals. See goals.h.
#define _CRT_SECURE_NO_WARNINGS
#include "tweaks_common.h"
#include "ui/menu_ext.h"
#include "goals.h"
#include "career.h"
#include "hud.h"
#include "skills.h"
#include "vitals.h"

static const float kDay = 7200.0f; static const long kExtras = 150, kPay[3] = { 20, 35, 60 }, kAll = 50;
enum { TRICKS = 0, DIFFERENT, GRIND_M, MANUAL_M, SKATE_KM, CHALLENGES, STANCES, LINE, TURNS, NEW_TRICKS, DROPS, COMBOS, ONE_GRIND, ONE_MANUAL, NG };
// lo, hi: what each of the three asks for at level 0 and at level 100; 0 = that one never asks for it
static const struct { const char* text; int lo[3], hi[3]; } kGoal[NG] = {
    { "Land %d tricks",                                  { 30, 0, 0 },  { 50, 0, 0 } },
    { "Land %d different tricks",                        { 8, 14, 0 },  { 14, 25, 0 } },
    { "Grind %d m",                                      { 30, 0, 0 },  { 60, 0, 0 } },
    { "Do %d m of manuals",                              { 30, 0, 0 },  { 60, 0, 0 } },
    { "Skate %d km",                                     { 3, 0, 0 },   { 5, 0, 0 } },
    { "Finish %d challenges",                            { 2, 4, 7 },   { 3, 6, 10 } },
    { "Land %d switch, fakie or nollie tricks",          { 0, 10, 20 }, { 0, 20, 35 } },
    { "Finish a line of %d different tricks",            { 0, 4, 6 },   { 0, 5, 8 } },
    { "Land %d tricks with a body turn",                 { 0, 8, 0 },   { 0, 15, 0 } },
    { "Learn %d new tricks",                             { 0, 3, 6 },   { 0, 4, 8 } },
    { "Land %d drops of 1.5 m",                          { 0, 8, 0 },   { 0, 15, 0 } },
    { "Do %d flips into or out of a grind or a manual",  { 0, 0, 4 },   { 0, 0, 8 } },
    { "Do one grind of %d m",                            { 0, 8, 15 },  { 0, 10, 20 } },
    { "Do one manual of %d m",                           { 0, 10, 20 }, { 0, 15, 30 } },
};
struct Goal { int type, need; float have; bool done; };
static Goal  g_goal[3]; static bool g_set = false, g_changed = false, g_all = false;       // there are goals; today's change is used; all three were paid
static int   g_day = 1; static float g_secs = 0.0f; static long g_extras = 0;               // of the day: seconds played, what the extras have paid
static unsigned g_today[128]; static int g_nToday = 0;                                     // the names landed today

static void words(char* out, size_t cap, const Goal& g) { snprintf(out, cap, kGoal[g.type].text, g.need); }
static bool canAsk(int type, int tier, int need) {
    if (!kGoal[type].lo[tier]) return false;
    if (type == CHALLENGES) return Rpg_On(ON_CHALLENGES);
    if (type == LINE)       return Rpg_On(ON_LINES);
    if (type == NEW_TRICKS) return Rpg_On(ON_SKILLS) && Book_Left() >= need * 10;          // when few are left they are the hard ones
    return true;
}
static bool roll(int tier) {
    int ok[NG], n = 0, need[NG];
    for (int t = 0; t < NG; t++) {
        need[t] = kGoal[t].lo[tier] + (kGoal[t].hi[tier] - kGoal[t].lo[tier]) * Skills_Level() / 100;
        bool used = false; for (const Goal& g : g_goal) used = used || (g.need && g.type == t);                 // never two of the same, nor the one being changed
        if (!used && canAsk(t, tier, need[t])) ok[n++] = t;
    }
    if (!n) return false;
    const int k = (int)(Rpg_Rand() * (float)n), t = ok[k < n ? k : n - 1]; char w[80];
    g_goal[tier] = { t, need[t], 0.0f, false };
    words(w, sizeof(w), g_goal[tier]); TwkLog("[goals] day %d, $%ld: %s", g_day, kPay[tier], w);
    return true;
}
static void morning() {
    memset(g_goal, 0, sizeof(g_goal)); g_changed = g_all = false; g_nToday = 0; g_set = true;
    for (int i = 2; i >= 0; i--) roll(i);                                                  // the hard one chooses first: it has the shortest list
    Rpg_MarkDirty();
}
static void add(int type, float much, bool best = false) {                                 // best: the longest one counts, not the sum
    if (!g_set || !Rpg_On(ON_GOALS)) return;
    for (int i = 0; i < 3; i++) {
        Goal& g = g_goal[i]; if (g.done || !g.need || g.type != type) continue;
        if (best) { if (much > g.have) g.have = much; } else g.have += much;
        if (g.have < (float)g.need) continue;
        g.done = true; g.have = (float)g.need; char w[80]; words(w, sizeof(w), g); Career_Earn(kPay[i]); Rpg_MarkDirty();
        TwkLog("[goals] done: %s (+$%ld)", w, kPay[i]);
        if (Rpg_On(ON_MONEY)) Hud_Say("Daily goal done: %s, +$%ld", w, kPay[i]); else Hud_Say("Daily goal done: %s", w);
    }
    if (!g_all && g_goal[0].done && g_goal[1].done && g_goal[2].done) {
        g_all = true; Career_Earn(kAll); Vitals_Add(MORALE, 10.0f); TwkLog("[goals] all three done (+$%ld)", kAll);
        if (Rpg_On(ON_MONEY)) Hud_Say("All the goals of the day: +$%ld", kAll); else Hud_Say("All the goals of the day");
    }
}
void Goals_Landed(const Trick& t) {
    add(TRICKS, 1.0f);
    unsigned h = 2166136261u; for (const char* p = t.name; *p; p++) h = (h ^ (unsigned char)*p) * 16777619u;
    int i = 0; while (i < g_nToday && g_today[i] != h) i++;
    if (i == g_nToday && g_nToday < 128) { g_today[g_nToday++] = h; add(DIFFERENT, 1.0f); }
    if (t.stance) add(STANCES, 1.0f);
    if (t.halves) add(TURNS, 1.0f);
    if (t.combo)  add(COMBOS, 1.0f);
    if (t.kind == 0 && t.drop >= 150.0f) add(DROPS, 1.0f);
    if (t.kind == 1) { add(GRIND_M, t.meters);  add(ONE_GRIND, t.meters, true); }
    if (t.kind == 2) { add(MANUAL_M, t.meters); add(ONE_MANUAL, t.meters, true); }
}
void Goals_NewTrick()     { add(NEW_TRICKS, 1.0f); }
void Goals_Line(int n)    { add(LINE, (float)n, true); }
void Goals_Challenge()    { add(CHALLENGES, 1.0f); }
long Goals_ExtraLeft()           { return g_extras < kExtras ? kExtras - g_extras : 0; }
long Goals_ExtraMoney(long want) { const long left = Goals_ExtraLeft(), pay = want < left ? want : left; g_extras += pay; return pay; }
int  Goals_Day()                 { return g_day; }
int  Goals_Hour()                { const int h = (int)(g_secs * 24.0f / kDay); return h < 0 ? 0 : h > 23 ? 23 : h; }

static volatile long g_askChange = 0;                // from the menu: which one + 1
void Goals_Tick(const Skater& s) {
    if (!s.sk) return;
    g_secs += s.dt;                                  // the day goes by with or without goals
    if (g_secs >= kDay) {
        g_secs = 0.0f; g_day++; g_extras = 0; g_set = false; Rpg_MarkDirty();
        if (Rpg_On(ON_GOALS)) Hud_Say("Day %d: three new goals (F1)", g_day);
    }
    if (!Rpg_On(ON_GOALS)) return;
    if (!g_set) morning();
    if (s.mode == 1 && s.speed > 100.0f) add(SKATE_KM, s.step / 100000.0f);
    const long r = g_askChange;
    if (r) { g_askChange = 0; if (r >= 1 && r <= 3 && !g_changed && !g_goal[r - 1].done && roll((int)r - 1)) { g_changed = true; Rpg_MarkDirty(); } }
}
void Goals_Reset() { g_set = false; g_day = 1; g_secs = 0.0f; g_extras = 0; g_nToday = 0; }

// ------------------------------------------------------------------ the screen, the file, the menu
static int line(char* out, size_t cap, const Goal& g) {
    char w[80]; words(w, sizeof(w), g);
    if (g.done) return snprintf(out, cap, "%s - done", w);
    if (g.type == SKATE_KM) return snprintf(out, cap, "%s - %.1f of %d", w, floorf(g.have * 10.0f) / 10.0f, g.need);
    return snprintf(out, cap, "%s - %d of %d", w, (int)g.have, g.need);
}
void Goals_Hud() {
    if (!Rpg_On(ON_GOALS) || !Rpg_On(HUD_ALL) || !g_set) return;
    char b[120]; for (const Goal& g : g_goal) if (g.need && !g.done) { line(b, sizeof(b), g); Hud_Right("%s", b); }
}
void Goals_Read(const char* b) {                     // DayGoals=type,need,hundredths of what is done,1 = paid; three times
    Goals_Reset();
    g_day = TwkIniIntQuiet(b, "Day", 1); if (g_day < 1 || g_day > 99999) g_day = 1;
    const int secs = TwkIniIntQuiet(b, "DaySeconds", 0); g_secs = secs > 0 && (float)secs < kDay ? (float)secs : 0.0f;
    g_extras = TwkIniIntQuiet(b, "DayExtraMoney", 0); if (g_extras < 0) g_extras = 0;
    g_changed = TwkIniIntQuiet(b, "DayChanged", 0) != 0;
    char t[128]; TwkIniStr(b, "DayGoals", t, sizeof(t), ""); int v[12], n = 0, used = 0; const char* q = t;
    while (n < 12 && sscanf(q, "%d%n", &v[n], &used) == 1) { n++; q += used; if (*q == ',') q++; }
    if (n != 12) return;                             // none yet, or not readable: the day starts with new ones
    for (int i = 0; i < 3; i++) {
        const int* g = v + i * 4;
        if (g[0] < 0 || g[0] >= NG || !kGoal[g[0]].lo[i] || g[1] < 1 || g[1] > 1000 || g[2] < 0) { memset(g_goal, 0, sizeof(g_goal)); return; }
        g_goal[i] = { g[0], g[1], (float)g[2] / 100.0f, g[3] != 0 };
    }
    g_all = g_goal[0].done && g_goal[1].done && g_goal[2].done; g_set = true;
}
void Goals_Write(RpgIni& o) {
    char t[128]; size_t l = 0; t[0] = 0;
    o.Int("Day", g_day, "two hours of play each"); o.Int("DaySeconds", (long)g_secs); o.Int("DayExtraMoney", g_extras); o.Int("DayChanged", g_changed);
    for (int i = 0; i < 3 && g_set; i++) l += (size_t)snprintf(t + l, sizeof(t) - l, "%s%d,%d,%ld,%d", i ? "," : "", g_goal[i].type, g_goal[i].need, (long)(g_goal[i].have * 100.0f + 0.5f), (int)g_goal[i].done);
    o.Str("DayGoals", t);
}
void Goals_Menu(const OmpMenuApi* api) {
    char b[200]; const int left = (int)((kDay - g_secs) / 60.0f);
    snprintf(b, sizeof(b), "Day %d, %d:%02d left to play", g_day, left / 60, left % 60); api->Text(b);
    if (!Rpg_On(ON_GOALS)) { api->Text("Daily goals are off (Options)"); return; }
    if (!g_set) return;
    for (int i = 0; i < 3; i++) {
        const Goal g = g_goal[i]; if (!g.need || g.type < 0 || g.type >= NG) continue;
        size_t l = (size_t)line(b, sizeof(b), g); if (l < sizeof(b)) snprintf(b + l, sizeof(b) - l, "   $%ld", kPay[i]);
        api->Text(b);
        if (!g.done && !g_changed) { snprintf(b, sizeof(b), "Change###goal%d", i); api->SameLine(); if (api->Button(b)) g_askChange = i + 1; }
    }
    snprintf(b, sizeof(b), "(all three: $%ld more and 10 of morale. One can be changed each day. Lines, the crowd and people have paid $%ld of $%ld extra today)", kAll, g_extras, kExtras); api->TextDisabled(b);
}
