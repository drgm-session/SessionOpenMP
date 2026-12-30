# Session RPG - Vitals Update

An RPG add-on for **Session: Skate Sim** (PC): level up your skater, take care of him, earn money and
complete trick challenges.

It is a modified version of **SessionTweaks**, part of
[SessionOpenMP by matsix](README-SessionOpenMP.md) (based on release 1.3.4). All the multiplayer and the
rest of SessionTweaks are his work.

> **Preliminary, not tried in the real game yet.** This is an unofficial fork: please send problems with the RPG here,
> not to matsix. For the original mod go to [matsixx/SessionOpenMP](https://github.com/matsixx/SessionOpenMP).

## Install

1. Install [SessionOpenMP 1.3.4](https://github.com/matsixx/SessionOpenMP/releases/tag/v1.3.4), which brings SessionTweaks.
2. Close the game and go to `SessionGame\Binaries\Win64\Mods\SessionTweaks\dlls`.
3. Rename `main.dll` to `main.dll.bak`, and copy the `main.dll` of this fork there. To go back, undo that.

The sounds are not in the download yet: [the full README](docs/session-rpg/README-full.txt) says how to add your own.

## What it adds

- **Skills and levels:** you start as a beginner and improve from level 0 to 100, with perks.
- **Injuries and fatigue:** falls hurt the part that hits the ground, and it takes time to heal.
- **Vitals:** thirst, energy, adrenaline, fear and morale.
- **Career and items:** money, a shop, and things to eat, drink and use.
- **Trick challenges:** flat tricks, late flips, grinds, manuals and combos, for money.
- **Lines, daily goals and a trick book:** more XP for different tricks in a row, three goals a day, and a
  signature trick.
- **One wallet:** the RPG and the game's own skate shop share the money.
- **People on the street:** somebody asks for a trick or wants to join you, and the others watch.
- **Crew, edits and rivals:** sign people, publish an edit a day and climb a weekly ranking.
- **Sponsors and skate shops:** contracts with a salary, and challenges with prizes.
- **Setting slots:** save and switch your advanced settings.

Everything is explained in [the full README](docs/session-rpg/README-full.txt), and the main changes are in
[the release notes](docs/session-rpg/RELEASE-NOTES.txt).

## Build

Only `main.dll` of SessionTweaks is needed. With Visual Studio 2022, in Developer PowerShell:

```
cmake -B build -DEOS_SDK=<path to the EOS SDK>
cmake --build build --config Release --target tweaks_mod
```

Copy `build\tweaks\Release\main.dll` to `SessionGame\Binaries\Win64\Mods\SessionTweaks\dlls\`.

## Where the code is

The RPG is in `src/tweaks`: `rpg`, `skills`, `injury`, `vitals`, `items`, `career`, `challenges`, `lines`,
`goals`, `book`, `street`, `crew`, `sponsors`, `game`, `hud` and `adv_settings`. The other files of that folder that changed have only small hooks into it.

## License

GPL v3 with the additional permission in [LICENSE-EXCEPTION.txt](LICENSE-EXCEPTION.txt), the same as
SessionOpenMP. Modified in December 2026. See [LICENSE](LICENSE).
