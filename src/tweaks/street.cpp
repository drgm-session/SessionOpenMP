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
// SessionRPG -- people on the street. See street.h.
#include "tweaks_common.h"
#include "street.h"
#include "catch_tweaks.h"        // CatchTweaks_RightTrigger
#include "challenges.h"
#include "crew.h"
#include "game.h"
#include "hud.h"
#include "sponsors.h"
#include "vitals.h"

enum { MOST = 3, WATCHES = 0, ASKS, JOINS, SHOP = 9, NOBODY = -1 };
struct Person { SitObjRef ref; int role, look; float at[3]; Member m; };      // at: his feet; m: who he is (his name, and the rest if he wants to join)
static Person g_p[MOST]; static int g_n = 0;          // made
static Person g_plan[MOST]; static int g_nPlan = 0;   // to be made, one at a time
static float  g_ax = 0, g_ay = 0, g_here = 0.0f, g_life = 0.0f; static uint64_t g_next = 0, g_tryAt = 0; static int g_failed = 0; static bool g_crowd = false;
static int    g_key = 'H', g_height = 0;              // KeyTalk, PeopleHeight: only in the file

static float sq(float v) { return v * v; }
static float flat2(const float a[3], float x, float y) { return sq(a[0] - x) + sq(a[1] - y); }
bool Street_Crowd() { return g_crowd; }

// ------------------------------------------------------------------ where somebody can stand
static bool stand(float x, float y, float z, float feet[3]) {
    float a[3] = { x, y, z + 120.0f }, b[3] = { x, y, z - 300.0f }, h[3];
    if (!Game_Trace(a, b, h)) return false;
    feet[0] = x; feet[1] = y; feet[2] = h[2];
    for (int i = 0; i < 4; i++) {                     // not on an edge, a rail or a slope
        const float sx = x + (i == 0 ? 35.0f : i == 1 ? -35.0f : 0.0f), sy = y + (i == 2 ? 35.0f : i == 3 ? -35.0f : 0.0f); float p[3] = { sx, sy, feet[2] + 60.0f }, q[3] = { sx, sy, feet[2] - 60.0f }, k[3];
        if (!Game_Trace(p, q, k) || fabsf(k[2] - feet[2]) > 12.0f) return false;
    }
    float low[3] = { x, y, feet[2] + 15.0f }, top[3] = { x, y, feet[2] + 195.0f };
    return !Game_Trace(low, top, h);
}
static bool clear(const float a[3], const float b[3]) { float h[3]; return !Game_Trace(a, b, h); }
static bool inView(const float feet[3]) {             // would the player see him there?
    float cam[3], ahead[3]; const float head[3] = { feet[0], feet[1], feet[2] + 150.0f };
    if (!Game_Camera(cam, ahead)) return true;
    const float d[3] = { head[0] - cam[0], head[1] - cam[1], head[2] - cam[2] }, l = sqrtf(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]);
    if (l > 1.0f && (d[0] * ahead[0] + d[1] * ahead[1] + d[2] * ahead[2]) / l < 0.40f) return false;
    return clear(cam, head);
}
static bool place(float cx, float cy, float cz, float from, float to, const float eye[3], float feet[3]) {
    const float r = from + (to - from) * Rpg_Rand(), a = 6.2831853f * Rpg_Rand();
    if (!stand(cx + r * cosf(a), cy + r * sinf(a), cz, feet)) return false;
    for (int i = 0; i < g_nPlan; i++) if (flat2(g_plan[i].at, feet[0], feet[1]) < sq(110.0f)) return false;
    const float head[3] = { feet[0], feet[1], feet[2] + 150.0f };
    return clear(eye, head) && !inView(feet);
}
static void plan(const Skater& s) {
    const float eye[3] = { s.x, s.y, s.z + 40.0f }; g_nPlan = 0; float f[3];
    for (int k = 0; k < 5 && !g_nPlan; k++) if (place(s.x, s.y, s.z, 900.0f, 1600.0f, eye, f)) { memcpy(g_plan[0].at, f, 12); g_nPlan = 1; }
    if (!g_nPlan) return;
    const int more = Rpg_Rand() < 0.65f ? 2 : 1; const float by[3] = { g_plan[0].at[0], g_plan[0].at[1], g_plan[0].at[2] + 150.0f };
    for (int k = 0; k < 8 && g_nPlan <= more; k++) if (place(g_plan[0].at[0], g_plan[0].at[1], g_plan[0].at[2] + 90.0f, 140.0f, 330.0f, by, f)) memcpy(g_plan[g_nPlan++].at, f, 12);
    const int first = (int)(Rpg_Rand() * (float)LOOKS) % LOOKS;
    for (int i = 0; i < g_nPlan; i++) { g_plan[i].role = WATCHES; g_plan[i].look = (first + i) % LOOKS; memset(&g_plan[i].m, 0, sizeof(Member)); }
    Person& one = g_plan[0]; const bool ask = Rpg_On(ON_CHALLENGES);
    if ((!ask || Rpg_Rand() < 0.45f) && Crew_Candidate(&one.m)) one.role = JOINS;
    else if (ask) { static const char* const kWho[] = { "Local", "Old-timer", "Kid", "Photographer", "Skate rat", "Shop guy", "Stranger", "Regular" }; one.role = ASKS; snprintf(one.m.name, sizeof(one.m.name), "%s", kWho[(int)(Rpg_Rand() * 8.0f) & 7]); }
}
static void take(const char* why) {
    if (g_n || g_nPlan) TwkLog("[street] %d people gone: %s", g_n, why);
    for (int i = 0; i < g_n; i++) Game_RemovePerson(&g_p[i].ref);
    g_n = g_nPlan = 0; g_life = 0.0f; g_next = Rpg_Skater().now + 45000; g_here = 0.0f;
}
static void people(const Skater& s) {
    for (int i = 0; i < g_n; i++) if (!SitUI_Alive(&g_p[i].ref)) { for (int k = i + 1; k < g_n; k++) g_p[k - 1] = g_p[k]; g_n--; i--; }        // the map took him
    if (!Rpg_On(ON_STREET)) { if (g_n || g_nPlan) take("switched off"); return; }
    if (!s.havePos) return;
    if (g_nPlan) {                                    // one a moment: making somebody takes the game a little
        if (s.now < g_tryAt) return;
        g_tryAt = s.now + 150; Person& q = g_plan[--g_nPlan]; const float feet[3] = { q.at[0], q.at[1], q.at[2] + (float)g_height };
        if (g_n < MOST && Game_MakePerson(q.look, feet, atan2f(s.y - q.at[1], s.x - q.at[0]) * 57.2957795f, &q.ref)) {
            g_p[g_n++] = q; g_failed = 0;
            TwkLog("[street] %s at %.0f %.0f %.0f, %.1f m away (ground there %.0f, he is at %.0f)", q.role == ASKS ? "somebody who asks for a trick" : q.role == JOINS ? Crew_Role(q.m.role) : "somebody who watches",
                   q.at[0], q.at[1], q.at[2], sqrtf(flat2(q.at, s.x, s.y)) * 0.01f, q.at[2], s.z);
        } else if (++g_failed >= 4) TwkLog("[street] the game makes nobody here: no more tries on this map");
        return;
    }
    if (g_n) {
        g_life += s.dt; float d = 1e18f; bool seen = false; for (int i = 0; i < g_n; i++) { const float k = flat2(g_p[i].at, s.x, s.y); if (k < d) d = k; }
        if (d > sq(7000.0f)) { take("he is far away"); return; }
        if (g_life < 420.0f || d < sq(1200.0f) || s.now < g_tryAt) return;
        g_tryAt = s.now + 1000; for (int i = 0; i < g_n && !seen; i++) seen = inView(g_p[i].at);
        if (!seen) take("it was time");
        return;
    }
    const float here[3] = { g_ax, g_ay, 0.0f };
    if (flat2(here, s.x, s.y) > sq(5000.0f)) { g_ax = s.x; g_ay = s.y; g_here = 0.0f; }     // another place
    g_here += s.dt;
    if (g_here < 25.0f || s.now < g_next || s.now < g_tryAt || s.air || s.ragdoll || g_failed >= 4) return;
    g_tryAt = s.now + 400; plan(s);
}

// ------------------------------------------------------------------ talking
enum { MEETS = 0, OFFER, WAITS, THANKS };
static int   g_with = NOBODY, g_stage = MEETS; static bool g_was = true; static float g_held = 0.0f; static uint64_t g_since = 0;
static char  g_text[160] = "", g_prize[32] = ""; static ShopNear g_shop;
static bool  pressing() { float v = 0.0f; return (CatchTweaks_RightTrigger(&v) && v > 0.5f) || Rpg_KeyDown(g_key); }
static void  stage(int to, uint64_t now) { g_stage = to; g_since = now; g_held = 0.0f; }
static void shopOffer(uint64_t now) { if (Sponsors_ShopOffer(g_shop, g_text, sizeof(g_text), g_prize, sizeof(g_prize))) stage(OFFER, now); else stage(MEETS, now); }
static void talk(const Skater& s) {
    int who = NOBODY; float best = sq(250.0f);
    if (s.onFoot && !s.air && !s.seated && !s.ragdoll && s.havePos) {
        for (int i = 0; i < g_n; i++) if (g_p[i].role != WATCHES && fabsf(g_p[i].at[2] + 90.0f - s.z) < 200.0f) { const float d = flat2(g_p[i].at, s.x, s.y) * (g_with == i ? 0.5f : 1.0f); if (d < best) { best = d; who = i; } }
        if (who == NOBODY && Sponsors_Shop(s, &g_shop)) who = SHOP;
    }
    const bool down = who != NOBODY && pressing(), press = down && !g_was;
    if (who != g_with) { g_with = who; stage(MEETS, s.now); g_was = true; return; }           // a button that was already down is not for him
    g_was = down;
    if (who == NOBODY) return;
    Person* p = who == SHOP ? nullptr : &g_p[who];
    switch (g_stage) {
    case MEETS:
        if (!press) return;
        if (p && p->role == JOINS) stage(OFFER, s.now);
        else if (p) { if (Challenges_Offer(p->m.name, -1, 25, false, g_text, sizeof(g_text))) stage(OFFER, s.now); else Hud_Say("Nothing for you now"); }
        else if (Sponsors_Mission()) stage(WAITS, s.now);
        else if (g_shop.asked < 3 && !Challenges_From("Skate shop")) shopOffer(s.now);
        return;
    case WAITS:                                       // the game was asked for one of its own missions: has its window come up?
        if (Game_ProposalOpen() || s.dt > 0.3f) { TwkLog("[street] the game's mission window is open"); stage(MEETS, s.now); }
        else if (s.now - g_since > 900) { TwkLog("[street] no mission window: the shop's own challenge"); shopOffer(s.now); }
        return;
    case OFFER:
        if (p && p->role == JOINS) {
            g_held = down ? g_held + s.dt : 0.0f; if (g_held < 1.0f) return;
            const int r = Crew_Sign(p->m); g_was = true; stage(MEETS, s.now);
            if (r == 1) Hud_Say("Not enough money: $%ld", Crew_Price(p->m)); else if (r == 2) Hud_Say("No place left: let somebody go in F1"); else { p->role = WATCHES; g_with = NOBODY; }
            return;
        }
        if (!press) return;
        Challenges_Accept(); if (p) p->role = WATCHES; else Sponsors_ShopAccept();
        stage(THANKS, s.now); if (p) g_with = NOBODY;
        return;
    case THANKS: if (s.now - g_since > 2000) stage(MEETS, s.now); return;
    }
}
int Street_Prompt(SitPromptEntry* out, int cap) {
    if (cap < 1 || g_with == NOBODY || g_stage > OFFER) return 0;
    if (g_with == SHOP && g_stage == MEETS && (g_shop.asked >= 3 || Challenges_From("Skate shop"))) return 0;
    const bool joins = g_with != SHOP && g_p[g_with].role == JOINS;
    out[0] = { g_stage == MEETS ? "Talk" : joins ? "Hold to sign" : "I'm in", 'T', joins && g_stage == OFFER ? upTo(g_held, 1.0f) : 0.0f };
    return 1;
}
void Street_Talk() {
    if (g_with == NOBODY || g_stage > OFFER) return;
    if (g_with == SHOP) {
        if (g_stage == OFFER) { Hud_Talk("Skate shop: %s%s", g_text, g_prize); Hud_Talk("R2 / RT: I'm in - walk away: no"); }
        else if (Challenges_From("Skate shop")) return;
        else if (g_shop.asked >= 3) Hud_Talk("Skate shop: nothing more today"); else { Hud_Talk("Skate shop: %s, %d of 3 today", Sponsors_Taste(g_shop.taste), g_shop.asked + 1); Hud_Talk("R2 / RT: talk"); }
        return;
    }
    const Person& p = g_p[g_with];
    if (p.role == JOINS) {
        static const char* const kSpec[3] = { "flat", "grinds", "manuals" }; char what[64];
        if (p.m.role == STOPPER) snprintf(what, sizeof(what), "%s", Crew_Role(p.m.role)); else if (p.m.role == FILMER) snprintf(what, sizeof(what), "%s %d", Crew_Role(p.m.role), p.m.level); else snprintf(what, sizeof(what), "%s %d, %s", Crew_Role(p.m.role), p.m.level, kSpec[p.m.spec % 3]);
        Hud_Talk("%s - %s", p.m.name, what);
        if (g_stage == MEETS) { Hud_Talk("R2 / RT: talk"); return; }
        Hud_Talk("Joins your crew for $%ld, then $%ld a day", Crew_Price(p.m), Crew_Wage(p.m)); Hud_Talk("Hold R2 / RT: sign - walk away: no");
    } else if (g_stage == MEETS) { Hud_Talk("%s", p.m.name); Hud_Talk("R2 / RT: talk"); }
    else { Hud_Talk("%s: show me %s", p.m.name, g_text); Hud_Talk("R2 / RT: I'm in - walk away: no"); }
}
void Street_Hud() { if (g_crowd) Hud_Right("Crowd +10%%"); }

void Street_Tick(const Skater& s) {
    if (!s.sk) { g_with = NOBODY; g_crowd = false; g_nPlan = 0; g_here = 0.0f; g_failed = 0; return; }        // an editor, or another map: nobody is touched
    people(s);
    g_crowd = false; if (s.havePos && Rpg_On(ON_STREET)) for (int i = 0; i < g_n; i++) if (flat2(g_p[i].at, s.x, s.y) < sq(2000.0f) && fabsf(g_p[i].at[2] - s.z) < 600.0f) g_crowd = true;
    if (s.fell && g_crowd) { Vitals_Add(MORALE, -2.0f); Hud_Say("They all saw that"); }
    talk(s);
}
void Street_Read(const char* b)  { g_key = TwkIniIntQuiet(b, "KeyTalk", 'H'); if (g_key < 0 || g_key > 255) g_key = 0; g_height = TwkIniIntQuiet(b, "PeopleHeight", 0); if (g_height < -100 || g_height > 100) g_height = 0; }
void Street_Write(RpgIni& o)     { o.Int("KeyTalk", g_key, "talk to people, for who plays with the keyboard (72 = H)"); o.Int("PeopleHeight", g_height, "cm up or down, if the people on the street float or sink"); }
