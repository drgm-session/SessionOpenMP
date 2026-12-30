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
// SessionRPG -- THE CORE. One reading of the skater per tick, shared by every part; the settings file, the keys, the falls the mod
// causes, the sounds and the F1 tab. The parts hold only their own rules: injury (fatigue and injuries), skills, vitals, items, career
// (money), challenges, lines, goals (of the day), book (the tricks landed), crew (and edits, rivals), sponsors (and skate
// shops), street (people), game (what the game itself is asked to do), adv_settings (the limits on the game's advanced settings, and the slots) and hud.
//
// The shell (tweaks_mod.cpp) calls the first block. Four other modules call one line each: catch_tweaks (a key reached the game), sit (the
// replay editor opened; the pump has stopped), grind_pop (pop height) and flip_speed (flip speed).
#pragma once
#include <cstddef>
#include <cstdint>
struct OmpMenuApi;
struct SitPromptEntry;

void  Rpg_Load(const char* dir, const char* tweaksIni);      // SessionRPG.ini in dir; without one, what an older build kept in SessionTweaks.ini
void  Rpg_Unload();                                          // the last write
void  Rpg_Install();                                         // BEFORE RunOut_Install: the game's Bail is found while its prologue is intact
void  Rpg_PumpFrame();                                       // GAME THREAD, once per input tick
void  Rpg_DrawMenu(const OmpMenuApi* api, void* user);       // RENDER THREAD: posts requests, never touches the game
void  Rpg_NoteKey();                                         // a keyboard key reached the game (it was not typed in the chat or the F1 window)
void  Rpg_NoteReplayOpen();                                  // the replay editor opened
int   Rpg_Prompt(SitPromptEntry* out, int cap);              // a button to show at the bottom right, when nobody else has the bar (sit)
void  Rpg_NoteStalled();                                     // the pump has stopped under an editor: the HUD comes off the screen
float Rpg_PopFactor();                                       // the local skater's pop height, 1 = untouched
float Rpg_FlipFactor();                                      // ...and his flip speed

// ------------------------------------------------------------------ the skater, read once per tick
enum { HOLD_NONE = 0, HOLD_MANUAL, HOLD_GRIND };
enum { STANCE_NONE = 0, STANCE_REGULAR, STANCE_FAKIE, STANCE_NOLLIE, STANCE_SWITCH };     // the game's EFootPositionType
struct Skater {
    void*    sk;                     // null = there is no local skater right now, and nothing below means anything
    uint64_t now; float dt;          // milliseconds; seconds since the last tick (half a second at most: a loading screen is not play)
    int      mode;                   // the board: 1 riding, 2 grind, 3 air, 4 and 5 on foot, 6 and 7 getting on it, 8 bailing
    bool     onFoot, seated, ragdoll, air, canBail, goofy;
    int      stance, popStance;      // the stance now; the one the last trick was popped in (a pop out of a grind is regular, rolling off something is none)
    int      hold, holdStance;       // in a manual or a grind, and its stance: the one a manual rolls in, the one a grind was popped in
    float    holdSecs;
    bool     nose, boardUp;          // a nose manual; the board is really tipped up at this moment
    bool     havePos; float x, y, z;
    bool     moved;                  // the game put him somewhere else (a session marker)
    float    step, speed, carried;   // cm since the last tick; cm/s over the last 0.2 s; the fastest of the last 0.6 s (what a fall is judged by)
    bool     fell, popped, landed;   // true for one tick: the ragdoll began; a pop; back on the ground on his feet
    float    aloft, drop;            // of the jump that has just landed: seconds, and cm under its highest point
};
const Skater& Rpg_Skater();

// ------------------------------------------------------------------ settings: one table of switches, one of rates (rpg.cpp)
enum { ON_SKILLS = 0, ON_FATIGUE, ON_VITALS, ON_ITEMS, ON_MONEY, ON_CHALLENGES, ON_LINES, ON_GOALS, ON_STREET, ON_CREW, ON_SLOTS, ON_SOUNDS, HUD_ALL, HUD_COMPACT, NUM_SWITCHES };
bool  Rpg_On(int what);
enum { RATE_FATIGUE = 0, RATE_RECOVERY, RATE_INJURIES, RATE_HEAL_TIME, RATE_FALLS, RATE_XP, RATE_MONEY, RATE_FILMER, RATE_REWARD, NUM_RATES };
float Rpg_Rate(int what);            // what the difficulty makes of it, times the player's own fine-tuning (1 = Normal)

// ------------------------------------------------------------------ what the parts share
float Rpg_Rand();                                            // 0..1
static inline float upTo(float v, float most) { return v < most ? v : most; }
bool  Rpg_MayFall();                                         // may the mod knock him down now? never twice within ten seconds, nor right after a fall
void  Rpg_Fall(const char* why);                             // he loses his balance: the game's own bail
bool  Rpg_KeyHit(int vk);                                    // this key has just been pressed, and it was meant for the game
bool  Rpg_KeyDown(int vk);
void  Rpg_Sound(const unsigned char* wav);                   // the name of a WAV in Mods\SessionTweaks\sounds
void  Rpg_MarkDirty();                                       // something worth saving changed (any thread)

// The settings file is written whole, in order, each key with a word about it.
struct RpgIni {
    char* b; size_t cap, n;
    void Line(const char* fmt, ...);
    void Int(const char* key, long value, const char* note = nullptr);
    void Str(const char* key, const char* value);
};
