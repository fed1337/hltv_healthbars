## v1.11.1 (2027-01-02)

### Fix

- readme and release icons path

## v1.11.0 (2027-01-02)

### Feat

- draw weapon icons in health bars and scoreboard

## v1.10.0 (2027-01-02)

### Feat

- add wallhack for living players on HLTV and demos

## v1.9.0 (2027-01-02)

### Feat

- add widescreen overview alignment for spectator map

## v1.8.1 (2027-01-02)

### Fix

- bound string copies and stop formatting HUD text
- stop sprite loading at the first incomplete record

### Refactor

- move scoreboard match stats into MatchRecorder
- drop stb_truetype

## v1.8.0 (2026-12-31)

### Feat

- add current and match-total dominance scoreboards

### Refactor

- rename identifiers to clang-tidy naming
- make casts and drawing coordinates explicit & fix formatting

## v1.7.0 (2026-12-30)

### Feat

- add current and match-total weapon scoreboards

### Fix

- escape percent in scoreboard header
- pixel perfect VGUI sizing for 1280x720

### Refactor

- stop sorting half, clutch, and weapon scoreboard rows by frags, deaths, and slot.
- use std::array and typed module pointer helpers

## v1.6.0 (2026-12-29)

### Feat

- add current and match-total clutch scoreboards

### Fix

- center the basic scoreboard columns, label the player column PLAYER, add titles to the score and clutch boards

### Refactor

- make integer flag checks explicit
- rename source files to snake_case

## v1.5.0 (2026-12-29)

### Feat

- save the current period into match totals with hltv_save_totals command
- add match-total scoreboard

### Fix

- swap overlay slots when hltv_swap flips team sides
- record scoreboard stats only while hltv_record is on
- compute match-total scoreboard from banked period score
- sort players like the original scoreboard

### Refactor

- include project headers explicitly instead of through pch.h

## v1.4.0 (2026-12-29)

### Feat

- add basic scoreboard for current half
- add match autofollow mode with scores and stats recorder

## v1.3.0 (2026-12-27)

### Feat

- add configurable overlay font weights

### Refactor

- remove overlay's current T/CT score from top bar (only the in-game one displayed)

## v1.2.3 (2026-12-27)

### Fix

- keep overlay above sniper scope

## v1.2.2 (2026-12-27)

### Fix

- keep swapped team names after hltv_reload

### Refactor

- replace stdafx with pch header

## v1.2.1 (2026-05-13)

### Fix

- compile error in dllmain
- dll version, readme update

## v1.2.0 (2026-05-13)

### Feat

- implement scoreboard showing each player's frags/headshots/deaths/ping

## v1.1.5 (2026-05-13)

### Fix

- skull drawing doesn't affect other sprites
- top bar drawing correctly
- clang-tidy configs incorrectly swapping parameters in fillrgba

## v1.1.4 (2026-05-13)

### Fix

- Skull sprites sometimes break after bomb planting

### Refactor

- remove unused flag in makefile calls

## v1.1.3 (2026-05-12)

### Fix

- build changelog and tag before zipping the distributable

## v1.1.2 (2026-05-12)

### Fix

- build changelog and tag after release workflow

## v1.1.1 (2026-05-12)

### Fix

- delete obsolete entry in build workflow

## v1.1.0 (2026-05-12)

### Feat

- update `CClassicHealthBar` class with new design and better indicating reloading/planting status
- add bomb and timer icons to topbar
- add possibility to adjust font weight (but haven't added command)
- display skull sprite instead of HP in case of death

### Fix

- HP number aligned to center
- use custom topbar background to solve text z-index issue

### Refactor

- remove unused `CCSPHealthBar`

## v1.0.0 (2026-05-07)

### Feat

- update setting team's flag command to only require alpha2 country code instead of full path
- team_1 is now on the left and is terrorists, team_2 is on the right and is counter-terrorists
- add build & release workflow
- add ci workflow
- update in-game spectator GUI & assets

### Fix

- strip tags stripping the wrong part of nicknames

### Refactor

- update flag images
- bump lodepng version
- update CFont class to use truetype fonts
- format code with clang-format
