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
// SessionRPG -- on screen. See hud.h.
#include "tweaks_common.h"
#include "hud.h"
#include "sit_ui.h"
#include "radial.h"
#include "injury.h"
#include "vitals.h"
#include "career.h"
#include "items.h"
#include "challenges.h"
#include "goals.h"
#include "lines.h"
#include "street.h"
#include <cstdarg>

static int  g_key = 0x60;                            // HudKey: Numpad 0
static bool g_hidden = false;                        // not saved: a new session starts with the HUD on

enum { LEN = 160, LEFT = 14, RIGHT = 20, SAYS = 5, TALK = 3, LINES = LEFT + RIGHT + 1 + SAYS + TALK };
static char g_left[LEFT][LEN], g_right[RIGHT][LEN], g_top[LEN];
static char g_talk[TALK][LEN];
static int  g_nLeft = 0, g_nRight = 0, g_nTalk = 0;
struct Say { char text[LEN]; float left; };
enum { WAITING = 14 };
static Say  g_say[WAITING]; static int g_nSay = 0;       // the first ones are on the screen, the rest wait for their turn

static void words(char* out, const char* fmt, va_list ap) {
    vsnprintf(out, LEN, fmt, ap);
    for (char* q = out; *q; q++) if (*q >= 'a' && *q <= 'z') *q = (char)(*q - 32);
}
void Hud_Left(const char* fmt, ...)  { if (g_nLeft >= LEFT) return;   va_list ap; va_start(ap, fmt); words(g_left[g_nLeft++], fmt, ap); va_end(ap); }
void Hud_Right(const char* fmt, ...) { if (g_nRight >= RIGHT) return; va_list ap; va_start(ap, fmt); words(g_right[g_nRight++], fmt, ap); va_end(ap); }
void Hud_Top(const char* fmt, ...)   { va_list ap; va_start(ap, fmt); words(g_top, fmt, ap); va_end(ap); }
void Hud_Talk(const char* fmt, ...)  { if (g_nTalk >= TALK) return; va_list ap; va_start(ap, fmt); words(g_talk[g_nTalk++], fmt, ap); va_end(ap); }
void Hud_Say(const char* fmt, ...) {
    char t[LEN]; va_list ap; va_start(ap, fmt); words(t, fmt, ap); va_end(ap);
    int i = 0; while (i < g_nSay && strcmp(g_say[i].text, t)) i++;               // the same words again: only their time starts over
    if (i == g_nSay) {
        if (g_nSay == WAITING) { memmove(g_say, g_say + 1, sizeof(Say) * (WAITING - 1)); g_nSay--; i--; }
        memcpy(g_say[i].text, t, LEN); g_nSay++;
    }
    g_say[i].left = 5.0f;
}

// Compact: the lines of a column share rows, three spaces apart, as long as a row stays short.
static int compact(char l[][LEN], int n) {
    int k = 0;
    for (int i = 1; i < n; i++) {
        const size_t a = strlen(l[k]), b = strlen(l[i]);
        if (a + b + 3 < 62) { memcpy(l[k] + a, "   ", 3); memcpy(l[k] + a + 3, l[i], b + 1); }
        else if (++k != i) memcpy(l[k], l[i], LEN);
    }
    return n ? k + 1 : 0;
}
void Hud_Tick(const Skater& s) {
    if (s.sk && g_key && Rpg_KeyHit(g_key)) { g_hidden = !g_hidden; Hud_Say(g_hidden ? "HUD hidden" : "HUD shown"); }
    float vw = 0.0f, vh = 0.0f;
    if (!s.sk || Radial_Open() || !SitUI_Viewport(s.sk, &vw, &vh)) { SitUI_PumpHud(s.sk, false, nullptr, 0); return; }
    g_nLeft = g_nRight = g_nTalk = 0; g_top[0] = 0;
    Street_Talk();                                                              // the one he is talking to: with the HUD hidden too
    if (!g_hidden) {
        Vitals_Hud(); Injury_Hud();                                             // left, from top to bottom
        Career_Hud(); Lines_Hud(); Street_Hud(); Items_Hud(); Goals_Hud();      // right, from top to bottom
        Challenges_Hud();                                                       // top
        if (Rpg_On(HUD_COMPACT)) { g_nLeft = compact(g_left, g_nLeft); g_nRight = compact(g_right, g_nRight); }
    }
    const float edge = 40.0f, row = 30.0f;
    SitHudLine out[LINES]; int n = 0;
    for (int i = 0; i < g_nLeft; i++)  out[n++] = { g_left[i], edge, vh * 0.88f - row * (float)(g_nLeft - i), 0.0f };
    for (int i = 0; i < g_nRight; i++) out[n++] = { g_right[i], vw - edge, vh * 0.065f + row * (float)i, 1.0f };
    if (g_top[0]) out[n++] = { g_top, vw * 0.5f, vh * 0.04f, 0.5f };
    int k = 0;
    for (int i = 0; i < g_nSay; i++) { if (i < SAYS) g_say[i].left -= s.dt; if (g_say[i].left > 0.0f) { if (k != i) g_say[k] = g_say[i]; k++; } }
    g_nSay = k;
    for (int i = 0; i < g_nSay && i < SAYS; i++) out[n++] = { g_say[i].text, vw * 0.5f, vh * 0.16f + row * (float)i, 0.5f };
    for (int i = 0; i < g_nTalk; i++) out[n++] = { g_talk[i], vw * 0.5f, vh * 0.70f + row * (float)i, 0.5f };
    SitUI_PumpHud(s.sk, n > 0, out, n);
}
void Hud_Stalled() { SitUI_HideHudNow(); }

void Hud_Read(const char* b)  { g_key = TwkIniIntQuiet(b, "HudKey", 0x60); }
void Hud_Write(RpgIni& o)     { o.Int("HudKey", g_key, "hides and shows the whole HUD (96 = Numpad 0)"); }
