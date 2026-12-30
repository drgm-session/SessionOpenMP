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
// SessionRPG -- the game's side. See game.h.
#include "tweaks_common.h"
#include "game.h"
#include "challenges.h"          // Challenges_ReadText
#include "radial.h"              // the actor kit
#include "sit.h"                 // Sit_TraceSurface

enum {                                               // offsets: the game's own reflection data
    PAWN_CTRL = 0x258, PC_CAMERA = 0x2B8, PC_CHEATS = 0x338, PC_PAUSE = 0x710,       // APawn::Controller; PlayerCameraManager, CheatManager, _activePauseMenuPageContainer
    PAUSE_MONEY = 0x388, PAUSE_EXPOSURE = 0x3A0, SHOPUI_MONEY = 0x260, TB_TEXT = 0x128,
    CAM_POV = 0x1AF0,                                // APlayerCameraManager::CameraCachePrivate.POV: location, rotation (pitch, yaw, roll)
    QHUD_PROPOSAL = 0x2D0, UW_VIS = 0xC3,            // UQuestsHUD::_questProposalUI; UWidget::Visibility
    GIVER_ONLY = 0x240,                              // AQuestGiver::_showOnlyIfQuestsAvailable
    SHOP_DOOR = 0x230, ACTOR_ROOT = 0x130, COMP_AT = 0x1D0, OBJ_CLASS = 0x10, OBJ_NUMBER = 0x1C, OBJ_OUTER = 0x20
};
// The common reads answer for a bad pointer by catching the fault, which is slow: nothing is asked of a null one.
static void* ptr(const void* p, int off) { return p ? twkP(p, off) : nullptr; }
static float real(const void* p, int off) { return p ? twkF(p, off) : -999999.0f; }
static int   whole(const void* p, int off) { return p ? twkI(p, off) : -1; }
// ------------------------------------------------------------------ finding things: one walk over the objects
enum { F_MONEY = 0, F_SETMONEY, F_EXPOSURE, F_ADDSPONSOR, F_ENDSPONSOR, F_PROPOSE, F_HIDE, NF };
static const char* const kFn[NF][2] = { { "PlayerInventoryGiveMoney", "SessionCheatManager" }, { "PlayerInventorySetMoney", "SessionCheatManager" }, { "PlayerGiveExposure", "SessionCheatManager" },
    { "PlayerAddSponsorship", "SessionCheatManager" }, { "PlayerRemoveSponsorship", "SessionCheatManager" }, { "ProposeQuestByName", "SessionCheatManager" }, { "SetActorHiddenInGame", "Actor" } };
static void* g_fn[NF];
static float g_shop[4][3]; static int g_nShop = 0;
static SitObjRef g_questHud;
struct Best { void* w; int number; };
static Best g_pauseSeen, g_shopSeen;                 // the newest widget of each kind. The engine counts new names downwards: the lower number is the newer
enum { C_NONE = 0, C_FUNCTION, C_PAUSE, C_SHOPUI, C_SHOP, C_QUESTHUD };
static struct { void* c; char v; } g_kind[16384]; static bool g_wantFns = true;
static char kindOf(void* cls) {
    const size_t h = ((size_t)cls >> 4) % 16384;
    for (size_t k = 0; k < 64; k++) {
        auto& e = g_kind[(h + k) % 16384];
        if (e.c == cls) return e.v;
        if (e.c) continue;
        char n[96] = ""; SitUI_NameOf(cls, n, sizeof(n));
        e.v = !strcmp(n, "Function") ? C_FUNCTION : !strncmp(n, "PBP_MenuPageContainer_InGamePause", 33) ? C_PAUSE
            : !strncmp(n, "PBP_SkateShopUI", 15) ? C_SHOPUI : !strncmp(n, "PBP_SkateShop_", 14) ? C_SHOP : !strncmp(n, "PBP_QuestsHUD", 13) ? C_QUESTHUD : C_NONE;
        e.c = cls; return e.v;
    }
    return C_NONE;
}
static bool visit(void* o, void* cls, void*) {
    const char k = kindOf(cls);
    if (k == C_NONE) return true;
    const int number = whole(o, OBJ_NUMBER);
    if (k == C_PAUSE)  { if (!g_pauseSeen.w || number < g_pauseSeen.number) g_pauseSeen = { o, number }; }
    if (k == C_SHOPUI) { if (!g_shopSeen.w || number < g_shopSeen.number) g_shopSeen = { o, number }; }
    if (k == C_QUESTHUD) SitUI_Track(&g_questHud, o);
    if (k == C_SHOP && g_nShop < 4 && number < 1000000) {                                      // one made while playing (the radial menu's) has a huge number
        void* door = ptr(o, SHOP_DOOR); if (!door) door = ptr(o, ACTOR_ROOT);
        const float x = real(door, COMP_AT), y = real(door, COMP_AT + 4), z = real(door, COMP_AT + 8);
        if (x > -900000.0f && y > -900000.0f && z > -900000.0f && (x != 0.0f || y != 0.0f)) { g_shop[g_nShop][0] = x; g_shop[g_nShop][1] = y; g_shop[g_nShop++][2] = z; }
    }
    if (k == C_FUNCTION && g_wantFns) {
        char n[96], on[96];
        if (SitUI_NameOf(o, n, sizeof(n))) for (int i = 0; i < NF; i++) if (!g_fn[i] && !strcmp(n, kFn[i][0]) && SitUI_NameOf(ptr(o, OBJ_OUTER), on, sizeof(on)) && !strcmp(on, kFn[i][1])) g_fn[i] = o;
    }
    return true;
}
static void walk() {
    g_nShop = 0; g_pauseSeen = g_shopSeen = { nullptr, 0 };
    SitUI_ForEachObject(visit, nullptr);
    if (g_wantFns) {
        g_wantFns = false; int n = 0; for (void* f : g_fn) n += f != nullptr;                    // they are part of the game's code: they never go away
        TwkLog("[game] commands found: %d of %d", n, (int)NF);
    }
}

// ------------------------------------------------------------------ commands
typedef void (*ProcessFn)(void* self, void* function, void* parms);
static ProcessFn g_process = nullptr; static bool g_looked = false; static int g_faults = 0;
static void* g_sk = nullptr; static void* g_pc = nullptr;
static void* cheats() {
    void* c = ptr(g_pc, PC_CHEATS); char n[96];
    return c && SitUI_NameOf(ptr(c, OBJ_CLASS), n, sizeof(n)) && strstr(n, "CheatManager") ? c : nullptr;
}
static bool call(void* self, int f, void* parms) {
    if (!g_process || !self || !g_fn[f]) return false;
    __try { g_process(self, g_fn[f], parms); return true; }
    __except (EXCEPTION_EXECUTE_HANDLER) {
        TwkLog("[game] %s failed (%d)", kFn[f][0], ++g_faults); if (g_faults >= 3) { g_process = nullptr; TwkLog("[game] no more commands until the game is started again"); }
        return false;
    }
}
bool Game_Linked() { return g_process && g_fn[F_MONEY] && g_sk && cheats(); }
bool Game_GiveMoney(long amount) {
    alignas(16) uint8_t p[32] = {}; *(float*)p = (float)amount;
    const bool ok = call(cheats(), F_MONEY, p); TwkLog("[game] money %+ld%s", amount, ok ? "" : ": NOT given"); return ok;
}
bool Game_SetMoney(long amount) {
    alignas(16) uint8_t p[32] = {}; *(float*)p = (float)amount;
    const bool ok = call(cheats(), F_SETMONEY, p); TwkLog("[game] money = %ld%s", amount, ok ? "" : ": NOT set"); return ok;
}
bool Game_GiveExposure(int amount) {
    alignas(16) uint8_t p[32] = {}; *(int*)p = amount;
    const bool ok = call(cheats(), F_EXPOSURE, p); TwkLog("[game] exposure %+d%s", amount, ok ? "" : ": NOT given"); return ok;
}
bool Game_Sponsor(const char* brand, int discount) {
    alignas(16) uint8_t p[32] = {}; const uint64_t name = SitUI_MakeName(brand);
    if (!name) return false;
    memcpy(p, &name, 8); p[8] = (uint8_t)discount;
    const bool ok = call(cheats(), discount ? F_ADDSPONSOR : F_ENDSPONSOR, p); TwkLog("[game] sponsor %s %d%%%s", brand, discount, ok ? "" : ": NOT done"); return ok;
}
bool Game_Propose(const char* mission) {
    static wchar_t w[96]; int n = 0; while (mission[n] && n < 95) { w[n] = (wchar_t)(unsigned char)mission[n]; n++; } w[n] = 0;
    alignas(16) uint8_t p[32] = {}; struct { wchar_t* d; int num, max; } s = { w, n + 1, n + 1 }; memcpy(p, &s, 16);        // an FString; the game copies it
    const bool ok = call(cheats(), F_PROPOSE, p); TwkLog("[game] mission %s%s", mission, ok ? "" : ": NOT proposed"); return ok;
}
bool Game_ProposalOpen() {
    if (!SitUI_Alive(&g_questHud)) return false;
    void* w = ptr(g_questHud.obj, QHUD_PROPOSAL); const int v = w ? twkB(w, UW_VIS) : -1; return v == 0 || v == 3 || v == 4;       // visible, or visible and not clickable
}

// ------------------------------------------------------------------ readings
static long g_money = 0, g_exposure = 0; static bool g_fresh = false;
static long number(const char* t) {                  // "$1189", "$1,189": -1 = no number
    long v = 0; int digits = 0; bool minus = false;
    for (const char* p = t; *p; p++) {
        if (*p == '-' && !digits) minus = true;
        if (*p == '.' && p[1] && p[2] && !p[3]) break;                                           // cents
        if (*p >= '0' && *p <= '9' && digits < 9) { v = v * 10 + (*p - '0'); digits++; }
    }
    return !digits ? -1 : minus ? -v : v;
}
static bool words(void* widget, int field, char* out, int cap) { void* tb = widget ? ptr(widget, field) : nullptr; return tb && Challenges_ReadText((const uint8_t*)tb + TB_TEXT, out, cap); }
static bool read(void* widget, bool pause) {
    char m[56], e[56]; if (!words(widget, pause ? PAUSE_MONEY : SHOPUI_MONEY, m, sizeof(m))) return false;
    const long v = number(m), x = pause && words(widget, PAUSE_EXPOSURE, e, sizeof(e)) ? number(e) : -1;
    if (v < 0) return false;
    g_money = v; if (x >= 0) g_exposure = x;
    g_fresh = true; TwkLog("[game] %s says: money %s, exposure %ld", pause ? "the pause menu" : "the skate shop", m, g_exposure);
    return true;
}
bool Game_Reading(long* money, long* exposure) { if (!g_fresh) return false; g_fresh = false; *money = g_money; *exposure = g_exposure; return true; }
// The pause menu is made anew each time, so the newest one that has not been read yet is what he has just looked at. The skate shop's line is always
// the same one, and before the first visit it holds the words of the drawing board: only a change counts.
static Best g_pauseRead = { nullptr, 0 }; static void* g_shopRead = nullptr; static char g_shopWords[56] = "";
static bool shopChanged() {
    char w[56]; if (!g_shopSeen.w || !words(g_shopSeen.w, SHOPUI_MONEY, w, sizeof(w))) return false;
    const bool same = g_shopRead == g_shopSeen.w, changed = same && strcmp(w, g_shopWords) != 0;
    g_shopRead = g_shopSeen.w; memcpy(g_shopWords, w, sizeof(g_shopWords)); return changed;
}
static void newMap() { memset(g_kind, 0, sizeof(g_kind)); walk(); g_pauseRead = g_pauseSeen; shopChanged(); }                      // what is there already is old
static void readings(uint64_t now, bool gap) {       // while the pause menu is open, if this tick runs under it; if it does not, right after it
    static void* open = nullptr; static uint64_t openAt = 0, walkAt = 0, walked = 0; static bool done = false;
    void* p = ptr(g_pc, PC_PAUSE);
    if (p != open) { if (open && !done) walkAt = now + 50; open = p; openAt = now; done = false; }
    if (p && !done && now - openAt > 150) { char n[96]; done = true; if (SitUI_NameOf(ptr(p, OBJ_CLASS), n, sizeof(n)) && strstr(n, "InGamePause") && read(p, true)) g_pauseRead = { p, whole(p, OBJ_NUMBER) }; }
    if (gap && !walkAt) walkAt = now + 100;
    if (!walkAt || now < walkAt || now - walked < 1000) return;
    walkAt = 0; walked = now; walk();
    const bool pause = g_pauseSeen.w && (g_pauseSeen.w != g_pauseRead.w || g_pauseSeen.number != g_pauseRead.number);
    if (pause && read(g_pauseSeen.w, true)) g_pauseRead = g_pauseSeen;
    if (shopChanged()) read(g_shopRead, false);
}

// ------------------------------------------------------------------ the world
int  Game_Shops(const float** at) { *at = &g_shop[0][0]; return g_nShop; }
bool Game_Trace(const float a[3], const float b[3], float hit[3]) { return g_sk && Sit_TraceSurface(g_sk, a, b, hit, nullptr); }
bool Game_Camera(float at[3], float ahead[3]) {
    void* cam = ptr(g_pc, PC_CAMERA); if (!cam) return false;
    for (int i = 0; i < 3; i++) at[i] = real(cam, CAM_POV + 4 * i);
    const float pitch = real(cam, CAM_POV + 12) * 0.0174533f, yaw = real(cam, CAM_POV + 16) * 0.0174533f; const Skater& s = Rpg_Skater();
    if (!(fabsf(at[0] - s.x) < 5000.0f && fabsf(at[1] - s.y) < 5000.0f && fabsf(at[2] - s.z) < 5000.0f) || !(fabsf(pitch) < 10.0f && fabsf(yaw) < 10.0f)) return false;
    ahead[0] = cosf(pitch) * cosf(yaw); ahead[1] = cosf(pitch) * sinf(yaw); ahead[2] = sinf(pitch);
    return true;
}
bool Game_MakePerson(int look, const float feet[3], float yaw, SitObjRef* out) {
    static const char* const kLook[LOOKS] = { "Skater1", "Skater2", "Skater3", "Skater4", "Skater7" };
    static SitObjRef cls[LOOKS], cdo[LOOKS];
    char path[160]; out->obj = nullptr;
    if (!SitUI_Alive(&cls[look])) { snprintf(path, sizeof(path), "/Game/Quests/NPC/PBP_QuestGiver_NPC_%s.PBP_QuestGiver_NPC_%s_C", kLook[look], kLook[look]); SitUI_Track(&cls[look], SitUI_LoadObject(path)); }
    if (!SitUI_Alive(&cls[look])) return false;
    if (!SitUI_Alive(&cdo[look])) { snprintf(path, sizeof(path), "/Game/Quests/NPC/PBP_QuestGiver_NPC_%s.Default__PBP_QuestGiver_NPC_%s_C", kLook[look], kLook[look]); SitUI_Track(&cdo[look], SitUI_LoadObject(path)); }
    // He hides when he has no mission to give. His class says otherwise while he is made.
    uint8_t* only = SitUI_Alive(&cdo[look]) && ptr(cdo[look].obj, OBJ_CLASS) == cls[look].obj ? (uint8_t*)cdo[look].obj + GIVER_ONLY : nullptr;
    uint8_t was = 0; const float rot[3] = { 0.0f, yaw, 0.0f };
    __try { if (only) { was = *only; *only = 0; } } __except (EXCEPTION_EXECUTE_HANDLER) { only = nullptr; }
    void* a = Radial_SpawnActor(g_sk, cls[look].obj, feet, rot);
    __try { if (only) *only = was; if (a) *((uint8_t*)a + GIVER_ONLY) = 0; } __except (EXCEPTION_EXECUTE_HANDLER) { }
    if (!a) return false;
    alignas(16) uint8_t p[32] = {}; call(a, F_HIDE, p);                                            // SetActorHiddenInGame(false)
    SitUI_Track(out, a);
    if (!out->obj) { Radial_DestroyActor(a); return false; }
    return true;
}
void Game_RemovePerson(SitObjRef* p) { if (SitUI_Alive(p)) Radial_DestroyActor(p->obj); p->obj = nullptr; }

void Game_Tick(const Skater& s) {
    static uint64_t last = 0, again = 0;
    const bool gap = last && s.now - last > 250; last = s.now;
    if (!s.sk) { g_sk = nullptr; g_pc = nullptr; return; }
    if (!g_looked) {
        g_looked = true; HMODULE m = GetModuleHandleA("UE4SS.dll");
        if (m) g_process = (ProcessFn)GetProcAddress(m, "?ProcessEvent@UObject@Unreal@RC@@QEAAXPEAVUFunction@23@PEAX@Z");
        TwkLog("[game] ProcessEvent %s", g_process ? "ok" : "NOT FOUND in UE4SS.dll: the money stays apart from the game's, no exposure, no sponsors");
    }
    if (s.sk != g_sk) { g_sk = s.sk; g_pc = ptr(g_sk, PAWN_CTRL); newMap(); again = s.now + 30000; }         // a new map
    g_pc = ptr(g_sk, PAWN_CTRL);
    if (again && s.now >= again) { again = 0; walk(); TwkLog("[game] skate shops on this map: %d", g_nShop); }
    readings(s.now, gap);
}
