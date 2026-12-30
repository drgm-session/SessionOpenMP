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
// SessionRPG -- THE TRICK BOOK: every trick landed clean, by the name the game gives it, and how many times.
//
//   learned    the first time: 10 XP          solid   10 times: 15 XP          mastered   40 times: 30 XP
//   signature  the one landed most, 20 times at least (plain ollies and manuals do not count): it earns half as much XP again
// The XP of the book is only XP: no money comes with it.
#pragma once
#include "rpg.h"
struct Trick {                                       // something that has just been landed clean (challenges.cpp tells it)
    const char* name;                                // the game's own, in capitals
    int   kind, stance, halves;                      // 0 a jump, 1 a grind, 2 a manual; 0 regular, 1 fakie, 2 nollie, 3 switch; half turns of the body
    bool  listed, combo;                             // one of the tricks of the book; a flip straight into or out of a grind or a manual
    float drop, meters, secs;                        // cm; of a grind or a manual
    float worth; bool signature;                     // how hard it is (15 to 150); it is his signature trick
};
bool  Book_Landed(const Trick& t);                   // true: it is the signature trick
void  Book_Total(int tricks);                        // how many the game has to learn, once they are known
int   Book_Left();                                   // tricks still to learn (0 before the total is known)
void  Book_Read(const char* ini);
void  Book_Write(RpgIni& o);
void  Book_Reset();
void  Book_Menu(const OmpMenuApi* api);
