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
// SessionRPG -- THE GAME'S SIDE: everything the RPG asks the game to do, or reads out of its menus, is here and only here.
//
//   commands   USessionCheatManager's own functions (money, exposure, sponsorships, missions), called through UObject::ProcessEvent, which UE4SS.dll exports
//   readings   the money and the exposure, from the words of the game's own pause menu and skate shop: they are written nowhere else within reach
//   people     the game's own NPCs who give missions, made and taken away with matsix's actor kit (radial.cpp)
// Every one of them is optional: what is not found is said once in the log, and the RPG goes on without it. GAME THREAD.
#pragma once
#include "rpg.h"
#include "sit_ui.h"
void  Game_Tick(const Skater& s);
bool  Game_Linked();                                 // the commands can be called
bool  Game_Reading(long* money, long* exposure);     // true once for each time the player has looked at them
bool  Game_GiveMoney(long amount);                   // may be negative
bool  Game_SetMoney(long amount);
bool  Game_GiveExposure(int amount);
bool  Game_Sponsor(const char* brand, int discount); // 0 = no more
bool  Game_Propose(const char* mission);
bool  Game_ProposalOpen();                           // the game's mission window is on the screen
enum { LOOKS = 5 };
bool  Game_MakePerson(int look, const float feet[3], float yaw, SitObjRef* out);
void  Game_RemovePerson(SitObjRef* p);
bool  Game_Trace(const float a[3], const float b[3], float hit[3]);           // the world only, not the skater and his board
bool  Game_Camera(float at[3], float ahead[3]);
int   Game_Shops(const float** at);                  // the skate shops of this map: how many, and x, y, z of each door
