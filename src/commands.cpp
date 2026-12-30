#include "pch.h"
#include <array>
#include "c_commands.h"
#include "con_vars.h"
#include "font.h"
#include "helpers.h"
#include "scoreboard.h"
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

auto commands = new CCommands();
auto cvars = new CConVars();

// Lists all commands & convars that we've registered
void PrintHelp() {
    CONPRINTF("Commands:\r\n");
    commands->printHelp();
    CONPRINTF("Cvars:\r\n");
    cvars->printHelp();
}

// reload everything not accessed directly through a cvar
void cmd_HUD_Reload() {
    delete g_Positions.iArrPosCT;
    delete g_Positions.iArrPosT;

    g_Positions.iArrPosCT = new pos_s[5];
    g_Positions.iArrPosT = new pos_s[5];

    g_Positions.team_1_name_pos.x = static_cast<int>(CConVars::getConVarFloat("team_1_name_xpos"));
    g_Positions.team_1_name_pos.y = static_cast<int>(CConVars::getConVarFloat("team_1_name_ypos"));

    g_Positions.team_2_name_pos.x = static_cast<int>(CConVars::getConVarFloat("team_2_name_xpos"));
    g_Positions.team_2_name_pos.y = static_cast<int>(CConVars::getConVarFloat("team_2_name_ypos"));

    g_Positions.topbar_pos.x = static_cast<int>(CConVars::getConVarFloat("topbar_xpos"));
    g_Positions.topbar_pos.y = static_cast<int>(CConVars::getConVarFloat("topbar_ypos"));

    g_Positions.flag_1_pos.x = static_cast<int>(CConVars::getConVarFloat("flag_1_xpos"));
    g_Positions.flag_1_pos.y = static_cast<int>(CConVars::getConVarFloat("flag_1_ypos"));

    g_Positions.flag_2_pos.x = static_cast<int>(CConVars::getConVarFloat("flag_2_xpos"));
    g_Positions.flag_2_pos.y = static_cast<int>(CConVars::getConVarFloat("flag_2_ypos"));

    g_Positions.roundTimer_pos.x = static_cast<int>(CConVars::getConVarFloat("roundtimer_xpos"));
    g_Positions.roundTimer_pos.y = static_cast<int>(CConVars::getConVarFloat("roundtimer_ypos"));

    g_Positions.team_1_teamScore_pos.x = static_cast<int>(CConVars::getConVarFloat("team_1_teamscore_xpos"));
    g_Positions.team_1_teamScore_pos.y = static_cast<int>(CConVars::getConVarFloat("team_1_teamscore_ypos"));

    g_Positions.team_2_teamScore_pos.x = static_cast<int>(CConVars::getConVarFloat("team_2_teamscore_xpos"));
    g_Positions.team_2_teamScore_pos.y = static_cast<int>(CConVars::getConVarFloat("team_2_teamscore_ypos"));

    std::array<char, 64> buffer{};
    for (int i = 0; i < 5; i++) {
        sprintf(buffer.data(), "ct_%d_xpos", i + 1);
        g_Positions.iArrPosCT[i].x = static_cast<int>(CConVars::getConVarFloat(buffer.data()));

        sprintf(buffer.data(), "ct_%d_ypos", i + 1);
        g_Positions.iArrPosCT[i].y = static_cast<int>(CConVars::getConVarFloat(buffer.data()));

        sprintf(buffer.data(), "t_%d_xpos", i + 1);
        g_Positions.iArrPosT[i].x = static_cast<int>(CConVars::getConVarFloat(buffer.data()));

        sprintf(buffer.data(), "t_%d_ypos", i + 1);
        g_Positions.iArrPosT[i].y = static_cast<int>(CConVars::getConVarFloat(buffer.data()));
    }

    g_HUD_Vars.szClanNames[0] = CConVars::getConVarString("team_1_name");
    g_HUD_Vars.szClanNames[1] = CConVars::getConVarString("team_2_name");

    g_fontGeneral.SetFont(CConVars::getConVarString("general_font"));
    g_fontGeneral.SetSize(static_cast<int>(CConVars::getConVarFloat("general_font_size")));
    g_fontGeneral.SetWeight(static_cast<int>(CConVars::getConVarFloat("general_font_weight")));

    g_fontHealthBar.SetFont(CConVars::getConVarString("healthbar_font"));
    g_fontHealthBar.SetSize(static_cast<int>(CConVars::getConVarFloat("healthbar_font_size")));
    g_fontHealthBar.SetWeight(static_cast<int>(CConVars::getConVarFloat("healthbar_font_weight")));

    g_fontRoundTimer.SetFont(CConVars::getConVarString("roundtimer_font"));
    g_fontRoundTimer.SetSize(static_cast<int>(CConVars::getConVarFloat("roundtimer_font_size")));
    g_fontRoundTimer.SetWeight(static_cast<int>(CConVars::getConVarFloat("roundtimer_font_weight")));

    g_fontTeamScore.SetFont(CConVars::getConVarString("teamscore_font"));
    g_fontTeamScore.SetSize(static_cast<int>(CConVars::getConVarFloat("teamscore_font_size")));
    g_fontTeamScore.SetWeight(static_cast<int>(CConVars::getConVarFloat("teamscore_font_weight")));

    g_fontTeamNames.SetFont(CConVars::getConVarString("teamname_font"));
    g_fontTeamNames.SetSize(static_cast<int>(CConVars::getConVarFloat("teamname_font_size")));
    g_fontTeamNames.SetWeight(static_cast<int>(CConVars::getConVarFloat("teamname_font_weight")));

    ReinitializeFonts();
    InitializeSprites();

    CONPRINTF("HUD reloaded.\r\n");
}

// increment/decrement cvar, helpers for setting the scores
void cmd_Increment() {
    if (ARGC != 2) {
        CONPRINTF("Usage %s <ConVar>\r\n", ARGV(0));
        return;
    }
    ENGINE.Cvar_SetValue(ARGV(1), ENGINE.pfnGetCvarFloat(ARGV(1)) + 1);
}
void cmd_Decrement() {
    if (ARGC != 2) {
        CONPRINTF("Usage %s <ConVar>\r\n", ARGV(0));
        return;
    }
    ENGINE.Cvar_SetValue(ARGV(1), ENGINE.pfnGetCvarFloat(ARGV(1)) - 1);
}
// toggle cvar 0/1
void cmd_Toggle() {
    if (ARGC != 2) {
        CONPRINTF("Usage %s <ConVar>\r\n", ARGV(0));
        return;
    }
    ENGINE.Cvar_SetValue(ARGV(1), static_cast<float>(static_cast<int>(ENGINE.pfnGetCvarFloat(ARGV(1))) ^ 1));
}

void Set_Team1_Flag() {
    std::array<char, MAX_PATH> flagPath{};

    // Construct the path: <plugin_path>/flags/<input>.png
    // Using _snprintf to ensure we never exceed MAX_PATH
    _snprintf(flagPath.data(), flagPath.size(), "%sflags/%s.png", g_szPluginPath, ARGV(1));
    flagPath[MAX_PATH - 1] = '\0'; // Manual null-termination safety

    if (CHelpers::bFileExists(flagPath.data())) {
        unsigned int oldTexture = g_HUD_Vars.team1_flag.texID;

        // Load the new texture
        unsigned int newTexture = LOAD_TEXTURE(g_HUD_Vars.team1_flag, flagPath.data());

        // Only delete the old texture if the new one loaded successfully
        if (newTexture != 0) {
            g_HUD_Vars.team1_flag.texID = newTexture;
            if (oldTexture != 0) {
                glDeleteTextures(1, &oldTexture);
            }
        }
    } else {
        CONPRINTF("Error - Flag file '%s' not found", flagPath.data());
    }
}

void Set_Team2_Flag() {
    std::array<char, MAX_PATH> flagPath{};
    _snprintf(flagPath.data(), flagPath.size(), "%sflags/%s.png", g_szPluginPath, ARGV(1));
    flagPath[MAX_PATH - 1] = '\0';

    if (CHelpers::bFileExists(flagPath.data())) {
        unsigned int oldTexture = g_HUD_Vars.team2_flag.texID;

        // Load the new texture
        unsigned int newTexture = LOAD_TEXTURE(g_HUD_Vars.team2_flag, flagPath.data());

        // Only delete the old texture if the new one loaded successfully
        if (newTexture != 0) {
            g_HUD_Vars.team2_flag.texID = newTexture;
            if (oldTexture != 0) {
                glDeleteTextures(1, &oldTexture);
            }
        }
    } else {
        CONPRINTF("Error - Flag file '%s' not found", flagPath.data());
    }
}

// switch the scores around
// positions swapped through the cfg
void cmd_Swap() {
    float score1 = CConVars::getConVarFloat("team_1_score");
    float score2 = CConVars::getConVarFloat("team_2_score");
    CConVars::setValue("team_1_score", score2);
    CConVars::setValue("team_2_score", score1);

    // Swap the name cvars themselves so hltv_reload keeps the swapped names.
    // Build 4554 has no Cvar_Set; swap the engine-owned string pointers instead.
    cvar_s *nameCvar1 = ENGINE.pfnGetCvarPointer("hltv_team_1_name");
    cvar_s *nameCvar2 = ENGINE.pfnGetCvarPointer("hltv_team_2_name");
    if ((nameCvar1 != nullptr) && (nameCvar2 != nullptr)) {
        swap(nameCvar1->string, nameCvar2->string);
        swap(nameCvar1->value, nameCvar2->value);
    }

    swap(g_HUD_Vars.iClanScores[0], g_HUD_Vars.iClanScores[1]);
    g_HUD_Vars.szClanNames[0] = CConVars::getConVarString("team_1_name");
    g_HUD_Vars.szClanNames[1] = CConVars::getConVarString("team_2_name");
    swap(g_HUD_Vars.team1_flag, g_HUD_Vars.team2_flag);
    MatchRecorder::OnOverlaySwap();

    CONPRINTF("Teams swapped.\r\n");
}

void cmd_ClearRecord() {
    MatchRecorder::Clear();
    CScoreboard::ClearMatchTotals();
    CONPRINTF("Match record cleared.\r\n");
}

void cmd_SaveTotals() {
    if (CScoreboard::SaveTotals() != 0) {
        CONPRINTF("Current half saved to match totals.\r\n");
    } else {
        CONPRINTF("Current half is already saved to match totals.\r\n");
    }
}

// adds a substr to be stripped
void cmd_StripTag() {
    if (ARGC != 2) {
        CONPRINTF("Usage %s <String>\r\n", ARGV(0));
        return;
    }
    AddTag(ARGV(1));
    CONPRINTF("Tag added\r\n");
}
// clears tags, restores names
void cmd_ClearTags() {
    ClearTags();
    CONPRINTF("All tags cleared\r\n");
}

// just added this to prevent others and myself from getting tempted by game invites or to otherwise wander off to
// VAC-servers
void Hook_Connect() { CONPRINTF("**Use the plugin-specific command to connect**\r\n"); }

// Display available fonts
char fontBuffer[128];
int CALLBACK EnumFontFamiliesExProc(ENUMLOGFONTEX *lpelfe, NEWTEXTMETRICEX *lpntme, int FontType, LPARAM lParam) {
    if ((strcmp(fontBuffer, reinterpret_cast<char *>(lpelfe->elfFullName)) == 0) || lpelfe->elfFullName[0] == '@') {
        return 1;
    }

    CONPRINTF("%s\n", lpelfe->elfFullName);
    sprintf(fontBuffer, reinterpret_cast<char *>(lpelfe->elfFullName));
    return 1;
}
void PrintAvailableFonts() {
    CONPRINTF("Available fonts (use them exactly as they appear on each line)\r\n");

    ZeroMemory(&fontBuffer, sizeof(fontBuffer));

    HDC hDC = GetDC(nullptr);

    LOGFONT lf = {0, 0, 0, 0, 0, 0, 0, 0, DEFAULT_CHARSET, 0, 0, 0, 0, 0};
    EnumFontFamiliesEx(hDC, &lf, reinterpret_cast<FONTENUMPROC>(EnumFontFamiliesExProc), 0, 0);
    ReleaseDC(nullptr, hDC);
}

void Debug() {
    CONPRINTF("unhooking\n");
    UnhookUserMessages();
}

void RegisterCommands() {
    // Fonts
    cvars->addConVar("healthbar_font_yoffset", "0", "Vertical pixel offset for health-bar text");
    cvars->addConVar("healthbar_use_engine_font", "1",
                     "Draw health-bar text with the engine font (1) or overlay font (0)");
    cvars->addConVar("general_font", "Verdana", "Font used for general overlay text such as the scoreboard");
    cvars->addConVar("healthbar_font", "Verdana", "Font used for health-bar names and HP");
    cvars->addConVar("roundtimer_font", "Verdana", "Font used for the round and bomb timer");
    cvars->addConVar("teamscore_font", "Verdana", "Font used for cumulative team scores");
    cvars->addConVar("teamname_font", "Verdana", "Font used for team names on the top bar");

    // Sizes
    cvars->addConVar("general_font_size", "22", "Point size of the general overlay font");
    cvars->addConVar("healthbar_font_size", "18", "Point size of the health-bar font");
    cvars->addConVar("roundtimer_font_size", "22", "Point size of the round timer font");
    cvars->addConVar("teamscore_font_size", "26", "Point size of the cumulative team score font");
    cvars->addConVar("teamname_font_size", "38", "Point size of the team name font");

    cvars->addConVar("general_font_weight", "700", "Font weight, 400=regular, 700=bold");
    cvars->addConVar("healthbar_font_weight", "700", "Font weight, 400=regular, 700=bold");
    cvars->addConVar("roundtimer_font_weight", "700", "Font weight, 400=regular, 700=bold");
    cvars->addConVar("teamscore_font_weight", "700", "Font weight, 400=regular, 700=bold");
    cvars->addConVar("teamname_font_weight", "700", "Font weight, 400=regular, 700=bold");

    commands->addCommand("debug_cmd", "Unhook overlay user messages (debug)", Debug);
    cvars->addConVar("debug_cvar", "debug", "Unused debug cvar");

    // Rename connect => dj_connect, let connect display a message
    void *pfnConnect = CCommands::hookCommand("connect", Hook_Connect);
    commands->addCommand("connect", "Original connect handler; the default connect command is blocked", pfnConnect);

    commands->addCommand("help", "List registered overlay commands and cvars", PrintHelp);
    commands->addCommand("reload", "Reload overlay positions, fonts, and team names from cvars", cmd_HUD_Reload);

    commands->addCommand("strip_tag", "Hide a tag in player names, e.g. hltv_strip_tag [TAG]", cmd_StripTag);
    commands->addCommand("clear_tags", "Remove all stripped name tags", cmd_ClearTags);
    commands->addCommand("swap", "Swap team names, flags, and cumulative scores", cmd_Swap);
    commands->addCommand("clear_record", "Clear recorded scores and stats", cmd_ClearRecord);
    commands->addCommand("save_totals", "Save the current recorded half into match totals", cmd_SaveTotals);

    commands->addCommand("increment", "Add 1 to a numeric cvar, e.g. hltv_increment hltv_team_1_score", cmd_Increment);
    commands->addCommand("decrement", "Subtract 1 from a numeric cvar, e.g. hltv_decrement hltv_team_1_score",
                         cmd_Decrement);
    commands->addCommand("toggle", "Toggle a 0/1 cvar, e.g. hltv_toggle hltv_draw_half_scoreboard", cmd_Toggle);

    commands->addCommand("print_available_fonts", "List installed fonts that can be used in font cvars",
                         PrintAvailableFonts);

    cvars->addConVar("c4timer", "30", "Bomb timer length in seconds; match server mp_c4timer");

    cvars->addConVar("enable_roundtimer", "1", "Draw the overlay round timer (1=on, 0=off); bomb timer still shows");
    cvars->addConVar("draw_topbar", "0", "Draw the top bar (1=on, 0=off)");
    cvars->addConVar("draw_healthbars", "0", "Draw player health bars (1=on, 0=off)");
    cvars->addConVar("draw_half_scoreboard", "0", "Draw the current-half basic scoreboard (1=on, 0=off)");
    cvars->addConVar("draw_total_scoreboard", "0", "Draw the match-total basic scoreboard (1=on, 0=off)");
    cvars->addConVar("draw_half_clutch", "0", "Draw the current-half clutch scoreboard (1=on, 0=off)");
    cvars->addConVar("draw_total_clutch", "0", "Draw the match-total clutch scoreboard (1=on, 0=off)");
    cvars->addConVar("draw_half_weapons", "0", "Draw the current-half weapon scoreboard (1=on, 0=off)");
    cvars->addConVar("draw_total_weapons", "0", "Draw the match-total weapon scoreboard (1=on, 0=off)");
    cvars->addConVar("record", "0", "Record match stats and follow round wins (1=on, 0=off)");

    commands->addCommand("team_1_flag", "Set team 1 flag from a country code, e.g. hltv_team_1_flag ru",
                         Set_Team1_Flag);
    commands->addCommand("team_2_flag", "Set team 2 flag from a country code, e.g. hltv_team_2_flag us",
                         Set_Team2_Flag);

    // team names
    cvars->addConVar("team_1_name", "Team 1", "Team 1 display name on the top bar");
    cvars->addConVar("team_2_name", "Team 2", "Team 2 display name on the top bar");

    // cumulative / series scores
    cvars->addConVar("team_1_score", "0", "Team 1 cumulative / series score");
    cvars->addConVar("team_2_score", "0", "Team 2 cumulative / series score");

    // positions
    cvars->addConVar("team_1_name_xpos", "0", "Team 1 name X position");
    cvars->addConVar("team_1_name_ypos", "0", "Team 1 name Y position");

    cvars->addConVar("team_2_name_xpos", "0", "Team 2 name X position");
    cvars->addConVar("team_2_name_ypos", "0", "Team 2 name Y position");

    cvars->addConVar("topbar_xpos", "0", "Top bar background X position");
    cvars->addConVar("topbar_ypos", "0", "Top bar background Y position");
    cvars->addConVar("topbar_width", "0", "Top bar background width in pixels");
    cvars->addConVar("topbar_height", "0", "Top bar background height in pixels");

    cvars->addConVar("flag_1_xpos", "0", "Team 1 flag X position");
    cvars->addConVar("flag_1_ypos", "0", "Team 1 flag Y position");
    cvars->addConVar("flag_2_xpos", "0", "Team 2 flag X position");
    cvars->addConVar("flag_2_ypos", "0", "Team 2 flag Y position");

    cvars->addConVar("roundtimer_xpos", "0", "Round timer X position");
    cvars->addConVar("roundtimer_ypos", "0", "Round timer Y position");

    cvars->addConVar("team_1_teamscore_xpos", "0", "Team 1 cumulative score X position");
    cvars->addConVar("team_1_teamscore_ypos", "0", "Team 1 cumulative score Y position");

    cvars->addConVar("team_2_teamscore_xpos", "0", "Team 2 cumulative score X position");
    cvars->addConVar("team_2_teamscore_ypos", "0", "Team 2 cumulative score Y position");

    // HP bar positions
    for (int i = 0; i < 5; i++) {
        char *temp = new char[64];
        sprintf(temp, "ct_%d_xpos", i + 1);
        char *desc = new char[64];
        sprintf(desc, "CT player %d health bar X position", i + 1);
        cvars->addConVar(temp, "0", desc);

        temp = new char[64];
        sprintf(temp, "ct_%d_ypos", i + 1);
        desc = new char[64];
        sprintf(desc, "CT player %d health bar Y position", i + 1);
        cvars->addConVar(temp, "0", desc);

        temp = new char[64];
        sprintf(temp, "t_%d_xpos", i + 1);
        desc = new char[64];
        sprintf(desc, "T player %d health bar X position", i + 1);
        cvars->addConVar(temp, "0", desc);

        temp = new char[64];
        sprintf(temp, "t_%d_ypos", i + 1);
        desc = new char[64];
        sprintf(desc, "T player %d health bar Y position", i + 1);
        cvars->addConVar(temp, "0", desc);
    }
}
