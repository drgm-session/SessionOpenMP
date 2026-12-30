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
// SessionRPG -- crew, edits and rivals. See crew.h.
#define _CRT_SECURE_NO_WARNINGS
#include "tweaks_common.h"
#include "ui/menu_ext.h"
#include "crew.h"
#include "career.h"
#include "goals.h"
#include "hud.h"
#include "skills.h"
#include "sponsors.h"
#include "vitals.h"

static int   dice(int n) { const int k = (int)(Rpg_Rand() * (float)n); return k < n ? k : n - 1; }
static bool  chance(float p) { return Rpg_Rand() < p; }
static int   between(int a, int b) { return a + dice(b - a + 1); }

// ------------------------------------------------------------------ the crew
enum { PLACES = 7 };
static const int kFrom[6] = { 0, 0, 0, 0, 3, 5 }, kTo[6] = { 0, 3, 3, 3, 5, 7 };       // the places of each role
static const char* const kRole[6] = { "", "Skater", "Pro Skater", "FS Skater", "Filmer", "Traffic stopper" };
static const char* const kSpec[3] = { "flat", "grinds", "manuals" };
static const float kHurt[6] = { 0.0f, 0.08f, 0.06f, 0.05f, 0.04f, 0.12f };                // of getting hurt in a day
static const char* const kNames[] = { "Jay", "Mika", "Dusty", "Nico", "Lola", "Kenji", "Rook", "Tess", "Omar", "Pixie", "Vince", "Sami", "Goose", "Yuri", "Bea", "Chico", "Wes", "Nadia", "Loco", "Finn",
    "Ziggy", "Iris", "Moose", "Tariq", "Kat", "Benji", "Suki", "Remy", "Otto", "Lena", "Spud", "Milo", "Frankie", "Gus", "Noor", "Pepe", "Ash", "Toni", "Bruno", "Cleo" };
static const char* const kPros[] = { "Rex Molina", "Danny Volt", "Sasha Kerr", "Marco Falco", "Ivy Stone", "Leo Banks", "Kim Arrow", "Theo Rail", "Nina Cross", "Max Corvo" };       // nobody real
static Member g_m[PLACES]; static int g_poached = -1; static char g_poacher[24] = "";    // who has an offer from another crew, and whose
static char   g_fs[512] = "";                         // FsNames: the players who said yes to being in it, only in the file

const char* Crew_Role(int role) { return kRole[role > 0 && role < 6 ? role : 0]; }
long Crew_Price(const Member& m) {
    switch (m.role) {
        case SKATER:  return 60 + 4 * m.level;
        case PRO:     return 3 * (60 + 4 * m.level);
        case FS:      return 6 * (60 + 4 * m.level);
        case FILMER:  return 60 + 3 * m.level;
        case STOPPER: return 50;
    }
    return 0;
}
long Crew_Wage(const Member& m) { return m.role == STOPPER ? 5 : (Crew_Price(m) + 10) / 20; }                  // a twentieth of the price
static int  freePlace(int role) { for (int i = kFrom[role]; i < kTo[role]; i++) if (!g_m[i].role) return i; return -1; }
static bool taken(const char* name) { for (const Member& m : g_m) if (m.role && !strcmp(m.name, name)) return true; return false; }
static int  fsName(char* out, size_t cap) {            // one of the list, by chance; how many there are
    int n = 0, pick = -1; const char* p = g_fs;
    for (int pass = 0; pass < 2; pass++) {
        int i = 0; p = g_fs;
        while (*p) {
            while (*p == ',' || *p == ' ') p++;
            const char* e = strchr(p, ','); size_t l = e ? (size_t)(e - p) : strlen(p); while (l && p[l - 1] == ' ') l--;
            if (l) { if (pass && i == pick && out) snprintf(out, cap, "%.*s", (int)(l < cap ? l : cap - 1), p); i++; }
            if (!e) break; p = e + 1;
        }
        n = i; if (!n) return 0; if (!pass) pick = dice(n);
    }
    return n;
}
bool Crew_Candidate(Member* m) {
    if (!Rpg_On(ON_CREW)) return false;
    memset(m, 0, sizeof(*m)); const float r = Rpg_Rand(); char fs[24] = "";
    int role = r < 0.45f ? SKATER : r < 0.70f ? FILMER : r < 0.88f ? STOPPER : PRO;
    if (role == PRO && Skills_Level() < 20) role = SKATER;                                 // a pro does not join just anybody
    if (role == PRO && chance(0.15f) && fsName(fs, sizeof(fs)) && !taken(fs)) role = FS;
    if (freePlace(role) < 0) { static const int k[3] = { SKATER, FILMER, STOPPER }; role = 0; const int at = dice(3); for (int i = 0; i < 3 && !role; i++) if (freePlace(k[(at + i) % 3]) >= 0) role = k[(at + i) % 3]; if (!role) return false; }
    m->role = role; m->spec = dice(3);
    m->level = role == FS ? between(96, 100) : role == PRO ? between(75, 92) : role == STOPPER ? between(20, 60) : upTo((float)between(10, 55) + 0.2f * (float)Skills_Level(), 70.0f);
    if (role == FS) memcpy(m->name, fs, sizeof(m->name));
    else for (int g = 0; g < 60; g++) { snprintf(m->name, sizeof(m->name), "%s", role == PRO ? kPros[dice(10)] : kNames[dice((int)(sizeof(kNames) / sizeof(kNames[0])))]); if (!taken(m->name)) break; }
    return true;
}
int Crew_Sign(const Member& m) {
    const int at = m.role >= SKATER && m.role <= STOPPER ? freePlace(m.role) : -1; if (at < 0) return 2;
    if (!Career_Spend(Crew_Price(m))) return 1;
    g_m[at] = m; g_m[at].hurt = 0; g_m[at].owed = false; Rpg_MarkDirty();
    TwkLog("[crew] signed: %s, %s %d, $%ld, $%ld a day", m.name, kRole[m.role], m.level, Crew_Price(m), Crew_Wage(m)); Hud_Say("%s is in your crew", m.name);
    return 0;
}
static void leave(int i, const char* why) { TwkLog("[crew] %s leaves: %s", g_m[i].name, why); Hud_Say("%s %s", g_m[i].name, why); g_m[i].role = 0; if (g_poached == i) g_poached = -1; Rpg_MarkDirty(); }
static int  healthy(int role) { int n = 0; for (int i = kFrom[role]; i < kTo[role]; i++) n += g_m[i].role && !g_m[i].hurt; return n; }

// ------------------------------------------------------------------ clips and the edit
enum { CLIPS = 12, COUNT = 8, ENOUGH = 6 };           // kept; how many of them make the score; the fewest for an edit
struct Clip { char what[56]; char who[24]; int points; };
static Clip g_clip[CLIPS]; static int g_nClip = 0, g_filmed = 0, g_lost = 0, g_editDay = 0, g_lastEdit = 0;     // the day of the last edit, its score
static void film(const char* what, const char* who, float points) {
    g_filmed++;
    static const float kLost[3] = { 0.20f, 0.10f, 0.03f };
    if (chance(kLost[healthy(STOPPER)])) { g_lost++; return; }                              // a car, a passer-by
    const int p = points < 1.0f ? 1 : points > 150.0f ? 150 : (int)points; int i = 0;
    while (i < g_nClip && strcmp(g_clip[i].what, what)) i++;
    if (i < g_nClip && g_clip[i].points >= p) return;                                       // there is a better one of the same trick
    if (i == g_nClip) {
        if (g_nClip < CLIPS) g_nClip++;
        else { i = 0; for (int k = 1; k < CLIPS; k++) if (g_clip[k].points < g_clip[i].points) i = k; if (g_clip[i].points >= p) return; }
    }
    snprintf(g_clip[i].what, sizeof(g_clip[i].what), "%s", what); snprintf(g_clip[i].who, sizeof(g_clip[i].who), "%s", who); g_clip[i].points = p;
}
void Crew_Landed(const Trick& t) { if (Rpg_On(ON_CREW)) film(t.name, "", t.worth * (t.signature ? 1.5f : 1.0f)); }
static int quality() {                                // of the filming: 20 with your own phone; a second filmer gives it another angle
    int best = 0, n = 0; for (int i = kFrom[FILMER]; i < kTo[FILMER]; i++) if (g_m[i].role && !g_m[i].hurt) { n++; if (g_m[i].level > best) best = g_m[i].level; }
    if (!n) return 20;
    best = 25 + best * 3 / 4 + (n > 1 ? 12 : 0); return best > 100 ? 100 : best;
}
static int score(int* hard, int* varied) {
    int p[CLIPS]; const int n = g_nClip; for (int i = 0; i < n; i++) p[i] = g_clip[i].points;
    for (int i = 0; i < n; i++) for (int k = i + 1; k < n; k++) if (p[k] > p[i]) { const int x = p[i]; p[i] = p[k]; p[k] = x; }
    int sum = 0; for (int i = 0; i < n && i < COUNT; i++) sum += p[i];
    *hard = sum * 10 / (COUNT * 9); if (*hard > 100) *hard = 100;                           // eight clips of 90 are as hard as it gets
    *varied = n * 100 / CLIPS;
    return (*hard * 50 + *varied * 20 + quality() * 30 + 50) / 100;
}

// ------------------------------------------------------------------ the rivals
enum { RIVALS = 8, WEEK = 7 };
static const struct { const char* name; int strength; } kRival[RIVALS] = { { "RedBuffalo", 76 }, { "Monstrous Energy", 70 }, { "Baked", 63 }, { "Towel Peralta", 57 }, { "Flop", 50 }, { "Santo Cruce", 45 }, { "Trashcans", 39 }, { "Codependent", 33 } };
static struct { int points, last, form; } g_rival[RIVALS];       // of the week; the score of the last edit; how much better or worse than usual
static int g_points = 0, g_dare = -1, g_dareScore = 0, g_dareDay = 0; static char g_name[24] = "Your crew";      // yours; who dares you, to beat what, until which day
static int strength(int i) { const int s = kRival[i].strength + g_rival[i].form; return s < 10 ? 10 : s > 95 ? 95 : s; }
static long dareMoney() { return 40 + g_dareScore; }

static void publish() {
    if (g_editDay == Goals_Day() || g_nClip < ENOUGH) return;
    int hard, varied; const int s = score(&hard, &varied), fame = 5 + s / 5; const long money = 30 + s * 3 / 2;
    TwkLog("[edit] published: %d (hard %d, varied %d, filming %d), %d clips of %d, %d ruined: +$%ld, +%d exposure", s, hard, varied, quality(), g_nClip, g_filmed, g_lost, money, fame);
    g_editDay = Goals_Day(); g_lastEdit = s; g_points += s; g_nClip = g_filmed = g_lost = 0;
    Career_Earn(money); Career_EarnFame(fame); Sponsors_Edit(s);
    Hud_Say("Edit published: %d of 100, +$%ld, +%d exposure", s, money, fame);
    if (g_dare >= 0 && s > g_dareScore) {
        Career_Earn(dareMoney()); Career_EarnFame(8); Vitals_Add(MORALE, 5.0f);
        Hud_Say("You beat %s: +$%ld, +8 exposure", kRival[g_dare].name, dareMoney()); TwkLog("[rivals] beaten: %s, %d", kRival[g_dare].name, g_dareScore); g_dare = -1;
    }
    Rpg_MarkDirty();
}
static void hour() {
    for (int i = 0; i < PLACES; i++) {
        Member& m = g_m[i]; if (!m.role) continue;
        if (m.hurt > 0) { if (!--m.hurt) Hud_Say("%s is back", m.name); continue; }
        if (chance(kHurt[m.role] / 24.0f)) {
            const float r = Rpg_Rand(); const bool stays = m.role == PRO || m.role == FS;
            if (r >= 0.90f && !stays) { leave(i, "got hurt badly and retires"); continue; }
            m.hurt = r < 0.60f ? 24 : r < 0.90f ? between(48, 72) : 168;
            TwkLog("[crew] %s hurt: %d hours", m.name, m.hurt); Hud_Say("%s is hurt: %d day%s", m.name, (m.hurt + 23) / 24, m.hurt > 24 ? "s" : ""); Rpg_MarkDirty(); continue;
        }
        if (m.role <= FS && chance(0.30f)) {             // a clip of his own
            static const char* const kDoes[3][6] = { { "Kickflip", "Heelflip", "Varial flip", "Hardflip", "360 flip", "Laser flip" }, { "50-50", "5-0", "Smith", "Crooked", "Noseblunt", "Tailslide" }, { "Manual", "Nose manual", "Switch manual", "Kickflip manual", "Manual, heelflip out", "360 flip manual" } };
            char what[56]; snprintf(what, sizeof(what), "%s, %s", kDoes[m.spec % 3][dice(6)], m.name); film(what, m.name, 15.0f + 0.85f * (float)m.level + (float)between(-10, 10));
        }
    }
    for (int i = 0; i < RIVALS; i++) if (chance(1.0f / 22.0f)) { int s = strength(i) + between(-12, 12); s = s < 5 ? 5 : s > 100 ? 100 : s; g_rival[i].last = s; g_rival[i].points += s; }
}
static void week() {
    int place = 1; for (const auto& r : g_rival) place += r.points > g_points;
    static const int kPrize[3] = { 300, 150, 75 }, kFame[3] = { 30, 15, 8 };
    TwkLog("[rivals] the week is over: place %d with %d points", place, g_points);
    if (g_points > 0) {
        if (place <= 3) { Career_Earn(kPrize[place - 1]); Career_EarnFame(kFame[place - 1]); Hud_Say("Ranking of the week: number %d, +$%d, +%d exposure", place, kPrize[place - 1], kFame[place - 1]); }
        else Hud_Say("Ranking of the week: number %d of %d", place, (int)RIVALS + 1);
    }
    g_points = 0; for (auto& r : g_rival) { r.points = 0; r.form += between(-5, 5); r.form = r.form < -12 ? -12 : r.form > 12 ? 12 : r.form; }
}
static void day(int today) {
    if (g_poached >= 0 && g_m[g_poached].role) { if (chance(0.6f)) { char why[64]; snprintf(why, sizeof(why), "goes to %s", g_poacher); leave(g_poached, why); } else Hud_Say("%s stays with you", g_m[g_poached].name); }
    g_poached = -1; long wages = 0;
    for (int i = 0; i < PLACES; i++) {                   // who is not paid waits one day, and no more
        Member& m = g_m[i]; if (!m.role) continue;
        const long w = Crew_Wage(m);
        if (Career_Spend(w)) { wages += w; m.owed = false; } else if (m.owed) leave(i, "leaves: two days without wages"); else { m.owed = true; Hud_Say("No money for %s, who leaves tomorrow", m.name); }
    }
    if (wages) { Hud_Say("Wages: -$%ld", wages); TwkLog("[crew] wages: $%ld", wages); }
    if ((today - 1) % WEEK == 0) week();
    if (g_dare >= 0 && today > g_dareDay) { TwkLog("[rivals] the dare of %s is over", kRival[g_dare].name); g_dare = -1; }
    if (g_dare < 0 && chance(0.40f)) {                   // somebody near your level, once there has been an edit of yours
        int best = -1; for (int k = 0; k < 6; k++) { const int i = dice(RIVALS); if (g_rival[i].last && (best < 0 || abs(g_rival[i].last - g_lastEdit) < abs(g_rival[best].last - g_lastEdit))) best = i; }
        if (best >= 0 && g_lastEdit) { g_dare = best; g_dareScore = g_rival[best].last; g_dareDay = today + 1; Hud_Say("%s dare you: beat their %d with your edit, $%ld", kRival[best].name, g_dareScore, dareMoney()); TwkLog("[rivals] dare: %s, %d", kRival[best].name, g_dareScore); }
    }
    if (chance(0.12f)) {
        int c[PLACES], n = 0; for (int i = 0; i < PLACES; i++) if (g_m[i].role && g_m[i].role != STOPPER) c[n++] = i;
        if (n) { g_poached = c[dice(n)]; snprintf(g_poacher, sizeof(g_poacher), "%s", kRival[dice(RIVALS)].name); Hud_Say("%s want %s: see to it in F1 today", g_poacher, g_m[g_poached].name); TwkLog("[rivals] %s want %s", g_poacher, g_m[g_poached].name); }
    }
    Rpg_MarkDirty();
}

// ------------------------------------------------------------------ the tick
static volatile long g_askGo = 0, g_askKeep = 0, g_askEdit = 0;
static int g_doneDay = 0, g_doneHour = 0; static bool g_ready = false;
void Crew_Tick(const Skater& s) {
    const long go = g_askGo, keep = g_askKeep, edit = g_askEdit; g_askGo = 0; g_askKeep = 0; g_askEdit = 0;
    if (!s.sk || !Rpg_On(ON_CREW)) return;
    if (go >= 1 && go <= PLACES && g_m[go - 1].role) leave((int)go - 1, "is not in your crew any more");
    if (keep && g_poached >= 0 && g_m[g_poached].role) { if (Career_Spend(Crew_Price(g_m[g_poached]) / 4)) { Hud_Say("%s stays with you", g_m[g_poached].name); g_poached = -1; Rpg_MarkDirty(); } else Hud_Say("Not enough money"); }
    if (edit) publish();
    const int d = Goals_Day(), h = Goals_Hour();
    if (!g_ready || d < g_doneDay) { g_ready = true; g_doneDay = d; g_doneHour = h; }        // the first tick, or everything reset
    if (d != g_doneDay) { while (g_doneHour < 23) { g_doneHour++; hour(); } g_doneDay = d; g_doneHour = 0; hour(); day(d); }
    while (g_doneHour < h) { g_doneHour++; hour(); }
}
void Crew_Reset() {
    memset(g_m, 0, sizeof(g_m)); memset(g_rival, 0, sizeof(g_rival)); g_poached = g_dare = -1; g_nClip = g_filmed = g_lost = g_editDay = g_lastEdit = g_points = 0; g_ready = false;
}

// ------------------------------------------------------------------ the settings file
static void number(const char*& q, int* v) { int n = 0, used = 0; if (sscanf(q, "%d%n", &n, &used) == 1) { *v = n; q += used; } while (*q && *q != ',') q++; if (*q) q++; }
static int  clampi(int v, int a, int b) { return v < a ? a : v > b ? b : v; }
void Crew_Read(const char* b) {
    Crew_Reset(); char k[16], t[160];
    for (int i = 0; i < PLACES; i++) {                   // Crew1=role,level,speciality,hours,owed,name
        snprintf(k, sizeof(k), "Crew%d", i + 1); TwkIniStr(b, k, t, sizeof(t), ""); const char* q = t; Member m = {}; int owed = 0;
        number(q, &m.role); number(q, &m.level); number(q, &m.spec); number(q, &m.hurt); number(q, &owed); snprintf(m.name, sizeof(m.name), "%s", q);
        if (m.role < SKATER || m.role > STOPPER || i < kFrom[m.role] || i >= kTo[m.role] || !m.name[0]) continue;
        m.level = clampi(m.level, 1, 100); m.spec = clampi(m.spec, 0, 2); m.hurt = clampi(m.hurt, 0, 168); m.owed = owed != 0; g_m[i] = m;
    }
    for (int i = 0; i < CLIPS; i++) {                    // Clip1=points,name of the trick
        snprintf(k, sizeof(k), "Clip%d", i + 1); TwkIniStr(b, k, t, sizeof(t), ""); const char* q = t; int p = 0; number(q, &p);
        if (p > 0 && *q) { Clip& c = g_clip[g_nClip++]; snprintf(c.what, sizeof(c.what), "%s", q); c.who[0] = 0; c.points = clampi(p, 1, 150); }
    }
    TwkIniStr(b, "Rivals", t, sizeof(t), ""); const char* q = t; for (auto& r : g_rival) { number(q, &r.points); number(q, &r.last); number(q, &r.form); r.points = clampi(r.points, 0, 9999); r.last = clampi(r.last, 0, 100); r.form = clampi(r.form, -12, 12); }
    TwkIniStr(b, "Edits", t, sizeof(t), ""); q = t; g_dare = -1; int dare = 0; number(q, &g_editDay); number(q, &g_lastEdit); number(q, &g_points); number(q, &dare); number(q, &g_dareScore); number(q, &g_dareDay);
    g_lastEdit = clampi(g_lastEdit, 0, 100); g_points = clampi(g_points, 0, 9999); g_dareScore = clampi(g_dareScore, 0, 100); if (dare >= 1 && dare <= RIVALS) g_dare = dare - 1;
    TwkIniStr(b, "CrewName", g_name, sizeof(g_name), "Your crew"); if (!g_name[0]) snprintf(g_name, sizeof(g_name), "Your crew");
    TwkIniStr(b, "FsNames", g_fs, sizeof(g_fs), "");
}
void Crew_Write(RpgIni& o) {
    char k[16], t[200]; size_t l = 0;
    for (int i = 0; i < PLACES; i++) if (g_m[i].role) { const Member& m = g_m[i]; snprintf(k, sizeof(k), "Crew%d", i + 1); snprintf(t, sizeof(t), "%d,%d,%d,%d,%d,%s", m.role, m.level, m.spec, m.hurt, (int)m.owed, m.name); o.Str(k, t); }
    for (int i = 0; i < g_nClip; i++) { snprintf(k, sizeof(k), "Clip%d", i + 1); snprintf(t, sizeof(t), "%d,%s", g_clip[i].points, g_clip[i].what); o.Str(k, t); }
    t[0] = 0; for (int i = 0; i < RIVALS; i++) l += (size_t)snprintf(t + l, sizeof(t) - l, "%s%d,%d,%d", i ? "," : "", g_rival[i].points, g_rival[i].last, g_rival[i].form); o.Str("Rivals", t);
    snprintf(t, sizeof(t), "%d,%d,%d,%d,%d,%d", g_editDay, g_lastEdit, g_points, g_dare + 1, g_dareScore, g_dareDay); o.Str("Edits", t);
    o.Line("; the name of your crew, and the FS Skaters: players who have said yes to being in it, with commas between them"); o.Str("CrewName", g_name); o.Str("FsNames", g_fs);
}

// ------------------------------------------------------------------ the menus
void Crew_Menu(const OmpMenuApi* api) {
    char b[220]; int n = 0; long wages = 0;
    if (!Rpg_On(ON_CREW)) { api->Text("The crew is off (Options)"); return; }
    for (int i = 0; i < PLACES; i++) {
        const Member m = g_m[i]; if (m.role < SKATER || m.role > STOPPER) continue;
        n++; wages += Crew_Wage(m);
        size_t l = (size_t)snprintf(b, sizeof(b), "%s   %s", m.name, kRole[m.role]);
        if (m.role != STOPPER) l += (size_t)snprintf(b + l, sizeof(b) - l, " %d", m.level);
        if (m.role <= FS) l += (size_t)snprintf(b + l, sizeof(b) - l, ", %s", kSpec[m.spec % 3]);
        l += (size_t)snprintf(b + l, sizeof(b) - l, "   $%ld a day", Crew_Wage(m));
        if (m.hurt) l += (size_t)snprintf(b + l, sizeof(b) - l, "   hurt, %d h", m.hurt);
        if (m.owed) snprintf(b + l, sizeof(b) - l, "   not paid");
        api->Text(b); api->SameLine(); snprintf(b, sizeof(b), "Let go###go%d", i); if (api->Button(b)) g_askGo = i + 1;
        if (g_poached == i) { api->SameLine(); snprintf(b, sizeof(b), "%s are after this one: keep for $%ld###keep", g_poacher, Crew_Price(m) / 4); if (api->Button(b)) g_askKeep = 1; }
    }
    if (n) snprintf(b, sizeof(b), "(3 skaters, 2 filmers and 2 traffic stoppers at most. Wages: $%ld a day)", wages);
    else snprintf(b, sizeof(b), "(nobody yet: talk to people on the street. 3 skaters, 2 filmers and 2 traffic stoppers at most)");
    api->TextDisabled(b);
}
void Crew_EditMenu(const OmpMenuApi* api) {
    char b[220]; if (!Rpg_On(ON_CREW)) { api->Text("The crew is off (Options)"); return; }
    int hard, varied; const int s = score(&hard, &varied);
    snprintf(b, sizeof(b), "The edit now: %d of 100   (hard %d, varied %d, filming %d)   %d clips", s, hard, varied, quality(), g_nClip); api->Text(b);
    if (g_editDay == Goals_Day()) { snprintf(b, sizeof(b), "Today's edit is out: %d of 100", g_lastEdit); api->Text(b); }
    else if (g_nClip < ENOUGH) { snprintf(b, sizeof(b), "Land %d more different tricks to publish it", ENOUGH - g_nClip); api->Text(b); }
    else { if (api->Button("Publish the edit###edit")) g_askEdit = 1; api->SameLine(); snprintf(b, sizeof(b), "(+$%d, +%d exposure. One a day)", 30 + s * 3 / 2, 5 + s / 5); api->TextDisabled(b); }
    if (g_dare >= 0 && g_dare < RIVALS) { snprintf(b, sizeof(b), "%s dare you: beat their %d, $%ld and 8 exposure, until day %d", kRival[g_dare].name, g_dareScore, dareMoney(), g_dareDay); api->Text(b); }
    int order[RIVALS + 1]; for (int i = 0; i <= RIVALS; i++) order[i] = i;                  // the last one is you
    auto of = [](int i) { return i < RIVALS ? g_rival[i].points : g_points; };
    for (int i = 0; i <= RIVALS; i++) for (int k = i + 1; k <= RIVALS; k++) if (of(order[k]) > of(order[i])) { const int x = order[i]; order[i] = order[k]; order[k] = x; }
    snprintf(b, sizeof(b), "Ranking, day %d of %d", (Goals_Day() - 1) % WEEK + 1, (int)WEEK); api->Text(b);
    for (int i = 0; i <= RIVALS; i++) {
        const int r = order[i]; if (r < RIVALS) snprintf(b, sizeof(b), "%d. %s   %d   last edit %d", i + 1, kRival[r].name, g_rival[r].points, g_rival[r].last);
        else snprintf(b, sizeof(b), "%d. > %s <   %d   last edit %d", i + 1, g_name, g_points, g_lastEdit);
        if (r < RIVALS) api->TextDisabled(b); else api->Text(b);
    }
}
