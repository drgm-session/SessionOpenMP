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
// SessionRPG -- skills. See skills.h.
#define _CRT_SECURE_NO_WARNINGS
#include "tweaks_common.h"
#include "ui/menu_ext.h"
#include "skills.h"
#include "adv_settings.h"
#include "career.h"
#include "hud.h"
#include "injury.h"
#include "items.h"
#include "street.h"
#include "vitals.h"

enum { STRENGTH = 0, BOARD, POP, FLICK, AIR, RESIST, MIND, MANUALS, GRINDS, LANDING, NSK, MAX_POINTS = 10, MAX_LEVEL = 100 };
struct Perk { const char* name; const char* note; };
static const struct { const char* name; const char* note; Perk perk[2]; } kSkill[NSK] = {
    { "Strength", "Push Force, Max Push, Sprint and Pumping; 2% less fatigue from everything per point",
      { { "Marathoner", "15% less fatigue from pushing and running" }, { "Powerhouse", "fatigue goes 20% faster" } } },
    { "Board Control", "Banking, Crouching Bank, Side Impulse, Grinds Rotation",
      { { "Locked in", "30% fewer beginner falls" }, { "Smooth carver", "adrenaline grows 25% faster" } } },
    { "Pop", "Low, High, Grind and Manual Pop Height, Extra Pitch",
      { { "Explosive", "25% less fatigue from pops" }, { "Showman", "10% more money" } } },
    { "Scoop & Flick", "Flip Speed, Scoop Speed, Extra Scoop",
      { { "Quick feet", "adrenaline grows 20% faster" }, { "Clean flicks", "morale rises 25% more" } } },
    { "Air Control", "Body Rotation Rate, In-air Board Orient Speed",
      { { "Cat reflexes", "falls hurt 10% less" }, { "Sky high", "25% less fatigue from big drops" } } },
    { "Resistance", "less fatigue from running and falling, fewer injuries: half at 10 points",
      { { "Thick skin", "20% fewer injuries" }, { "Fast healer", "injuries heal 30% faster" } } },
    { "Mindset", "less fatigue from pops, grinds, manuals and drops: half at 10 points. It also tames switch, fakie and nollie",
      { { "Focus", "8% less fatigue from everything" }, { "Cool head", "fear grows half as fast" } } },
    { "Manuals", "fewer falls in manuals, none at 10 points, and less fatigue",
      { { "Balance", "30% less fatigue in manuals" }, { "Counterweight", "40% fewer falls in manuals" } } },
    { "Grinds", "fewer falls in grinds, none at 10 points, and less fatigue",
      { { "Stay on", "30% less fatigue in grinds" }, { "Steady", "40% fewer falls in grinds" } } },
    { "Landing", "falls hurt up to 20% less; less fatigue from big drops and fewer falls on them",
      { { "Shock absorbers", "falls hurt 10% less" }, { "Soft landing", "fear goes 50% faster" } } },
};
static const struct { int setting, skill; } kSetting[] = {
    { ADV_PUSH_FORCE, STRENGTH }, { ADV_MAX_PUSH, STRENGTH }, { ADV_MAX_SPRINT, STRENGTH }, { ADV_PUMPING, STRENGTH },
    { ADV_BANKING, BOARD }, { ADV_CROUCH_BANKING, BOARD }, { ADV_GRIND_ROTATION, BOARD }, { ADV_SIDE_IMPULSE, BOARD },
    { ADV_LOW_POP, POP }, { ADV_HIGH_POP, POP }, { ADV_GRIND_POP, POP }, { ADV_MANUAL_POP, POP }, { ADV_EXTRA_PITCH, POP },
    { ADV_FLIP_SPEED, FLICK }, { ADV_SCOOP_SPEED, FLICK }, { ADV_EXTRA_SCOOP, FLICK },
    { ADV_BODY_ROTATION, AIR }, { ADV_CATCH_ORIENT, AIR },
};

// ------------------------------------------------------------------ progress
static double g_xp = 0.0; static int g_level = 0;
static int g_pts[NSK], g_perk[NSK];                  // points; 0 none, 1 or 2 the perk chosen
// All the XP a level takes: 105 for the first one, about 330 for the last; 21 900 for the hundred.
static double xpFor(int level) { return 105.0 * level + 1.15 * level * (level - 1); }
static int  levelOf(double xp) { int l = 0; while (l < MAX_LEVEL && xp >= xpFor(l + 1)) l++; return l; }
static int  points() { int n = g_level; for (int p : g_pts) n -= p; return n > 0 ? n : 0; }
static int  perks()  { int n = g_level / 10; for (int p : g_perk) n -= p != 0; return n > 0 ? n : 0; }
int   Skills_Level() { return g_level; }
float Skills_Xp()    { return (float)g_xp; }

static void readList(const char* ini, const char* key, int* v, int most) {
    char t[64]; TwkIniStr(ini, key, t, sizeof(t), ""); const char* q = t;
    for (int i = 0; i < NSK; i++) { int n = 0, used = 0; v[i] = 0; if (sscanf(q, "%d%n", &n, &used) == 1) { v[i] = n < 0 ? 0 : n > most ? most : n; q += used; } if (*q == ',') q++; }
}
static void writeList(RpgIni& o, const char* key, const int* v) {
    char t[64]; size_t l = 0;
    for (int i = 0; i < NSK; i++) l += (size_t)snprintf(t + l, sizeof(t) - l, "%s%d", i ? "," : "", v[i]);
    o.Str(key, t);
}
void Skills_Read(const char* b) {
    const int xp = TwkIniIntQuiet(b, "SkillXp", 0); g_xp = xp > 0 ? (double)xp : 0.0; if (g_xp > xpFor(MAX_LEVEL)) g_xp = xpFor(MAX_LEVEL);
    g_level = levelOf(g_xp); readList(b, "SkillPoints", g_pts, MAX_POINTS); readList(b, "SkillPerks", g_perk, 2);
}
void Skills_Write(RpgIni& o) {
    o.Int("SkillXp", (long)g_xp);
    o.Line("; points and perks (0 none, 1 or 2) of: Strength, Board Control, Pop, Scoop & Flick, Air Control, Resistance, Mindset, Manuals, Grinds, Landing");
    writeList(o, "SkillPoints", g_pts); writeList(o, "SkillPerks", g_perk);
}

// ------------------------------------------------------------------ what they do
static bool  has(int skill, int perk) { return Rpg_On(ON_SKILLS) && g_perk[skill] == perk; }
static float cut(int skill) { return Rpg_On(ON_SKILLS) ? 1.0f - 0.05f * (float)g_pts[skill] : 1.0f; }                 // half at ten points
static float green(int skill) { return Rpg_On(ON_SKILLS) ? 1.0f - 0.1f * (float)g_pts[skill] : 0.0f; }                // how much of a beginner he still is
float Skills_FatigueMul(int what) {
    if (!Rpg_On(ON_SKILLS)) return 1.0f;
    float m = (1.0f - 0.02f * (float)g_pts[STRENGTH]) * (has(MIND, 1) ? 0.92f : 1.0f);
    switch (what) {
        case FAT_PUSH:   return m * (has(STRENGTH, 1) ? 0.85f : 1.0f);
        case FAT_RUN:    return m * cut(RESIST) * (has(STRENGTH, 1) ? 0.85f : 1.0f);
        case FAT_FALL:   return m * cut(RESIST);
        case FAT_POP:    return m * cut(MIND) * (has(POP, 1) ? 0.75f : 1.0f);
        case FAT_MANUAL: return m * cut(MIND) * cut(MANUALS) * (has(MANUALS, 1) ? 0.70f : 1.0f);
        case FAT_GRIND:  return m * cut(MIND) * cut(GRINDS) * (has(GRINDS, 1) ? 0.70f : 1.0f);
        case FAT_DROP:   return m * cut(MIND) * cut(LANDING) * (has(AIR, 2) ? 0.75f : 1.0f);
    }
    return m;
}
float Skills_RestMul()       { return has(STRENGTH, 2) ? 1.2f : 1.0f; }
float Skills_HealMul()       { return has(RESIST, 2) ? 1.3f : 1.0f; }
float Skills_InjuryMul()     { return cut(RESIST) * (has(RESIST, 1) ? 0.8f : 1.0f); }
float Skills_FallMul()       { return (Rpg_On(ON_SKILLS) ? 1.0f - 0.02f * (float)g_pts[LANDING] : 1.0f) * (has(AIR, 1) ? 0.9f : 1.0f) * (has(LANDING, 1) ? 0.9f : 1.0f); }
float Skills_DropMul()       { return Rpg_On(ON_SKILLS) ? green(LANDING) : 1.0f; }
float Skills_AdrenalineMul() { return (has(BOARD, 2) ? 1.25f : 1.0f) * (has(FLICK, 1) ? 1.2f : 1.0f); }
float Skills_MoraleMul()     { return has(FLICK, 2) ? 1.25f : 1.0f; }
float Skills_FearMul()       { return has(MIND, 2) ? 0.5f : 1.0f; }
float Skills_CalmMul()       { return has(LANDING, 2) ? 1.5f : 1.0f; }
float Skills_MoneyMul()      { return has(POP, 2) ? 1.1f : 1.0f; }

// ------------------------------------------------------------------ experience
enum { X_ROLL = 0, X_RUN, X_POP, X_LAND, X_GRIND, X_MANUAL, X_DROP, NX };
static const float kTired[NX] = { 60.0f, 50.0f, 120.0f, 100.0f, 60.0f, 60.0f, 100.0f };       // this much of one thing within about a minute, and it pays half
static float g_heat[NX];
struct Wait { uint64_t t; float xp, bonus; };        // the bonus brings no money
static Wait g_wait[16]; static int g_nWait = 0;      // earned but not safe yet, in quarters of a second

static void grow(float xp) {
    g_xp += xp; if (g_xp > xpFor(MAX_LEVEL)) g_xp = xpFor(MAX_LEVEL);
    const int l = levelOf(g_xp);
    if (l <= g_level) return;
    g_level = l; Rpg_MarkDirty(); TwkLog("[skills] level %d", l);
    if (l == MAX_LEVEL) Hud_Say("Level 100: Pro Skater");
    else if (perks()) Hud_Say("Level %d - points to spend: %d, perks to choose: %d (F1)", l, points(), perks());
    else Hud_Say("Level %d - points to spend: %d (F1)", l, points());
}
static void pay(const Wait& w) { Career_OnXp(w.xp); grow(w.xp + w.bonus); }                 // the money goes on at level 100
static float worth(int what, float raw) { return raw / (1.0f + g_heat[what] / kTired[what]) * Rpg_Rate(RATE_XP) * (1.0f - 0.25f * Injury_Fatigue()) * Vitals_XpMul(); }
static Wait& waiting(uint64_t now) {
    if (!g_nWait || now - g_wait[g_nWait - 1].t >= 250) {
        if (g_nWait == 16) { pay(g_wait[0]); memmove(g_wait, g_wait + 1, sizeof(Wait) * 15); g_nWait--; }
        g_wait[g_nWait++] = { now, 0.0f, 0.0f };
    }
    return g_wait[g_nWait - 1];
}
static const float kPopXp = 4.0f, kLandXp = 2.5f, kGrindXp = 3.0f, kManualXp = 2.5f;           // each; each; a second; a second
static float dropXp(float cm) { const float m = (cm - 150.0f) / 100.0f; return m <= 0.0f ? 0.0f : 6.0f + (m < 2.0f ? 12.0f * m : 24.0f); }
static void earn(int what, float raw, uint64_t now) {
    if (raw <= 0.0f) return;
    const float xp = worth(what, raw);
    Wait& w = waiting(now); g_heat[what] += raw; w.xp += xp; if (Street_Crowd()) w.bonus += 0.1f * xp;      // 10% more with people watching
}
void Skills_Bonus(int kind, float size, float times) {
    const Skater& s = Rpg_Skater();
    if (!Rpg_On(ON_SKILLS) || !s.sk || times <= 0.0f || size != size) return;
    const float xp = kind == 1 ? worth(X_GRIND, kGrindXp * upTo(size, 10.0f)) : kind == 2 ? worth(X_MANUAL, kManualXp * upTo(size, 10.0f))
                   : worth(X_POP, kPopXp) + worth(X_LAND, kLandXp) + worth(X_DROP, dropXp(size));
    waiting(s.now).bonus += xp * times;
}
float Skills_Gift(float xp) {
    if (!Rpg_On(ON_SKILLS)) return 0.0f;
    xp *= Rpg_Rate(RATE_XP); grow(xp); return xp;
}
static void experience(const Skater& s) {
    for (float& h : g_heat) h *= expf(-s.dt / 60.0f);
    if (s.fell) g_nWait = 0;                         // a fall: what was not safe yet is gone
    int n = 0; while (n < g_nWait && s.now - g_wait[n].t >= 2750) pay(g_wait[n++]);
    if (n) { g_nWait -= n; memmove(g_wait, g_wait + n, sizeof(Wait) * (size_t)g_nWait); }
    if (s.ragdoll || s.mode == 8) return;
    if (s.mode == 1 && s.speed > 100.0f) earn(X_ROLL, s.step / 3000.0f, s.now);                  // 1 XP every 30 m
    if (s.onFoot && !s.air && s.speed > 120.0f) earn(X_RUN, s.step / 5000.0f, s.now);
    if (s.popped) earn(X_POP, kPopXp, s.now);
    if (s.landed) { earn(X_LAND, kLandXp, s.now); earn(X_DROP, dropXp(s.drop), s.now); }
    if (s.hold == HOLD_GRIND) earn(X_GRIND, kGrindXp * s.dt, s.now);
    if (s.hold == HOLD_MANUAL && s.boardUp) earn(X_MANUAL, kManualXp * s.dt, s.now);
}

// ------------------------------------------------------------------ a beginner's falls
static const float kStance[5] = { 0.0f, 0.0f, 0.6f, 0.6f, 1.0f };                                // fakie and nollie are easier than switch
static const char* const kName[5] = { "regular", "regular", "fakie", "nollie", "switch" };
static uint64_t g_popAt = 0;                         // a pop whose fall is still to be decided, once the board is off the ground
static uint64_t g_landAt = 0;                        // a trick has touched down, and the stance he rolls away in is still to be read
static void beginner(const Skater& s) {
    if (s.popped) g_popAt = s.now; else if (s.ragdoll || s.onFoot || s.mode == 2) g_popAt = 0;
    const bool lifted = g_popAt && s.now - g_popAt >= 120; if (lifted) g_popAt = 0;
    if (s.landed && !s.onFoot && s.popStance) g_landAt = s.now;
    else if (s.air || s.ragdoll || s.onFoot || s.mode == 2) g_landAt = 0;
    const bool rolling = g_landAt && s.now - g_landAt >= 200; if (rolling) g_landAt = 0;          // the game turns the stance around just after the landing
    const float all = Rpg_Rate(RATE_FALLS) * (has(BOARD, 1) ? 0.7f : 1.0f); char why[80];
    if (Items_NeverFalls() || !Rpg_MayFall()) return;
    if (s.hold && s.holdSecs > (s.hold == HOLD_GRIND ? 0.5f : 0.8f)) {                            // a rate per second
        const bool grind = s.hold == HOLD_GRIND; const int skill = grind ? GRINDS : MANUALS;
        float rate = ((grind ? 0.45f : 0.28f) * green(skill) + 0.20f * kStance[s.holdStance] * green(MIND)) * all * Items_HoldMul() * (has(skill, 2) ? 0.6f : 1.0f);
        rate += Items_HoldAdd();
        if (Rpg_Rand() < rate * s.dt) { snprintf(why, sizeof(why), "in a %s, %s, %.0f%% a second", grind ? "grind" : "manual", kName[s.holdStance], rate * 100.0f); Rpg_Fall(why); }
    }
    if (lifted && s.air) {                                                                        // half as likely as on a landing, and nollie counts here
        const float chance = 0.10f * kStance[s.popStance] * green(MIND) * all;
        if (Rpg_Rand() < chance) { snprintf(why, sizeof(why), "a %s pop, chance %.0f%%", kName[s.popStance], chance * 100.0f); Rpg_Fall(why); return; }
    }
    if (rolling && (s.stance == STANCE_FAKIE || s.stance == STANCE_SWITCH)) {                     // rolling away in nollie is rolling regular
        const float chance = 0.20f * kStance[s.stance] * green(MIND) * all;
        if (Rpg_Rand() < chance) { snprintf(why, sizeof(why), "landed in %s (popped in %s), chance %.0f%%", kName[s.stance], kName[s.popStance], chance * 100.0f); Rpg_Fall(why); }
    }
}

// ------------------------------------------------------------------ the tick
static volatile long g_askPoint = 0, g_askPerk = 0;  // from the menu: skill + 1; skill * 2 + perk
void Skills_Tick(const Skater& s) {
    long r;
    if ((r = g_askPoint) != 0) { g_askPoint = 0; const int k = (int)r - 1; if (g_pts[k] < MAX_POINTS && points() > 0) { g_pts[k]++; Rpg_MarkDirty(); TwkLog("[skills] %s %d", kSkill[k].name, g_pts[k]); } }
    if ((r = g_askPerk) != 0)  { g_askPerk = 0; const int k = (int)(r - 1) / 2, p = (int)(r - 1) % 2; if (!g_perk[k] && perks() > 0) { g_perk[k] = p + 1; Rpg_MarkDirty(); TwkLog("[skills] perk: %s", kSkill[k].perk[p].name); } }
    if (!s.sk) { g_nWait = 0; g_popAt = 0; g_landAt = 0; return; }
    beginner(s);
    if (!Rpg_On(ON_SKILLS)) return;
    experience(s);
    const int plus[NSK] = { 0, Items_BoardBonus(), Items_PopBonus(), Items_PopBonus() };
    for (const auto& k : kSetting) { const int p = g_pts[k.skill] + plus[k.skill]; Adv_Scale(k.setting, 0.5f + 0.05f * (float)(p < MAX_POINTS ? p : MAX_POINTS)); }
}
void Skills_Reset() { g_xp = 0.0; g_level = 0; g_nWait = 0; memset(g_pts, 0, sizeof(g_pts)); memset(g_perk, 0, sizeof(g_perk)); memset(g_heat, 0, sizeof(g_heat)); }

// ------------------------------------------------------------------ the menu
void Skills_Status(char* out, size_t cap) {
    const int l = g_level;
    size_t n = (size_t)(l < MAX_LEVEL ? snprintf(out, cap, "Level %d   XP %.0f / %.0f", l, g_xp, xpFor(l + 1)) : snprintf(out, cap, "Level %d, Pro Skater", l));
    if (points() && n < cap) n += (size_t)snprintf(out + n, cap - n, "   Points %d", points());
    if (perks() && n < cap)  n += (size_t)snprintf(out + n, cap - n, "   Perks %d", perks());
    if (Rpg_On(ON_MONEY) && n < cap) snprintf(out + n, cap - n, "   $%ld", Career_Money());
}
void Skills_Menu(const OmpMenuApi* api) {
    char b[260];
    for (int k = 0; k < NSK; k++) {                  // one row each: the skill (a click spends a point), then its perk or the two to choose from
        const int p = g_perk[k];
        snprintf(b, sizeof(b), "%s  %d/%d%s###skill%d", kSkill[k].name, g_pts[k], (int)MAX_POINTS, points() && g_pts[k] < MAX_POINTS ? "  +" : "", k);
        if (api->Button(b)) g_askPoint = k + 1;
        snprintf(b, sizeof(b), "(%s)", kSkill[k].note); api->SameLine(); api->TextDisabled(b);
        for (int i = 0; i < 2; i++) if (p == i + 1 || (!p && perks())) {
            snprintf(b, sizeof(b), "%s%s###perk%d", p ? "" : "+ ", kSkill[k].perk[i].name, k * 2 + i); api->SameLine();
            if (api->Button(b)) g_askPerk = k * 2 + i + 1;
            snprintf(b, sizeof(b), "(%s)", kSkill[k].perk[i].note); api->SameLine(); api->TextDisabled(b);
        }
    }
}
