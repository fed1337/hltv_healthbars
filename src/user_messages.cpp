#include "pch.h"
#include <array>
#include "con_vars.h"
#include "scoreboard.h"
#include "match_recorder.h"
#include "dllmain.h"
#include "hud_globals.h"
#include "parse_msg.h"
#include "snabbmakaroner.h"
#include "user_messages.h"

// the complete struct is probably in the SDK somewhere, bleh
struct UserMessageList {
    int whatisthis;
    int idonteven;
    char func_name[16]; // NOLINT(modernize-avoid-c-arrays)
    UserMessageList *next;
    pfnUserMsgHook user_message_fn;
};

// inspired by stev3s post on AddCommand hooking
pfnUserMsgHook HookUserMsg(char *msg_name, void *user_message_fn) {
    UserMessageList *list = *ModulePtr<UserMessageList *>(hw_module, user_messages_offset);
    while (list != nullptr) {
        if (strcmp(list->func_name, msg_name) == 0) {
            pfnUserMsgHook ret = list->user_message_fn;
            list->user_message_fn = static_cast<pfnUserMsgHook>(user_message_fn);
            return ret;
        }
        list = list->next;
    }
    return nullptr;
}

// === Hooked usermessages below ===
// Team score is updated
pfnUserMsgHook original_team_score;
auto TeamScore(const char *msg_name, int size, void *buffer) -> int {
    BEGIN_READ(buffer, size);
    char *team_name = READ_STRING();
    int score = READ_BYTE();
    int side = 0;

    if (strcmp(team_name, "TERRORIST") == 0) {
        hud_vars.team_scores[0] = score;
        side = 1;
    } else if (strcmp(team_name, "CT") == 0) {
        hud_vars.team_scores[1] = score;
        side = 2;
    }

    {
        int result = original_team_score(msg_name, size, buffer);
        if (side != 0) {
            MatchRecorder::OnTeamScore(side, score);
        }
        return result;
    }
}

// Round time is updated
pfnUserMsgHook original_round_time;
auto RoundTime(const char *msg_name, int size, void *buffer) -> int {
    BEGIN_READ(buffer, size);
    int time = READ_SHORT();

    // Uppdate round time
    hud_vars.round_time = time;
    // Do not clear bomb_planted here: RoundTime repeats for the whole round; clearing it made the top bar alternate
    // between DrawTexture and pfnSPR_Draw, which broke sprite rendering for the rest of the HUD redraw.

    {
        int result = original_round_time(msg_name, size, buffer);
        MatchRecorder::OnRoundTime(time);
        return result;
    }
}

// Centered text
pfnUserMsgHook original_text_msg;
auto TextMsg(const char *msg_name, int size, void *buffer) -> int {
    BEGIN_READ(buffer, size);
    (void) READ_BYTE(); // TextMsg destination; the byte still has to be consumed
    char *message = READ_STRING();
    if (strcmp(message, "#Bomb_Planted") == 0) {
        hud_vars.bomb_planted = true;
        hud_vars.round_time = static_cast<int>(ConVars::GetConVarFloat("c4timer"));
    } else if (strcmp(message, "#Bomb_Defused") == 0 || strcmp(message, "#Target_Bombed") == 0 ||
               strcmp(message, "#CTs_Win") == 0 || strcmp(message, "#Terrorists_Win") == 0 ||
               strcmp(message, "#Round_Draw") == 0 || strcmp(message, "#Game_Commencing") == 0) {
        hud_vars.bomb_planted = false;
    }

    {
        int game_commencing = static_cast<int>(strcmp(message, "#Game_Commencing") == 0);
        int result = original_text_msg(msg_name, size, buffer);
        if (game_commencing != 0) {
            MatchRecorder::OnGameCommencing();
        }
        return result;
    }
}

pfnUserMsgHook original_score_info;
auto TryScoreInfo(void *buffer, int size, int skip_bytes, int *player_id, int *frags, int *deaths, int *class_id,
                  int *team_id) -> bool {
    BEGIN_READ(buffer, size);
    for (int s = 0; s < skip_bytes; s++) {
        READ_BYTE();
    }
    *player_id = READ_BYTE();
    *frags = READ_SHORT();
    *deaths = READ_SHORT();
    *class_id = READ_SHORT();
    *team_id = READ_SHORT();
    return READ_OK() != 0 && *player_id >= 1 && *player_id <= kScoreboardMaxIndex;
}

// HL/CS ScoreInfo: byte index + 4 shorts (see halflife dlls/player.cpp). Some paths pass an extra leading byte
// (e.g. size 10); try skip 0/1 so reads stay aligned with the game scoreboard.
auto ScoreInfo(const char *msg_name, int size, void *buffer) -> int {
    int player_id = 0;
    int frags = 0;
    int deaths = 0;
    int class_id = 0;
    int team_id = 0;
    bool ok = false;

    if (size >= 9) {
        for (int skip = 0; skip <= 1 && !ok; skip++) {
            if (TryScoreInfo(buffer, size, skip, &player_id, &frags, &deaths, &class_id, &team_id)) {
                ok = true;
            }
        }
    }

    if (ok) {
        Scoreboard::OnScoreInfo(player_id, frags, deaths, team_id);
        (void) class_id;
    }

    return original_score_info(msg_name, size, buffer);
}

pfnUserMsgHook original_death_msg;
auto DeathMsg(const char *msg_name, int size, void *buffer) -> int {
    BEGIN_READ(buffer, size);

    int killer_id = READ_BYTE();
    int victim_id = READ_BYTE();
    int is_headshot = READ_BYTE();
    char *truncated_weapon_name = READ_STRING();
    std::array<char, 32> weapon_name{};
    int i;

    for (i = 0; i < 31 && truncated_weapon_name[i] != 0; i++) {
        weapon_name[i] = truncated_weapon_name[i];
    }
    weapon_name[i] = 0;

    {
        int result = original_death_msg(msg_name, size, buffer);
        Scoreboard::OnDeath(killer_id, victim_id, is_headshot);
        MatchRecorder::OnDeath(killer_id, victim_id, is_headshot, weapon_name.data());
        return result;
    }
}

void HookUserMessages() {
    original_score_info = HookUserMsg("ScoreInfo", ScoreInfo);
    original_team_score = HookUserMsg("TeamScore", TeamScore);
    original_round_time = HookUserMsg("RoundTime", RoundTime);
    original_text_msg = HookUserMsg("TextMsg", TextMsg);
    original_death_msg = HookUserMsg("DeathMsg", DeathMsg);
}

void UnhookUserMessages() {
    HookUserMsg("ScoreInfo", original_score_info);
    HookUserMsg("TeamScore", original_team_score);
    HookUserMsg("RoundTime", original_round_time);
    HookUserMsg("TextMsg", original_text_msg);
    HookUserMsg("DeathMsg", original_death_msg);
}
