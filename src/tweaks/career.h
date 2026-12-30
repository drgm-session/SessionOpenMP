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
// SessionRPG -- CAREER: money.
//
//   in    0.25 for every XP that is safe (and it goes on at level 100), and what a challenge pays
//   out   the shop, and the filmer: opening the replay editor costs $50 on Normal. It is never refused: the balance may go below zero, and then the shop
//         sells nothing until it is paid off. The crew's wages come out of it too.
//   one   it is the game's own money as well: the skate shop and the RPG spend from the same wallet (see career.cpp). Edits and sponsors go by the
//         game's exposure.
#pragma once
#include "rpg.h"
void  Career_Tick(const Skater& s);
void  Career_OnXp(float xp);
void  Career_OnReplay();
void  Career_Hud();
void  Career_Read(const char* ini);
void  Career_Write(RpgIni& o);
void  Career_Reset();
long  Career_Money();
bool  Career_Spend(long price);                      // false when there is not enough
void  Career_Earn(long amount);
long  Career_Fame();                                 // the game's exposure
void  Career_EarnFame(int amount);
