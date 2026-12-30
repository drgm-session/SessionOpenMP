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
// SessionRPG -- THE GAME'S ADVANCED SETTINGS: the limits the RPG puts on them, and nine slots of the player's own.
//
// Every gameplay slider of the pause menu lives on the skater as one flat block of floats (ASkaterCharacterBase::_advancedSettings,
// 0x74 bytes at +0x998). Two things are done with it, here and nowhere else:
//   the limits  each tick the parts say how much of a setting the skater has (skills, fatigue, injuries, items); the product is applied
//               to the player's own number, which is a CEILING and is always remembered and put back. A number on the skater that is not
//               the one written last is the player's (or the game's) again and becomes the new ceiling.
//   the slots   Ctrl + Numpad 1..9 keeps the player's own numbers in a slot, Numpad 1..9 puts a slot on the skater, live, no pause. A slot that is
//               on goes back on when the game resets the settings at a spawn.
// Gravity, the frictions, Pop Board to Body Distance and Big Drop Max Height are never lowered; Grinds Friction is only held by the Wax rule.
#pragma once
#include "rpg.h"

enum {                                               // the settings by their place on the skater, in the order of the game's page
    ADV_PUSH_FORCE = 0x99c, ADV_MAX_PUSH = 0x9a0, ADV_BANKING = 0x9a8, ADV_CROUCH_BANKING = 0x9ac,
    ADV_LOW_POP = 0x9b4, ADV_HIGH_POP = 0x9b8, ADV_GRIND_POP = 0x9bc, ADV_MANUAL_POP = 0x9c0, ADV_BODY_ROTATION = 0x9c4, ADV_CATCH_ORIENT = 0x9cc,
    ADV_FLIP_SPEED = 0x9d0, ADV_SCOOP_SPEED = 0x9d8, ADV_GRIND_FRICTION = 0x9e0, ADV_GRIND_ROTATION = 0x9e4, ADV_SIDE_IMPULSE = 0x9f4,
    ADV_EXTRA_PITCH = 0x9f8, ADV_EXTRA_SCOOP = 0x9fc, ADV_PUMPING = 0xa04, ADV_MAX_SPRINT = 0xa08
};
void Adv_Scale(int setting, float factor);           // during a tick: he has this much of it (the factors of the parts multiply)
void Adv_Hold(int setting, float value);             // during a tick: held at this number, whatever the player set
void Adv_Begin(const Skater& s);                     // before the parts: nothing asked yet
void Adv_Tick(const Skater& s);                      // after them: the slots' keys, then the numbers go on the skater
void Adv_Read(const char* ini);
void Adv_Write(RpgIni& o);
void Adv_Menu(const OmpMenuApi* api);
