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
// SessionRPG -- LINES: different tricks one after the other without leaving the board.
//
//   XP     the 2nd different trick earns x1.2, the 3rd x1.5, the 4th x1.75, from the 5th on x2. Only the XP of the tricks, and no money with it.
//          The same trick again keeps the line alive and does not raise it.
//   end    8 seconds of rolling without another trick, or a marker used while rolling. Three different
//          ones pay $5, and $5 more each one after that, up to $40
//   lost   a fall, a run out, stepping off the board, or going back to a marker in the air
#pragma once
#include "book.h"
void Lines_Tick(const Skater& s);
void Lines_Landed(const Trick& t);
void Lines_Hud();
void Lines_Reset();
