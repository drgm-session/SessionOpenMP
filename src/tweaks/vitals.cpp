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
// SessionRPG -- vitals. See vitals.h.
#include "tweaks_common.h"
#include "vitals.h"
#include "adv_settings.h"
#include "hud.h"
#include "injury.h"
#include "items.h"
#include "skills.h"

static float g_v[NUM_VITALS] = { 100.0f, 100.0f, 0.0f, 0.0f, 50.0f };
static float g_calm = 0.0f; static int g_row = 0;    // seconds without anything exciting; clean landings in a row

static float low(int which)  { return Rpg_On(ON_VITALS) && g_v[which] < 50.0f ? (50.0f - g_v[which]) / 50.0f : 0.0f; }      // 0 at half or more, 1 at empty
static float mood()          { return Rpg_On(ON_VITALS) ? (g_v[MORALE] - 50.0f) / 50.0f : 0.0f; }                          // -1..1
static float rush()          { return Rpg_On(ON_VITALS) ? g_v[ADRENALINE] / 100.0f : 0.0f; }                                 // 0..1
static int   hurting()       { return Rpg_On(ON_VITALS) && !Items_Painkillers() ? Injury_Count() : 0; }
float Vitals_Get(int which)  { return g_v[which]; }
void  Vitals_Add(int which, float points) {
    if (which == MORALE && points > 0.0f) points *= Skills_MoraleMul();
    const float v = g_v[which] + points; g_v[which] = v < 0.0f ? 0.0f : v > 100.0f ? 100.0f : v;
}
void  Vitals_Reset()         { g_v[THIRST] = g_v[ENERGY] = 100.0f; g_v[ADRENALINE] = g_v[FEAR] = 0.0f; g_v[MORALE] = 50.0f; g_row = 0; }

float Vitals_FatigueMul()    { return (1.0f + 0.30f * low(THIRST) + 0.15f * low(ENERGY)) * (1.0f - 0.15f * mood()) * (1.0f - 0.30f * rush()); }
float Vitals_RestMul()       { return 1.0f - 0.30f * low(THIRST); }
float Vitals_PopFactor()     { return (1.0f - 0.10f * low(ENERGY)) * (1.0f + 0.08f * rush()); }
float Vitals_XpMul()         { const int n = hurting(); return (1.0f + 0.20f * mood()) * (1.0f - 0.10f * low(ENERGY)) * (1.0f + 0.10f * (float)(n < 4 ? n : 4)); }
float Vitals_MoneyMul()      { return 1.0f + 0.20f * mood(); }
float Vitals_StumbleMul(bool bigDrop) { return Rpg_On(ON_VITALS) ? 1.0f + g_v[FEAR] / 100.0f * (1.0f - 0.5f * rush()) * (bigDrop ? 1.0f : 0.3f) : 1.0f; }
float Vitals_InjuryMul()     { return hurting() ? 1.20f : 1.0f; }

static void excite(float points) { Vitals_Add(ADRENALINE, points * Skills_AdrenalineMul() * Injury_AdrenalineMul()); g_calm = 0.0f; }
void Vitals_Tick(const Skater& s) {
    if (!s.sk || !Rpg_On(ON_VITALS)) return;
    const float act = s.ragdoll ? 0.0f : s.speed < 400.0f ? s.speed / 400.0f : 1.0f, streak = 1.0f + 0.05f * (float)(g_row < 10 ? g_row : 10);
    Vitals_Add(THIRST, -(0.012f + 0.020f * act) * s.dt);
    Vitals_Add(ENERGY, (s.seated ? 0.050f : -(0.010f + 0.018f * act)) * s.dt);
    if (s.fell) {
        g_v[ADRENALINE] = 0.0f; g_row = 0;
        Vitals_Add(FEAR, 20.0f * Skills_FearMul()); Vitals_Add(MORALE, -3.0f);
    }
    if (s.popped) excite(1.5f * streak);
    if (s.landed) {
        g_row++; excite(4.0f * streak + (s.drop > 150.0f ? upTo(s.drop * 0.06f, 25.0f) : 0.0f));
        Vitals_Add(FEAR, -10.0f * Skills_CalmMul()); Vitals_Add(MORALE, 1.0f);
    }
    if (s.hold) excite(2.0f * s.dt);
    if (s.speed > 500.0f && !s.ragdoll) excite(1.5f * s.dt);
    g_calm += s.dt; if (g_calm > 3.0f) Vitals_Add(ADRENALINE, -1.5f * s.dt);
    Vitals_Add(FEAR, -0.25f * Skills_CalmMul() * s.dt);
    g_v[MORALE] += (50.0f - g_v[MORALE]) * 0.003f * s.dt;
    Adv_Scale(ADV_MAX_PUSH, (1.0f - 0.10f * low(ENERGY)) * (1.0f + 0.06f * rush()));
}
void Vitals_Hud() {
    if (!Rpg_On(ON_VITALS)) return;
    const bool all = Rpg_On(HUD_ALL);
    if (all || g_v[THIRST] < 60.0f)     Hud_Left("Thirst %.0f%%", g_v[THIRST]);
    if (all || g_v[ENERGY] < 60.0f)     Hud_Left("Energy %.0f%%", g_v[ENERGY]);
    if (all || g_v[ADRENALINE] >= 5.0f) Hud_Left("Adrenaline %.0f%%", g_v[ADRENALINE]);
    if (all || g_v[FEAR] >= 5.0f)       Hud_Left("Fear %.0f%%", g_v[FEAR]);
    if (all || fabsf(g_v[MORALE] - 50.0f) > 10.0f) Hud_Left("Morale %.0f%%", g_v[MORALE]);
    if (hurting())                      Hud_Left("Playing hurt: +%d%% XP", 10 * (hurting() < 4 ? hurting() : 4));
}

static float percent(const char* b, const char* key, int def) { const int v = TwkIniIntQuiet(b, key, def); return v < 0 ? 0.0f : v > 100 ? 100.0f : (float)v; }
void Vitals_Read(const char* b) { g_v[THIRST] = percent(b, "VitalsThirst", 100); g_v[ENERGY] = percent(b, "VitalsEnergy", 100); g_v[MORALE] = percent(b, "VitalsMorale", 50); }
void Vitals_Write(RpgIni& o) {
    o.Int("VitalsThirst", (long)(g_v[THIRST] + 0.5f)); o.Int("VitalsEnergy", (long)(g_v[ENERGY] + 0.5f)); o.Int("VitalsMorale", (long)(g_v[MORALE] + 0.5f));
}
