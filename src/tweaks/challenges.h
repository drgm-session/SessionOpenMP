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
// SessionRPG -- CHALLENGES: one trick at a time to land, paid in money. READ ONLY: the mod only reads what the game chose and printed.
//
//   flip tricks   one of the names the game itself keeps for its tricks, stance and body turn included; some ask for a drop as well
//   grinds        one of the game's grinds, some for a length in metres
//   manuals       manual, nose, switch or fakie manual, for a length in metres
//   two parts     a flip into or out of a grind or a manual; a late flip on top of a kickflip, a heelflip or a pop shove-it
// It counts when the landing (or the end of the grind) is clean. Grabs are not part of it. The harder ones come with the levels.
#pragma once
#include "rpg.h"
void Challenges_Tick(const Skater& s);                // it also tells the trick book, the lines and the goals what has been landed clean, with challenges off too
bool Challenges_Judging();                           // a trick is over and it is not known yet whether it was clean
// Somebody asks for a trick: one is drawn and kept aside; Accept puts it in the place of the one on the screen. taste: -1 anything, 0 grinds, 1 flat, 2 manuals,
// 3 late flips. more: percent on top of the pay, as far as the day's extra money goes. shop: it is a skate shop's, with a prize of its own.
bool Challenges_Offer(const char* who, int taste, int more, bool shop, char* text, size_t cap);
void Challenges_Accept();
bool Challenges_From(const char* who);               // the one on the screen is his
bool Challenges_ReadText(const void* ftext, char* out, int cap);     // an FText's words, in capitals
void Challenges_Hud();
void Challenges_Read(const char* ini);
void Challenges_Write(RpgIni& o);
void Challenges_Menu(const OmpMenuApi* api);
