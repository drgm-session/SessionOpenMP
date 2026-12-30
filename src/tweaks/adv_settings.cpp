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
// SessionRPG -- the game's advanced settings: limits and slots. See adv_settings.h.
#define _CRT_SECURE_NO_WARNINGS
#include "tweaks_common.h"
#include "ui/menu_ext.h"
#include "adv_settings.h"
#include "hud.h"

enum { BLOCK = 0x998, BYTES = 0x74, N = BYTES / 4, SLOTS = 9 };

// ------------------------------------------------------------------ the limits
struct Lim { float base, now; bool wrote; };         // the player's own number, the one written last
static Lim   g_lim[N];
static void* g_sk = nullptr;                         // the skater they are about: a new one starts clean, the old one is never touched again
static uint64_t g_spawn = 0;                          // since when
static float g_factor[N], g_holdAt[N]; static bool g_held[N];

static int  at(int setting) { const int i = (setting - BLOCK) / 4; return i < 0 || i >= N ? 0 : i; }
static bool sane(float v) { return v == v && fabsf(v) < 1000.0f; }
static bool put(void* sk, int i, float v) {
    __try { *(float*)((uint8_t*)sk + BLOCK + i * 4) = v; return true; }
    __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}
void Adv_Scale(int setting, float f) { if (f == f && f >= 0.0f) g_factor[at(setting)] *= f; }
void Adv_Hold(int setting, float v)  { const int i = at(setting); g_held[i] = true; g_holdAt[i] = v; }
void Adv_Begin(const Skater& s) {
    if (s.sk != g_sk) { g_sk = s.sk; g_spawn = s.now; memset(g_lim, 0, sizeof(g_lim)); }
    for (int i = 0; i < N; i++) { g_factor[i] = 1.0f; g_held[i] = false; }
}
static void limit(void* sk, int i) {
    Lim& L = g_lim[i];
    if (!L.wrote && !g_held[i] && g_factor[i] > 0.9995f) return;                  // nothing asked, nothing of ours there
    const float cur = twkF(sk, BLOCK + i * 4);
    if (!sane(cur)) return;
    if (!L.wrote || cur != L.now) { L.base = cur; L.wrote = false; }
    float want = g_held[i] ? g_holdAt[i] : L.base * (g_factor[i] < 1.0f ? g_factor[i] : 1.0f);
    if (BLOCK + i * 4 == ADV_MAX_SPRINT && want < 1.0f) want = L.base < 1.0f ? L.base : 1.0f;     // tired or not, a sprint is never slower than a walk
    if (want == L.base) { if (L.wrote) put(sk, i, L.base); L.wrote = false; return; }
    if (want != cur && !put(sk, i, want)) return;
    L.now = want; L.wrote = true;
}
// The block as the player set it: his own numbers where a limit is on. False when it does not look like settings yet.
static bool own(void* sk, float* out) {
    int set = 0;
    for (int i = 0; i < N; i++) {
        const float cur = twkF(sk, BLOCK + i * 4);
        out[i] = g_lim[i].wrote && cur == g_lim[i].now ? g_lim[i].base : cur;
        if (!sane(out[i])) return false;
        if (out[i] != 0.0f) set++;
    }
    return set >= 4;                                 // all zero: a skater that has not been set up
}

// ------------------------------------------------------------------ the slots
static int   g_key[SLOTS] = { 0x61, 0x62, 0x63, 0x64, 0x65, 0x66, 0x67, 0x68, 0x69 }, g_saveKey = 0x11;     // Numpad 1..9; Ctrl
static float g_slot[SLOTS][N]; static bool g_have[SLOTS];
static volatile long g_active = 0, g_askApply = 0, g_askSave = 0;      // 1..9, 0 = none

static int changes(const float* a, const float* b, char* why, size_t cap) {
    int n = 0; size_t l = 0; why[0] = 0;
    for (int i = 0; i < N; i++) {
        if (fabsf(a[i] - b[i]) <= 1e-4f) continue;
        if (n++ < 6 && l + 40 < cap) l += (size_t)snprintf(why + l, cap - l, " +0x%x %.3g->%.3g", (unsigned)(BLOCK + i * 4), (double)a[i], (double)b[i]);
    }
    return n;
}
static void wear(void* sk, int slot) {               // a slot's numbers on the skater: they are the player's own from now on
    for (int i = 0; i < N; i++) put(sk, i, g_slot[slot][i]);
    memset(g_lim, 0, sizeof(g_lim));
}
static void apply(void* sk, int slot) {
    if (!g_have[slot]) { Hud_Say("Slot %d is empty: Ctrl + its key saves your settings", slot + 1); return; }
    float cur[N]; char why[260]; int n = 0; why[0] = 0;
    if (own(sk, cur)) n = changes(cur, g_slot[slot], why, sizeof(why));
    wear(sk, slot); g_active = slot + 1;
    TwkLog("[slots] slot %d applied, %d settings changed:%s", slot + 1, n, why);
    if (n) Hud_Say("Slot %d applied: %d setting%s changed", slot + 1, n, n == 1 ? "" : "s"); else Hud_Say("Slot %d applied: same as before", slot + 1);
}
static void save(void* sk, int slot) {
    float cur[N];
    if (!own(sk, cur)) { Hud_Say("The settings could not be read: slot %d not saved", slot + 1); return; }
    memcpy(g_slot[slot], cur, sizeof(cur)); g_have[slot] = true; g_active = slot + 1; Rpg_MarkDirty();
    TwkLog("[slots] slot %d saved", slot + 1);
    for (int j = 0; j < SLOTS; j++) {
        char why[260];
        if (j != slot && g_have[j] && !changes(g_slot[j], cur, why, sizeof(why))) { Hud_Say("Slot %d saved, but it equals slot %d", slot + 1, j + 1); return; }
    }
    Hud_Say("Your settings are saved in slot %d", slot + 1);
}
static void slots(const Skater& s) {
    if (!Rpg_On(ON_SLOTS)) return;
    long r;
    if ((r = g_askSave) != 0)  { g_askSave = 0;  if (r >= 1 && r <= SLOTS) save(s.sk, (int)r - 1); }
    if ((r = g_askApply) != 0) { g_askApply = 0; if (r >= 1 && r <= SLOTS) apply(s.sk, (int)r - 1); }
    for (int i = 0; i < SLOTS; i++) if (Rpg_KeyHit(g_key[i])) { if (Rpg_KeyDown(g_saveKey)) save(s.sk, i); else apply(s.sk, i); }
    // A slot is kept only against the GAME, which copies its own profile over the skater a moment after he spawns. A difference that shows up
    // later is the player in the pause menu: his choice stands, and no slot is active.
    const long act = g_active; float cur[N]; char why[260];
    if (!act || !own(s.sk, cur) || !changes(cur, g_slot[act - 1], why, sizeof(why))) return;
    if (s.now - g_spawn < 6000) { wear(s.sk, (int)act - 1); TwkLog("[slots] the game reset the settings at a spawn: slot %ld is back on", act); }
    else { g_active = 0; TwkLog("[slots] settings changed in the pause menu: no slot active"); }
}
void Adv_Tick(const Skater& s) {
    if (!s.sk) return;
    slots(s);
    for (int i = 0; i < N; i++) limit(s.sk, i);
}

// ------------------------------------------------------------------ settings and menu
void Adv_Read(const char* b) {
    g_saveKey = TwkIniIntQuiet(b, "AdvKeySaveMod", 0x11);
    for (int i = 0; i < SLOTS; i++) {
        char key[24], hex[BYTES * 2 + 8];
        snprintf(key, sizeof(key), "AdvKeySlot%d", i + 1); g_key[i] = TwkIniIntQuiet(b, key, 0x61 + i);
        snprintf(key, sizeof(key), "AdvSlot%d", i + 1);    TwkIniStr(b, key, hex, sizeof(hex), "");
        uint8_t raw[BYTES]; int n = 0; unsigned v = 0;
        if (strlen(hex) >= BYTES * 2) while (n < BYTES && sscanf(hex + n * 2, "%2x", &v) == 1) raw[n++] = (uint8_t)v;
        g_have[i] = n == BYTES;
        if (!g_have[i]) continue;
        memcpy(g_slot[i], raw, BYTES);
        for (int k = 0; k < N; k++) if (!sane(g_slot[i][k])) g_have[i] = false;
    }
}
void Adv_Write(RpgIni& o) {
    o.Int("AdvKeySaveMod", g_saveKey, "held with a slot's key it saves (17 = Ctrl)");
    for (int i = 0; i < SLOTS; i++) { char key[24]; snprintf(key, sizeof(key), "AdvKeySlot%d", i + 1); o.Int(key, g_key[i], i ? nullptr : "97 to 105 = Numpad 1 to 9"); }
    for (int i = 0; i < SLOTS; i++) {
        if (!g_have[i]) continue;
        char key[24], hex[BYTES * 2 + 1]; uint8_t raw[BYTES]; memcpy(raw, g_slot[i], BYTES);
        for (int k = 0; k < BYTES; k++) snprintf(hex + k * 2, 3, "%02x", raw[k]);
        snprintf(key, sizeof(key), "AdvSlot%d", i + 1); o.Str(key, hex);
    }
}
void Adv_Menu(const OmpMenuApi* api) {               // two rows of nine buttons; the active slot between arrows, an empty one in brackets
    if (!Rpg_On(ON_SLOTS)) { api->Text("Slots are off (Options)"); return; }
    for (int row = 0; row < 2; row++) {
        api->Text(row ? "Save" : "Use ");
        for (int i = 0; i < SLOTS; i++) {
            char b[40]; const bool act = !row && g_active == i + 1, empty = !row && !g_have[i];
            snprintf(b, sizeof(b), "%s%d%s###%s%d", act ? ">" : empty ? "(" : "", i + 1, act ? "<" : empty ? ")" : "", row ? "save" : "use", i);
            api->SameLine();
            if (api->Button(b)) { if (row) g_askSave = i + 1; else g_askApply = i + 1; }
        }
        api->SameLine(); api->TextDisabled(row ? "(Ctrl + Numpad 1-9: keeps the advanced settings you have now)" : "(Numpad 1-9: puts a slot on, live)");
    }
}
