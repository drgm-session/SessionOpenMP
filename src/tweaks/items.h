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
// SessionRPG -- ITEMS: the shop and what he carries.
//
// Everything is on sale from the start and paid with career money. It is all stock, used with the number keys or in the F1
// window. What is eaten, drunk, smoked or wrapped around a knee only on foot or seated; the gear (T-tool, Wax, Better shoes, Better setup, Protections) anywhere.
// PRO SKATER is the perk of level 100: he never falls in grinds and manuals, everything is free, half the waiting, less fatigue and damage.
#pragma once
#include "rpg.h"
void  Items_Tick(const Skater& s);
void  Items_Hud();
void  Items_Read(const char* ini);
void  Items_Write(RpgIni& o);
void  Items_WriteKeys(RpgIni& o);
void  Items_Reset();
void  Items_Give(int item, int many);                // a prize; the number is the place in the shop
const char* Items_Name(int item);
void  Items_Menu(const OmpMenuApi* api);
// What the items do to the rest; all neutral when the part is off.
float Items_FatigueMul(int what);                    // FAT_* in injury.h
float Items_RestMul();
float Items_FatigueFloor();                          // the hangover: fatigue cannot go under this
float Items_FallMul();                               // a fall counts as this much of its speed
float Items_PopFactor();
float Items_HoldMul();                               // a beginner's falls in grinds and manuals
float Items_HoldAdd();                               // beer: a flat extra, per second
bool  Items_NeverFalls();                            // Pro Skater
bool  Items_Painkillers();
bool  Items_PadsTakeIt();                            // a fall was going to hurt: the protections take it, if there are any (and lose a hit)
int   Items_BoardBonus();                            // points of Board Control
int   Items_PopBonus();                              // points of Pop and of Scoop & Flick
