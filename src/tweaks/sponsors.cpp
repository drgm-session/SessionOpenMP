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
// SessionRPG -- sponsors and skate shops. See sponsors.h.
#define _CRT_SECURE_NO_WARNINGS
#include "tweaks_common.h"
#include "ui/menu_ext.h"
#include "sponsors.h"
#include "career.h"
#include "challenges.h"
#include "game.h"
#include "goals.h"
#include "hud.h"
#include "items.h"

static int dice(int n) { const int k = (int)(Rpg_Rand() * (float)n); return k < n ? k : n - 1; }

// ------------------------------------------------------------------ contracts
enum { CONTRACTS = 2, WEEK = 7, WANT = 15, EDIT = 50 };
static const char* const kBrand[] = {                // as the game writes them: it is how it knows them
    "Autobahn Wheel Co", "Destructo", "Element", "Fallen Footwear", "Flat Face", "Grind King", "Haze Wheels", "Heroin Skateboards", "Jenkem", "MOB Grip", "Madrid Skateboards", "Magenta Skateboards",
    "No Comply", "Roger Skate Co.", "Santa Cruz Skateboards", "Satori Wheels", "Schlaudie Skate Co.", "Snot Wheel Co", "Sugar Skate Co", "Thank You Skateboards", "Zero Skateboards" };
enum { BRANDS = (int)(sizeof(kBrand) / sizeof(kBrand[0])) };
static const struct { int fame, discount, salary; } kTier[4] = { { 100, 30, 20 }, { 300, 50, 30 }, { 700, 75, 45 }, { 1500, 100, 60 } };
struct Contract { int brand, tier, day, done; bool edit; };       // brand 0 = none, else its place + 1; since which day; challenges done; an edit good enough
static Contract g_c[CONTRACTS]; static int g_offer = 0, g_offerTier = 0;
static int tierNow() { int t = -1; for (int i = 0; i < 4; i++) if (Career_Fame() >= kTier[i].fame) t = i; return t; }
static bool mine(int brand) { for (const Contract& c : g_c) if (c.brand == brand) return true; return false; }
static int  room() { for (int i = 0; i < CONTRACTS; i++) if (!g_c[i].brand) return i; return -1; }
static void offer(bool say) {
    int b = 0; for (int k = 0; k < 40 && (!b || mine(b) || b == g_offer); k++) b = 1 + dice(BRANDS);
    if (mine(b)) return;
    g_offer = b; g_offerTier = tierNow() < 0 ? 0 : tierNow(); Rpg_MarkDirty();
    TwkLog("[sponsors] offer: %s, %d%%, $%d a day", kBrand[b - 1], kTier[g_offerTier].discount, kTier[g_offerTier].salary);
    if (say) Hud_Say("%s want to sponsor you (F1)", kBrand[b - 1]);
}
void Sponsors_Challenge()    { for (Contract& c : g_c) if (c.brand) { c.done++; Rpg_MarkDirty(); } }
void Sponsors_Edit(int score) { if (score >= EDIT) for (Contract& c : g_c) if (c.brand) c.edit = true; }
static void end(Contract& c, const char* why) { Game_Sponsor(kBrand[c.brand - 1], 0); Hud_Say("%s: %s", kBrand[c.brand - 1], why); TwkLog("[sponsors] over: %s, %s", kBrand[c.brand - 1], why); c.brand = 0; Rpg_MarkDirty(); }
static void day(int today) {
    long pay = 0;
    for (Contract& c : g_c) if (c.brand) {
        pay += kTier[c.tier].salary;
        if (today - c.day < WEEK) continue;
        if (c.done < WANT && !c.edit) { end(c, "the contract is over, not enough work"); continue; }
        c.day = today; c.done = 0; c.edit = false; Hud_Say("%s: seven more days", kBrand[c.brand - 1]);
    }
    if (pay) { Career_Earn(pay); Hud_Say("Sponsors: +$%ld", pay); TwkLog("[sponsors] salary: $%ld", pay); }
    if (!g_offer && room() >= 0 && tierNow() >= 0 && Game_Linked() && Rpg_Rand() < 0.35f) offer(true);
}

// ------------------------------------------------------------------ skate shops
struct Today { int id, done; };
static Today g_today[6]; static int g_missionDay = 0, g_doingShop = 0, g_doingPrize = 0, g_offerShop = 0, g_offerPrize = 0;
static const int kPrize[4][3] = { { 1, 0, 8 }, { 3, 2, 7 }, { 0, 4, 9 }, { 2, 6, 8 } };           // places in the shop (items.cpp): wax, T-tool, setup; snacks, water, shoes; ...
static const char* const kTaste[4] = { "grinds", "flat tricks", "manuals", "late flips" };
static Today& today(int id) {
    Today* free = nullptr; for (Today& t : g_today) { if (t.id == id) return t; if (!t.id && !free) free = &t; }
    if (!free) free = &g_today[0];
    free->id = id; free->done = 0; return *free;
}
bool Sponsors_Shop(const Skater& s, ShopNear* door) {
    const float* p; const int n = Game_Shops(&p);
    if (!Rpg_On(ON_CREW) || !Rpg_On(ON_CHALLENGES)) return false;
    for (int i = 0; i < n; i++, p += 3) {
        const float dx = p[0] - s.x, dy = p[1] - s.y, dz = p[2] - s.z;
        if (dx * dx + dy * dy > 450.0f * 450.0f || fabsf(dz) > 400.0f) continue;
        unsigned h = 2166136261u; for (int k = 0; k < 3; k++) h = (h ^ (unsigned)(int)(p[k] / 100.0f)) * 16777619u;       // a shop is known by its place
        door->id = (int)(h & 0x7FFFFFFF) | 1; door->taste = (int)(h >> 7) & 3; door->asked = today(door->id).done;
        return true;
    }
    return false;
}
bool Sponsors_Mission() {                            // the six of the skate shop, one a day: they are apart from the story
    if (g_missionDay == Goals_Day() || !Game_Linked()) return false;
    g_missionDay = Goals_Day(); Rpg_MarkDirty(); const int n = (Goals_Day() - 1) % 6;
    char m[40]; if (n) snprintf(m, sizeof(m), "QST_SkateShopTrials_%d", n + 1); else snprintf(m, sizeof(m), "QST_SkateShopTrials");
    return Game_Propose(m);
}
bool Sponsors_ShopOffer(const ShopNear& door, char* text, size_t cap, char* prize, size_t prizeCap) {
    if (door.asked >= 3 || !Challenges_Offer("Skate shop", door.taste, 0, true, text, cap)) return false;
    g_offerShop = door.id; g_offerPrize = kPrize[door.taste][door.asked];
    if (Rpg_On(ON_ITEMS)) snprintf(prize, prizeCap, " and %s", Items_Name(g_offerPrize)); else prize[0] = 0;
    return true;
}
const char* Sponsors_Taste(int t) { return kTaste[t & 3]; }
void Sponsors_ShopAccept() { g_doingShop = g_offerShop; g_doingPrize = g_offerPrize; }
void Sponsors_ShopDone() {
    if (!g_doingShop) return;
    Today& t = today(g_doingShop); t.done++; g_doingShop = 0; Items_Give(g_doingPrize, 1); Rpg_MarkDirty();
    if (Rpg_On(ON_ITEMS)) Hud_Say("Prize: %s", Items_Name(g_doingPrize));
    if (t.done == 3) { Career_EarnFame(10); Hud_Say("The shop has no more for today: +10 exposure"); }
}

// ------------------------------------------------------------------ the tick, the file, the menu
static volatile long g_askSign = 0, g_askOther = 0, g_askEnd = 0; static int g_doneDay = 0; static bool g_ready = false;
void Sponsors_Tick(const Skater& s) {
    const long sign = g_askSign, other = g_askOther, stop = g_askEnd; g_askSign = 0; g_askOther = 0; g_askEnd = 0;
    if (!s.sk || !Rpg_On(ON_CREW)) return;
    const int d = Goals_Day(); if (!g_ready || d < g_doneDay) { g_ready = true; g_doneDay = d; }
    if (d != g_doneDay) { g_doneDay = d; memset(g_today, 0, sizeof(g_today)); day(d); }
    if (g_offer && other) offer(false);
    if (stop >= 1 && stop <= CONTRACTS && g_c[stop - 1].brand) end(g_c[stop - 1], "you leave them");
    const int at = room();
    if (g_offer && sign && at >= 0) {
        if (!Game_Sponsor(kBrand[g_offer - 1], kTier[g_offerTier].discount)) { Hud_Say("The game did not take the contract"); return; }
        g_c[at] = { g_offer, g_offerTier, d, 0, false }; Hud_Say("%s sponsor you: %d%% off, $%d a day", kBrand[g_offer - 1], kTier[g_offerTier].discount, kTier[g_offerTier].salary); g_offer = 0; Rpg_MarkDirty();
    }
}
void Sponsors_Reset() { memset(g_today, 0, sizeof(g_today)); g_offer = 0; g_missionDay = 0; g_ready = false; for (Contract& c : g_c) if (c.brand) { Game_Sponsor(kBrand[c.brand - 1], 0); c.brand = 0; } }
void Sponsors_Read(const char* b) {
    memset(g_today, 0, sizeof(g_today)); memset(g_c, 0, sizeof(g_c)); g_ready = false; char t[64], k[16];
    for (int i = 0; i < CONTRACTS; i++) {
        snprintf(k, sizeof(k), "Sponsor%d", i + 1); TwkIniStr(b, k, t, sizeof(t), ""); int v[5] = {};
        if (sscanf(t, "%d,%d,%d,%d,%d", &v[0], &v[1], &v[2], &v[3], &v[4]) == 5 && v[0] >= 1 && v[0] <= BRANDS && v[1] >= 0 && v[1] < 4 && !mine(v[0])) g_c[i] = { v[0], v[1], v[2], v[3] < 0 ? 0 : v[3], v[4] != 0 };
    }
    TwkIniStr(b, "SponsorOffer", t, sizeof(t), ""); int o = 0, tier = 0; sscanf(t, "%d,%d", &o, &tier); g_offer = o >= 1 && o <= BRANDS && !mine(o) ? o : 0; g_offerTier = tier >= 0 && tier < 4 ? tier : 0;
    g_missionDay = TwkIniIntQuiet(b, "MissionDay", 0);
    TwkIniStr(b, "ShopsToday", t, sizeof(t), ""); const char* q = t; for (Today& d : g_today) { int id = 0, n = 0, used = 0; if (sscanf(q, "%d,%d%n", &id, &n, &used) != 2) break; if (id > 0 && n >= 0) d = { id, n }; q += used; if (*q == ',') q++; else break; }
}
void Sponsors_Write(RpgIni& o) {
    char t[128], k[16]; size_t l = 0; t[0] = 0;
    for (int i = 0; i < CONTRACTS; i++) if (g_c[i].brand) { char v[64]; snprintf(k, sizeof(k), "Sponsor%d", i + 1); snprintf(v, sizeof(v), "%d,%d,%d,%d,%d", g_c[i].brand, g_c[i].tier, g_c[i].day, g_c[i].done, (int)g_c[i].edit); o.Str(k, v); }
    if (g_offer) { char v[32]; snprintf(v, sizeof(v), "%d,%d", g_offer, g_offerTier); o.Str("SponsorOffer", v); }
    o.Int("MissionDay", g_missionDay);
    for (const Today& d : g_today) if (d.id && l + 24 < sizeof(t)) l += (size_t)snprintf(t + l, sizeof(t) - l, "%s%d,%d", l ? "," : "", d.id, d.done);
    if (l) o.Str("ShopsToday", t);
}
void Sponsors_Menu(const OmpMenuApi* api) {
    char b[220]; if (!Rpg_On(ON_CREW)) { api->Text("Sponsors are off (Options)"); return; }
    snprintf(b, sizeof(b), "Exposure %ld", Career_Fame()); api->Text(b); bool any = false;
    for (int i = 0; i < CONTRACTS; i++) {
        const Contract c = g_c[i]; if (c.brand < 1 || c.brand > BRANDS) continue; any = true;
        snprintf(b, sizeof(b), "%s   %d%% off, $%d a day   %d days left: %s%d of %d challenges%s", kBrand[c.brand - 1], kTier[c.tier & 3].discount, kTier[c.tier & 3].salary, WEEK - (Goals_Day() - c.day), c.edit ? "done, " : "", c.done, (int)WANT, c.edit ? "" : ", or an edit of 50");
        api->Text(b); api->SameLine(); snprintf(b, sizeof(b), "Leave###leave%d", i); if (api->Button(b)) g_askEnd = i + 1;
    }
    const int o = g_offer;
    if (o >= 1 && o <= BRANDS) {
        snprintf(b, sizeof(b), "%s offer %d%% off and $%d a day", kBrand[o - 1], kTier[g_offerTier & 3].discount, kTier[g_offerTier & 3].salary); api->Text(b);
        if (room() >= 0) { api->SameLine(); if (api->Button("Sign###sign")) g_askSign = 1; }
        api->SameLine(); if (api->Button("Another brand###brand")) g_askOther = 1;
        api->TextDisabled("(not a brand that already sponsors you in the game: this contract would take the place of that one)");
    } else if (!any || room() >= 0) { snprintf(b, sizeof(b), tierNow() < 0 ? "(brands come from %d exposure on)" : "(an offer can come any day)", kTier[0].fame); api->TextDisabled(b); }
}
