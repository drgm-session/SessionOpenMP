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
// SessionRPG -- challenges. See challenges.h.
//
// NAMES. The game keeps every name it can print inside the trick definition itself: DisplayName ("Kickflip", "Fakie Heelflip") and
// _displayNamesWithRotation, a map from the body's turn (frontside / backside, 180 to 1080) to the name of the trick done with that turn. A
// challenge asks for one of those names, letter by letter.
// DETECTION. Two independent reads. (1) The trick readout itself: UTrickDisplayWidget's lines, the text the player sees. (2) The game's own
// choice (trick definition, grind definition) plus the body's turn measured here. The readout wins whenever it printed a name the game's
// definitions know; the second read is for a hidden readout.
// LINES. Every jump, grind and manual is an element with a number, and knows the element it came straight out of. A two-part challenge
// (flip in, flip out) asks for two elements joined that way. A late flip is a second trick inside the same jump: it is asked for alone or on
// top of a kickflip, a heelflip or a pop shove-it, never with a body turn and never next to a grind or a manual.
#include "tweaks_common.h"
#include "ui/menu_ext.h"
#include "challenges.h"
#include "book.h"
#include "career.h"
#include "crew.h"
#include "goals.h"
#include "hud.h"
#include "lines.h"
#include "sit_ui.h"
#include "skills.h"
#include "sponsors.h"
#include "street.h"
#include "vitals.h"
#include <cctype>

enum {
    SK_BOARD = 0x568, SK_TRICK = 0x590,                // skater: the board; the trick the last flick chose (a late flip shows only here)
    SK_GRIND_SET = 0x6D0,                              // the grind the game settled on (about 0.1 s in; +0x6C8 is only its running guess)
    BD_TRICK = 0x4C8,                                  // board: the trick it left the ground with (cleared on landing)
    MD_NAMES = 0x50,                                   // UManualsDatabase: Names (TMap<uint8, FString>)
    FD_TEXT = 0x68, FD_ROTNAMES = 0x80,                // UFlipTrickDefinition: DisplayName, _displayNamesWithRotation (TMap<uint8, FText>)
    GD_TEXT = 0x40,                                    // UGrindOrSlideDefinition: DisplayName
    TDW_PANEL = 0x268, PANEL_SLOTS = 0x108, SLOT_CONTENT = 0x30, TDT_TEXT = 0x260, TB_TEXT = 0x128,   // the readout's lines
    ACTOR_ROOT = 0x130,
    MAX_DEF = 300, MAX_NAME = 1600, NAME_LEN = 56, MAX_LINES = 16, MAX_SEEN = 8
};
static const uint64_t kLandHoldMs = 500;                // a clean landing: this long without a bail
static const uint64_t kReadoutMs = 1200;                // how long a landing waits for the readout to print its name
static const uint64_t kIntoManualMs = 400;              // a manual this soon after the landing belongs to the jump
static const uint64_t kOutOfManualMs = 350;             // a pop this soon after the board came down belongs to the manual
static int g_dropPct = 25;                              // of the flip challenges, how many ask for a drop

// ------------------------------------------------------------------ the families: one number per trick, whatever the stance or the turn
struct Fam { const char* key; int value; bool out; };   // out = never asked for
static const Fam kFam[] = {
    { "", 0, true },
    /*  1 */ { "kickflip", 25, false },        { "heelflip", 25, false },        { "varialflip", 35, false },      { "varialheel", 35, false },
    /*  5 */ { "treflip", 55, false },         { "hardflip", 45, false },        { "hardflip360", 60, false },     { "inwardheel", 45, false },
    /*  9 */ { "inward360", 60, false },       { "laserflip", 60, false },       { "impossible", 55, false },      { "bspopshuvit", 20, false },
    /* 13 */ { "fspopshuvit", 20, false },     { "bspopshuvit360", 35, false },  { "fspopshuvit360", 35, false },  { "bsshoveit", 15, false },
    /* 17 */ { "fsshoveit", 15, false },       { "bsshoveit360", 30, false },    { "fsshoveit360", 30, false },    { "primokickflip", 45, true },
    /* 21 */ { "primoheelflip", 45, true },   { "ollie", 8, false },
    /* 23 */ { "pressure", 30, true },        { "pressure360", 45, true },     { "pressureheelflip", 35, true },{ "pressurehardflip", 45, true },
    /* 27 */ { "pressurehardflip360", 60, true },
    /* 28 */ { "lateollie", 15, false },       { "latebs", 30, false },          { "latefs", 30, false },          { "latekickflip", 35, false },
    /* 32 */ { "lateheelflip", 35, false },
    /* 33 */ { "50-50", 15, false },           { "five0", 20, false },           { "nosegrind", 25, false },       { "smith", 30, false },
    /* 37 */ { "feeble", 30, false },          { "crooked", 25, false },         { "overcrook", 30, false },       { "suski", 30, false },
    /* 41 */ { "salad", 30, false },           { "willy", 30, false },           { "overwilly", 35, false },       { "boardslide", 20, false },
    /* 45 */ { "lipslide", 25, false },        { "noseslide", 20, false },       { "tail", 25, false },            { "blunt", 45, false },
    /* 49 */ { "noseblunt", 50, false },       { "darkslide", 60, true },       { "darklip", 65, true },         { "dark50-50", 60, true },
    /* 53 */ { "manual0", 15, false },         { "manual1", 20, false },         { "manual2", 25, false },         { "manual3", 20, false },
};
static bool isLateFam(int f) { return f >= 28 && f <= 32; }
static bool isLateBase(int f) { return f == 1 || f == 2 || (f >= 12 && f <= 15); }             // what a late flip may come on top of
static bool isFlipFam(int f) { return f >= 1 && f <= 19; }                                      // what may go into or out of a grind or a manual
static const int kNumFam = (int)(sizeof(kFam) / sizeof(kFam[0]));
static int famOf(const char* asset, int* stance) {      // the asset's name -> family; 0 = not something to ask for
    char b[72]; int n = 0; const char* p = asset; bool grind = false;
    *stance = 0;
    if (!strncmp(p, "TRICK_", 6)) {
        p += 6;
        if (!strncmp(p, "RGS_", 4)) *stance = 0; else if (!strncmp(p, "FKS_", 4)) *stance = 1;
        else if (!strncmp(p, "NLS_", 4)) *stance = 2; else if (!strncmp(p, "SWS_", 4)) *stance = 3; else return 0;
        p += 4;
    } else if (!strncmp(p, "GRIND_BS_", 9) || !strncmp(p, "GRIND_FS_", 9)) { p += 9; grind = true; }
    else return 0;
    for (; *p && n < 71; p++) if (*p != '_') b[n++] = (char)tolower((unsigned char)*p);
    b[n] = 0;
    const char* k = b;
    if (grind) { if (!strcmp(b, "boardsliderail")) k = "boardslide"; }
    else {
        if (!strcmp(b, "nollie")) k = "ollie";
        else if (!strcmp(b, "bsshuvit")) k = "bspopshuvit";
        else if (!strncmp(b, "late", 4)) {
            const char* r = b + 6;                      // past "latelf" / "laterf"
            k = !strncmp(r, "bs", 2) ? "latebs" : !strncmp(r, "fs", 2) ? "latefs" : !strcmp(r, "kickflip") ? "latekickflip"
              : !strcmp(r, "heelflip") ? "lateheelflip" : "lateollie";
        }
    }
    for (int i = 1; i < kNumFam; i++) if (i < 53 && (i >= 33) == grind && !strcmp(kFam[i].key, k)) return i;
    return 0;                                           // low-pop attempts, grind exits, the pressure kickflip
}

// ------------------------------------------------------------------ the pool, read from the game's loaded definitions
enum { K_FLIP = 0, K_GRIND = 1, K_MANUAL = 2 };
struct Def  { void* p; char asset[64]; int fam, stance, kind; };       // stance 0 regular, 1 fakie, 2 nollie, 3 switch
struct Name { char text[NAME_LEN]; short def; unsigned char rot, kind; bool ask; };   // rot = EEventLineTrickRotationType
static Def  g_def[MAX_DEF];   static int g_nDef = 0;
static Name g_name[MAX_NAME]; static int g_nName = 0;
static int g_nAskFlip = 0, g_nAskGrind = 0;
static int g_manDef[4] = { -1, -1, -1, -1 };             // EEventManualType: 0 manual, 1 nose manual, 2 switch manual, 3 fakie manual
static bool g_poolDone = false; static uint64_t g_poolNext = 0; static int g_poolTries = 0;

// ELTRT: 0 none, 1..6 frontside 180/360/540/720/900/1080, 7..12 backside the same
static int rotHalves(int rot) { return rot <= 0 || rot > 12 ? 0 : (rot - 1) % 6 + 1; }

struct ClsVerdict { void* c; char v; };                 // 1 flip definition, 2 grind definition, 3 neither, 4 the manuals database
static ClsVerdict g_cv[8192];
static char classKind(void* cls) {
    const size_t h = ((size_t)cls >> 4) % 8192;
    for (size_t k = 0; k < 8192; k++) {
        ClsVerdict& e = g_cv[(h + k) % 8192];
        if (e.c == cls) return e.v;
        if (!e.c) {
            char nm[96]; nm[0] = 0; char v = 3;
            if (SitUI_NameOf(cls, nm, sizeof(nm))) { if (!strcmp(nm, "FlipTrickDefinition")) v = 1; else if (!strcmp(nm, "GrindOrSlideDefinition")) v = 2; else if (!strcmp(nm, "ManualsDatabase")) v = 4; }
            e.c = cls; e.v = v; return v;
        }
    }
    return 3;
}
// An FText is {text data*, refs*, flags}; the text data keeps its FString {wchar*, num, max} inline, at +0x28 in this engine (the other
// places are tried only if that one is empty). Upper-cased, trimmed.
static bool fstr(const uint8_t* fs, char* out, int cap) {      // FString {wchar*, num, max}; faults are the caller's
    out[0] = 0;
    const wchar_t* w = *(const wchar_t* const*)fs;
    const int num = *(const int*)(fs + 8), mx = *(const int*)(fs + 12);
    if (!w || (uintptr_t)w < 0x10000 || ((uintptr_t)w & 1) || num < 2 || num > 120 || mx < num || mx > 4096 || w[num - 1] != 0) return false;
    int n = 0;
    for (int i = 0; i < num - 1; i++) {
        const wchar_t c = w[i];
        if (c < 32 || c > 126) { out[0] = 0; return false; }
        if (n < cap - 1 && !(n == 0 && c == ' ')) out[n++] = (char)((c >= 'a' && c <= 'z') ? c - 32 : c);
    }
    while (n > 0 && out[n - 1] == ' ') n--;
    out[n] = 0; return n > 0;
}
static bool ftext(const void* ft, char* out, int cap) {
    out[0] = 0;
    __try {
        const uint8_t* td = *(const uint8_t* const*)ft;
        if (!td || (uintptr_t)td < 0x10000) return false;
        static const int at[] = { 0x28, 0x20, 0x30, 0x18, 0x38, 0x10, 0x40, 0x48, 0x50 };
        for (int k = 0; k < (int)(sizeof(at) / sizeof(at[0])); k++) if (fstr(td + at[k], out, cap)) return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) { out[0] = 0; }
    return false;
}
bool Challenges_ReadText(const void* ft, char* out, int cap) { return ftext(ft, out, cap); }
static void addName(int def, int rot, const char* text) {
    if (g_nName >= MAX_NAME || !text[0]) return;
    const Def& d = g_def[def]; Name& n = g_name[g_nName++];
    snprintf(n.text, sizeof(n.text), "%s", text); n.def = (short)def; n.rot = (unsigned char)rot; n.kind = (unsigned char)d.kind;
    const int most = (d.kind != K_FLIP || isLateFam(d.fam)) ? 0 : d.fam == 22 ? 3 : 2;   // Ollie and Nollie up to 540, the rest of flat up to 360, late flips none
    n.ask = d.fam > 0 && !kFam[d.fam].out && rotHalves(rot) <= most && rot <= 12 && !strstr(n.text, "BODY VARIAL");     // body varials: never
    if (n.ask) for (int i = 0; i < g_nName - 1; i++) if (g_name[i].ask && !strcmp(g_name[i].text, n.text)) { n.ask = false; break; }   // the same words once
    if (n.ask && d.kind == K_GRIND) g_nAskGrind++; else if (n.ask && d.kind == K_FLIP) g_nAskFlip++;
}
static int rotNames(const void* def, unsigned char* key, char text[][NAME_LEN], int cap) {   // TMap: elements {uint8 key; FText @8; 2 ints}, 0x28 apart
    int n = 0;
    __try {
        const uint8_t* m = (const uint8_t*)def + FD_ROTNAMES;
        const uint8_t* data = *(const uint8_t* const*)m; const int num = *(const int*)(m + 8);
        if (!data || num < 1 || num > 32) return 0;
        for (int i = 0; i < num && n < cap; i++) {
            const uint8_t* e = data + (size_t)i * 0x28;
            if (e[0] < 1 || e[0] > 12 || !ftext(e + 8, text[n], NAME_LEN)) continue;
            key[n++] = e[0];
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) { }
    return n;
}
static char g_manText[4][NAME_LEN];
static void readManualNames(const void* db) {             // TMap: elements {uint8 key; FString @8; 2 ints}, 0x20 apart
    __try {
        const uint8_t* m = (const uint8_t*)db + MD_NAMES;
        const uint8_t* data = *(const uint8_t* const*)m; const int num = *(const int*)(m + 8);
        if (!data || num < 1 || num > 8) return;
        for (int i = 0; i < num; i++) {
            const uint8_t* e = data + (size_t)i * 0x20; char t[NAME_LEN];
            if (e[0] < 4 && fstr(e + 8, t, sizeof(t)) && strstr(t, "MANUAL") && !strchr(t, '_')) snprintf(g_manText[e[0]], NAME_LEN, "%s", t);
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) { }
}
static bool cbPool(void* obj, void* cls, void*) {
    const char k = classKind(cls);
    if (k == 3) return true;
    if (k == 4) { readManualNames(obj); return true; }
    if (g_nDef >= MAX_DEF) return false;
    char nm[80];
    if (!SitUI_NameOf(obj, nm, sizeof(nm))) return true;
    Def& d = g_def[g_nDef];
    d.p = obj; snprintf(d.asset, sizeof(d.asset), "%s", nm); d.kind = k == 2 ? K_GRIND : K_FLIP; d.fam = famOf(nm, &d.stance);
    const int id = g_nDef++;
    char t[NAME_LEN];
    if (ftext((const uint8_t*)obj + (d.kind == K_GRIND ? GD_TEXT : FD_TEXT), t, sizeof(t))) addName(id, 0, t);
    if (d.kind == K_FLIP) {
        static unsigned char key[16]; static char rt[16][NAME_LEN];
        const int n = rotNames(obj, key, rt, 16);
        for (int i = 0; i < n; i++) addName(id, key[i], rt[i]);
    }
    return true;
}
static void addManuals() {
    for (int i = 0; i < 4 && g_nDef < MAX_DEF; i++) {
        Def& d = g_def[g_nDef]; d.p = nullptr; d.kind = K_MANUAL; d.fam = 53 + i; d.stance = 0;
        snprintf(d.asset, sizeof(d.asset), "MANUAL_%d", i); g_manDef[i] = g_nDef;
        addName(g_nDef++, 0, g_manText[i]);
    }
}
static bool poolOk() { return g_nAskFlip >= 20 && g_nAskGrind >= 4; }
static void logPool() {                                 // every name the game can print, once per run
    static bool said = false;
    if (said) return;
    said = true;
    for (int d = 0; d < g_nDef; d++) {
        char line[700]; int at = snprintf(line, sizeof(line), "[challenges] list %d %s:", g_def[d].fam, g_def[d].asset);
        for (int i = 0; i < g_nName && at < 620; i++) if (g_name[i].def == d) at += snprintf(line + at, sizeof(line) - (size_t)at, " %s(%d) %s;", g_name[i].ask ? "" : "-", g_name[i].rot, g_name[i].text);
        TwkLog("%s", line);
    }
}
static void buildPool(uint64_t now) {
    if (g_poolDone || now < g_poolNext) return;
    g_poolTries++; g_poolNext = now + 5000;
    g_nDef = g_nName = g_nAskFlip = g_nAskGrind = 0; memset(g_cv, 0, sizeof(g_cv));
    { static const char* const t[4] = { "MANUAL", "NOSE MANUAL", "SWITCH MANUAL", "FAKIE MANUAL" }; for (int i = 0; i < 4; i++) snprintf(g_manText[i], NAME_LEN, "%s", t[i]); }
    SitUI_ForEachObject(cbPool, nullptr);
    addManuals();
    TwkLog("[challenges] pool: %d definitions, %d names, to ask for: %d flip names and %d grinds (try %d)", g_nDef, g_nName, g_nAskFlip, g_nAskGrind, g_poolTries);
    if (poolOk()) {
        int all = 0; for (int i = 0; i < g_nName; i++) all += g_name[i].ask;
        g_poolDone = true; Book_Total(all); logPool();
    }
    else if (g_poolTries >= 6) { g_poolDone = true; TwkLog("[challenges] the game's tricks are not there: no challenges on this map"); }
}
static int defOf(const void* p) { if (p) for (int i = 0; i < g_nDef; i++) if (g_def[i].p == p) return i; return -1; }
static int nameOf(int def, int rot) { for (int i = 0; i < g_nName; i++) if (g_name[i].def == def && g_name[i].rot == rot) return i; return -1; }
static int findText(const char* t) { for (int i = 0; i < g_nName; i++) if (!strcmp(g_name[i].text, t)) return i; return -1; }

// ------------------------------------------------------------------ the active challenge
// One step, or two joined steps. How a flip step is compared: S_NAME its exact name, turn included; S_TRICK the trick and the stance, any turn
// (a slide takes a quarter turn to get into); S_FAMILY the trick alone (the stance out of a grind depends on the end of the board that is down).
enum { S_NAME, S_TRICK, S_FAMILY };
struct Step { int kind, how, fam; char text[NAME_LEN]; char base[NAME_LEN]; };   // base: the trick a late flip comes on top of, "" = any
struct Challenge { bool active; int n; Step st[2]; int dropCm, meters, reward, extra; bool shop; uint64_t t0; char text[2 * NAME_LEN + 16], who[24]; };       // extra: what somebody adds
static Challenge g_ch, g_offer; static uint64_t g_nextAt = 0; static volatile long g_askNew = 0;

static int dice(int n) { const int k = (int)(Rpg_Rand() * (float)n); return k < n ? k : n - 1; }
static int pickWeighted(const int* w, int n) { int t = 0; for (int i = 0; i < n; i++) t += w[i]; if (t <= 0) return 0; int r = dice(t); for (int i = 0; i < n; i++) { if (r < w[i]) return i; r -= w[i]; } return 0; }
typedef bool (*FamFn)(int);
static bool isFlatFam(int f) { return f >= 1 && f <= 27; }
static bool isGrindFam(int f) { return f >= 33 && f <= 52; }
static bool isLateFlipFam(int f) { return f >= 29 && f <= 32; }
// a random name of the wanted families: a trick first, then one of its names, so a trick with many turns does not come up more often
static int pickName(FamFn ok, int stance, bool turns) {
    int cand[MAX_DEF], n = 0;
    for (int d = 0; d < g_nDef; d++) {
        if (!ok(g_def[d].fam) || (stance >= 0 && g_def[d].stance != stance)) continue;
        for (int i = 0; i < g_nName; i++) if (g_name[i].def == d && g_name[i].ask && (turns || !g_name[i].rot)) { cand[n++] = d; break; }
    }
    if (!n) return -1;
    const int d = cand[dice(n)]; int id[16], w[16], m = 0;
    for (int i = 0; i < g_nName && m < 16; i++) if (g_name[i].def == d && g_name[i].ask && (turns || !g_name[i].rot)) { static const int rw[4] = { 6, 4, 2, 1 }; id[m] = i; w[m++] = rw[rotHalves(g_name[i].rot) & 3]; }
    return id[pickWeighted(w, m)];
}
static float worth(int name) {
    static const int stv[4] = { 0, 5, 8, 10 };
    const Def& d = g_def[g_name[name].def];
    return (float)kFam[d.fam].value + (d.kind == K_FLIP ? (float)stv[d.stance] : 0.0f) + (float)rotHalves(g_name[name].rot) * 20.0f;
}
static void setStep(Step& s, int name, int how) { const Def& d = g_def[g_name[name].def]; s.kind = d.kind; s.how = how; s.fam = d.fam; snprintf(s.text, sizeof(s.text), "%s", g_name[name].text); }
static bool draw(Challenge& c, int taste) {
    enum { FLAT, GRIND, MANUAL, LATE, FLIP_LATE, FLIP_GRIND, GRIND_FLIP, FLIP_MANUAL, MANUAL_FLIP, TYPES };
    static const int tw[TYPES] = { 40, 15, 10, 6, 5, 8, 6, 5, 5 }, sw[4] = { 4, 2, 2, 2 };     // regular is the common stance
    static const int gm[4] = { 0, 5, 10, 15 }, gw[4] = { 4, 3, 2, 1 }, mm[4] = { 3, 5, 10, 15 }, mw[4] = { 3, 4, 2, 1 };
    memset(&c, 0, sizeof(c)); c.n = 1;
    static const int by[4][TYPES] = { { 0, 6, 0, 0, 0, 3, 3, 0, 0 }, { 1, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 6, 0, 0, 0, 0, 3, 3 }, { 0, 0, 0, 6, 5, 0, 0, 0, 0 } };
    const int type = pickWeighted(taste >= 0 ? by[taste & 3] : tw, TYPES), stance = pickWeighted(sw, 4);
    int a = -1, b = -1; float r = 0.0f;
    switch (type) {
    case FLAT: a = pickName(isFlatFam, stance, true); if (a < 0) return false; setStep(c.st[0], a, S_NAME); r = worth(a); break;
    case LATE: a = pickName(isLateFam, stance, false); if (a < 0) return false; setStep(c.st[0], a, S_NAME); r = worth(a); break;
    case FLIP_LATE:
        a = pickName(isLateBase, stance, false); b = pickName(isLateFlipFam, stance, false); if (a < 0 || b < 0) return false;
        setStep(c.st[0], b, S_NAME); snprintf(c.st[0].base, NAME_LEN, "%s", g_name[a].text);
        snprintf(c.text, sizeof(c.text), "%s + %s", g_name[a].text, g_name[b].text); r = (worth(a) + worth(b)) * 1.5f; break;
    case GRIND: a = pickName(isGrindFam, -1, false); if (a < 0) return false; setStep(c.st[0], a, S_NAME); c.meters = gm[pickWeighted(gw, 4)]; r = worth(a); break;
    case MANUAL: a = nameOf(g_manDef[dice(4)], 0); if (a < 0) return false; setStep(c.st[0], a, S_NAME); c.meters = mm[pickWeighted(mw, 4)]; r = worth(a); break;
    case FLIP_GRIND: case GRIND_FLIP: {
        const bool in = type == FLIP_GRIND;
        a = pickName(isFlipFam, in ? stance : 0, false); b = pickName(isGrindFam, -1, false); if (a < 0 || b < 0) return false;
        c.n = 2; setStep(c.st[in ? 0 : 1], a, in ? S_TRICK : S_FAMILY); setStep(c.st[in ? 1 : 0], b, S_NAME);
        c.meters = gm[pickWeighted(gw, 4)]; if (c.meters > 5) c.meters = 5; r = (worth(a) + worth(b)) * 1.5f; break; }
    case FLIP_MANUAL: case MANUAL_FLIP: {
        const bool in = type == FLIP_MANUAL; static const int own[4] = { 0, 3, 0, 2 };          // regular and nollie roll regular, fakie and switch their own
        a = pickName(isFlipFam, in ? stance : 0, false); b = nameOf(g_manDef[dice(100) < 35 ? 1 : in ? own[stance] : 0], 0); if (a < 0 || b < 0) return false;
        c.n = 2; setStep(c.st[in ? 0 : 1], a, in ? S_TRICK : S_FAMILY); setStep(c.st[in ? 1 : 0], b, S_NAME);
        c.meters = mm[dice(100) < 60 ? 0 : 1]; r = (worth(a) + worth(b)) * 1.5f; break; }
    }
    if (c.n == 2) snprintf(c.text, sizeof(c.text), "%s + %s%s", c.st[0].text, c.st[1].text, c.st[1].how == S_FAMILY ? " OUT" : "");
    else if (!c.text[0]) snprintf(c.text, sizeof(c.text), "%s", c.st[0].text);
    r += (float)c.meters * 4.0f;
    if ((type == FLAT || type == LATE) && dice(100) < g_dropPct) { static const int dc[3] = { 50, 100, 200 }; c.dropCm = dc[dice(3)]; r += (float)c.dropCm / 100.0f * 20.0f; }
    c.reward = (int)(r * Rpg_Rate(RATE_REWARD) / 5.0f + 0.5f) * 5;
    if (c.reward < 5) c.reward = 5;
    c.active = true; c.t0 = GetTickCount64();
    return r <= 60.0f + 2.0f * (float)Skills_Level();                                               // not yet: too hard for his level
}
static void newChallenge() {
    static Challenge c;
    for (int guard = 0; guard < 40; guard++) if (draw(c, -1) && strcmp(c.text, g_ch.text)) {          // never the same one twice in a row
        g_ch = c;
        TwkLog("[challenges] new: %s | drop %d cm | %d m | $%d", c.text, c.dropCm, c.meters, c.reward);
        return;
    }
    g_nextAt = GetTickCount64() + 1000;
}
static void words(const Challenge& c, char* out, size_t cap) {
    char extra[40] = "";
    if (c.dropCm) snprintf(extra, sizeof(extra), " - drop %.1f m", (float)c.dropCm / 100.0f); else if (c.meters) snprintf(extra, sizeof(extra), " - %d m", c.meters);
    if (Rpg_On(ON_MONEY)) snprintf(out, cap, "%s%s - $%d", c.text, extra, c.reward + c.extra); else snprintf(out, cap, "%s%s", c.text, extra);
}
bool Challenges_Offer(const char* who, int taste, int more, bool shop, char* text, size_t cap) {
    if (!Rpg_On(ON_CHALLENGES) || !g_poolDone || !poolOk()) return false;
    static Challenge c;
    for (int guard = 0; guard < 80; guard++) if (draw(c, taste) && strcmp(c.text, g_ch.text)) {
        c.shop = shop; snprintf(c.who, sizeof(c.who), "%s", who);
        const long want = (long)(c.reward * more + 50) / 100, left = Goals_ExtraLeft(); c.extra = (int)(want < left ? want : left);
        g_offer = c; words(c, text, cap); return true;
    }
    return false;
}
void Challenges_Accept() {
    if (!g_offer.active) return;
    g_offer.extra = (int)Goals_ExtraMoney(g_offer.extra); g_offer.t0 = GetTickCount64();         // set aside now: what was promised is what he pays
    g_ch = g_offer; g_offer.active = false; TwkLog("[challenges] for %s: %s | drop %d cm | %d m | $%d + $%d", g_ch.who, g_ch.text, g_ch.dropCm, g_ch.meters, g_ch.reward, g_ch.extra);
}
bool Challenges_From(const char* who) { return g_ch.active && !strcmp(g_ch.who, who); }
static void complete() {
    const int crowd = Street_Crowd() && Rpg_On(ON_MONEY) ? (int)Goals_ExtraMoney(g_ch.reward / 10) : 0, all = g_ch.reward + g_ch.extra + crowd;
    Career_Earn(all); Vitals_Add(MORALE, 8.0f); Goals_Challenge(); Sponsors_Challenge();
    if (!Rpg_On(ON_MONEY)) Hud_Say("Challenge done"); else if (g_ch.who[0]) Hud_Say("%s pays you: +$%d", g_ch.who, all); else Hud_Say("Challenge done: +$%d", all);
    TwkLog("[challenges] done: %s (+$%d, of them %d extra and %d for the crowd)%s%s", g_ch.text, all, g_ch.extra, crowd, g_ch.who[0] ? " for " : "", g_ch.who);
    if (g_ch.shop) Sponsors_ShopDone();
    g_ch.active = false; g_nextAt = GetTickCount64() + 4000;
}

// ------------------------------------------------------------------ the readout: which names it printed since a moment
// The lines are counted by their words, not by their widget: when a new line pushes the others along, an old name moves but its count stays.
struct Seen { int id[MAX_SEEN]; int n; };
static void seenAdd(Seen& s, int id) { if (s.n < MAX_SEEN) s.id[s.n++] = id; }
static void seenDrop(Seen& s, int id) { for (int i = s.n - 1; i >= 0; i--) if (s.id[i] == id) { for (int k = i; k < s.n - 1; k++) s.id[k] = s.id[k + 1]; s.n--; return; } }
static bool seenHas(const Seen& s, const char* t) { for (int i = 0; i < s.n; i++) if (!strcmp(g_name[s.id[i]].text, t)) return true; return false; }
static Seen g_seen[3];                                  // by kind: flips, grinds, manuals
static char g_line[MAX_LINES][NAME_LEN]; static int g_nLine = 0;
static SitObjRef g_tdw; static uint64_t g_tdwNext = 0; static int g_tdwTries = 0;

static int readLines(char out[][NAME_LEN]) {
    int n = 0;
    __try {
        const uint8_t* panel = *(const uint8_t* const*)((const uint8_t*)g_tdw.obj + TDW_PANEL);
        if (!panel) return 0;
        void* const* slots = *(void* const* const*)(panel + PANEL_SLOTS); const int num = *(const int*)(panel + PANEL_SLOTS + 8);
        if (!slots || num < 1 || num > 64) return 0;
        for (int i = 0; i < num && n < MAX_LINES; i++) {
            const uint8_t* sl = (const uint8_t*)slots[i]; if (!sl) continue;
            const uint8_t* line = *(const uint8_t* const*)(sl + SLOT_CONTENT); if (!line) continue;
            const uint8_t* tb = *(const uint8_t* const*)(line + TDT_TEXT); if (!tb) continue;
            if (ftext(tb + TB_TEXT, out[n], NAME_LEN)) n++;
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) { }
    return n;
}
static int countIn(char l[][NAME_LEN], int n, const char* t) { int c = 0; for (int i = 0; i < n; i++) if (!strcmp(l[i], t)) c++; return c; }
static void readout(void* sk, uint64_t now) {
    if (!SitUI_Alive(&g_tdw)) {
        g_nLine = 0;
        if (now < g_tdwNext) return;
        g_tdwNext = now + (g_tdwTries < 3 ? 10000u : 120000u); g_tdwTries++;        // a walk over every object is not free: with the readout off, seldom
        void* w = SitUI_FindInstanceOf("TrickDisplayWidget", sk, nullptr);
        SitUI_Track(&g_tdw, w);
        TwkLog("[challenges] trick readout %s", w ? "found" : "not found (the names are worked out from the trick and the turn)");
        if (!w || !SitUI_Alive(&g_tdw)) return;
        g_tdwTries = 0;
    }
    static char cur[MAX_LINES][NAME_LEN];
    const int n = readLines(cur);
    for (int i = 0; i < n; i++) {
        if (countIn(cur, i, cur[i])) continue;                                   // each word group once
        const int more = countIn(cur, n, cur[i]) - countIn(g_line, g_nLine, cur[i]);
        if (more <= 0) continue;
        const int id = findText(cur[i]);
        TwkLog("[challenges] readout: %s%s", cur[i], id < 0 ? "   (not a name of the game's list)" : "");
        if (id >= 0) seenAdd(g_seen[g_name[id].kind], id);
    }
    if (n >= g_nLine) for (int i = 0; i < g_nLine; i++) {                        // a line rewritten in place takes its old name back (a faded one does not)
        if (countIn(g_line, i, g_line[i]) || countIn(cur, n, g_line[i]) >= countIn(g_line, g_nLine, g_line[i])) continue;
        const int id = findText(g_line[i]);
        if (id >= 0) seenDrop(g_seen[g_name[id].kind], id);
    }
    memcpy(g_line, cur, sizeof(g_line)); g_nLine = n;
}

// ------------------------------------------------------------------ watching the skater (all reads)
struct Elem {                                           // a jump, a grind or a manual
    int id, link, kind; uint64_t t0, landAt;            // link: the element it came straight out of, 0 = none
    bool pend;                                          // over, waiting to see that it was clean
    int def, pop; float yaw, drop, meters, secs; bool goofy;  // pop: the trick a late flip was done on top of (-1 = no late flip)
    Seen seen;
};
struct Watch {
    void* sk; int prev, late0, ids; bool haveYaw, inMan; float lastYaw, z0;
    uint64_t landedAt, manEnd; int lastFlip, lastMan;   // the last landing, the last manual: when, and which element
};
static Watch g_w; static Elem g_e[3];                   // the running or waiting element of each kind
static Elem g_past[16]; static int g_nPast = 0;         // the clean ones, a ring

static bool yawOf(void* sk, float* yaw) {
    float q[4];
    if (!TwkCompQuat(twkP(sk, ACTOR_ROOT), q)) return false;
    *yaw = atan2f(2.0f * (q[3] * q[2] + q[0] * q[1]), 1.0f - 2.0f * (q[1] * q[1] + q[2] * q[2])) * 57.2957795f;
    return true;
}
// The body's turn as the game's rotation type. Yaw grows clockwise seen from above. A regular rider's chest is on the right of the way he
// rolls in regular and nollie, on the left in fakie and switch; frontside brings the chest to the front. Goofy mirrors it.
static int rotOf(float yaw, int stance, bool goofy) {
    int h = (int)(fabsf(yaw) / 180.0f + 0.5f); if (h <= 0) return 0; if (h > 6) h = 6;
    bool fs = (stance == 0 || stance == 2) ? yaw < 0.0f : yaw > 0.0f;
    if (goofy) fs = !fs;
    return (fs ? 0 : 6) + h;
}
static int ownName(const Elem& e) { return e.def < 0 ? -1 : nameOf(e.def, e.kind == K_FLIP ? rotOf(e.yaw, g_def[e.def].stance, e.goofy) : 0); }
static const char* baseText(int def) { const int i = def >= 0 ? nameOf(def, 0) : -1; return i >= 0 ? g_name[i].text : "-"; }
static bool stepOk(const Step& s, const Elem& e) {
    if (s.kind != e.kind || e.def < 0 || e.t0 < g_ch.t0) return false;
    if (e.kind == K_FLIP) {
        const bool late = isLateFam(g_def[e.def].fam);
        if (late != isLateFam(s.fam)) return false;                              // a late flip on top makes it another trick
        if (s.base[0] && strcmp(baseText(e.pop), s.base)) return false;
        if (s.how == S_FAMILY) return g_def[e.def].fam == s.fam;
        if (s.how == S_TRICK) return !strcmp(baseText(e.def), s.text);
    }
    if (e.seen.n) return seenHas(e.seen, s.text);
    const int own = ownName(e);
    return own >= 0 && !strcmp(g_name[own].text, s.text);
}
static bool extrasOk(const Elem& e) {                   // the drop, the length: on the element they belong to
    if (e.kind == K_FLIP) { if (!g_ch.dropCm || e.drop >= (float)g_ch.dropCm) return true; TwkLog("[challenges] right trick, drop %.0f of %d cm", e.drop, g_ch.dropCm); return false; }
    if (!g_ch.meters || e.meters >= (float)g_ch.meters) return true;
    TwkLog("[challenges] right one, %.1f of %d m", e.meters, g_ch.meters); return false;
}
static void judge() {
    if (!g_ch.active || !Rpg_On(ON_CHALLENGES)) return;
    const int from = g_nPast > 16 ? g_nPast - 16 : 0;
    const Elem& last = g_past[(g_nPast - 1) & 15];
    if (g_ch.n == 1) { if (stepOk(g_ch.st[0], last) && extrasOk(last)) complete(); return; }
    for (int i = from; i < g_nPast; i++) for (int k = from; k < g_nPast; k++) {                  // the two halves may settle in either order
        const Elem& a = g_past[i & 15]; const Elem& b = g_past[k & 15];
        if (b.link != a.id || !a.id || (a.id != last.id && b.id != last.id)) continue;
        if (stepOk(g_ch.st[0], a) && stepOk(g_ch.st[1], b) && extrasOk(a) && extrasOk(b)) { complete(); return; }
    }
}
// What was landed goes to the trick book, the lines and the goals: by the name on the screen, or the one worked out here when there is none.
static bool flipIn(int link) {                          // was that element a real flip?
    for (int i = g_nPast > 16 ? g_nPast - 16 : 0; i < g_nPast; i++) { const Elem& e = g_past[i & 15]; if (e.id == link) return e.kind == K_FLIP && e.def >= 0 && isFlipFam(g_def[e.def].fam); }
    return false;
}
static void tell(const Elem& e) {
    const int id = e.seen.n ? e.seen.id[e.seen.n - 1] : ownName(e);
    if (id < 0 || !g_def[g_name[id].def].fam) return;                                            // no trick, or a low-pop attempt
    if ((e.kind == K_MANUAL && e.meters < 2.0f) || (e.kind == K_GRIND && e.meters < 0.5f)) return;                 // touched, not held
    const Name& n = g_name[id]; const Def& d = g_def[n.def]; Trick t = {};
    t.name = n.text; t.kind = e.kind; t.stance = d.kind == K_MANUAL ? (d.fam == 55 ? 3 : d.fam == 56 ? 1 : 0) : d.kind == K_FLIP ? d.stance : 0; t.halves = rotHalves(n.rot);
    for (int i = 0; i < g_nName && !t.listed; i++) t.listed = g_name[i].ask && !strcmp(g_name[i].text, n.text);
    t.combo = e.link && (e.kind == K_FLIP ? isFlipFam(d.fam) : flipIn(e.link));
    t.drop = e.drop; t.meters = e.meters; t.secs = e.secs;
    t.worth = worth(id) + (e.drop > 100.0f && e.kind == K_FLIP ? upTo(e.drop * 0.08f, 30.0f) : 0.0f) + upTo(e.meters, 10.0f) * 2.0f;
    t.signature = Book_Landed(t); Lines_Landed(t); Goals_Landed(t); Crew_Landed(t);
}
static void settle(int kind) {
    Elem& e = g_e[kind]; e.pend = false; e.seen = g_seen[kind];
    const int own = ownName(e); const char* rd = e.seen.n ? g_name[e.seen.id[e.seen.n - 1]].text : "-";
    static const char* const kw[3] = { "jump", "grind", "manual" };
    TwkLog("[challenges] %s #%d%s: %s%s%s, body %+.0f deg%s, drop %.0f cm, %.1f m -> %s | readout: %s", kw[kind], e.id, e.link ? " (joined)" : "", e.def >= 0 ? g_def[e.def].asset : "no trick",
           e.pop >= 0 ? " on top of " : "", e.pop >= 0 ? g_def[e.pop].asset : "", e.yaw, e.goofy ? " goofy" : "", e.drop, e.meters, own >= 0 ? g_name[own].text : "-", rd);
    g_past[g_nPast++ & 15] = e;
    tell(e);
    judge();
}
static bool settled(const Elem& e, uint64_t now, bool leaving) {
    if (leaving) return true;                           // popped again or went into a grind: nobody does that in the middle of a bail
    if (!e.landAt) return false;
    const uint64_t t = now - e.landAt;
    return t >= kLandHoldMs && (g_seen[e.kind].n > 0 || !SitUI_Alive(&g_tdw) || t >= kReadoutMs);
}
static Elem& begin(int kind, int link, uint64_t now) {
    Elem& e = g_e[kind]; memset(&e, 0, sizeof(e));
    e.id = ++g_w.ids; e.link = link; e.kind = kind; e.t0 = now; e.def = e.pop = -1; g_seen[kind].n = 0;
    return e;
}
static void watch(const Skater& s) {
    const uint64_t now = s.now; const int m = s.mode; void* bd = twkP(s.sk, SK_BOARD);
    Watch& w = g_w;
    if (s.sk != w.sk) { memset(&w, 0, sizeof(w)); w.sk = s.sk; w.prev = m; w.late0 = -1; memset(g_e, 0, sizeof(g_e)); g_nPast = 0; g_tdwNext = 0; g_tdwTries = 0; for (int k = 0; k < 3; k++) g_seen[k].n = 0; }
    readout(s.sk, now);
    const bool ride = m == 1 || m == 2, off = (!ride && m != 3) || s.moved;      // off: bailing, on foot, or put back at a marker
    const bool toAir = m == 3 && w.prev != 3, toGrind = m == 2 && w.prev != 2;

    if (s.moved) for (int k = 0; k < 3; k++) if (g_e[k].pend && g_e[k].landAt && now - g_e[k].landAt >= kLandHoldMs) settle(k);        // it was clean already
    if (off) { memset(g_e, 0, sizeof(g_e)); w.inMan = false; w.manEnd = w.landedAt = 0; }
    if (w.inMan && s.hold != HOLD_MANUAL) { Elem& e = g_e[K_MANUAL]; w.inMan = false; w.manEnd = now; w.lastMan = e.id; e.pend = true; e.landAt = m == 1 ? now : 0; }
    // what ended is judged before the next one of its kind starts; the clock of a grind or a manual left in the air starts on the landing
    for (int k = 0; k < 3; k++) {
        Elem& e = g_e[k]; if (!e.pend) continue;
        if (!e.landAt && ride && w.prev == 3) e.landAt = now;
        if (settled(e, now, e.landAt && (toAir || (toGrind && k != K_FLIP)))) settle(k);
    }

    if (m == 3) {
        if (toAir) {
            const bool fromMan = w.prev == 1 && w.lastMan && now - w.manEnd <= kOutOfManualMs;
            begin(K_FLIP, w.prev == 2 ? g_e[K_GRIND].id : fromMan ? w.lastMan : 0, now).goofy = s.goofy;
            w.haveYaw = false; w.z0 = s.z; w.late0 = defOf(twkP(s.sk, SK_TRICK));
        }
        Elem& e = g_e[K_FLIP]; float yaw;
        if (yawOf(s.sk, &yaw)) {
            if (w.haveYaw) { float d = yaw - w.lastYaw; while (d > 180.0f) d -= 360.0f; while (d < -180.0f) d += 360.0f; if (fabsf(d) < 120.0f) e.yaw += d; }
            w.lastYaw = yaw; w.haveYaw = true;
        }
        const int pop = defOf(twkP(bd, BD_TRICK)), last = defOf(twkP(s.sk, SK_TRICK));
        const bool late = e.def >= 0 && isLateFam(g_def[e.def].fam);
        if (pop >= 0 && !late) e.def = pop;
        if (last >= 0 && last != w.late0 && last != e.def && isLateFam(g_def[last].fam)) { if (!late) e.pop = e.def; e.def = last; }   // a late flip never reaches the board's field
    } else if (w.prev == 3 && ride) {
        Elem& e = g_e[K_FLIP];
        if (e.id) { e.pend = true; e.landAt = now; e.drop = s.havePos ? w.z0 - s.z : 0.0f; w.landedAt = now; w.lastFlip = e.id; }
    }

    if (m == 2) {
        if (toGrind) begin(K_GRIND, w.prev == 3 ? g_e[K_FLIP].id : 0, now); else { g_e[K_GRIND].meters += s.step / 100.0f; g_e[K_GRIND].secs += s.dt; }
        const int g = defOf(twkP(s.sk, SK_GRIND_SET)); if (g >= 0) g_e[K_GRIND].def = g;
    } else if (w.prev == 2 && !off) { g_e[K_GRIND].pend = true; g_e[K_GRIND].landAt = m == 1 ? now : 0; }

    if (s.hold == HOLD_MANUAL) {
        if (!w.inMan) {
            if (g_e[K_MANUAL].pend) settle(K_MANUAL);
            begin(K_MANUAL, w.landedAt && now - w.landedAt <= kIntoManualMs ? w.lastFlip : 0, now); w.inMan = true;
        } else if (s.boardUp) { g_e[K_MANUAL].meters += s.step / 100.0f; g_e[K_MANUAL].secs += s.dt; }
        if (s.boardUp) g_e[K_MANUAL].def = g_manDef[s.nose ? 1 : s.stance == STANCE_SWITCH ? 2 : s.stance == STANCE_FAKIE ? 3 : 0];
    }
    w.prev = m;
}

// ------------------------------------------------------------------ the tick, the screen, the settings
void Challenges_Tick(const Skater& s) {
    const bool ask = Rpg_On(ON_CHALLENGES);
    if (!s.sk || !(ask || Rpg_On(ON_SKILLS) || Rpg_On(ON_LINES) || Rpg_On(ON_GOALS))) return;
    static void* on = nullptr;
    if (s.sk != on) { on = s.sk; if (!poolOk()) { g_poolDone = false; g_poolTries = 0; } }           // another map: look again
    buildPool(s.now);
    if (!g_poolDone || !poolOk()) return;
    if (g_askNew) { g_askNew = 0; g_ch.active = false; g_nextAt = 0; }
    if (ask && !g_ch.active && s.now >= g_nextAt) newChallenge();
    watch(s);
}
bool Challenges_Judging() { return g_e[K_FLIP].pend || g_e[K_GRIND].pend || g_e[K_MANUAL].pend; }
void Challenges_Hud() {
    if (!Rpg_On(ON_CHALLENGES) || !g_ch.active) return;
    char t[3 * NAME_LEN]; words(g_ch, t, sizeof(t));
    if (g_ch.who[0]) Hud_Top("%s: %s", g_ch.who, t); else Hud_Top("Challenge: %s", t);
}
void Challenges_Read(const char* b)  { g_dropPct = TwkIniIntQuiet(b, "ChallengeDrop", 25); if (g_dropPct < 0) g_dropPct = 0; if (g_dropPct > 100) g_dropPct = 100; }
void Challenges_Write(RpgIni& o)     { o.Int("ChallengeDrop", g_dropPct, "of the flip challenges, the percent that ask for a drop (not a rate: 25 as designed)"); }
void Challenges_Menu(const OmpMenuApi* api) {
    if (!Rpg_On(ON_CHALLENGES)) return;
    if (api->Button("New challenge")) g_askNew = 1;
    api->SameLine(); api->TextDisabled("(another trick instead of the one on the screen)");
}
