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
// SessionRPG -- VITALS: how he feels.
//
//   thirst, energy   go down slowly while he skates, faster when he goes fast. Water and Snacks fill them; sitting rests the energy. Under half, he tires
//                    faster, recovers slower, pops and pushes a little less, and learns less.
//   adrenaline       grows with clean landings in a row, speed, drops, grinds and manuals. Less fatigue, a little more pop and push. A fall ends it.
//   fear             a fall brings it: more falls on landings, above all on big drops. Clean landings and time take it away; adrenaline masks it.
//   morale           clean landings and challenges raise it, falls lower it; it goes back to the middle by itself. More XP and money, less fatigue.
//   playing hurt     with an injury and no painkillers he earns more XP, and gets hurt a little more easily.
#pragma once
#include "rpg.h"
enum { THIRST = 0, ENERGY, ADRENALINE, FEAR, MORALE, NUM_VITALS };
void  Vitals_Tick(const Skater& s);
void  Vitals_Hud();
void  Vitals_Read(const char* ini);
void  Vitals_Write(RpgIni& o);
void  Vitals_Reset();
float Vitals_Get(int which);                         // 0..100
void  Vitals_Add(int which, float points);           // an item, a challenge
// What they do to the rest; all 1 when the part is off.
float Vitals_FatigueMul();
float Vitals_RestMul();
float Vitals_PopFactor();                            // a little over 1 with adrenaline
float Vitals_XpMul();
float Vitals_MoneyMul();
float Vitals_StumbleMul(bool bigDrop);
float Vitals_InjuryMul();
