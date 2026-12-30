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
// SessionRPG -- FATIGUE AND INJURIES.
//
//   fatigue    0 to 100%. Everything he does adds to it; it goes down all the time, faster the more tired he is, twice as fast standing still and faster
//              still seated. A tired skater pushes, sprints, pops and flips a little less; over half of it he may lose his balance on a landing, and at
//              100% his legs give out in grinds and manuals.
//   injuries   a real fall at speed may hurt the part of the body that hits the ground: ankle, knee, wrist, back or head; light, medium or heavy. Each
//              takes something away, less and less while it heals. The roll happens at the impact, not when the fall begins.
//   scratched hands   one fall in five that injures nothing: for a minute adrenaline grows faster.
#pragma once
#include "rpg.h"
enum { FAT_PUSH = 0, FAT_RUN, FAT_POP, FAT_MANUAL, FAT_GRIND, FAT_DROP, FAT_FALL, NUM_FAT };       // what tired him
void  Injury_Tick(const Skater& s);
void  Injury_Hud();
void  Injury_Reset();
float Injury_Fatigue();                              // 0..1, 0 when the part is off
void  Injury_Relieve(float fatigue);                 // an item takes this much fatigue off
int   Injury_Count();
void  Injury_Heal(float part);                       // every injury loses this part of the time it has left
float Injury_AdrenalineMul();                        // over 1 with scratched hands
float Injury_PopFactor();
float Injury_FlipFactor();
