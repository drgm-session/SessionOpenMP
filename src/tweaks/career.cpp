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
// SessionRPG -- career. See career.h.
//
// ONE WALLET. The game keeps its money where it cannot be read, and gives or takes some when it is told to. So the balance is kept here, with what the
// game is believed to have; every so often the difference is sent. When the player looks at the pause menu or buys in the skate shop, the game's own
// words tell how much it really has, and whatever it earned or spent on its own is put into the balance.
#include "tweaks_common.h"
#include "career.h"
#include "game.h"
#include "goals.h"
#include "hud.h"
#include "skills.h"
#include "street.h"
#include "vitals.h"

static long  g_money = 0; static float g_cents = 0.0f, g_crowd = 0.0f;
static uint64_t g_replayAt = 0;
static bool  g_joined = false, g_setOnly = false;    // one wallet; the game does not take less than nothing as a gift, so its money is set instead
static long  g_game = 0, g_taken = 0, g_fame = 0;    // what the game is believed to have; taken from it since it was last read; the exposure

long Career_Money() { return g_money; }
long Career_Fame()  { return g_fame; }
void Career_OnXp(float xp) {
    if (!Rpg_On(ON_MONEY)) return;
    const float money = xp * 0.25f * Rpg_Rate(RATE_MONEY) * Vitals_MoneyMul() * Skills_MoneyMul();
    g_cents += money; long whole = (long)g_cents; g_cents -= (float)whole; g_money += whole;
    if (!Street_Crowd()) return;
    g_crowd += 0.1f * money; whole = (long)g_crowd; g_crowd -= (float)whole; if (whole) g_money += Goals_ExtraMoney(whole);      // people are watching
}
void Career_Earn(long amount) { if (Rpg_On(ON_MONEY)) { g_money += amount; Rpg_MarkDirty(); } }
bool Career_Spend(long price) {
    if (Rpg_On(ON_MONEY) && g_money < price) return false;       // with money off the shop is free
    if (Rpg_On(ON_MONEY)) { g_money -= price; Rpg_MarkDirty(); }
    return true;
}
void Career_EarnFame(int amount) { if (amount && Game_GiveExposure(amount)) { g_fame += amount; Rpg_MarkDirty(); } }
void Career_OnReplay() {
    const uint64_t now = GetTickCount64(); const long fee = (long)(50.0f * Rpg_Rate(RATE_FILMER) + 0.5f);
    if (!Rpg_On(ON_MONEY) || fee <= 0 || now - g_replayAt < 5000) return;
    g_replayAt = now; g_money -= fee; Rpg_MarkDirty();
    Hud_Say("Filmer: -$%ld", fee); TwkLog("[career] the filmer takes $%ld, $%ld left", fee, g_money);
}
static void looked(long v) {                         // the game has said how much it has
    if (!g_joined) {
        g_joined = true; g_game = v; g_taken = 0; const long mine = g_money; g_money += v;
        TwkLog("[career] one wallet: $%ld of the RPG and $%ld of the game", mine, v); Hud_Say("One wallet now: $%ld here and in the skate shop", g_money); Rpg_MarkDirty(); return;
    }
    const long diff = v - g_game;
    if (diff && g_taken > 0 && diff == g_taken && !g_setOnly) { g_setOnly = true; TwkLog("[career] the game did not take the $%ld away: from now on its money is set", g_taken); }
    else if (diff) { g_money += diff; TwkLog("[career] the game had $%ld and not $%ld: %+ld, $%ld now", v, g_game, diff, g_money); }
    g_game = v; g_taken = 0; Rpg_MarkDirty();
}
void Career_Tick(const Skater& s) {
    static uint64_t sentAt = 0, startAt = 0; long v, x;
    if (!s.sk) { startAt = 0; return; }
    if (!Rpg_On(ON_MONEY) || !Game_Linked()) { Game_Reading(&v, &x); return; }
    if (!startAt) startAt = s.now;
    if (Game_Reading(&v, &x)) { if (x != g_fame) { g_fame = x; Rpg_MarkDirty(); } looked(v); }
    if (!g_joined) { static bool said = false; if (!said && s.now - startAt > 20000) { said = true; Hud_Say("Open the pause menu once: your money and the game's will be one"); } return; }
    const long want = (g_money > 0 ? g_money : 0) - g_game;                                      // a debt stays here: the game never goes under zero
    if (!want || s.now - sentAt < 2000 || (want > -20 && want < 20 && !s.onFoot && s.now - sentAt < 30000)) return;           // small change goes in one piece
    sentAt = s.now;
    if (g_setOnly && want < 0 ? !Game_SetMoney(g_game + want) : !Game_GiveMoney(want)) return;
    g_game += want; if (want < 0 && !g_setOnly) g_taken -= want;
    Rpg_MarkDirty();
}
void Career_Hud() { if (Rpg_On(ON_MONEY)) Hud_Right("$ %ld", g_money); }
void Career_Read(const char* b) {
    g_money = TwkIniIntQuiet(b, "Money", 0); g_joined = TwkIniIntQuiet(b, "OneWallet", 0) != 0; g_game = TwkIniIntQuiet(b, "GameMoney", 0); g_fame = TwkIniIntQuiet(b, "Exposure", 0);
    g_setOnly = TwkIniIntQuiet(b, "GameMoneySet", 0) != 0; g_taken = 0;
}
void Career_Write(RpgIni& o) {
    o.Int("Money", g_money); o.Int("OneWallet", g_joined, "1 = the RPG's money and the game's are one"); o.Int("GameMoney", g_game, "what the game has of it"); o.Int("GameMoneySet", g_setOnly); o.Int("Exposure", g_fame);
}
void Career_Reset() { g_money = g_joined ? g_game : 0; g_cents = g_crowd = 0.0f; }               // the game's own money is not the RPG's to take
