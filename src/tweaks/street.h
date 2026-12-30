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
// SessionRPG -- PEOPLE ON THE STREET: after a while in one place up to three of the game's own people turn up, never in front of the camera.
//
//   one      asks for a trick, for a quarter more than usual, or wants to join the crew. On foot, next to him: R2 to talk, R2 again to say yes (held, when
//            it costs money), walking away to say no. The door of a skate shop is talked to in the same way (sponsors.h).
//   others   only watch. With people within 20 m tricks and riding earn 10% more XP and money; a fall in front of them costs 2 of morale.
// They go when he is far away, or after some minutes, when nobody is looking.
#pragma once
#include "rpg.h"
void Street_Tick(const Skater& s);
bool Street_Crowd();                                 // somebody is watching
void Street_Hud();
void Street_Talk();                                  // the words of the one he is talking to
int  Street_Prompt(SitPromptEntry* out, int cap);
void Street_Read(const char* ini);
void Street_Write(RpgIni& o);
