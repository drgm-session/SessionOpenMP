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
// SessionRPG -- SPONSORS AND SKATE SHOPS.
//
//   sponsors   the game's own brands. With enough exposure one offers a contract: a discount in the skate shop (the game's own sponsorship) and a salary a
//              day. Every seven days it wants 15 challenges or an edit of 50; if not, it is over. Two at most.
//   shops      each skate shop has a taste (grinds, flat, manuals, late flips) and asks for up to three tricks a day, with a prize on top of the money. The
//              first talk of the day offers one of the game's own missions.
#pragma once
#include "rpg.h"
void Sponsors_Tick(const Skater& s);
void Sponsors_Challenge();                           // one was done
void Sponsors_Edit(int score);
void Sponsors_ShopAccept();                          // the one that was offered last
const char* Sponsors_Taste(int taste);
void Sponsors_ShopDone();                            // a skate shop's was done: the prize
struct ShopNear { int id, asked, taste; };           // which one, how many were done today
bool Sponsors_Shop(const Skater& s, ShopNear* door);
bool Sponsors_Mission();                             // the game's own: true when it was asked to propose one
bool Sponsors_ShopOffer(const ShopNear& door, char* text, size_t cap, char* prize, size_t prizeCap);
void Sponsors_Read(const char* ini);
void Sponsors_Write(RpgIni& o);
void Sponsors_Reset();
void Sponsors_Menu(const OmpMenuApi* api);
