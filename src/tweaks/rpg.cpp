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
// SessionRPG -- the core. See rpg.h.
#define _CRT_SECURE_NO_WARNINGS
#include "tweaks_common.h"
#include "ui/menu_ext.h"
#include "rpg.h"
#include "adv_settings.h"
#include "book.h"
#include "career.h"
#include "catch_tweaks.h"        // CatchTweaks_Skater -- the local skater, or null unless he is alive
#include "challenges.h"
#include "crew.h"
#include "foot_place.h"          // FootPlace_AnimInstance -- stance and manuals
#include "game.h"
#include "goals.h"
#include "grind_pop.h"           // GrindPop_LastJumpMs -- every pop of the local skater
#include "hud.h"
#include "injury.h"
#include "items.h"
#include "lines.h"
#include "sit.h"
#include "skills.h"
#include "sponsors.h"
#include "street.h"
#include "vitals.h"
#include <cstdarg>

// ------------------------------------------------------------------ settings
struct Switch { const char* key; const char* label; const char* note; int on; };
static Switch g_sw[NUM_SWITCHES] = {
    { "Skills",      "Skills",              "XP, levels, skill points and perks", 1 },
    { "Injuries",    "Fatigue & injuries",  "tiredness, injuries, and the falls they cause", 1 },
    { "Vitals",      "Vitals",              "thirst, energy, adrenaline, fear and morale", 1 },
    { "Items",       "Items",               "the shop and what you carry", 1 },
    { "Career",      "Money",               "earned by skating and by challenges; the filmer charges for the replay editor", 1 },
    { "Challenges",  "Challenges",          "one trick to land at a time, paid in money", 1 },
    { "Lines",       "Lines",               "different tricks in a row: more XP, and money at the end", 1 },
    { "DailyGoals",  "Daily goals",         "three for every two hours of play", 1 },
    { "Street",      "People on the street", "up to three now and then: one to talk to (R2), the others watch, for 10% more XP and money", 1 },
    { "Crew",        "Crew & sponsors",     "people to sign, edits, rivals, sponsors and the skate shops' challenges", 1 },
    { "AdvProfiles", "Slots",               "nine sets of the game's advanced settings, on the numpad", 1 },
    { "ItemSounds",  "Sounds",              "the items, and a hit on the head", 1 },
    { "HudAll",      "HUD: every value",    "off: only what matters at the moment. Numpad 0 hides and shows the whole HUD", 0 },
    { "HudCompact",  "HUD: compact",        "several values on one line", 0 },
};
static const char* const kDiff[3] = { "Casual", "Normal", "Hardcore" };
struct Rate { const char* key; const char* note; float by[3]; int pct; };                    // casual, normal, hardcore; the player's own percentage
static Rate g_rate[NUM_RATES] = {
    { "RateFatigue",  "fatigue gained",                                      { 0.70f, 1.0f, 1.20f }, 100 },
    { "RateRecovery", "fatigue recovered",                                   { 1.20f, 1.0f, 0.90f }, 100 },
    { "RateInjuries", "the chance of an injury in a fall",                   { 0.50f, 1.0f, 1.50f }, 100 },
    { "RateHealTime", "how long an injury lasts",                            { 0.70f, 1.0f, 1.40f }, 100 },
    { "RateFalls",    "falls from tiredness, injuries and lack of practice", { 0.50f, 1.0f, 1.40f }, 100 },
    { "RateXp",       "XP",                                                  { 1.40f, 1.0f, 0.75f }, 100 },
    { "RateMoney",    "the money that comes with XP",                        { 1.20f, 1.0f, 0.80f }, 100 },
    { "RateFilmer",   "the filmer's fee",                                    { 0.50f, 1.0f, 2.00f }, 100 },
    { "RateReward",   "what a challenge pays",                               { 1.00f, 1.0f, 1.00f }, 100 },
};
static int g_diff = 1;
bool  Rpg_On(int what)   { return g_sw[what].on != 0; }
float Rpg_Rate(int what) { return g_rate[what].by[g_diff] * (float)g_rate[what].pct * 0.01f; }

static char g_path[MAX_PATH], g_text[65536], g_last[65536];
static volatile LONG g_dirty = 0; static volatile LONGLONG g_dirtyAt = 0; static uint64_t g_savedAt = 0;
void Rpg_MarkDirty() { InterlockedExchange64(&g_dirtyAt, (LONGLONG)GetTickCount64()); InterlockedExchange(&g_dirty, 1); }

void RpgIni::Line(const char* fmt, ...) {
    if (n + 2 >= cap) return;
    va_list ap; va_start(ap, fmt); const int k = vsnprintf(b + n, cap - n - 1, fmt, ap); va_end(ap);
    if (k < 0) { b[n] = 0; return; }
    n += (size_t)k < cap - n - 1 ? (size_t)k : cap - n - 2;
    b[n++] = '\n'; b[n] = 0;
}
void RpgIni::Int(const char* key, long value, const char* note) { if (note) Line("%s=%ld   ; %s", key, value, note); else Line("%s=%ld", key, value); }
void RpgIni::Str(const char* key, const char* value) { Line("%s=%s", key, value); }

static void save() {
    if (!g_path[0]) return;
    g_dirty = 0; g_savedAt = GetTickCount64();
    RpgIni o = { g_text, sizeof(g_text), 0 }; g_text[0] = 0;
    o.Line("; SESSION RPG -- settings and progress. Everything here can be changed in the F1 window while you play, except the lines that say");
    o.Line("; otherwise. Edit it with the game closed: the game writes it again every minute. SessionRPG.bak is the file as it was at the last start.");
    o.Line("\n[Difficulty]"); o.Int("Difficulty", g_diff, "0 casual, 1 normal, 2 hardcore");
    o.Line("\n[Parts, 1 = on]"); for (const Switch& s : g_sw) o.Int(s.key, s.on, s.note);
    o.Line("\n[Fine tuning, only here: percent of what the difficulty says, 100 = as designed]"); for (const Rate& r : g_rate) o.Int(r.key, r.pct, r.note);
    Challenges_Write(o);
    o.Line("\n[Progress]"); Skills_Write(o); Career_Write(o); Vitals_Write(o); Items_Write(o); Goals_Write(o); Crew_Write(o); Sponsors_Write(o); Book_Write(o);
    o.Line("\n[Keys, only here: Windows key numbers, 0 = none]"); Items_WriteKeys(o); Hud_Write(o); Street_Write(o);
    o.Line("\n[Advanced settings slots]"); Adv_Write(o);
    o.Line("\nComplete=1   ; the end of the file: without this line it counts as damaged");
    if (!strcmp(g_text, g_last)) return;
    char tmp[MAX_PATH + 8]; snprintf(tmp, sizeof(tmp), "%s.tmp", g_path);
    FILE* f = fopen(tmp, "w"); bool ok = f != nullptr;                            // a new file, then a rename: a crash in the middle loses nothing
    if (f) { ok = fwrite(g_text, 1, o.n, f) == o.n; ok = fclose(f) == 0 && ok; }
    ok = ok && MoveFileExA(tmp, g_path, MOVEFILE_REPLACE_EXISTING);
    static bool said = false;
    if (ok) memcpy(g_last, g_text, sizeof(g_last)); else if (!said) { said = true; TwkLog("[rpg] SessionRPG.ini could not be written (error %lu)", GetLastError()); }
}
static bool slurp(const char* path) {
    FILE* f = fopen(path, "r");
    if (!f) return false;
    const size_t n = fread(g_text, 1, sizeof(g_text) - 1, f); g_text[n] = 0; fclose(f);
    return TwkIniIntQuiet(g_text, "Complete", 0) == 1;
}
void Rpg_Load(const char* dir, const char* tweaksIni) {
    char bak[MAX_PATH];
    snprintf(g_path, sizeof(g_path), "%sSessionRPG.ini", dir); snprintf(bak, sizeof(bak), "%sSessionRPG.bak", dir);
    const char* from = "SessionRPG.ini"; const char* t = g_text;
    if (slurp(g_path)) CopyFileA(g_path, bak, FALSE);
    else if (g_text[0] && slurp(bak)) from = "SessionRPG.bak (SessionRPG.ini was damaged)";
    else { t = tweaksIni; from = "SessionTweaks.ini (there is no SessionRPG.ini yet)"; Rpg_MarkDirty(); }
    const int oldXp = TwkIniIntQuiet(t, "SkillXpPct", 100);                      // what an older build called a preset, seen in the number it set
    g_diff = TwkIniIntQuiet(t, "Difficulty", oldXp > 130 ? 0 : oldXp < 80 ? 2 : 1); if (g_diff < 0 || g_diff > 2) g_diff = 1;
    for (Switch& s : g_sw) s.on = TwkIniIntQuiet(t, s.key, s.on) != 0;
    if (t == tweaksIni) g_sw[HUD_ALL].on = TwkIniIntQuiet(t, "StatusPanel", 1) > 1;
    for (Rate& r : g_rate) { r.pct = TwkIniIntQuiet(t, r.key, 100); if (r.pct < 0) r.pct = 0; if (r.pct > 1000) r.pct = 1000; }
    Skills_Read(t); Career_Read(t); Vitals_Read(t); Items_Read(t); Hud_Read(t); Adv_Read(t); Challenges_Read(t); Goals_Read(t); Crew_Read(t); Sponsors_Read(t); Street_Read(t); Book_Read(t);
    TwkLog("[rpg] settings and progress from %s: %s, level %d, $%ld", from, kDiff[g_diff], Skills_Level(), Career_Money());
}

// ------------------------------------------------------------------ the skater
enum { SK_BOARD = 0x568, SK_IS_FALLING = 0x614, SK_CAN_BAIL = 0x649, SK_FLAGS = 0x710 /* bit 0x02 = _isRagDoll */,
       BD_MOVE = 0x298, BM_MODE = 0x534, ACTOR_ROOT = 0x130, ROOT_X = 0x1d0, ROOT_Y = 0x1d4, ROOT_Z = 0x1d8,
       AN_GOOFY = 0x304, AN_STANCE = 0x305, AN_MANUAL = 0x32e, AN_NOSE = 0x32f, AN_RATIO = 0x330 };
static Skater S;
struct Sample { uint64_t t; float x, y, v; };
static struct {                                      // what it takes to know what has just begun and ended
    Sample ring[64]; int head;                       // a sample every 16 ms at most: a second of the way
    uint64_t pop, airAt, levelAt, downAt; float top; // the last pop seen; since when he is in the air, the board is level; last in a ragdoll; the highest point
} W;
const Skater& Rpg_Skater() { return S; }

static void speeds() {                               // from where he was: 0.2 s back smooths out the jitter of a frame
    Sample& last = W.ring[W.head & 63];
    if (S.now - last.t >= 16) {
        Sample& s = W.ring[++W.head & 63]; s.t = S.now; s.x = S.x; s.y = S.y; s.v = 0.0f;
        const Sample* best = nullptr; uint64_t off = 1000;
        for (const Sample& p : W.ring) {
            const uint64_t age = S.now - p.t, d = age > 200 ? age - 200 : 200 - age;
            if (p.t && age >= 100 && age <= 350 && d < off) { off = d; best = &p; }
        }
        if (best) s.v = sqrtf((S.x - best->x) * (S.x - best->x) + (S.y - best->y) * (S.y - best->y)) * 1000.0f / (float)(S.now - best->t);
    }
    S.speed = W.ring[W.head & 63].v; S.carried = 0.0f;
    for (const Sample& p : W.ring) if (p.t && S.now - p.t < 600 && p.v > S.carried) S.carried = p.v;
}
static bool look(void* sk, uint64_t now, float dt) {
    if (!sk) return false;
    void* bd = twkP(sk, SK_BOARD); void* mv = bd ? twkP(bd, BD_MOVE) : nullptr;
    const int mode = mv ? twkB(mv, BM_MODE) : -1, flags = twkB(sk, SK_FLAGS);
    if (mode < 0 || flags < 0) return false;
    const bool fresh = sk != S.sk;
    if (fresh) { memset(&S, 0, sizeof(S)); memset(&W, 0, sizeof(W)); W.pop = GrindPop_LastJumpMs(); }
    const Skater was = S;
    S.sk = sk; S.now = now; S.dt = dt; S.mode = mode;
    S.onFoot = mode == 4 || mode == 5; S.seated = Sit_IsSeated(); S.ragdoll = (flags & 2) != 0; S.canBail = twkB(sk, SK_CAN_BAIL) > 0;
    S.fell = !fresh && S.ragdoll && !was.ragdoll && now - W.downAt > 1000;       // a ragdoll that flickers is one fall
    if (S.ragdoll) W.downAt = now;
    void* an = FootPlace_AnimInstance();
    const int st = an ? twkB(an, AN_STANCE) : 0; S.stance = st >= STANCE_REGULAR && st <= STANCE_SWITCH ? st : STANCE_NONE;
    S.goofy = an && twkB(an, AN_GOOFY) == 1;
    const uint64_t pop = GrindPop_LastJumpMs(); S.popped = pop != W.pop; W.pop = pop;
    if (S.popped) S.popStance = was.mode == 2 || !S.stance ? STANCE_REGULAR : S.stance;

    void* root = twkP(sk, ACTOR_ROOT);
    const float x = root ? twkF(root, ROOT_X) : -999999.0f, y = root ? twkF(root, ROOT_Y) : -999999.0f, z = root ? twkF(root, ROOT_Z) : -999999.0f;
    S.havePos = x > -900000.0f && y > -900000.0f && z > -900000.0f; S.step = 0.0f; S.moved = false;
    if (S.havePos) {
        if (was.havePos) S.step = sqrtf((x - S.x) * (x - S.x) + (y - S.y) * (y - S.y) + (z - S.z) * (z - S.z));
        if (S.step > 150.0f + 3000.0f * dt) { S.moved = true; S.step = 0.0f; memset(W.ring, 0, sizeof(W.ring)); W.airAt = now; W.top = z; }      // not speed, nor a drop
        S.x = x; S.y = y; S.z = z; speeds();
    }

    // In the air: the board's mode says it, and on foot the animation's IsFalling does.
    S.air = mode == 3 || (S.onFoot && twkB(sk, SK_IS_FALLING) == 1); S.landed = false;
    if (S.air) {
        if (!was.air) { W.airAt = now; W.top = S.z; if (now - W.pop > 400) S.popStance = STANCE_NONE; }          // rolled off something: no trick, no stance
        if (S.z > W.top) W.top = S.z;
    }
    else if (was.air) {
        S.aloft = (float)(now - W.airAt) * 0.001f; S.drop = S.havePos ? W.top - S.z : 0.0f;
        S.landed = !S.ragdoll && mode != 8 && mode != 2 && S.aloft >= 0.25f;
    }

    // Held in a grind or a manual. The two manual flags outlive some landings by seconds: the ratio says whether the board is really up. It may dip
    // level for a moment without ending the manual.
    int hold = mode == 2 ? HOLD_GRIND : HOLD_NONE; S.boardUp = false;
    if (mode == 1 && an) {
        const bool nose = twkB(an, AN_NOSE) == 1, set = nose || twkB(an, AN_MANUAL) == 1;
        const float r = fabsf(twkF(an, AN_RATIO)); const bool level = !set || r < 0.1f || r > 100.0f;
        if (!level) W.levelAt = 0; else if (!W.levelAt) W.levelAt = now;
        if ((!level && r > 0.2f) || (was.hold == HOLD_MANUAL && (!level || now - W.levelAt < 150))) hold = HOLD_MANUAL;
        S.boardUp = hold && !level; if (S.boardUp) S.nose = nose;
    }
    if (hold != S.hold) {
        S.hold = hold; S.holdSecs = 0.0f;
        S.holdStance = was.mode == 3 ? S.popStance : S.stance == STANCE_FAKIE || S.stance == STANCE_SWITCH ? S.stance : STANCE_REGULAR;
    } else if (hold) {
        S.holdSecs += dt;                            // a manual landed in: the stance he rolls in is only known a moment after touching down
        if (hold == HOLD_MANUAL && S.holdSecs < 0.35f) S.holdStance = S.stance == STANCE_FAKIE || S.stance == STANCE_SWITCH ? S.stance : STANCE_REGULAR;
    }
    return true;
}

// ------------------------------------------------------------------ falls: the game's own Bail, for every fall the mod causes
static const char* SIG_BAIL =   // ASkaterCharacterBase::Bail -- (this, FString*, byte, byte); the signature run_out uses
    "48 89 5C 24 10 48 89 6C 24 18 48 89 74 24 20 57 48 83 EC 70 80 B9 49 06 00 00 00 41 0F B6 F9 41 0F B6 F0";
typedef void (*BailFn)(void* skater, void* reasonFString, bool a, bool bRagdoll);
static BailFn g_bail = nullptr; static uint64_t g_fallAt = 0; static int g_falls = 0, g_mine = 0;
void Rpg_Install() {                                 // run_out may hook Bail after this: calling the address then goes through it, and a stumble may become a run-out
    g_bail = (BailFn)TwkScanExe(SIG_BAIL);
    TwkLog("[rpg] Bail %s", g_bail ? "found" : "NOT FOUND: the mod causes no falls (game updated?)");
}
bool Rpg_MayFall() { return g_bail && S.sk && S.canBail && !S.ragdoll && S.mode != 8 && S.now - g_fallAt >= 10000; }
void Rpg_Fall(const char* why) {
    if (!Rpg_MayFall()) return;
    static wchar_t text[] = L"SessionRPG"; static struct { wchar_t* d; int n, max; } reason = { text, 11, 11 };
    g_fallAt = S.now; g_mine++;
    TwkLog("[rpg] he falls: %s", why);
    g_bail(S.sk, &reason, true, true);
}

// ------------------------------------------------------------------ keys, chance, sounds
// The state of a key is read from Windows, which also shows what is typed in the multiplayer chat and in the F1 window. A press counts only once the
// game itself has been handed a key at that moment (catch_tweaks sits on UPlayerInput::InputKey). If that hook never says a word, every press counts.
struct Key { unsigned tick; bool down, hit; uint64_t at; };
static Key g_key[256]; static unsigned g_tick = 1; static bool g_focus = false; static volatile LONGLONG g_keyAt = 0;
void Rpg_NoteKey() { g_keyAt = (LONGLONG)GetTickCount64(); }
static const Key& key(int vk) {
    Key& k = g_key[vk & 255];
    if (k.tick == g_tick) return k;
    k.tick = g_tick;
    const bool down = g_focus && vk > 0 && vk < 256 && (GetAsyncKeyState(vk) & 0x8000) != 0;
    if (down && !k.down) k.at = S.now;
    k.down = down; k.hit = false;
    if (k.at) {
        const uint64_t given = (uint64_t)g_keyAt;
        if (!given || given + 100 >= k.at) { k.hit = true; k.at = 0; } else if (S.now - k.at > 250) k.at = 0;
    }
    return k;
}
bool Rpg_KeyHit(int vk)  { return key(vk).hit; }
bool Rpg_KeyDown(int vk) { return key(vk).down; }
float Rpg_Rand() {
    static uint32_t r = 0;
    if (!r) r = (uint32_t)GetTickCount64() * 2654435761u | 1u;
    r ^= r << 13; r ^= r >> 17; r ^= r << 5;
    return (float)(r >> 8) / 16777216.0f;
}
void Rpg_Sound(const unsigned char* name) {          // a file in Mods\SessionTweaks\sounds: without the file, silence. Not on the game's volume sliders
    typedef BOOL (WINAPI* PlayFn)(LPCWSTR, HMODULE, DWORD);
    static PlayFn play = nullptr; static bool tried = false; static wchar_t dir[MAX_PATH] = L"";
    if (!name || !Rpg_On(ON_SOUNDS)) return;
    if (!tried) {                                    // winmm's PlaySoundW, found at run time, and the folder above this DLL's own
        tried = true; HMODULE m = LoadLibraryA("winmm.dll"), me = nullptr;
        if (m) play = (PlayFn)GetProcAddress(m, "PlaySoundW");
        if (!play) TwkLog("[rpg] no PlaySoundW: no sounds");
        GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, (LPCWSTR)&Rpg_Sound, &me);
        GetModuleFileNameW(me, dir, MAX_PATH); dir[MAX_PATH - 1] = 0;
        for (int up = 0; up < 2; up++) if (wchar_t* c = wcsrchr(dir, L'\\')) *c = 0;       // ...\SessionTweaks\dlls\main.dll
    }
    if (!play || !dir[0]) return;
    wchar_t path[MAX_PATH + 40]; swprintf(path, MAX_PATH + 40, L"%ls\\sounds\\%hs", dir, (const char*)name);
    if (GetFileAttributesW(path) == INVALID_FILE_ATTRIBUTES) return;
    play(path, nullptr, 0x00020000 /*SND_FILENAME*/ | 0x0001 /*SND_ASYNC*/ | 0x0002 /*SND_NODEFAULT*/);
}

// ------------------------------------------------------------------ the tick
struct Part { const char* name; void (*tick)(const Skater&); int faults; };
static Part g_part[] = {                             // in this order: the game, who is around, what the items do, how he feels, what it costs him, what he learns; then it is applied and shown
    { "game", Game_Tick, 0 }, { "street", Street_Tick, 0 },
    { "items", Items_Tick, 0 }, { "vitals", Vitals_Tick, 0 }, { "injury", Injury_Tick, 0 }, { "skills", Skills_Tick, 0 }, { "challenges", Challenges_Tick, 0 },
    { "lines", Lines_Tick, 0 }, { "goals", Goals_Tick, 0 }, { "crew", Crew_Tick, 0 }, { "sponsors", Sponsors_Tick, 0 }, { "money", Career_Tick, 0 },
    { "settings", Adv_Tick, 0 }, { "hud", Hud_Tick, 0 },
};
static void run(Part& p) {
    if (p.faults >= 3) return;
    __try { p.tick(S); }
    __except (EXCEPTION_EXECUTE_HANDLER) { p.faults++; TwkLog("[rpg] a fault in %s (%d)%s", p.name, p.faults, p.faults >= 3 ? ": off until the game is started again" : ""); }
}
static volatile float g_pop = 1.0f, g_flip = 1.0f;   // what the hooks read
float Rpg_PopFactor()  { return g_pop; }
float Rpg_FlipFactor() { return g_flip; }

static struct { float secs, fat, inj, vit[NUM_VITALS]; float xp; long money; int falls, mine, pops; } D;      // five minutes of play in one line of the log
static void diary() {
    if (!S.sk) return;
    if (D.secs <= 0.0f) { D.xp = Skills_Xp(); D.money = Career_Money(); D.falls = g_falls; D.mine = g_mine; }
    D.secs += S.dt; D.fat += Injury_Fatigue() * S.dt; D.inj += (float)Injury_Count() * S.dt; D.pops += S.popped;
    for (int i = 0; i < NUM_VITALS; i++) D.vit[i] += Vitals_Get(i) * S.dt;
    if (D.secs < 300.0f) return;
    const float t = D.secs, m = t / 60.0f;
    TwkLog("[rpg] the last 5 min, %s: level %d, %.1f XP a minute, $%ld (%+.1f a minute), %.1f pops and %.1f falls a minute (%.1f by the mod) | average fatigue %.0f%%, injuries %.1f, "
           "thirst %.0f, energy %.0f, adrenaline %.0f, fear %.0f, morale %.0f", kDiff[g_diff], Skills_Level(), (Skills_Xp() - D.xp) / m, Career_Money(), (float)(Career_Money() - D.money) / m,
           (float)D.pops / m, (float)(g_falls - D.falls) / m, (float)(g_mine - D.mine) / m, D.fat / t * 100.0f, D.inj / t, D.vit[0] / t, D.vit[1] / t, D.vit[2] / t, D.vit[3] / t, D.vit[4] / t);
    memset(&D, 0, sizeof(D));
}
static volatile long g_askReset = 0;
void Rpg_PumpFrame() {
    const uint64_t now = GetTickCount64(); static uint64_t last = 0;
    float dt = last ? (float)(now - last) * 0.001f : 0.0f; last = now;
    if (dt > 0.5f) dt = 0.5f;
    g_tick++; DWORD pid = 0; GetWindowThreadProcessId(GetForegroundWindow(), &pid); g_focus = pid == GetCurrentProcessId();
    if (!look(CatchTweaks_Skater(), now, dt)) { memset(&S, 0, sizeof(S)); S.now = now; S.dt = dt; }
    if (S.fell) { g_fallAt = now; g_falls++; }
    if (g_askReset) { g_askReset = 0; Skills_Reset(); Items_Reset(); Career_Reset(); Injury_Reset(); Vitals_Reset(); Lines_Reset(); Goals_Reset(); Book_Reset(); Crew_Reset(); Sponsors_Reset(); Rpg_MarkDirty(); TwkLog("[rpg] progress reset"); Hud_Say("Everything starts again from zero"); }
    Adv_Begin(S);
    for (Part& p : g_part) run(p);
    g_pop = S.sk ? Injury_PopFactor() * Vitals_PopFactor() * Items_PopFactor() : 1.0f; g_flip = S.sk ? Injury_FlipFactor() : 1.0f;
    diary();
    if (g_dirty ? now - (uint64_t)g_dirtyAt > 1500 : S.sk && now - g_savedAt > 60000) save();
}
void Rpg_Unload() { save(); }
void Rpg_NoteReplayOpen() { Career_OnReplay(); }
void Rpg_NoteStalled() { Hud_Stalled(); }
int  Rpg_Prompt(SitPromptEntry* out, int cap) { return Street_Prompt(out, cap); }

// ------------------------------------------------------------------ the F1 tab
static void options(const OmpMenuApi* api) {
    for (int i = 0; i < NUM_SWITCHES; i++) {
        static const char kRow[NUM_SWITCHES] = { 0, 1, 1, 0, 1, 1, 0, 1, 0, 1, 0, 1, 0, 1 };                 // 1 = beside the one before
        char note[160]; bool on = g_sw[i].on != 0;
        if (kRow[i]) api->SameLine();
        if (api->Checkbox(g_sw[i].label, &on)) { g_sw[i].on = on; Rpg_MarkDirty(); }
        snprintf(note, sizeof(note), "(%s)", g_sw[i].note); api->SameLine(); api->TextDisabled(note);
    }
    static uint64_t armed = 0; const uint64_t now = GetTickCount64();
    if (now > armed) armed = 0;
    if (api->Button(armed ? "Sure? Click again###reset" : "Reset progress###reset")) { if (armed) g_askReset = 1; armed = armed ? 0 : now + 5000; }
    api->SameLine(); api->TextDisabled("(levels, points, perks, items, money, the day, the trick book, the crew and the sponsors. The slots and the game's own money stay)");
}
void Rpg_DrawMenu(const OmpMenuApi* api, void*) {
    if (!api || api->version < 3) return;
    char b[160];
    for (int i = 0; i < 3; i++) {
        if (i) api->SameLine();
        snprintf(b, sizeof(b), i == g_diff ? "> %s <###diff%d" : "%s###diff%d", kDiff[i], i);
        if (api->Button(b)) { g_diff = i; Rpg_MarkDirty(); }
    }
    Skills_Status(b, sizeof(b)); api->Text(b);
    Challenges_Menu(api);
    static const struct { const char* title; void (*draw)(const OmpMenuApi*); } kGroup[] = {
        { "Skills & perks", Skills_Menu }, { "Items & shop", Items_Menu }, { "Daily goals", Goals_Menu }, { "Trick book", Book_Menu },
        { "Crew", Crew_Menu }, { "Edits & rivals", Crew_EditMenu }, { "Sponsors", Sponsors_Menu },
        { "Slots for the advanced settings", Adv_Menu }, { "Options", options } };
    for (const auto& g : kGroup) { if (api->BeginGroup(g.title)) g.draw(api); api->EndGroup(); }
}
