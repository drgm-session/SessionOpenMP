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
// SessionRPG -- SKILLS: experience, levels, ten skills of ten points and the perks.
//
//   experience  for what is completed: distance, running, pops, landings, grinds, manuals, big drops. A fall loses the last seconds of it, and the same
//               thing over and over pays less and less for a minute.
//   levels      100 of them, a skill point each, and a perk every tenth: one of the two of a skill.
//   skills      five are the game's own advanced settings: with no points a setting is at half of what the player has set, with ten it is exactly
//               his. Two cut the fatigue and the injuries. Three are learnt: a beginner falls in manuals, in grinds and on big drops.
//   stances     a pop in switch, fakie or nollie may go wrong, and so may, twice as often, a landing in switch or fakie; manuals and grinds are harder too. Mindset tames them.
#pragma once
#include "rpg.h"
void  Skills_Tick(const Skater& s);
void  Skills_Read(const char* ini);
void  Skills_Write(RpgIni& o);
void  Skills_Reset();
void  Skills_Status(char* out, size_t cap);          // RENDER THREAD, like the menu
void  Skills_Menu(const OmpMenuApi* api);
int   Skills_Level();
float Skills_Xp();
float Skills_Gift(float xp);                         // XP that is safe at once and brings no money (the trick book); returns what the difficulty makes of it
void  Skills_Bonus(int kind, float size, float times);       // a trick just landed earns this many times its own XP again (lines, the signature trick). Kind 0: a
                                                     // jump, size = its drop in cm; 1 a grind, 2 a manual, size = seconds. Lost with a fall like the rest; no money
// What the skills and the perks do to the rest; all 1 when the part is off.
float Skills_FatigueMul(int what);                   // FAT_* in injury.h
float Skills_RestMul();                              // fatigue recovered
float Skills_HealMul();                              // injuries healed
float Skills_InjuryMul();                            // the chance of one
float Skills_FallMul();                              // a fall counts as this much of its speed
float Skills_DropMul();                              // falls on big drops
float Skills_AdrenalineMul();
float Skills_MoraleMul();                            // of what raises it
float Skills_FearMul();
float Skills_CalmMul();                              // how fast the fear goes
float Skills_MoneyMul();
