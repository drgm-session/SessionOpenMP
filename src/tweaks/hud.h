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
// SessionRPG -- ON SCREEN. Two columns, a line at the top and the messages, all in the game's own text widget, white and in CAPITALS.
//
//   left    bottom-left, stacked upwards: the vitals, the fatigue and the injuries
//   right   top-right, stacked downwards: the money and what is in effect
//   top     the challenge
//   middle  the messages, newest last
//   talk    low in the middle: the person he is talking to
// Every line is pinned by its own edge (left lines by the left one, right lines by the right one) and measured by the engine, so a column is
// a straight line whatever the words are. Each part adds its lines when it is asked (see Hud_Tick); the layout lives here and only here.
// Numpad 0 hides everything but the messages. In the replay and prop editors nothing is shown.
#pragma once
#include "rpg.h"
void Hud_Say(const char* fmt, ...);                  // GAME THREAD: a message in the middle, a few seconds
void Hud_Left(const char* fmt, ...);                 // one line of a column, from a part's own Xxx_Hud()
void Hud_Right(const char* fmt, ...);
void Hud_Top(const char* fmt, ...);
void Hud_Talk(const char* fmt, ...);                 // what somebody says, low in the middle; up to three lines
void Hud_Tick(const Skater& s);                      // the last thing of the tick; without a skater it only hides
void Hud_Stalled();                                  // the pump has stopped: off the screen now
void Hud_Read(const char* ini);
void Hud_Write(RpgIni& o);
