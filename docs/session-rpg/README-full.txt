SESSION RPG - VITALS UPDATE
==============================================================================
Your skater gets tired, gets hurt, levels up, learns, earns money and has to look after himself.
An RPG layer for Session: Skate Sim.

An add-on build of SessionTweaks (part of SessionOpenMP by matsix). GPL v3.


CONTENTS
  1. From the author
  2. The pack at a glance
  3. Install
  4. Quick start
  5. Skills (XP, levels, perks, a beginner's falls)
  6. Fatigue and injuries
  7. Vitals (thirst, energy, adrenaline, fear, morale)
  8. Money and items
  9. Trick challenges
 10. Lines, daily goals and the trick book
 11. People on the street
 12. Crew, edits and rivals
 13. Sponsors and skate shops
 14. Slots for the advanced settings
 15. Difficulty
 16. The menu, the HUD, the keys and the file
 17. Known limits
 18. Credits

==============================================================================
1. FROM THE AUTHOR
==============================================================================

ABOUT THIS MOD – A PERSONAL NOTE

I made this mod after shutting down my Project Zomboid server, which I had been running for three years. And honestly? I really miss watching players suffer. So I decided to bring a little bit of that suffering into Session: Skate Sim.

This mod wouldn’t exist without SessionOpenMP and SessionTweaks by matsix. This community owes you a lot. Thank you for the incredible work you’ve put into making things like this possible.

A special thanks to my friend EaSkateVideo for lending me his legendary “Ouwie” sound when you hit your head in-game. It was a pleasure and an honour to borrow it.

A little disclaimer about how this was made:
AI was used throughout the entire coding process. The ideas, mechanics, values, numbers and percentages are mine. I’m not a programmer, and I don’t pretend to be one. I work in an IVF clinic, I’m a bit of a nerd and a wizard, and I’m passionate about skateboarding, RPGs and survival games. Literally.

I had an idea, some curiosity, and the help of AI. This is what came out of it.

Finally, this is a GPL v3 project. Do whatever you want with my mod. Modify it, improve it, break it, build on top of it. Just respect the license and give credit where it’s due.

Have fun. And try not to break your head.

==============================================================================
2. THE PACK AT A GLANCE
==============================================================================

  SKILLS               You earn XP, level up and spend points on ten skills. You start weak and
                       grow. Every 10 levels you pick a perk.
  FATIGUE & INJURIES   The price of skating hard: you get tired, falls hurt, landings can go
                       wrong. Protections soften the hits.
  VITALS               Thirst, energy, adrenaline, fear and morale.
  MONEY & ITEMS        You earn money by skating and spend it in a shop: tools, wax, water,
                       snacks, painkillers, pads... Everything is on sale from the start.
  CHALLENGES           One trick at a time to land, paid in money.
  LINES                Different tricks in a row: more XP for each one, and money at the end.
  DAILY GOALS          Three goals for every 2 hours of play, paid in money.
  TRICK BOOK           Every trick you learn is written down. The one you land most is your
                       signature.
  PEOPLE               Now and then somebody turns up on the street: one to talk to, the others
                       watch you skate.
  CREW & EDITS         Sign skaters, filmers and traffic stoppers, publish an edit a day and
                       fight eight rival crews for the ranking.
  SPONSORS             Brands that pay you, and skate shops with challenges and prizes.
  SLOTS                Nine setups of your advanced settings, one key each (vert, street...).
  DIFFICULTY           Casual, Normal or Hardcore, with one click.

Everything is in one F1 tab, "Session RPG", and every part can be switched off on its own.

HOW IT FITS TOGETHER
  * You skate and earn XP and money. Every level gives you a skill point.
  * Your advanced settings are the CEILING. At level 0 your skater only has half of what you
    have set. Each point brings a skill closer to exactly your own number and never above it.
    Your own numbers are never lost.
  * Fatigue and injuries push back: a tired or hurt skater skates worse and learns less.
  * The vitals feed that: thirst and low energy wear you out, adrenaline and morale help, fear
    makes you fall.
  * Maxing everything takes about 6 to 7 hours of skating in Normal: 100 levels, 100 points,
    ten skills at 10.

==============================================================================
3. INSTALL
==============================================================================

You need Session: Skate Sim with UE4SS and SessionOpenMP 1.3.4 (SessionTweaks comes with it).
This mod replaces the main.dll of SessionTweaks and keeps all the original tweaks.

  1. Close the game.
  2. Go to   ...\SessionGame\Binaries\Win64\Mods\SessionTweaks\dlls\
  3. Rename the existing main.dll to main.dll.bak (your backup).
  4. Copy the new main.dll into that folder.
  5. Start the game.

SOUNDS
  The items and the hit on the head can have a sound, but the sounds are not in the download yet. Put
  your own WAV files in Mods\SessionTweaks\sounds: Water, Snacks, Bandages, Beer, Painkillers, Weed,
  FirstAid, Cocaine and Head, each one .wav.

To go back: delete the new main.dll and rename the backup.

==============================================================================
4. QUICK START
==============================================================================

  * Open the game's pause menu once and close it: from then on the RPG and the game share one
    wallet.
  * Just skate. When you level up, open F1 > Session RPG > Skills & perks and click the skill
    you want to improve.
  * Bottom left: how you feel, your fatigue and your injuries. Top right: your money, your line,
    the crowd and what is in effect. Top: the challenge.
  * Somebody on the street? Walk up to him and press R2.
  * Tired? Stand still for a few seconds, sit down, or drink some water (key 1, on foot).
  * Numpad 0 hides and shows the whole HUD.
  * Everything is saved by itself.

==============================================================================
5. SKILLS
==============================================================================

HOW YOU EARN XP
  Riding (1 XP every 30 m), running, pops, landings, time in grinds and manuals, big drops.
  Lines, the trick book and people watching add more (sections 10 and 11).
  * A fall throws away the XP of the last 2-3 seconds.
  * Doing the same thing over and over pays less and less for about a minute.
  * Being tired pays up to 25% less.

LEVELS AND POINTS
  100 levels, one skill point each. Ten skills, ten points each.

THE TEN SKILLS
------------------------------------------------------------------------------
  Strength       Push force, max push speed, max sprint speed, pumping.
                 Also 2% less fatigue from EVERYTHING per point.
  Board Control  Banking, crouching bank, side impulse, grinds rotation.
  Pop            Low, high, grind and manual pop height, extra pitch.
  Scoop & Flick  Flip speed, scoop speed, extra scoop.
  Air Control    Body rotation rate, in-air board orient speed.
------------------------------------------------------------------------------
  Resistance     Less fatigue from running and falling, fewer injuries (half at 10).
  Mindset        Less fatigue from pops, grinds, manuals and drops (half at 10). It also tames
                 switch, fakie and nollie (see below).
  Landing        Falls hurt up to 20% less, less fatigue from big drops, fewer falls on them.
------------------------------------------------------------------------------
  Manuals        Fewer falls in manuals (none at 10) and less fatigue in them (half at 10).
  Grinds         Fewer falls in grinds (none at 10) and less fatigue in them (half at 10).
------------------------------------------------------------------------------
  * The first five are the game's own advanced settings: 50% of what you have set with no
    points, 100% with ten.
  * Gravity, the frictions, Pop Board to Body Distance and Big Drop Max Height are never
    touched: they are yours. (Grind Friction is only held by the Wax rule, see section 8.)
  * The fatigue cuts multiply: Strength, Mindset and Manuals all count in a manual.

PERKS
  One every 10 levels. Each skill has two and takes ONE of them, for good (until you reset).

    Strength        Marathoner: 15% less fatigue from pushing and running
                    Powerhouse: fatigue goes 20% faster
    Board Control   Locked in: 30% fewer beginner falls
                    Smooth carver: adrenaline grows 25% faster
    Pop             Explosive: 25% less fatigue from pops
                    Showman: 10% more money
    Scoop & Flick   Quick feet: adrenaline grows 20% faster
                    Clean flicks: morale rises 25% more
    Air Control     Cat reflexes: falls hurt 10% less
                    Sky high: 25% less fatigue from big drops
    Resistance      Thick skin: 20% fewer injuries
                    Fast healer: injuries heal 30% faster
    Mindset         Focus: 8% less fatigue from everything
                    Cool head: fear grows half as fast
    Manuals         Balance: 30% less fatigue in manuals
                    Counterweight: 40% fewer falls in manuals
    Grinds          Stay on: 30% less fatigue in grinds
                    Steady: 40% fewer falls in grinds
    Landing         Shock absorbers: falls hurt 10% less
                    Soft landing: fear goes 50% faster

  PRO SKATER comes by itself at level 100:
    * you never fall in manuals and grinds
    * items are free and unlimited, and the waiting between them is halved
    * 10% less fatigue, 25% faster recovery, falls hurt 10% less

A BEGINNER'S FALLS
  With no points you cannot hold a manual or a grind for long: after the first moment (0.8 s
  in a manual, 0.5 s in a grind) you may lose your balance at any time. On average a manual
  lasts about 4 seconds and a grind less than 3. Every point in Manuals or Grinds takes a
  tenth of that risk away, and at 10 you hold them from start to end.

SWITCH, FAKIE AND NOLLIE
  Both ends of a trick count, each with its own stance. With Mindset at 0, this is how often
  you fall:
                 Switch    Fakie    Nollie    Regular
    Popping        10%       6%        6%        0%
    Landing        20%      12%        0%        0%
  A 180 from regular lands in fakie, so it counts too. A nollie is landed as a regular.
  A manual rolled in switch or fakie, and a grind popped into in switch, fakie or nollie, are
  harder to hold. Every point of Mindset takes a tenth away, and at 10 it is gone.

THE MOD NEVER KNOCKS YOU DOWN TWICE IN A ROW
  After any fall you have 10 seconds in which nothing in this mod can make you fall.

==============================================================================
6. FATIGUE AND INJURIES
==============================================================================

FATIGUE goes from 0% to 100%. The numbers are for Normal, with no points in any skill.

  What tires you
    Pushing        1.5% each push, and 1.5% for every second you keep pushing
    Popping        1.5% each
    Running        about 2% per second, the faster the more (walking is free)
    Grinds and manuals   2.5% per second
    Falling        6%
    Big drops      8% for every metre over 1.5 m, 35% at most

  What takes it away
    Time. The more tired you are, the faster it goes: about 0.3% per second when you are fresh
    and 2.7% per second at the top. Twice as fast standing still, and 1.5 times faster seated.
    Ten seconds without moving do a lot. Water takes 20% off at once.

  What it does
    * Up to 25% off your push, 20% off your sprint, 15% off your pop and your flips.
    * Over 50%, you may lose your balance when you land: 12% of the time at the very top.
    * At 100%, your legs give out in grinds and manuals.
    * You learn less and get hurt more easily.

INJURIES
  A fall can hurt you if you were going fast enough:
    from  9 km/h   light    10% of the time     1 minute
    from 20 km/h   medium   22% of the time     4 minutes
    from 31 km/h   heavy    50% of the time    10 minutes
  (a little more when you are tired). It is decided when your body really hits the ground, and
  the part that hits is the part that gets hurt:

    Ankle   Slower push and run, slower flips, more fatigue in grinds and manuals.
    Knee    Slower push and run, lower pop, more fatigue in grinds and manuals.
    Wrist   More fatigue in grinds and manuals.
    Back    Slower push and run, more fatigue from everything, slower recovery.
    Head    A bit of everything (and its sound plays, if you have put one).

  SCRATCHED HANDS
    A fall over 9 km/h that injures nothing has a 20% chance of leaving you with scratched
    hands: for 1 minute your adrenaline grows 25% faster. It has no levels, it is not an
    injury, and getting it again starts the minute again.

  An injury gets weaker as it heals. It heals twice as fast standing still and 1.5 times
  faster seated. Hurting the same part again makes it longer, or worse.
  A hurt skater also loses his balance more easily when he lands, above all with a bad head
  or knee. So does anybody after a drop of more than 1.5 m: Landing takes that away.

==============================================================================
7. VITALS
==============================================================================

Each one goes from 0 to 100% and shows up on the left when it matters.

THIRST AND ENERGY
  They go down slowly, faster when you skate fast: about half an hour from full to half. Over
  50% nothing happens. Under 50% you tire faster (up to 45% more), recover slower, pop and
  push up to 10% less and learn less. Water: +35% thirst. Snacks: +40% energy. Sitting rests
  your energy.

ADRENALINE
  Grows with    a clean landing (+4), a pop (+1.5), a big drop (+6 per metre, up to +25), a
                grind or a manual (+2 per second) and speed over 18 km/h (+1.5 per second).
                Ten clean landings in a row make pops and landings count 50% more.
  At 100%       30% less fatigue, 8% more pop, 6% more push, and it hides half of your fear.
  Goes          by itself after 3 quiet seconds, and all of it with a fall.
  Faster        25% for a minute with scratched hands (section 6).

FEAR
  Every fall brings 20%. A clean landing takes 10% away, and time does the rest. At 100% you
  are twice as likely to lose your balance after a big drop, and 30% more on other landings.

MORALE
  A clean landing +1, a fall -3 (-5 with people watching), a challenge +8, the three goals of the
  day +10, beating a rival's dare +5. It goes back to 50% by itself. At 100% you earn 20% more XP
  and money and tire 15% less; at 0% it is the other way round.

PLAYING HURT
  With an injury and no painkillers you earn 10% more XP for each injury, and get hurt a
  little more easily.

Thirst, energy and morale are saved. Adrenaline and fear start from zero every time.

==============================================================================
8. MONEY AND ITEMS
==============================================================================

MONEY
  * You earn it with your XP: $0.25 for each point in Normal, a bit more or less with your
    morale. That is roughly $500 to $800 an hour, plus the challenges.
  * ONE WALLET: it is the game's own money. What you earn here can be spent in the game's skate
    shop, and what the game pays you can be spent here. The first time, open the pause menu once:
    the mod reads there how much you have, and puts the two together. It looks again every time
    you open the pause menu or buy something in the skate shop.
  * Lines, daily goals, the people who watch and the ones who ask for tricks add up to $315 for
    every 2 hours of play at most (sections 10 and 11).
  * The filmer takes $50 every time you open the replay editor (Normal). He never says no: your
    balance can go below zero, and then the shop sells you nothing until you have paid. The debt
    stays here: the game's own money never goes under zero.

THE SHOP (F1 > Session RPG > Items & shop)
  One row per item: click its name to use it, click the price to buy one. There is no limit
  to what you carry.

  Key  Item                Price   What it does
  ---  ------------------  -----   ----------------------------------------------------------
   *   T-tool               $10    1 hour: 30% fewer beginner falls in manuals and grinds
   1   Water                 $5    -20% fatigue and +35% thirst at once. One a minute
   2   Bandages             $20    Your injuries lose 10-20% of the time they have left.
                                   One every 5 minutes
   3   Beer                  $8    5 min: -30% fatigue from pops, manuals and grinds, but you
                                   wobble in manuals and grinds. Morale +20
   4   Painkillers          $50    10 min: falls hurt 30% less. Your injuries lose 20-40% of
                                   the time they have left
   5   Weed                 $70    5 min: -30% fatigue and double recovery, but pop -15% and
                                   push -10%. Morale +20
   6   First Aid           $150    Your injuries lose 50-60% of the time they have left.
                                   One a minute
   7   Cocaine              $90    10 min with no fatigue at all, then a 3 min hangover: fatigue
                                   never under 60%, slower recovery. Morale +40
   8   Snacks               $10    +40% energy. One a minute
   9   Wax                  $30    30 min: your own Grind Friction (see below)
   0   Better shoes        $130    1 hour: +1 point of Board Control, 20% fewer beginner falls
                                   and 10% less fatigue in manuals and grinds
   -   Better setup        $170    1 hour: +2 points of Pop and of Scoop & Flick, 25% fewer
                                   beginner falls in manuals and grinds
   +   Protections          $80    Pads. They take the next 5 falls that were going to hurt
                                   you: more than half of the time nothing happens, and
                                   otherwise the injury is one step lighter. One set at a time

  * The T-tool is the key to the left of the 1 (on a Spanish keyboard, the one with the º).
  * The keys are the ones of the row above the letters, not the numpad. The last two are the
    ones after the 0 on a US keyboard ( - and = ). On a Spanish keyboard they are the - next to
    the right Shift and the + next to the Enter.
  * Food, drink, medicine and drugs: only ON FOOT or SEATED. Wax, shoes, setup and protections:
    anywhere.
  * Beer, weed and cocaine do not mix, and none of them goes on top of a hangover.
  * What does nothing is not used up: no bandages without an injury, no second pair of shoes.
  * With Money switched off in Options, the shop is free.
  * Extra points never take a skill over 10, so your own settings are still the ceiling.
  * The time left of the wax, the shoes and the setup, and the hits left of the protections,
    are saved when you leave the game.

THE WAX AND THE GRIND FRICTION
  Without wax, the Grind Friction of your advanced settings is held at 10, whatever you have
  set. While the wax lasts you have your own number.

==============================================================================
9. TRICK CHALLENGES
==============================================================================

One at a time, at the top of the screen, for example "CHALLENGE: FAKIE BS HEELFLIP - $50". Do it,
land it clean (half a second without a bail) and the money is yours. The next one comes 4
seconds later. The names are the ones the game itself prints. The hard ones come with your
levels. "New challenge" in F1 gives you another one.

  * Flat tricks   regular, fakie, nollie and switch, plain or with a frontside or backside body
                  turn: 180 and 360, and up to 540 for Ollie and Nollie. Some ask for a drop of
                  0.5, 1 or 2 metres, from take-off to landing.
  * Late flips    alone, or on top of a kickflip, a heelflip or a pop shove-it in the same jump.
                  No body turn.
  * Grinds        frontside or backside, some for 5, 10 or 15 metres.
  * Manuals       Manual, Nose Manual, Switch Manual and Fakie Manual, for 3 to 15 metres.
  * Flip in       "KICKFLIP + BS BOARDSLIDE", "HEELFLIP + MANUAL - 3 M": straight into it.
  * Flip out      "BS SMITH + KICKFLIP OUT", "MANUAL + HEELFLIP OUT - 3 M": straight out of it.
                  Any stance counts for the flip out.

Harder tricks, turns, drops and metres pay more; two-part ones pay 50% more. Grabs, pressure and
primo flips, dark slides and low-pop ollies are never asked for.

==============================================================================
10. LINES, DAILY GOALS AND THE TRICK BOOK
==============================================================================

LINES
  Land different tricks one after the other without getting off the board, and each one earns
  more XP than the one before:

    2nd trick x1.2      3rd x1.5      4th x1.75      from the 5th on x2

  * Flips, grinds and manuals all count, each by its own name: kickflip in, smith, heelflip out
    are three tricks. A manual needs 2 metres.
  * Doing the same trick again keeps the line alive, but does not raise it.
  * The line ends after 8 seconds of rolling without a trick, or when you go back to a marker
    while rolling. The clock stops in the air, in a grind and in a manual.
  * Then it pays: $5 for 3 different tricks, $10 for 4, $15 for 5, and $5 more for each one after
    that, up to $40. The day has $150 of extra money for lines, crowds and the people who ask for
    tricks, all together; the XP has no limit.
  * A fall, a run out or stepping off the board loses it.
  * While it lasts you see it at the top right: "LINE X1.5 - 3 TRICKS".
  * The extra XP does not bring money with it.

DAILY GOALS (F1 > Session RPG > Daily goals)
  Two hours of play are one day. Every day brings three goals: $20, $35 and $60. Do all three and
  you get $50 more and +10 morale.
  * For example: land 30 tricks, finish a line of 4 different tricks, do one grind of 15 m. They
    ask for more as you level up.
  * You can change one of them for another each day.
  * Nothing happens if you do not finish them. The next day brings three others.
  * Only the time you play counts, and the day is saved when you leave.

THE TRICK BOOK (F1 > Session RPG > Trick book)
  Every trick you land clean goes into the book, with the number of times you have landed it. The
  book has the same tricks the challenges can ask for.

    Learned     the first time    +10 XP
    Solid       10 times          +15 XP
    Mastered    40 times          +30 XP

  * SIGNATURE TRICK: the one you have landed most, from 20 times on. It earns 50% more XP. Plain
    ollies and manuals cannot be it. If another trick passes it, that one takes its place.

==============================================================================
11. PEOPLE ON THE STREET
==============================================================================

Stay around one place for a while (about half a minute) and up to three people turn up, never in
front of your eyes. They go when you leave, or after some minutes.

  ONE OF THEM wants something. Walk up to him, on foot, and press R2 (RT; H on the keyboard).
    * A trick: he asks for one from the challenges and pays 25% more. R2 again to say yes. It takes
      the place of the challenge on your screen.
    * To join your crew: you see what he is good at, what he costs and his wage. HOLD R2 for a
      second to sign him.
    * Walk away to say no.
  THE OTHERS only watch. With people within 20 metres you see "CROWD +10%": 10% more XP and money
  for everything you do. Fall in front of them and you lose 2 of morale.

On the board R2 does what it always does.

==============================================================================
12. CREW, EDITS AND RIVALS
==============================================================================

All of it is in F1, and time is the day of section 10: 2 hours of play are 24 hours, so 5 minutes
are an hour. Nothing moves while you do not play.

THE CREW (F1 > Session RPG > Crew)
  Up to 3 skaters, 2 filmers and 2 traffic stoppers. You find them on the street.

    Who               To sign           What for
    Skater            $100 to $340      adds clips of his own
    Pro Skater        x3                the same, much better. From your level 20 on
    FS Skater         x6                very rare, and the best at everything
    Filmer            $90 to $270       the better he is, the better your edit
    Traffic stopper   $50               fewer clips ruined

  * Pros and FS Skaters take one of the 3 skater places. With a full crew you have to let somebody
    go to sign another.
  * Everybody costs a wage a day, 5% of the price ($5 a stopper). Who is not paid two days in a row
    leaves.
  * They get hurt: from one day to a week off. One in ten times it is serious and they retire,
    except Pro Skaters and FS Skaters, who never do. Stoppers get hurt the most.
  * Other crews may want one of yours. You have until the end of the day to keep him, for a quarter
    of his price. If you do not, he will probably go.

THE EDIT (F1 > Session RPG > Edits & rivals)
  Every trick you land clean is a clip, and your crew adds theirs. Cars and passers-by ruin 20% of
  them, 10% with one traffic stopper and 3% with two. The best 12 are kept.
  You can publish one edit a day, from 6 clips on. Its score, up to 100:
    half        how hard the best 8 clips are. Your signature trick counts 50% more
    a fifth     how many different ones there are
    the rest    the filming: 20 with your own phone, much more with a good filmer
  It pays $30 to $180, and 5 to 25 of the game's own exposure.

THE RIVALS
  RedBuffalo, Monstrous Energy, Baked, Towel Peralta, Flop, Santo Cruce, Trashcans and Codependent
  publish their own edits. The scores add up in a ranking of 7 days: $300, $150 and $75 for the
  first three, with 30, 15 and 8 of exposure.
  Some days one of them dares you to beat a score with your next edit: $40 plus the score, and 8 of
  exposure. There is no punishment if you do not.

==============================================================================
13. SPONSORS AND SKATE SHOPS
==============================================================================

SPONSORS (F1 > Session RPG > Sponsors)
  From 100 exposure on, a brand may offer you a contract: a discount in the game's skate shop and a
  salary a day.

    Exposure    Discount    Salary
      100         30%        $20
      300         50%        $30
      700         75%        $45
     1500        100%        $60

  * Every 7 days they want 15 challenges done, or one edit of 50 or more. If not, it is over.
  * Two contracts at most. You can ask for another brand before you sign.
  * Do not take a brand that already sponsors you in the game: this contract takes the place of
    that one, and when it ends the discount goes.

SKATE SHOPS
  On foot at the door of the game's skate shop, press R2.
  * The first time each day it offers you one of the game's own missions.
  * After that, up to three challenges a day. Each shop has its taste (grinds, flat tricks, manuals
    or late flips), and gives you an item on top of the money. Do all three for 10 of exposure.

==============================================================================
14. SLOTS FOR THE ADVANCED SETTINGS
==============================================================================

Change from your vert setup to your street setup with a key, without pausing.

  1. Set your sliders in the pause menu and confirm them.
  2. Back in the game, press Ctrl + Numpad 1-9: they are saved in that slot.
  3. Do the same for your other setups.
  4. Numpad 1-9 puts a slot on.

  * Num Lock has to be on.
  * Your skills work on top of the slot: the slot sets the ceiling.
  * If you change the settings in the pause menu, your change stays and no slot is active.
  * Gravity does not change with a slot: the game only reads it at the start.
  * If the "Keybinds" mod of UE4SS is on (Mods\mods.txt), Ctrl + Numpad 6, 7, 8 and 9 also start
    its dumps, which freeze the game for a while. Switch it off, or use slots 1 to 5.

==============================================================================
15. DIFFICULTY
==============================================================================

Three buttons at the top of the tab. You can change it whenever you like.

                              Casual    Normal    Hardcore
  Fatigue gained               x0.7       x1        x1.2
  Fatigue recovered            x1.2       x1        x0.9
  Chance of an injury          x0.5       x1        x1.5
  How long it lasts            x0.7       x1        x1.4
  Falls caused by the mod      x0.5       x1        x1.4
  XP                           x1.4       x1        x0.75
  Money that comes with XP     x1.2       x1        x0.8
  The filmer                    $25       $50       $100

==============================================================================
16. THE MENU, THE HUD, THE KEYS AND THE FILE
==============================================================================

F1 > SESSION RPG
  The difficulty, your level, points and money, "New challenge", and some groups: Skills & perks,
  Items & shop, Daily goals, Trick book, Crew, Edits & rivals, Sponsors, Slots and Options.
  Hover a button to read what it does.
  Options: switch each part on or off, the sounds, the HUD, and "Reset progress", which
  takes everything back to zero except the slots and the game's own money.

THE HUD
  Normally it only shows what matters at the moment. In Options: "every value" shows everything
  all the time, and the goals of the day; "compact" puts several values on one line. It goes away
  by itself in the replay editor and with the radial menu.

KEYS (the numpad ones with Num Lock on)
  Numpad 0                 hide and show the HUD
  1 to 9, 0, - and +       use an item (section 8)
  the key left of the 1    use a T-tool
  R2 / RT, or H            on foot: talk to somebody, or to a skate shop
  Numpad 1-9               put a slot on
  Ctrl + Numpad 1-9        save a slot
  What you type in the multiplayer chat does not use items.

THE FILE: SessionRPG.ini (next to the game's exe, in Binaries\Win64)
  Your settings, your progress, your trick book and your slots, with a word about each line. Edit
  it with the game closed. SessionRPG.bak is the file as it was the last time the game started.
  Only there: the name of your crew (CrewName), the names of the FS Skaters (FsNames, with commas
  between them), how high the people stand (PeopleHeight, in cm), the keys, and the fine tuning
  (RateFatigue, RateRecovery, RateInjuries, RateHealTime, RateFalls, RateXp, RateMoney,
  RateFilmer, RateReward: percentages on top of the difficulty, 100 = as designed, 0 = none).
  The first time, your progress and your slots are taken from SessionTweaks.ini.

==============================================================================
17. KNOWN LIMITS
==============================================================================

  * This build has not been tried in the real game yet. If something looks wrong, send
    SessionTweaks.log (Binaries\Win64). If the game crashed and you have started it again since,
    the log of the crash is SessionTweaks.previous.log.
  * A fall where nothing hits hard in 1.5 seconds counts as a slide: it never injures you.
  * ExpandedTricks also writes the push speed. If you use it with other values than the game's,
    the two can fight: switch Skills off to compare.
  * The people on the street are only for you: in multiplayer the others do not see them.
  * If your money here and in the game are not the same, open and close the pause menu.
  * The crew is not seen on the street.
  * Injuries, and the time left of food, drinks and drugs, are not saved when you leave the game.

==============================================================================
18. CREDITS
==============================================================================

SessionOpenMP / SessionTweaks by matsix. Skills, fatigue, injuries, vitals, money, items,
challenges, lines, daily goals, trick book, people, crew, edits, sponsors and slots added on
top. Licensed GPL v3 with the LICENSE-EXCEPTION of the original project.
