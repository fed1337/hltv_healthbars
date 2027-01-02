#include "pch.h"
#include <array>
#include "c_commands.h"
#include "con_vars.h"
#include "font.h"
#include "helpers.h"
#include "match_recorder.h"
#include "commands.h"
#include "dllmain.h"
#include "hud_redraw.h"
#include "hud_globals.h"
#include "positions.h"
#include "snabbmakaroner.h"
#include "sprite.h"
#include "strip_tags.h"
#include "textures.h"
#include "user_messages.h"
#include "weapon_icons.h"

auto commands = new Commands();
auto cvars = new ConVars();

// Lists all commands & convars that we've registered
void PrintHelp() {
    CONPRINTF("Commands:\r\n");
    commands->PrintHelp();
    CONPRINTF("Cvars:\r\n");
    cvars->PrintHelp();
}

// reload everything not accessed directly through a cvar
void CmdHudReload() {
    delete positions.ct_positions;
    delete positions.t_positions;

    positions.ct_positions = new Pos[5];
    positions.t_positions = new Pos[5];

    positions.team_1_name_pos.x = static_cast<int>(ConVars::GetConVarFloat("team_1_name_xpos"));
    positions.team_1_name_pos.y = static_cast<int>(ConVars::GetConVarFloat("team_1_name_ypos"));

    positions.team_2_name_pos.x = static_cast<int>(ConVars::GetConVarFloat("team_2_name_xpos"));
    positions.team_2_name_pos.y = static_cast<int>(ConVars::GetConVarFloat("team_2_name_ypos"));

    positions.topbar_pos.x = static_cast<int>(ConVars::GetConVarFloat("topbar_xpos"));
    positions.topbar_pos.y = static_cast<int>(ConVars::GetConVarFloat("topbar_ypos"));

    positions.flag_1_pos.x = static_cast<int>(ConVars::GetConVarFloat("flag_1_xpos"));
    positions.flag_1_pos.y = static_cast<int>(ConVars::GetConVarFloat("flag_1_ypos"));

    positions.flag_2_pos.x = static_cast<int>(ConVars::GetConVarFloat("flag_2_xpos"));
    positions.flag_2_pos.y = static_cast<int>(ConVars::GetConVarFloat("flag_2_ypos"));

    positions.round_timer_pos.x = static_cast<int>(ConVars::GetConVarFloat("roundtimer_xpos"));
    positions.round_timer_pos.y = static_cast<int>(ConVars::GetConVarFloat("roundtimer_ypos"));

    positions.team_1_team_score_pos.x = static_cast<int>(ConVars::GetConVarFloat("team_1_teamscore_xpos"));
    positions.team_1_team_score_pos.y = static_cast<int>(ConVars::GetConVarFloat("team_1_teamscore_ypos"));

    positions.team_2_team_score_pos.x = static_cast<int>(ConVars::GetConVarFloat("team_2_teamscore_xpos"));
    positions.team_2_team_score_pos.y = static_cast<int>(ConVars::GetConVarFloat("team_2_teamscore_ypos"));

    std::array<char, 64> buffer{};
    for (int i = 0; i < 5; i++) {
        snprintf(buffer.data(), buffer.size(), "ct_%d_xpos", i + 1);
        positions.ct_positions[i].x = static_cast<int>(ConVars::GetConVarFloat(buffer.data()));

        snprintf(buffer.data(), buffer.size(), "ct_%d_ypos", i + 1);
        positions.ct_positions[i].y = static_cast<int>(ConVars::GetConVarFloat(buffer.data()));

        snprintf(buffer.data(), buffer.size(), "t_%d_xpos", i + 1);
        positions.t_positions[i].x = static_cast<int>(ConVars::GetConVarFloat(buffer.data()));

        snprintf(buffer.data(), buffer.size(), "t_%d_ypos", i + 1);
        positions.t_positions[i].y = static_cast<int>(ConVars::GetConVarFloat(buffer.data()));
    }

    hud_vars.clan_names[0] = ConVars::GetConVarString("team_1_name");
    hud_vars.clan_names[1] = ConVars::GetConVarString("team_2_name");

    font_general.SetFont(ConVars::GetConVarString("general_font"));
    font_general.SetSize(static_cast<int>(ConVars::GetConVarFloat("general_font_size")));
    font_general.SetWeight(static_cast<int>(ConVars::GetConVarFloat("general_font_weight")));

    font_health_bar.SetFont(ConVars::GetConVarString("healthbar_font"));
    font_health_bar.SetSize(static_cast<int>(ConVars::GetConVarFloat("healthbar_font_size")));
    font_health_bar.SetWeight(static_cast<int>(ConVars::GetConVarFloat("healthbar_font_weight")));

    font_round_timer.SetFont(ConVars::GetConVarString("roundtimer_font"));
    font_round_timer.SetSize(static_cast<int>(ConVars::GetConVarFloat("roundtimer_font_size")));
    font_round_timer.SetWeight(static_cast<int>(ConVars::GetConVarFloat("roundtimer_font_weight")));

    font_team_score.SetFont(ConVars::GetConVarString("teamscore_font"));
    font_team_score.SetSize(static_cast<int>(ConVars::GetConVarFloat("teamscore_font_size")));
    font_team_score.SetWeight(static_cast<int>(ConVars::GetConVarFloat("teamscore_font_weight")));

    font_team_names.SetFont(ConVars::GetConVarString("teamname_font"));
    font_team_names.SetSize(static_cast<int>(ConVars::GetConVarFloat("teamname_font_size")));
    font_team_names.SetWeight(static_cast<int>(ConVars::GetConVarFloat("teamname_font_weight")));

    ReinitializeFonts();
    InitializeSprites();
    LoadWeaponIcons();

    CONPRINTF("HUD reloaded.\r\n");
}

// increment/decrement cvar, helpers for setting the scores
void CmdIncrement() {
    if (ARGC != 2) {
        CONPRINTF("Usage %s <ConVar>\r\n", ARGV(0));
        return;
    }
    ENGINE.Cvar_SetValue(ARGV(1), ENGINE.pfnGetCvarFloat(ARGV(1)) + 1);
}
void CmdDecrement() {
    if (ARGC != 2) {
        CONPRINTF("Usage %s <ConVar>\r\n", ARGV(0));
        return;
    }
    ENGINE.Cvar_SetValue(ARGV(1), ENGINE.pfnGetCvarFloat(ARGV(1)) - 1);
}
// toggle cvar 0/1
void CmdToggle() {
    if (ARGC != 2) {
        CONPRINTF("Usage %s <ConVar>\r\n", ARGV(0));
        return;
    }
    ENGINE.Cvar_SetValue(ARGV(1), static_cast<float>(static_cast<int>(ENGINE.pfnGetCvarFloat(ARGV(1))) ^ 1));
}

void SetTeam1Flag() {
    std::array<char, MAX_PATH> flag_path{};

    // Construct the path: <plugin_path>/flags/<input>.png
    // Using _snprintf to ensure we never exceed MAX_PATH
    _snprintf(flag_path.data(), flag_path.size(), "%sflags/%s.png", plugin_path, ARGV(1));
    flag_path[MAX_PATH - 1] = '\0'; // Manual null-termination safety

    if (Helpers::FileExists(flag_path.data())) {
        unsigned int old_texture = hud_vars.team1_flag.tex_id;

        // Load the new texture
        unsigned int new_texture = LOAD_TEXTURE(hud_vars.team1_flag, flag_path.data());

        // Only delete the old texture if the new one loaded successfully
        if (new_texture != 0) {
            hud_vars.team1_flag.tex_id = new_texture;
            if (old_texture != 0) {
                glDeleteTextures(1, &old_texture);
            }
        }
    } else {
        CONPRINTF("Error - Flag file '%s' not found", flag_path.data());
    }
}

void SetTeam2Flag() {
    std::array<char, MAX_PATH> flag_path{};
    _snprintf(flag_path.data(), flag_path.size(), "%sflags/%s.png", plugin_path, ARGV(1));
    flag_path[MAX_PATH - 1] = '\0';

    if (Helpers::FileExists(flag_path.data())) {
        unsigned int old_texture = hud_vars.team2_flag.tex_id;

        // Load the new texture
        unsigned int new_texture = LOAD_TEXTURE(hud_vars.team2_flag, flag_path.data());

        // Only delete the old texture if the new one loaded successfully
        if (new_texture != 0) {
            hud_vars.team2_flag.tex_id = new_texture;
            if (old_texture != 0) {
                glDeleteTextures(1, &old_texture);
            }
        }
    } else {
        CONPRINTF("Error - Flag file '%s' not found", flag_path.data());
    }
}

// switch the scores around
// positions swapped through the cfg
void CmdSwap() {
    float score1 = ConVars::GetConVarFloat("team_1_score");
    float score2 = ConVars::GetConVarFloat("team_2_score");
    ConVars::SetValue("team_1_score", score2);
    ConVars::SetValue("team_2_score", score1);

    // Swap the name cvars themselves so hltv_reload keeps the swapped names.
    // Build 4554 has no Cvar_Set; swap the engine-owned string pointers instead.
    cvar_s *name_cvar_1 = ENGINE.pfnGetCvarPointer("hltv_team_1_name");
    cvar_s *name_cvar_2 = ENGINE.pfnGetCvarPointer("hltv_team_2_name");
    if ((name_cvar_1 != nullptr) && (name_cvar_2 != nullptr)) {
        swap(name_cvar_1->string, name_cvar_2->string);
        swap(name_cvar_1->value, name_cvar_2->value);
    }

    swap(hud_vars.clan_scores[0], hud_vars.clan_scores[1]);
    hud_vars.clan_names[0] = ConVars::GetConVarString("team_1_name");
    hud_vars.clan_names[1] = ConVars::GetConVarString("team_2_name");
    swap(hud_vars.team1_flag, hud_vars.team2_flag);
    MatchRecorder::OnOverlaySwap();

    CONPRINTF("Teams swapped.\r\n");
}

void CmdClearRecord() {
    MatchRecorder::Clear();
    CONPRINTF("Match record cleared.\r\n");
}

void CmdSaveTotals() {
    if (MatchRecorder::SaveTotals() != 0) {
        CONPRINTF("Current half saved to match totals.\r\n");
    } else {
        CONPRINTF("Current half is already saved to match totals.\r\n");
    }
}

// adds a substr to be stripped
void CmdStripTag() {
    if (ARGC != 2) {
        CONPRINTF("Usage %s <String>\r\n", ARGV(0));
        return;
    }
    AddTag(ARGV(1));
    CONPRINTF("Tag added\r\n");
}
// clears tags, restores names
void CmdClearTags() {
    ClearTags();
    CONPRINTF("All tags cleared\r\n");
}

// just added this to prevent others and myself from getting tempted by game invites or to otherwise wander off to
// VAC-servers
void HookConnect() { CONPRINTF("**Use the plugin-specific command to connect**\r\n"); }

// Display available fonts
char font_buffer[128]; // NOLINT(modernize-avoid-c-arrays)
int CALLBACK EnumFontFamiliesExProc(ENUMLOGFONTEX *lpelfe, NEWTEXTMETRICEX *lpntme,
                                    int FontType, // NOLINT(readability-identifier-naming)
                                    LPARAM lParam) { // NOLINT(readability-identifier-naming)
    if ((strcmp(font_buffer, reinterpret_cast<char *>(lpelfe->elfFullName)) == 0) || lpelfe->elfFullName[0] == '@') {
        return 1;
    }

    CONPRINTF("%s\n", lpelfe->elfFullName);
    snprintf(font_buffer, sizeof(font_buffer), "%s", reinterpret_cast<char *>(lpelfe->elfFullName));
    return 1;
}
void PrintAvailableFonts() {
    CONPRINTF("Available fonts (use them exactly as they appear on each line)\r\n");

    ZeroMemory(&font_buffer, sizeof(font_buffer));

    HDC hdc = GetDC(nullptr);

    LOGFONT lf = {0, 0, 0, 0, 0, 0, 0, 0, DEFAULT_CHARSET, 0, 0, 0, 0, 0};
    EnumFontFamiliesEx(hdc, &lf, reinterpret_cast<FONTENUMPROC>(EnumFontFamiliesExProc), 0, 0);
    ReleaseDC(nullptr, hdc);
}

void Debug() {
    CONPRINTF("unhooking\n");
    UnhookUserMessages();
}

void RegisterCommands() {
    // Fonts
    cvars->AddConVar("healthbar_font_yoffset", "0", "Vertical pixel offset for health-bar text");
    cvars->AddConVar("healthbar_use_engine_font", "1",
                     "Draw health-bar text with the engine font (1) or overlay font (0)");
    cvars->AddConVar("general_font", "Verdana", "Font used for general overlay text such as the scoreboard");
    cvars->AddConVar("healthbar_font", "Verdana", "Font used for health-bar names and HP");
    cvars->AddConVar("roundtimer_font", "Verdana", "Font used for the round and bomb timer");
    cvars->AddConVar("teamscore_font", "Verdana", "Font used for cumulative team scores");
    cvars->AddConVar("teamname_font", "Verdana", "Font used for team names on the top bar");

    // Sizes
    cvars->AddConVar("general_font_size", "22", "Point size of the general overlay font");
    cvars->AddConVar("healthbar_font_size", "18", "Point size of the health-bar font");
    cvars->AddConVar("roundtimer_font_size", "22", "Point size of the round timer font");
    cvars->AddConVar("teamscore_font_size", "26", "Point size of the cumulative team score font");
    cvars->AddConVar("teamname_font_size", "38", "Point size of the team name font");

    cvars->AddConVar("general_font_weight", "700", "Font weight, 400=regular, 700=bold");
    cvars->AddConVar("healthbar_font_weight", "700", "Font weight, 400=regular, 700=bold");
    cvars->AddConVar("roundtimer_font_weight", "700", "Font weight, 400=regular, 700=bold");
    cvars->AddConVar("teamscore_font_weight", "700", "Font weight, 400=regular, 700=bold");
    cvars->AddConVar("teamname_font_weight", "700", "Font weight, 400=regular, 700=bold");

    commands->AddCommand("debug_cmd", "Unhook overlay user messages (debug)", Debug);
    cvars->AddConVar("debug_cvar", "debug", "Unused debug cvar");

    // Rename connect => dj_connect, let connect display a message
    void *connect_fn = Commands::HookCommand("connect", HookConnect);
    commands->AddCommand("connect", "Original connect handler; the default connect command is blocked", connect_fn);

    commands->AddCommand("help", "List registered overlay commands and cvars", PrintHelp);
    commands->AddCommand("reload", "Reload overlay positions, fonts, and team names from cvars", CmdHudReload);

    commands->AddCommand("strip_tag", "Hide a tag in player names, e.g. hltv_strip_tag [TAG]", CmdStripTag);
    commands->AddCommand("clear_tags", "Remove all stripped name tags", CmdClearTags);
    commands->AddCommand("swap", "Swap team names, flags, and cumulative scores", CmdSwap);
    commands->AddCommand("clear_record", "Clear recorded scores and stats", CmdClearRecord);
    commands->AddCommand("save_totals", "Save the current recorded half into match totals", CmdSaveTotals);

    commands->AddCommand("increment", "Add 1 to a numeric cvar, e.g. hltv_increment hltv_team_1_score", CmdIncrement);
    commands->AddCommand("decrement", "Subtract 1 from a numeric cvar, e.g. hltv_decrement hltv_team_1_score",
                         CmdDecrement);
    commands->AddCommand("toggle", "Toggle a 0/1 cvar, e.g. hltv_toggle hltv_draw_half_scoreboard", CmdToggle);

    commands->AddCommand("print_available_fonts", "List installed fonts that can be used in font cvars",
                         PrintAvailableFonts);

    cvars->AddConVar("c4timer", "30", "Bomb timer length in seconds; match server mp_c4timer");

    cvars->AddConVar("enable_roundtimer", "1", "Draw the overlay round timer (1=on, 0=off); bomb timer still shows");
    cvars->AddConVar("draw_topbar", "0", "Draw the top bar (1=on, 0=off)");
    cvars->AddConVar("draw_healthbars", "0", "Draw player health bars (1=on, 0=off)");
    cvars->AddConVar("draw_half_scoreboard", "0", "Draw the current-half basic scoreboard (1=on, 0=off)");
    cvars->AddConVar("draw_total_scoreboard", "0", "Draw the match-total basic scoreboard (1=on, 0=off)");
    cvars->AddConVar("draw_half_clutch", "0", "Draw the current-half clutch scoreboard (1=on, 0=off)");
    cvars->AddConVar("draw_total_clutch", "0", "Draw the match-total clutch scoreboard (1=on, 0=off)");
    cvars->AddConVar("draw_half_weapons", "0", "Draw the current-half weapon scoreboard (1=on, 0=off)");
    cvars->AddConVar("draw_total_weapons", "0", "Draw the match-total weapon scoreboard (1=on, 0=off)");
    cvars->AddConVar("draw_half_dominance", "0", "Draw the current-half dominance scoreboard (1=on, 0=off)");
    cvars->AddConVar("draw_total_dominance", "0", "Draw the match-total dominance scoreboard (1=on, 0=off)");
    cvars->AddConVar("draw_wallhack", "0", "Show living players through walls, HLTV and demos only (1=on, 0=off)");
    cvars->AddConVar("widescreen_overview", "0",
                     "Align the native map overview with players on widescreen (1=on, 0=off)");
    cvars->AddConVar("record", "0", "Record match stats and follow round wins (1=on, 0=off)");

    commands->AddCommand("team_1_flag", "Set team 1 flag from a country code, e.g. hltv_team_1_flag ru", SetTeam1Flag);
    commands->AddCommand("team_2_flag", "Set team 2 flag from a country code, e.g. hltv_team_2_flag us", SetTeam2Flag);

    // team names
    cvars->AddConVar("team_1_name", "Team 1", "Team 1 display name on the top bar");
    cvars->AddConVar("team_2_name", "Team 2", "Team 2 display name on the top bar");

    // cumulative / series scores
    cvars->AddConVar("team_1_score", "0", "Team 1 cumulative / series score");
    cvars->AddConVar("team_2_score", "0", "Team 2 cumulative / series score");

    // positions
    cvars->AddConVar("team_1_name_xpos", "0", "Team 1 name X position");
    cvars->AddConVar("team_1_name_ypos", "0", "Team 1 name Y position");

    cvars->AddConVar("team_2_name_xpos", "0", "Team 2 name X position");
    cvars->AddConVar("team_2_name_ypos", "0", "Team 2 name Y position");

    cvars->AddConVar("topbar_xpos", "0", "Top bar background X position");
    cvars->AddConVar("topbar_ypos", "0", "Top bar background Y position");
    cvars->AddConVar("topbar_width", "0", "Top bar background width in pixels");
    cvars->AddConVar("topbar_height", "0", "Top bar background height in pixels");

    cvars->AddConVar("flag_1_xpos", "0", "Team 1 flag X position");
    cvars->AddConVar("flag_1_ypos", "0", "Team 1 flag Y position");
    cvars->AddConVar("flag_2_xpos", "0", "Team 2 flag X position");
    cvars->AddConVar("flag_2_ypos", "0", "Team 2 flag Y position");

    cvars->AddConVar("roundtimer_xpos", "0", "Round timer X position");
    cvars->AddConVar("roundtimer_ypos", "0", "Round timer Y position");

    cvars->AddConVar("team_1_teamscore_xpos", "0", "Team 1 cumulative score X position");
    cvars->AddConVar("team_1_teamscore_ypos", "0", "Team 1 cumulative score Y position");

    cvars->AddConVar("team_2_teamscore_xpos", "0", "Team 2 cumulative score X position");
    cvars->AddConVar("team_2_teamscore_ypos", "0", "Team 2 cumulative score Y position");

    // HP bar positions
    const size_t text_size = 64;
    for (int i = 0; i < 5; i++) {
        char *temp = new char[text_size];
        snprintf(temp, text_size, "ct_%d_xpos", i + 1);
        char *desc = new char[text_size];
        snprintf(desc, text_size, "CT player %d health bar X position", i + 1);
        cvars->AddConVar(temp, "0", desc);

        temp = new char[text_size];
        snprintf(temp, text_size, "ct_%d_ypos", i + 1);
        desc = new char[text_size];
        snprintf(desc, text_size, "CT player %d health bar Y position", i + 1);
        cvars->AddConVar(temp, "0", desc);

        temp = new char[text_size];
        snprintf(temp, text_size, "t_%d_xpos", i + 1);
        desc = new char[text_size];
        snprintf(desc, text_size, "T player %d health bar X position", i + 1);
        cvars->AddConVar(temp, "0", desc);

        temp = new char[text_size];
        snprintf(temp, text_size, "t_%d_ypos", i + 1);
        desc = new char[text_size];
        snprintf(desc, text_size, "T player %d health bar Y position", i + 1);
        cvars->AddConVar(temp, "0", desc);
    }
}
