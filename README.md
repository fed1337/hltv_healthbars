# HLTV Health bars

[![CI](https://github.com/fed1337/hltv_healthbars/actions/workflows/ci.yml/badge.svg)](https://github.com/fed1337/hltv_healthbars/actions/workflows/ci.yml)
[![Build & Release](https://github.com/fed1337/hltv_healthbars/actions/workflows/release.yml/badge.svg)](https://github.com/fed1337/hltv_healthbars/actions/workflows/release.yml)

A tool for watching HLTV demos and live HLTV servers.
Mostly used by Counter-Strike 1.6 streamers in the 2010s.

![Screenshot of a HLTV Healthbars Overlay](assets/screenshot.webp)

<details>
<summary>More screenshots</summary>

![Current-half scoreboard](assets/screenshot2.webp)

![Clutch scoreboard](assets/screenshot3.webp)

![Weapon scoreboard](assets/screenshot4.webp)

</details>

## Features

- Set up team names and flags
- Team total score
- Autofollowing teams score
- Round & bomb timers
- Health bars
    - Side
    - Nickname
    - HP
    - Current weapon
    - Bomb/Defuse kit
    - Reloading status (Weapon icon turns orange)
    - Bomb planting (C4 icon turns orange)
- Advanced statistics (only works when autofollowing enabled)
    - Basic stats (Frags, headshots, HS %, Death, Ping) per current period and match total
    - Clutch board per player (2/3/4/5 frags in one round; 1vs1/2/3/4/5 round wins) per current period and match total
    - Weapon board per player (kills/HS by weapon) per current period and match total
    - Dominance board: 5x5 PvP kill matrix per current period and match total
- Widescreen overview fix (tested `de_dust2` should work on every map)
- Wallhack for HLTV/demo only
- High quality weapon sprites

## Quickstart

1. Download the latest release
2. Extract the archive into your counterstrike 1.6 folder (replace existing files, it's harmless,
   but you may want to make a backup first)
3. Run the game in 1280x720 resolution
4. Inject the dll in `<your game folder>/hltv_healthbars/hltv_healthbars.dll` to `hl.exe` process using
   [Extreme Injector](https://github.com/master131/extremeinjector) or any other suitable tool
5. Open in-game console (default `~`) and type `exec 720.cfg`
6. Connect to HLTV server with `hltv_connect IP` or play a demo
7. Type `hltv_help` to print available commands
8. Enjoy

Tested on

```text
Protocol version 48
Exe version 1.1.2.6 (cstrike)
Exe build: 16:05:41 Jun 15 2009 (4554)
```

Unfortunatelly, newer versions of the game are not supported (yet).

### NOTE THAT

1. You **will** get VAC-banned if connected to the game server.
2. You will **not** get VAC-banned if you play a demo or connect to HLTV server.
3. Therefore `connect` command is disabled and renamed to `hltv_connect` however, it does **not** distinguish
   between HLTV server and HLDS.

## Configuration

The overlay is configured from the in-game console. Commands and cvars use the `hltv_` prefix. Type `hltv_help` to list
them.

For 1280x720, run `exec 720.cfg`. That file sets fonts, layout, team defaults, and binds, then calls `hltv_reload`. If
you change a font, name, or position cvar by hand, run `hltv_reload` afterward.

If you do not play at 1280x720, copy `720.cfg` and adjust the position cvars.

### Teams, flags, and score

| Cvar / command                                    | Purpose                                                                                                         |
|---------------------------------------------------|-----------------------------------------------------------------------------------------------------------------|
| `hltv_team_1_name` / `hltv_team_2_name`           | Team names                                                                                                      |
| `hltv_team_1_flag <cc>` / `hltv_team_2_flag <cc>` | Flag from a country code i.e. `hltv_team_1_flag ru`                                                             |
| `hltv_team_1_score` / `hltv_team_2_score`         | Cumulative score                                                                                                |
| `hltv_swap`                                       | Swap overlay names, flags, series scores, and which side is team 1                                              |
| `hltv_increment <cvar>` / `hltv_decrement <cvar>` | Add or subtract 1, used for manual score edits                                                                  |
| `hltv_record`                                     | `1` records series scores and basic scoreboard stats; `0` freezes those values and draws the series scores gray |
| `hltv_save_totals`                                | Save the current recorded half into match totals, once                                                          |
| `hltv_clear_record`                               | Set both series scores to 0 and clear recorded stats                                                            |
| `hltv_strip_tag "<tag>"`                          | Strips this string from player nicknames                                                                        
| `hltv_clear_tags`                                 | Unstrips all previously entered tags                                                                            |

`team_1` starts as T and `team_2` starts as CT. A game side swap does not flip the teams. Press `hltv_swap` to flip team
sides and move names, flags, and series scores to the other overlay slot. A later round win is added to the slot that
currently shows the winning team. `#Game_Commencing` does not clear recorded totals.

### Recording a match

Half length is manual. The overlay does not treat round 15, a score reset, or a restart as the end of a half.

1. `hltv_record 1` when the half should start counting.
2. After the last counted round, before the restart and warmup rounds, run `hltv_save_totals`.
3. `hltv_record 0` so later kills and rounds do not change the boards or the series score.
4. `hltv_swap` if the sides changed.
5. After the restart, when the next half should start counting, `hltv_record 1` again.

Save before turning recording off if that half should enter the totals. `hltv_record 0` freezes the boards and does not
save by itself. `hltv_swap` only flips teams. A second `hltv_save_totals` does not add the same half again. Press
`hltv_record 1` after the restart, not while the saved half is still the one on screen. `hltv_clear_record` clears saved
totals, the current half, and the series scores.

### Overlay toggles

| Cvar                         | Purpose                                                     |
|------------------------------|-------------------------------------------------------------|
| `hltv_draw_topbar`           | Top bar                                                     |
| `hltv_draw_healthbars`       | Health bars                                                 |
| `hltv_draw_half_scoreboard`  | Current-half scoreboard                                     |
| `hltv_draw_total_scoreboard` | Match-total scoreboard                                      |
| `hltv_draw_half_clutch`      | Current-half clutch scoreboard                              |
| `hltv_draw_total_clutch`     | Match-total clutch scoreboard                               |
| `hltv_draw_half_weapons`     | Current-half weapon scoreboard                              |
| `hltv_draw_total_weapons`    | Match-total weapon scoreboard                               |
| `hltv_draw_half_dominance`   | Current-half dominance scoreboard                           |
| `hltv_draw_total_dominance`  | Match-total dominance scoreboard                            |
| `hltv_draw_wallhack`         | Living players through walls; works only on HLTV and demos  |
| `hltv_widescreen_overview`   | Align the native map overview with players on widescreen    |
| `hltv_enable_roundtimer`     | Round timer; the bomb timer still shows when this is off    |
| `hltv_c4timer`               | Bomb timer length in seconds; match the server `mp_c4timer` |

Use `hltv_toggle <cvar>` to flip a 0/1 cvar.

### Fonts

| Cvar                                         | Used for                                                |
|----------------------------------------------|---------------------------------------------------------|
| `hltv_general_font` / `_size` / `_weight`    | Scoreboard                                              |
| `hltv_healthbar_font` / `_size` / `_weight`  | Health-bar names and HP                                 |
| `hltv_teamname_font` / `_size` / `_weight`   | Top-bar team names                                      |
| `hltv_teamscore_font` / `_size` / `_weight`  | Top-bar series scores                                   |
| `hltv_roundtimer_font` / `_size` / `_weight` | Round and bomb timer                                    |
| `hltv_healthbar_font_yoffset`                | Vertical text offset for health bars and the scoreboard |
| `hltv_healthbar_use_engine_font`             | `1` draws health-bar text with the engine font          |

`hltv_print_available_fonts` lists installed font names. Weight `400` is regular, `700` is bold.

### Layout

`720.cfg` contains the 1280x720 positions:

- top bar: `hltv_topbar_xpos/ypos/width/height`
- team names: `hltv_team_1_name_xpos/ypos`, `hltv_team_2_name_xpos/ypos`
- flags: `hltv_flag_1_xpos/ypos`, `hltv_flag_2_xpos/ypos`
- series scores: `hltv_team_1_teamscore_xpos/ypos`, `hltv_team_2_teamscore_xpos/ypos`
- round timer: `hltv_roundtimer_xpos/ypos`
- health bars: `hltv_t_1_xpos/ypos` … `hltv_t_5_xpos/ypos`, `hltv_ct_1_xpos/ypos` … `hltv_ct_5_xpos/ypos`

Those overlay cvars are screen pixels. `cstrike/resource/UI/Spectator.res` uses VGUI units. At 1280x720 the engine
multiplies every `.res` number by `720 / 480 = 1.5`. `xpos` is the left edge.

| `.res` value    | 1280x720 screen position   |
|-----------------|----------------------------|
| `"xpos" "100"`  | `100 * 1.5 = 150`          |
| `"xpos" "c-50"` | `640 + (-50 * 1.5) = 565`  |
| `"xpos" "c46"`  | `640 + (46 * 1.5) = 709`   |
| `"xpos" "r40"`  | `1280 - (40 * 1.5) = 1220` |
| `"wide" "4"`    | `4 * 1.5 = 6`              |
| `"ypos" "20"`   | `20 * 1.5 = 30`            |
| `"tall" "40"`   | `40 * 1.5 = 60`            |

To place a control at a chosen screen pixel, divide back by `1.5`:

- plain `xpos`: `screen_x / 1.5`
- `c` offset: `(screen_x - 640) / 1.5`
- `r` offset: `(1280 - screen_x) / 1.5`
- `wide` / `tall` / `ypos`: `screen_size / 1.5`

Example: a 6 px line whose left edge should sit at screen `709` is `"xpos" "c46"` and `"wide" "4"`.

### Default binds in `720.cfg`

| Key                     | Command                                         |
|-------------------------|-------------------------------------------------|
| `TAB`                   | Hold to show the current-half scoreboard        |
| `SHIFT`                 | Hold to show the match-total scoreboard         |
| `[`                     | Hold to show the current-half clutch scoreboard |
| `]`                     | Hold to show the match-total clutch scoreboard  |
| `;`                     | Hold to show the current-half weapon scoreboard |
| `'`                     | Hold to show the match-total weapon scoreboard  |
| `.`                     | Hold to show the current-half dominance board   |
| `/`                     | Hold to show the match-total dominance board    |
| `F9`                    | Toggle `hltv_record`                            |
| `Insert` / `Delete`     | Increment / decrement team 1 series score       |
| `Page Up` / `Page Down` | Increment / decrement team 2 series score       |
| `End`                   | `hltv_swap`                                     |
| `\`                     | `hltv_save_totals`                              |
| `I`                     | `hltv_reload`                                   |
| `Home`                  | Toggle overview                                 |

### Other commands

| Command             | Purpose                                                        |
|---------------------|----------------------------------------------------------------|
| `hltv_help`         | List commands and cvars                                        |
| `hltv_reload`       | Reload fonts, positions, and team names from cvars             |
| `hltv_connect <ip>` | Connect through the plugin command; plain `connect` is blocked |

## Building from source

1. Clone this repo with `git clone --recursive https://github.com/ValveSoftware/hltv_healthbars.git`
2. Use a Win32/x86 toolchain. CMake and Ninja must be on `PATH`.
3. Configure, then build, check, or fix:

```text
cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build --target hltv_healthbars
cmake --build build --target format
cmake --build build --target tidy
cmake --build build --target fix
```

On Windows, configure from an x86 Native Tools / Visual Studio developer prompt so Ninja picks the 32-bit compiler.

## License

This project is licensed under the GNU Affero General Public License v3.0. See [LICENSE](LICENSE).

## Contributing

Issues and pull requests are welcome in any form

## References

Most of the code is based on the source code once published on gamedeception.net by some dick jones.
The original code is stored in kallkod branch along with some references.

I believe that's the original post was on currently unavailable page 5 of this thread:

- https://web.archive.org/web/20120107075444/http://www.gamedeception.net/threads/22277-Healthbars/page4
- https://web.archive.org/web/20120106231641/http://www.gamedeception.net/threads/22277-Healthbars/page3
- https://web.archive.org/web/20120106231250/http://www.gamedeception.net/threads/22277-Healthbars/page2

Health bar design heavily inspired by [RomkaNAT version](https://www.youtube.com/watch?v=5ZpKHmD9ApE)

Country flags are provided by awesome [hampusborgos](https://github.com/hampusborgos/country-flags)

Timer icon is provided by [Fontawesome](https://github.com/FortAwesome/Font-Awesome)
