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
// SessionRPG -- fatigue and injuries. See injury.h.
#include "tweaks_common.h"
#include "injury.h"
#include "adv_settings.h"
#include "hud.h"
#include "items.h"
#include "sit.h"                 // Sit_BodySample -- where the points of his body are
#include "skills.h"
#include "vitals.h"
#include "injury_sound.h"        // kSndHead

// ------------------------------------------------------------------ the numbers (fatigue as a fraction: 0.01 = 1%)
static const float kPush = 0.015f, kPushing = 0.015f;            // each push, and each second of pushing; both times the game's own push speed
static const float kPop = 0.015f, kRun = 0.025f, kHold = 0.025f; // each pop; a second of running; a second in a grind or a manual
static const float kFall = 0.06f;
static const float kDropFrom = 150.0f, kDrop = 0.08f, kDropMost = 0.35f;     // a drop: from this height (cm), per metre above it, at most
static const float kRest = 0.003f, kRestTired = 0.024f;          // recovered each second: this, and this much more the more tired he is
static const float kSpeed[3]  = { 250.0f, 550.0f, 850.0f };      // cm/s of a fall that hurts lightly, medium, heavily (100 cm/s = 3.6 km/h)
static const float kChance[3] = { 0.10f, 0.22f, 0.50f };
static const float kSecs[3]   = { 60.0f, 240.0f, 600.0f };
static const float kPower[3]  = { 0.4f, 0.7f, 1.0f };
static const char* const kSevName[3] = { "light", "medium", "heavy" };

// What each part of the body does at full strength (heavy and fresh); it fades as it heals. push, run, pop, flip: how much of them goes.
// hold: more fatigue in grinds and manuals; all: more from everything; slow: slower recovery; stumble: more falls on landings.
struct Body { const char* name; float push, run, pop, flip, hold, all, slow, stumble; };
static const Body kBody[] = {
    { "Ankle", 0.35f, 0.35f, 0.00f, 0.30f, 0.50f, 0.00f, 0.00f, 0.15f },
    { "Knee",  0.25f, 0.30f, 0.35f, 0.00f, 0.50f, 0.00f, 0.00f, 0.25f },
    { "Wrist", 0.00f, 0.00f, 0.00f, 0.00f, 0.50f, 0.00f, 0.00f, 0.00f },
    { "Back",  0.25f, 0.25f, 0.00f, 0.00f, 0.00f, 0.40f, 0.50f, 0.00f },
    { "Head",  0.20f, 0.20f, 0.25f, 0.25f, 0.00f, 0.50f, 0.50f, 0.40f },
};
enum { ANKLE = 0, KNEE, WRIST, BACK, HEAD, MAX_INJURIES = 4 };

// ------------------------------------------------------------------ state
struct Injury { int part, sev; float left, total; };
static Injury g_inj[MAX_INJURIES]; static int g_n = 0;
static float  g_fat = 0.0f;
struct Hurt { float push, run, pop, flip, stumble, all, hold, rest; };       // all of them together
static Hurt g_hurt = { 0, 0, 0, 0, 0, 1, 1, 1 };
static struct { bool on; int sev, lowest; float chance; uint64_t t0, seen; float z[9], v[9]; } g_hit;       // a fall on its way to the ground
static int g_push = 0;
static float g_scratch = 0.0f;                       // scratched hands: seconds left

static void sumUp() {
    Hurt h = { 0, 0, 0, 0, 0, 1, 1, 1 };
    for (int i = 0; i < g_n; i++) {
        const Body& b = kBody[g_inj[i].part]; const float k = kPower[g_inj[i].sev] * g_inj[i].left / g_inj[i].total;
        h.push += b.push * k; h.run += b.run * k; h.pop += b.pop * k; h.flip += b.flip * k; h.stumble += b.stumble * k;
        h.all *= 1.0f + b.all * k; h.hold *= 1.0f + b.hold * k; h.rest *= 1.0f - b.slow * k;
    }
    h.push = upTo(h.push, 0.5f); h.run = upTo(h.run, 0.5f); h.pop = upTo(h.pop, 0.5f); h.flip = upTo(h.flip, 0.5f); h.stumble = upTo(h.stumble, 0.7f);
    if (h.rest < 0.5f) h.rest = 0.5f;
    g_hurt = h;
}
void  Injury_Reset()      { g_fat = 0.0f; g_n = 0; g_hit.on = false; g_scratch = 0.0f; sumUp(); }
float Injury_Fatigue()    { return Rpg_On(ON_FATIGUE) ? g_fat : 0.0f; }
int   Injury_Count()      { return Rpg_On(ON_FATIGUE) ? g_n : 0; }
void  Injury_Relieve(float f) { g_fat = g_fat > f ? g_fat - f : 0.0f; }
void  Injury_Heal(float part) { for (int i = 0; i < g_n; i++) g_inj[i].left *= 1.0f - part; }
float Injury_AdrenalineMul() { return Rpg_On(ON_FATIGUE) && g_scratch > 0.0f ? 1.25f : 1.0f; }
float Injury_PopFactor()  { return Rpg_On(ON_FATIGUE) ? (1.0f - 0.15f * g_fat) * (1.0f - g_hurt.pop) : 1.0f; }
float Injury_FlipFactor() { return Rpg_On(ON_FATIGUE) ? (1.0f - 0.15f * g_fat) * (1.0f - g_hurt.flip) : 1.0f; }

static void tire(int what, float f) {
    f *= Rpg_Rate(RATE_FATIGUE) * g_hurt.all * Skills_FatigueMul(what) * Items_FatigueMul(what) * Vitals_FatigueMul();
    if (what == FAT_MANUAL || what == FAT_GRIND) f *= g_hurt.hold;
    g_fat = upTo(g_fat + f, 1.0f);
}

// ------------------------------------------------------------------ a fall
static void hurt(int part, int sev) {
    const float secs = kSecs[sev] * Rpg_Rate(RATE_HEAL_TIME);
    if (secs <= 0.0f) return;
    int i = 0; while (i < g_n && g_inj[i].part != part) i++;
    if (i < g_n) {                                               // the same part again: worse, not twice
        Injury& j = g_inj[i];
        if (sev > j.sev || j.left < secs) j.sev = sev;           // ...unless the old one was nearly gone: then it is the new one
        j.total = j.left = (secs > j.left ? secs : j.left) + 30.0f;
    } else {
        if (g_n == MAX_INJURIES) { i = 0; for (int k = 1; k < g_n; k++) if (g_inj[k].left < g_inj[i].left) i = k; } else g_n++;       // no room: the one nearest to healed makes it
        g_inj[i] = { part, sev, secs, secs };
    }
    TwkLog("[injury] %s: %s, %.0f s", kBody[part].name, kSevName[g_inj[i].sev], g_inj[i].left);
    Hud_Say("%s injured: %s", kBody[part].name, kSevName[g_inj[i].sev]);
    if (part == HEAD) Rpg_Sound(kSndHead);
}
static void fallen(const Skater& s) {                            // the fall begins: how bad it can be depends on the speed he carried
    tire(FAT_FALL, kFall);
    const float v = s.carried * Skills_FallMul() * Items_FallMul();
    int sev = -1; for (int i = 0; i < 3; i++) if (v >= kSpeed[i]) sev = i;
    g_hit.on = false;
    if (sev < 0) return;
    memset(&g_hit, 0, sizeof(g_hit)); g_hit.on = true; g_hit.sev = sev; g_hit.lowest = -1; g_hit.t0 = s.now;
    g_hit.chance = (kChance[sev] + 0.10f * g_fat) * Rpg_Rate(RATE_INJURIES) * Skills_InjuryMul() * Vitals_InjuryMul();
}
static void unhurt() {                                           // a fall that injured nothing: one in five leaves him with scratched hands, which is not an injury
    const float roll = Rpg_Rand();
    TwkLog("[injury] no injury, scratched hands: chance 20%%, roll %.0f", roll * 100.0f);
    if (roll >= 0.20f || !Rpg_On(ON_VITALS)) return;             // it is all about adrenaline
    g_scratch = 60.0f; Hud_Say("Scratched hands: adrenaline grows 25%% faster");
}
static void impact(int point) {                                  // Sit_BodySample: 0 head, 1 upper back, 2 pelvis, 3/4 feet, 5/6 knees, 7/8 hands; -1 unknown
    static const int kPart[9] = { HEAD, BACK, BACK, ANKLE, ANKLE, KNEE, KNEE, WRIST, WRIST };
    const int part = point < 0 ? (int)(Rpg_Rand() * 5.0f) % 5 : kPart[point];
    const float roll = Rpg_Rand(); int sev = g_hit.sev; const char* pads = "";
    g_hit.on = false;
    if (roll < g_hit.chance && Items_PadsTakeIt()) { sev = roll < g_hit.chance * 0.4f ? sev - 1 : -1; pads = ", the protections took it"; }      // often nothing is left of it, or a step less
    TwkLog("[injury] hits the ground with the %s: chance %.0f%%, roll %.0f%s", kBody[part].name, g_hit.chance * 100.0f, roll * 100.0f, pads);
    if (roll < g_hit.chance && sev >= 0) hurt(part, sev); else unhurt();
}
static void falling(const Skater& s) {                           // which point of the body comes down hard and stops first?
    if (!s.ragdoll || s.now - g_hit.t0 > 1500) { if (g_hit.lowest < 0) impact(-1); else { g_hit.on = false; unhurt(); } return; }      // a slide hits nothing; -1: his body could not be read
    if (s.now - g_hit.seen < 8) return;
    float p[9][3]; const int mask = Sit_BodySample(s.sk, p); const float dt = g_hit.seen ? (float)(s.now - g_hit.seen) * 0.001f : 0.0f;
    int hit = -1, low = -1;
    for (int i = 0; i < 9; i++) if (mask & (1 << i)) {
        const float z = p[i][2], v = dt > 0.0f ? (z - g_hit.z[i]) / dt : 0.0f;
        if (low < 0 || z < p[low][2]) low = i;
        if (g_hit.v[i] <= -120.0f && v > -40.0f && (hit < 0 || z < p[hit][2])) hit = i;
        g_hit.z[i] = z; g_hit.v[i] = v;
    }
    if (mask) { g_hit.lowest = low; g_hit.seen = s.now; }
    if (hit >= 0) impact(hit);
}

// ------------------------------------------------------------------ the tick
void Injury_Tick(const Skater& s) {
    enum { SK_PUSH_STATE = 0x61c, SK_PUSH_SPEED = 0x620 };       // FSkateboardingAnimParams: PushState (0 = not pushing), PushSpeedMultiplier (over 1 when tapped fast)
    if (!s.sk || !Rpg_On(ON_FATIGUE)) return;
    sumUp();
    // what tires him
    const int push = twkB(s.sk, SK_PUSH_STATE);
    if (push > 0) {
        float k = twkF(s.sk, SK_PUSH_SPEED); if (!(k >= 1.0f && k < 10.0f)) k = 1.0f;
        tire(FAT_PUSH, ((push != g_push ? kPush : 0.0f) + kPushing * s.dt) * k);
    }
    g_push = push;
    if (s.onFoot && !s.ragdoll && s.speed > 120.0f) tire(FAT_RUN, kRun * upTo(s.speed / 450.0f, 1.5f) * s.dt);       // a walk is free
    if (s.popped) tire(FAT_POP, kPop);
    if (s.hold) tire(s.hold == HOLD_GRIND ? FAT_GRIND : FAT_MANUAL, kHold * s.dt);
    if (s.hold && g_fat > 0.995f) Rpg_Fall("exhausted, his legs give out");
    if (s.fell) fallen(s); else if (g_hit.on) falling(s);
    // rest
    const float rest = s.dt * (s.speed < 30.0f ? 2.0f : 1.0f) * (s.seated ? 1.5f : 1.0f);
    g_fat -= (kRest + kRestTired * g_fat) * rest * Rpg_Rate(RATE_RECOVERY) * g_hurt.rest * Items_RestMul() * Vitals_RestMul() * Skills_RestMul();
    if (g_fat < Items_FatigueFloor()) g_fat = Items_FatigueFloor();
    if (g_fat < 0.0f) g_fat = 0.0f;
    if (g_scratch > 0.0f) g_scratch -= s.dt;
    for (int i = 0; i < g_n; i++) {
        g_inj[i].left -= rest * Skills_HealMul();
        if (g_inj[i].left > 0.0f) continue;
        Hud_Say("%s healed", kBody[g_inj[i].part].name);
        for (int k = i + 1; k < g_n; k++) g_inj[k - 1] = g_inj[k];
        g_n--; i--;
    }
    // a landing: a big drop costs, and a tired, hurt or scared skater may not hold it
    if (s.landed) {
        const float high = s.drop > kDropFrom ? (s.drop - kDropFrom) / 100.0f : 0.0f;
        if (high > 0.0f) tire(FAT_DROP, upTo(kDrop * high, kDropMost));
        const float tired = g_fat > 0.5f ? (g_fat - 0.5f) * 2.0f : 0.0f;
        const float chance = upTo((0.12f * tired + 0.20f * g_hurt.stumble + upTo(0.06f * high, 0.25f) * Skills_DropMul()) * Vitals_StumbleMul(high > 0.0f) * Rpg_Rate(RATE_FALLS), 0.35f);
        if (Rpg_MayFall() && Rpg_Rand() < chance) {
            char why[96]; snprintf(why, sizeof(why), "a landing, chance %.0f%% (fatigue %.0f%%, drop %.1f m)", chance * 100.0f, g_fat * 100.0f, s.drop / 100.0f);
            Rpg_Fall(why);
        }
    }
    // what it takes from him
    Adv_Scale(ADV_MAX_PUSH, (1.0f - 0.25f * g_fat) * (1.0f - g_hurt.push));
    Adv_Scale(ADV_MAX_SPRINT, (1.0f - 0.20f * g_fat) * (1.0f - g_hurt.run));
}
void Injury_Hud() {
    if (!Rpg_On(ON_FATIGUE)) return;
    if (Rpg_On(HUD_ALL) || g_fat >= 0.15f) Hud_Left("Fatigue %.0f%%", g_fat * 100.0f);
    for (int i = 0; i < g_n; i++) Hud_Left("%s - %s", kBody[g_inj[i].part].name, kSevName[g_inj[i].sev]);
    if (g_scratch > 0.0f && Rpg_On(ON_VITALS)) { const int left = (int)(g_scratch + 0.99f); Hud_Left("Scratched hands %d:%02d", left / 60, left % 60); }
}
