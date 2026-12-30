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
// SessionRPG -- CREW, EDITS AND RIVALS. All in menus: nobody of the crew is seen on the street. It moves with the day (goals.h): 5 minutes of play are an hour.
//
//   crew     3 skaters (Pro Skaters and FS Skaters take one of those places), 2 filmers, 2 traffic stoppers. They are signed on the street, and cost a wage
//            a day. They get hurt; who gets hurt badly retires, except pros and FS skaters.
//   clips    every trick landed clean is one, and the healthy skaters add theirs. Cars and passers-by ruin one in five; one in ten with a stopper, 3% with two.
//   edit     one a day, of the best clips: how hard they are, how different, how good the filmer is. It pays money and exposure.
//   rivals   eight crews with edits of their own: a ranking that is paid every seven days, dares, and offers to the people of the crew.
#pragma once
#include "book.h"
enum { SKATER = 1, PRO, FS, FILMER, STOPPER };
struct Member { char name[24]; int role, level, spec, hurt; bool owed; };     // role 0 = nobody; level 1..100; spec 0 flat, 1 grinds, 2 manuals; hours to heal
void Crew_Tick(const Skater& s);
void Crew_Landed(const Trick& t);
bool Crew_Candidate(Member* m);                      // somebody to sign, made up now: false when every place is taken
long Crew_Price(const Member& m);
long Crew_Wage(const Member& m);
const char* Crew_Role(int role);
int  Crew_Sign(const Member& m);                     // 0 signed, 1 not enough money, 2 no place
void Crew_Read(const char* ini);
void Crew_Write(RpgIni& o);
void Crew_Reset();
void Crew_Menu(const OmpMenuApi* api);
void Crew_EditMenu(const OmpMenuApi* api);
