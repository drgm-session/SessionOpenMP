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
// SessionRPG -- THE DAY: two hours of play are one day, and every day brings three goals.
//
//   goals   $20, $35 and $60, and with all three $50 more and 10 of morale. One of them can be changed for another each day. What is not done by
//           the end of the day is simply gone.
//   extras  lines, the crowd and what people on the street add to a challenge share $150 a day. With the goals that is up to $315 a day, 20 to 25 percent
//           of what a day of skating pays.
#pragma once
#include "book.h"
void Goals_Tick(const Skater& s);
void Goals_Landed(const Trick& t);
void Goals_NewTrick();                               // one more in the book
void Goals_Line(int tricks);                         // a line came to its end
void Goals_Challenge();                              // a challenge was done
long Goals_ExtraMoney(long want);                    // how much of it the day still pays; it is taken off
long Goals_ExtraLeft();
int  Goals_Day();                                    // 1, 2, 3...
int  Goals_Hour();                                   // 0 to 23: five minutes of play each
void Goals_Hud();                                    // only with every value on
void Goals_Read(const char* ini);
void Goals_Write(RpgIni& o);
void Goals_Reset();
void Goals_Menu(const OmpMenuApi* api);
