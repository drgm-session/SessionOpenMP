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
// SessionRPG -- items. See items.h.
#define _CRT_SECURE_NO_WARNINGS
#include "tweaks_common.h"
#include "ui/menu_ext.h"
#include "items.h"
#include "adv_settings.h"
#include "career.h"
#include "hud.h"
#include "injury.h"
#include "items_sound.h"         // kSndWater...: ready-made WAV files
#include "skills.h"
#include "vitals.h"

enum { TTOOL = 0, WAX, WATER, SNACKS, BANDAGES, BEER, PAINKILLERS, SHOES, SETUP, PADS, WEED, FIRST_AID, COCAINE, NI };       // in the order of the shop
enum { PAD_HITS = 5 };
struct Def { const char* name; const char* save; int price, key; bool gear; float lasts, wait; const unsigned char* sound; const char* note; };
static const Def kItem[NI] = {                       // save: its name in the settings file; key: a Windows key number (T-tool: see defaultKey); lasts, wait: seconds
    { "T-tool",       "TTool",       10,  0,    true,  3600, 0,   nullptr,         "1 hour: 30% fewer beginner falls in manuals and grinds" },
    { "Wax",          "Wax",         30,  '9',  true,  1800, 0,   nullptr,         "30 min: your own Grinds Friction. Without it the friction is held at 10" },
    { "Water",        "Water",       5,   '1',  false, 0,    60,  kSndWater,       "20% less fatigue and 35% less thirst at once. One a minute" },
    { "Snacks",       "Snacks",      10,  '8',  false, 0,    60,  kSndSnacks,      "40% more energy. One a minute" },
    { "Bandages",     "Bandages",    20,  '2',  false, 0,    300, kSndBandages,    "injuries lose 10-20% of the time they have left. One every 5 min" },
    { "Beer",         "Beer",        8,   '3',  false, 300,  0,   kSndBeer,        "5 min: 30% less fatigue from pops, manuals and grinds, but he wobbles in manuals and grinds. Morale +20" },
    { "Painkillers",  "Painkillers", 50,  '4',  false, 600,  600, kSndPainkillers, "10 min: falls hurt 30% less. Injuries lose 20-40% of the time they have left" },
    { "Better shoes", "Shoes",       130, '0',  true,  3600, 0,   nullptr,         "1 hour: one point more of Board Control, 20% fewer beginner falls and 10% less fatigue in manuals and grinds" },
    { "Better setup", "Setup",       170, 0xBD, true,  3600, 0,   nullptr,         "1 hour: two points more of Pop and of Scoop & Flick, 25% fewer beginner falls in manuals and grinds" },
    { "Protections",  "Pads",        80,  0xBB, true,  0,    0,   nullptr,         "they take the next 5 falls that were going to hurt: often nothing happens, or the injury is a step lighter" },
    { "Weed",         "Weed",        70,  '5',  false, 300,  0,   kSndWeed,        "5 min: 30% less fatigue, twice the recovery; 15% less pop, 10% less push. Morale +20" },
    { "First Aid",    "FirstAid",    150, '6',  false, 0,    60,  kSndFirstAid,    "injuries lose 50-60% of the time they have left" },
    { "Cocaine",      "Cocaine",     90,  '7',  false, 600,  0,   kSndCocaine,     "10 min without any fatigue, then a 3 min hangover: fatigue never under 60%, slower recovery. Morale +40" },
};
static const float kHangover = 180.0f;
static int   g_stock[NI], g_key[NI], g_pads = 0;     // hits the protections can still take
static float g_left[NI], g_wait[NI], g_hang = 0.0f;  // seconds of effect left, until it can be used again, of hangover

static bool  on(int i) { return g_left[i] > 0.0f && Rpg_On(ON_ITEMS); }
static bool  pro()     { return Rpg_On(ON_ITEMS) && Skills_Level() >= 100; }
static int   defaultKey(int i) {                     // the key to the left of the 1 has another number on every keyboard (Spanish, American...): ask for the one in that place
    if (i != TTOOL) return kItem[i].key;
    const int k = (int)MapVirtualKeyA(0x29, 1 /* place -> key number */); return k > 0 && k < 256 ? k : 0xDC;
}

float Items_FatigueMul(int what) {
    if (on(COCAINE)) return 0.0f;
    const bool hold = what == FAT_MANUAL || what == FAT_GRIND;
    return (pro() ? 0.90f : 1.0f) * (on(WEED) ? 0.70f : 1.0f) * (on(BEER) && (hold || what == FAT_POP) ? 0.70f : 1.0f) * (on(SHOES) && hold ? 0.90f : 1.0f);
}
float Items_RestMul()       { return (pro() ? 1.25f : 1.0f) * (on(WEED) ? 2.0f : 1.0f) * (g_hang > 0.0f && Rpg_On(ON_ITEMS) ? 0.7f : 1.0f); }
float Items_FatigueFloor()  { return g_hang > 0.0f && Rpg_On(ON_ITEMS) ? 0.60f : 0.0f; }
float Items_FallMul()       { return (pro() ? 0.90f : 1.0f) * (on(PAINKILLERS) ? 0.70f : 1.0f); }
float Items_PopFactor()     { return on(WEED) ? 0.85f : 1.0f; }
float Items_HoldMul()       { return (on(TTOOL) ? 0.70f : 1.0f) * (on(SETUP) ? 0.75f : 1.0f) * (on(SHOES) ? 0.80f : 1.0f); }
float Items_HoldAdd()       { return on(BEER) ? 0.10f : 0.0f; }
bool  Items_NeverFalls()    { return pro(); }
bool  Items_Painkillers()   { return on(PAINKILLERS); }
int   Items_BoardBonus()    { return on(SHOES) ? 1 : 0; }
int   Items_PopBonus()      { return on(SETUP) ? 2 : 0; }
bool  Items_PadsTakeIt() {
    if (g_pads <= 0 || !Rpg_On(ON_ITEMS)) return false;
    if (--g_pads) Hud_Say("The protections took it, %d of %d left", g_pads, (int)PAD_HITS); else Hud_Say("The protections took it and broke");
    Rpg_MarkDirty(); return true;
}

// ------------------------------------------------------------------ using and buying
static void mmss(char* out, size_t cap, float secs) { const int s = (int)(secs + 0.99f); snprintf(out, cap, "%d:%02d", s / 60, s % 60); }
static void use(const Skater& s, int i) {
    const Def& d = kItem[i]; char t[16];
    if (!d.gear && !s.onFoot && !s.seated) { Hud_Say("%s: get off the board or sit down first", d.name); return; }
    if (g_left[i] > 0.0f) { mmss(t, sizeof(t), g_left[i]); Hud_Say("%s: still on, %s", d.name, t); return; }
    if (i == PADS && g_pads > 0) { Hud_Say("Protections: still on, %d of %d left", g_pads, (int)PAD_HITS); return; }
    if (g_wait[i] > 0.0f) { mmss(t, sizeof(t), g_wait[i]); Hud_Say("%s: again in %s", d.name, t); return; }
    if ((i == BEER || i == WEED || i == COCAINE) && (on(BEER) || on(WEED) || on(COCAINE) || g_hang > 0.0f)) { Hud_Say("%s: not on top of the other one", d.name); return; }
    if ((i == BANDAGES || i == FIRST_AID) && !Injury_Count()) { Hud_Say("%s: no injuries", d.name); return; }
    if (g_stock[i] <= 0 && !pro()) { Hud_Say("%s: none left", d.name); return; }
    if (!pro()) g_stock[i]--;
    g_left[i] = d.lasts; g_wait[i] = d.wait * (pro() ? 0.5f : 1.0f);
    float healed = 0.0f;
    switch (i) {
        case WATER:       Injury_Relieve(0.20f); Vitals_Add(THIRST, 35.0f); break;
        case SNACKS:      Vitals_Add(ENERGY, 40.0f); break;
        case BANDAGES:    healed = 0.10f + 0.10f * Rpg_Rand(); break;
        case FIRST_AID:   healed = 0.50f + 0.10f * Rpg_Rand(); break;
        case PAINKILLERS: if (Injury_Count()) healed = 0.20f + 0.20f * Rpg_Rand(); break;
        case BEER: case WEED: Vitals_Add(MORALE, 20.0f); break;
        case COCAINE:     Vitals_Add(MORALE, 40.0f); break;
        case PADS:        g_pads = PAD_HITS; break;
    }
    if (healed > 0.0f) { Injury_Heal(healed); Hud_Say("%s: %.0f%% less time to heal", d.name, healed * 100.0f); }
    else if (d.lasts > 0.0f) Hud_Say("%s: %.0f min", d.name, d.lasts / 60.0f);
    else Hud_Say("%s used", d.name);
    Rpg_Sound(d.sound); Rpg_MarkDirty();
    TwkLog("[items] %s used, %d left", d.name, g_stock[i]);
}
static void buy(int i) {
    const Def& d = kItem[i];
    if (pro()) return;
    if (i == PADS && (g_stock[i] || g_pads)) { Hud_Say("%s: you already have it", d.name); return; }
    if (!Career_Spend(d.price)) { Hud_Say("%s: not enough money", d.name); return; }
    g_stock[i]++; Rpg_MarkDirty(); Hud_Say("%s bought", d.name); TwkLog("[items] %s bought for $%d", d.name, d.price);
}
static volatile long g_askUse = 0, g_askBuy = 0;     // from the menu: item + 1
void Items_Tick(const Skater& s) {
    if (!Rpg_On(ON_ITEMS)) { g_askUse = 0; g_askBuy = 0; return; }
    long r;
    if ((r = g_askBuy) != 0) { g_askBuy = 0; buy((int)r - 1); }
    if (!s.sk) return;
    for (int i = 0; i < NI; i++) {
        if (g_wait[i] > 0.0f) g_wait[i] -= s.dt;
        if (g_left[i] <= 0.0f || (g_left[i] -= s.dt) > 0.0f) continue;
        g_left[i] = 0.0f;
        if (i == COCAINE) { g_hang = kHangover; Hud_Say("Cocaine: hangover"); } else Hud_Say("%s: it is over", kItem[i].name);
    }
    if (g_hang > 0.0f) g_hang -= s.dt;
    if ((r = g_askUse) != 0) { g_askUse = 0; use(s, (int)r - 1); }
    for (int i = 0; i < NI; i++) if (g_key[i] && Rpg_KeyHit(g_key[i])) use(s, i);
    if (on(WEED)) Adv_Scale(ADV_MAX_PUSH, 0.90f);
    if (!on(WAX)) Adv_Hold(ADV_GRIND_FRICTION, 10.0f);
}
void Items_Hud() {
    if (!Rpg_On(ON_ITEMS)) return;
    char t[16];
    for (int i = 0; i < NI; i++) if (g_left[i] > 0.0f) { mmss(t, sizeof(t), g_left[i]); Hud_Right("%s %s", kItem[i].name, t); }
    if (g_hang > 0.0f) { mmss(t, sizeof(t), g_hang); Hud_Right("Hangover %s", t); }
    if (g_pads > 0) Hud_Right("Protections %d/%d", g_pads, (int)PAD_HITS);
}
void Items_Give(int i, int many) { if (i >= 0 && i < NI && many > 0) { g_stock[i] += many; Rpg_MarkDirty(); } }
const char* Items_Name(int i) { return i >= 0 && i < NI ? kItem[i].name : ""; }
void Items_Reset() { memset(g_stock, 0, sizeof(g_stock)); memset(g_left, 0, sizeof(g_left)); memset(g_wait, 0, sizeof(g_wait)); g_hang = 0.0f; g_pads = 0; }

// ------------------------------------------------------------------ the settings file
static int numbers(const char* b, const char* key, int* v, int most) {
    char t[128]; TwkIniStr(b, key, t, sizeof(t), ""); const char* q = t; int n = 0, used = 0;
    while (n < most && sscanf(q, "%d%n", &v[n], &used) == 1) { n++; q += used; if (*q == ',') q++; }
    return n;
}
void Items_Read(const char* b) {
    char k[40]; int bought[16] = {}, used[16] = {};
    const int n = numbers(b, "ItemsBought", bought, 16); numbers(b, "ItemsUsed", used, 16);           // an older build: two lists in the order of its table
    static const int kOld[13] = { TTOOL, WAX, WATER, BANDAGES, BEER, PAINKILLERS, SETUP, WEED, FIRST_AID, COCAINE, SNACKS, SHOES, PADS };
    for (int i = 0; i < NI; i++) {
        int old = 0; for (int j = 0; j < 13; j++) if (kOld[j] == i) { const int at = j + (n == 14 && j >= 10 ? 1 : 0); old = at < 16 ? i == TTOOL ? (bought[at] > 0) : bought[at] - used[at] : 0; }
        snprintf(k, sizeof(k), "Stock%s", kItem[i].save); g_stock[i] = TwkIniIntQuiet(b, k, old); if (g_stock[i] < 0) g_stock[i] = 0; if (g_stock[i] > 9999) g_stock[i] = 9999;
        snprintf(k, sizeof(k), "Key%s", kItem[i].save);   g_key[i] = TwkIniIntQuiet(b, k, defaultKey(i)); if (g_key[i] < 0 || g_key[i] > 255) g_key[i] = 0;
        snprintf(k, sizeof(k), "Left%s", kItem[i].save);  g_left[i] = kItem[i].lasts >= 1800.0f ? upTo((float)TwkIniIntQuiet(b, k, 0), kItem[i].lasts) : 0.0f;
    }
    g_pads = TwkIniIntQuiet(b, "ProtectionHits", 0); if (g_pads < 0 || g_pads > PAD_HITS) g_pads = 0;
}
void Items_Write(RpgIni& o) {
    char k[40];
    for (int i = 0; i < NI; i++) { snprintf(k, sizeof(k), "Stock%s", kItem[i].save); o.Int(k, g_stock[i]); }
    for (int i = 0; i < NI; i++) if (kItem[i].lasts >= 1800.0f) { snprintf(k, sizeof(k), "Left%s", kItem[i].save); o.Int(k, (long)g_left[i], "seconds left"); }
    o.Int("ProtectionHits", g_pads);
}
void Items_WriteKeys(RpgIni& o) { char k[40]; for (int i = 0; i < NI; i++) { snprintf(k, sizeof(k), "Key%s", kItem[i].save); o.Int(k, g_key[i], kItem[i].name); } }

// ------------------------------------------------------------------ the menu: one row each, a click uses it, the second button buys one
void Items_Menu(const OmpMenuApi* api) {
    char b[260], t[16];
    if (!Rpg_On(ON_ITEMS)) { api->Text("Items are off (Options)"); return; }
    for (int i = 0; i < NI; i++) {
        const Def& d = kItem[i]; const int k = g_key[i];
        size_t l = (size_t)snprintf(b, sizeof(b), "%s", d.name);
        l += pro() ? (size_t)snprintf(b + l, sizeof(b) - l, "  free") : (size_t)snprintf(b + l, sizeof(b) - l, "  x%d", g_stock[i]);
        if ((k >= '0' && k <= '9') || (k >= 'A' && k <= 'Z')) l += (size_t)snprintf(b + l, sizeof(b) - l, "  [%c]", k);
        else if (k == 0xBD || k == 0xBB) l += (size_t)snprintf(b + l, sizeof(b) - l, k == 0xBD ? "  [-]" : "  [+]");
        else if (i == TTOOL && k == defaultKey(i)) l += (size_t)snprintf(b + l, sizeof(b) - l, "  [left of 1]");
        if (g_left[i] > 0.0f) { mmss(t, sizeof(t), g_left[i]); l += (size_t)snprintf(b + l, sizeof(b) - l, "  on %s", t); }
        else if (i == PADS && g_pads > 0) l += (size_t)snprintf(b + l, sizeof(b) - l, "  on %d/%d", g_pads, (int)PAD_HITS);
        else if (g_wait[i] > 0.0f) { mmss(t, sizeof(t), g_wait[i]); l += (size_t)snprintf(b + l, sizeof(b) - l, "  wait %s", t); }
        snprintf(b + l, sizeof(b) - l, "###use%d", i);
        if (api->Button(b)) g_askUse = i + 1;
        snprintf(b, sizeof(b), "(%s)", d.note); api->SameLine(); api->TextDisabled(b);
        if (pro()) continue;
        snprintf(b, sizeof(b), "Buy $%d###buy%d", d.price, i); api->SameLine();
        if (api->Button(b)) g_askBuy = i + 1;
    }
}
