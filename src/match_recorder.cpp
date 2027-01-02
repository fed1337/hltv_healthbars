#include "pch.h"
#include <array>
#include "con_vars.h"
#include "helpers.h"
#include "match_recorder.h"
#include "dllmain.h"
#include "snabbmakaroner.h"
#include "strip_tags.h"

enum { kSideNone = 0, kSideT = 1, kSideCt = 2 }; // NOLINT(performance-enum-size)

static int seeded_t = 0;
static int seeded_ct = 0;
static int live_score_t = 0;
static int live_score_ct = 0;
static int round_live = 0;
static int round_index = 0;
static int last_round_time = 0;
static int team1_side = kSideT;
static int overlay_swapped = 0;
static int player_side[33]; // NOLINT(modernize-avoid-c-arrays)
static int prev_round_side[33]; // NOLINT(modernize-avoid-c-arrays)
static int alive[33]; // NOLINT(modernize-avoid-c-arrays)
static int round_kills[33]; // NOLINT(modernize-avoid-c-arrays)
static int round_side[33]; // NOLINT(modernize-avoid-c-arrays)
static int clutch_player_t = 0;
static int clutch_player_ct = 0;
static int clutch_enemies_t = 0;
static int clutch_enemies_ct = 0;

static int record_was_on = 0;
static int current_half_saved = 0;
static int live_team_id[kMaxPlayers + 1]; // NOLINT(modernize-avoid-c-arrays)
static int pair_kills[kMaxPlayers + 1][kMaxPlayers + 1]; // NOLINT(modernize-avoid-c-arrays)
static int bank_pair_kills[kMaxPlayers + 1][kMaxPlayers + 1]; // NOLINT(modernize-avoid-c-arrays)

static PlayerRecord players[33]; // NOLINT(modernize-avoid-c-arrays)
static RoundRecord rounds[128]; // NOLINT(modernize-avoid-c-arrays)
static int round_count = 0;
static KillEvent kills[1024]; // NOLINT(modernize-avoid-c-arrays)
static int kill_count = 0;

static void CopyName(char *dst, const char *src) {
    int i;
    if (src == nullptr) {
        dst[0] = 0;
        return;
    }
    for (i = 0; i < 31 && src[i] != 0; i++) {
        dst[i] = src[i];
    }
    dst[i] = 0;
}

static int IsRecordingNow() { return static_cast<int>(ConVars::GetConVarFloat("record") != 0.0F); }

int MatchRecorder::GetPlayerSide(int index) {
    char *model;
    int team;
    int team_id;

    if (index < 1 || index > 32) {
        return kSideNone;
    }

    model = Helpers::GetPlayerModel(index);
    if (model != nullptr && model[0] != 0) {
        team = Helpers::GetTeam(model);
        if (team == kSideT || team == kSideCt) {
            return team;
        }
    }

    team_id = live_team_id[index];
    if (team_id == 1) {
        return kSideT;
    }
    if (team_id == 2) {
        return kSideCt;
    }
    return kSideNone;
}

static int IsActivePlayer(int index) {
    hud_player_info_t info;
    ZeroMemory(&info, sizeof(info));
    ENGINE.pfnGetPlayerInfo(index, &info);
    if (info.name == nullptr || info.name[0] == 0 || info.spectator != 0) {
        return 0;
    }
    return static_cast<int>(MatchRecorder::GetPlayerSide(index) != kSideNone);
}

// Stores the display name and side, so the row survives a disconnect.
static void RememberPlayer(int index) {
    hud_player_info_t pi{};
    PlayerRecord *record = &players[index];
    std::array<char, 64> stripped{};
    int side;

    ENGINE.pfnGetPlayerInfo(index, &pi);
    if (pi.name == nullptr || pi.name[0] == 0 || pi.spectator != 0) {
        return;
    }

    side = MatchRecorder::GetPlayerSide(index);
    if (side != kSideT && side != kSideCt) {
        return;
    }

    StripTags(stripped.data(), stripped.size(), pi.name);
    strncpy(record->name, stripped.data(), sizeof(record->name) - 1);
    record->name[sizeof(record->name) - 1] = 0;
    record->side = side;
}

static int CountAlive(int side) {
    int i;
    int count = 0;
    for (i = 1; i <= 32; i++) {
        if (alive[i] != 0 && player_side[i] == side) {
            count++;
        }
    }
    return count;
}

static int LastAlive(int side) {
    int i;
    int found = 0;
    for (i = 1; i <= 32; i++) {
        if (alive[i] != 0 && player_side[i] == side) {
            if (found != 0) {
                return 0;
            }
            found = i;
        }
    }
    return found;
}

static int TeamForSide(int side) {
    if (team1_side == side) {
        return 1;
    }
    return 2;
}

static int OverlaySlotForSide(int side) {
    int team = TeamForSide(side);
    if (overlay_swapped != 0) {
        team = 3 - team;
    }
    return team;
}

// side is kSideT or kSideCt
static StatBucket *SideBucket(PlayerRecord *player, int side) {
    return side == kSideT ? &player->as_t : &player->as_ct;
}

static void ResetLiveState() {
    seeded_t = 0;
    seeded_ct = 0;
    live_score_t = 0;
    live_score_ct = 0;
    round_live = 0;
    last_round_time = 0;
    clutch_player_t = 0;
    clutch_player_ct = 0;
    clutch_enemies_t = 0;
    clutch_enemies_ct = 0;
    ZeroMemory(alive, sizeof(alive));
    ZeroMemory(round_kills, sizeof(round_kills));
}

static void RefreshTeamMapping() {
    int i;
    int side;

    for (i = 1; i <= 32; i++) {
        if (IsActivePlayer(i) == 0) {
            continue;
        }
        side = MatchRecorder::GetPlayerSide(i);
        if (side != kSideNone) {
            prev_round_side[i] = side;
        }
    }
}

static void SnapshotPlayers() {
    int i;
    int side;

    RefreshTeamMapping();
    for (i = 1; i <= 32; i++) {
        player_side[i] = kSideNone;
        alive[i] = 0;
        round_kills[i] = 0;
        round_side[i] = kSideNone;
        if (IsActivePlayer(i) == 0) {
            continue;
        }
        side = MatchRecorder::GetPlayerSide(i);
        player_side[i] = side;
        round_side[i] = side;
        alive[i] = 1;
    }
}

static void UpdateClutch() {
    int alive_t = CountAlive(kSideT);
    int alive_ct = CountAlive(kSideCt);

    if (clutch_player_t == 0 && alive_t == 1 && alive_ct >= 1 && alive_ct <= 5) {
        clutch_player_t = LastAlive(kSideT);
        clutch_enemies_t = alive_ct;
    }
    if (clutch_player_ct == 0 && alive_ct == 1 && alive_t >= 1 && alive_t <= 5) {
        clutch_player_ct = LastAlive(kSideCt);
        clutch_enemies_ct = alive_t;
    }
}

static void StartRound() {
    if (round_live != 0) {
        return;
    }
    SnapshotPlayers();
    round_live = 1;
    clutch_player_t = 0;
    clutch_player_ct = 0;
    clutch_enemies_t = 0;
    clutch_enemies_ct = 0;
    UpdateClutch();
}

static void AddWeaponStat(StatBucket *bucket, const char *name, int kills, int headshots) {
    int i;

    for (i = 0; i < bucket->weapon_count; i++) {
        if (strcmp(bucket->weapons[i].name, name) == 0) {
            bucket->weapons[i].kills += kills;
            bucket->weapons[i].headshots += headshots;
            return;
        }
    }

    if (bucket->weapon_count >= 32) {
        return;
    }

    CopyName(bucket->weapons[bucket->weapon_count].name, name);
    bucket->weapons[bucket->weapon_count].kills = kills;
    bucket->weapons[bucket->weapon_count].headshots = headshots;
    bucket->weapon_count++;
}

static void AddWeaponKill(StatBucket *bucket, const char *weapon, int headshot) {
    std::array<char, 32> name{};

    CopyName(name.data(), weapon);
    if (name[0] == 0) {
        CopyName(name.data(), "unknown");
    }
    AddWeaponStat(bucket, name.data(), 1, headshot != 0 ? 1 : 0);
}

// Current-half headshots count every kill of another player, teamkills included.
static void CreditCurrentDeath(int killer, int victim, int headshot) {
    if (IsRecordingNow() == 0 || current_half_saved != 0) {
        return;
    }
    if (killer >= 1 && killer <= 32 && killer != victim && headshot == 1) {
        players[killer].current.headshots++;
        RememberPlayer(killer);
    }
    if (victim >= 1 && victim <= 32) {
        RememberPlayer(victim);
    }
}

static void CreditCurrentEnemyKill(int killer, int victim, int headshot, const char *weapon) {
    if (current_half_saved != 0) {
        return;
    }
    if (weapon[0] != 0) {
        AddWeaponKill(&players[killer].current, weapon, headshot);
    }
    pair_kills[killer][victim]++;
    RememberPlayer(killer);
    RememberPlayer(victim);
}

static void CreditRoundStats(int winner_side) {
    int i;
    int kills;
    int slot;
    int clutch_player;
    int clutch_enemies;

    for (i = 1; i <= 32; i++) {
        kills = round_kills[i];
        if (kills >= 2 && kills <= 5) {
            slot = kills - 2;
            MatchRecorder::SyncRecordState();
            if (current_half_saved == 0) {
                players[i].current.multi_kills[slot]++;
                RememberPlayer(i);
            }
            if (round_side[i] == kSideT || round_side[i] == kSideCt) {
                SideBucket(&players[i], round_side[i])->multi_kills[slot]++;
            }
        }
    }

    if (winner_side == kSideT) {
        clutch_player = clutch_player_t;
        clutch_enemies = clutch_enemies_t;
    } else {
        clutch_player = clutch_player_ct;
        clutch_enemies = clutch_enemies_ct;
    }

    if (clutch_player >= 1 && clutch_enemies >= 1 && clutch_enemies <= 5) {
        slot = clutch_enemies - 1;
        MatchRecorder::SyncRecordState();
        if (current_half_saved == 0) {
            players[clutch_player].current.clutch_wins[slot]++;
            RememberPlayer(clutch_player);
        }
        SideBucket(&players[clutch_player], winner_side)->clutch_wins[slot]++;
    }
}

static void FinishRound(int winner_side) {
    int slot;
    RoundRecord *round;

    if (round_live == 0) {
        StartRound();
    }

    if (IsRecordingNow() != 0) {
        slot = OverlaySlotForSide(winner_side);
        if (slot == 1) {
            ConVars::SetValue("team_1_score", ConVars::GetConVarFloat("team_1_score") + 1);
        } else {
            ConVars::SetValue("team_2_score", ConVars::GetConVarFloat("team_2_score") + 1);
        }

        CreditRoundStats(winner_side);

        if (round_count < 128) {
            round = &rounds[round_count++];
            round->index = round_index;
            round->winner_side = winner_side;
            round->live_score_t = live_score_t + ((winner_side == kSideT) ? 1 : 0);
            round->live_score_ct = live_score_ct + ((winner_side == kSideCt) ? 1 : 0);
            round->team1_score = (int) ConVars::GetConVarFloat("team_1_score");
            round->team2_score = (int) ConVars::GetConVarFloat("team_2_score");
            round->recording = 1;
        }
        round_index++;
    }

    round_live = 0;
    clutch_player_t = 0;
    clutch_player_ct = 0;
    clutch_enemies_t = 0;
    clutch_enemies_ct = 0;
}

int MatchRecorder::IsRecording() { return IsRecordingNow(); }

int MatchRecorder::GetTeam1Side() { return team1_side; }

int MatchRecorder::IsOverlaySwapped() { return overlay_swapped; }

const PlayerRecord &MatchRecorder::GetPlayer(int index) { return players[index]; }

void MatchRecorder::AddStats(StatBucket *into, const StatBucket &from) {
    int i;

    into->kills += from.kills;
    into->headshots += from.headshots;
    into->deaths += from.deaths;
    for (i = 0; i < 4; i++) {
        into->multi_kills[i] += from.multi_kills[i];
    }
    for (i = 0; i < 5; i++) {
        into->clutch_wins[i] += from.clutch_wins[i];
    }
    for (i = 0; i < from.weapon_count; i++) {
        AddWeaponStat(into, from.weapons[i].name, from.weapons[i].kills, from.weapons[i].headshots);
    }
}

StatBucket MatchRecorder::GetSlice(int player, int match_total) {
    if (match_total == 0) {
        return players[player].current;
    }

    StatBucket slice = players[player].bank;
    if (current_half_saved == 0) {
        AddStats(&slice, players[player].current);
    }
    return slice;
}

int MatchRecorder::GetPairKills(int killer, int victim, int match_total) {
    if (match_total == 0) {
        return pair_kills[killer][victim];
    }
    if (current_half_saved != 0) {
        return bank_pair_kills[killer][victim];
    }
    return bank_pair_kills[killer][victim] + pair_kills[killer][victim];
}

void MatchRecorder::SyncRecordState() {
    int recording = IsRecordingNow();
    int i;

    if (recording != 0 && record_was_on == 0) {
        if (current_half_saved != 0) {
            for (i = 1; i <= kMaxPlayers; i++) {
                ZeroMemory(&players[i].current, sizeof(players[i].current));
            }
            current_half_saved = 0;
            ZeroMemory(pair_kills, sizeof(pair_kills));
        }
        for (i = 1; i <= kMaxPlayers; i++) {
            RememberPlayer(i);
        }
    }

    record_was_on = recording;
}

void MatchRecorder::RefreshPlayers() {
    int i;

    SyncRecordState();
    if (IsRecordingNow() == 0) {
        return;
    }
    for (i = 1; i <= kMaxPlayers; i++) {
        RememberPlayer(i);
    }
}

int MatchRecorder::SaveTotals() {
    int i;
    int victim;

    if (current_half_saved != 0) {
        return 0;
    }

    for (i = 1; i <= kMaxPlayers; i++) {
        AddStats(&players[i].bank, players[i].current);
        for (victim = 1; victim <= kMaxPlayers; victim++) {
            bank_pair_kills[i][victim] += pair_kills[i][victim];
        }
    }
    current_half_saved = 1;
    return 1;
}

void MatchRecorder::Clear() {
    ConVars::SetValue("team_1_score", 0);
    ConVars::SetValue("team_2_score", 0);
    ZeroMemory(players, sizeof(players));
    ZeroMemory(rounds, sizeof(rounds));
    ZeroMemory(kills, sizeof(kills));
    ZeroMemory(prev_round_side, sizeof(prev_round_side));
    ZeroMemory(pair_kills, sizeof(pair_kills));
    ZeroMemory(bank_pair_kills, sizeof(bank_pair_kills));
    current_half_saved = 0;
    record_was_on = IsRecordingNow();
    round_count = 0;
    kill_count = 0;
    round_index = 0;
    team1_side = kSideT;
    overlay_swapped = 0;
    ResetLiveState();
}

void MatchRecorder::OnGameCommencing() {
    ZeroMemory(prev_round_side, sizeof(prev_round_side));
    ResetLiveState();
}

void MatchRecorder::OnOverlaySwap() {
    if (team1_side == kSideT) {
        team1_side = kSideCt;
    } else {
        team1_side = kSideT;
    }
    overlay_swapped = overlay_swapped == 0 ? 1 : 0;
}

void MatchRecorder::OnRoundTime(int time) {
    if (time > last_round_time) {
        StartRound();
    }
    last_round_time = time;
}

void MatchRecorder::OnTeamScore(int side, int score) {
    int *seeded;
    int *live_score;
    int previous;

    if (side == kSideT) {
        seeded = &seeded_t;
        live_score = &live_score_t;
    } else if (side == kSideCt) {
        seeded = &seeded_ct;
        live_score = &live_score_ct;
    } else {
        return;
    }

    if (*seeded == 0) {
        *live_score = score;
        *seeded = 1;
        return;
    }

    previous = *live_score;
    if (score == previous + 1) {
        FinishRound(side);
        *live_score = score;
        return;
    }
    if (score == 0 && previous > 0) {
        ResetLiveState();
        *live_score = score;
        *seeded = 1;
        return;
    }
    if (score != previous) {
        *live_score = score;
        *seeded = 1;
        return;
    }

    *live_score = score;
}

void MatchRecorder::OnScoreInfo(int player, int frags, int deaths, int team_id) {
    PlayerRecord *record = &players[player];

    SyncRecordState();
    live_team_id[player] = team_id;

    if (record->seen != 0 && IsRecordingNow() != 0 && current_half_saved == 0 && (frags != 0 || deaths != 0)) {
        record->current.kills += frags - record->seen_frags;
        record->current.deaths += deaths - record->seen_deaths;
        RememberPlayer(player);
    }

    record->seen_frags = frags;
    record->seen_deaths = deaths;
    record->seen = 1;
}

void MatchRecorder::OnDeath(int killer, int victim, int headshot, char *weapon) {
    int victim_side;
    int killer_side;
    int enemy_kill;
    KillEvent *event;
    PlayerRecord *player;

    SyncRecordState();
    CreditCurrentDeath(killer, victim, headshot);

    if (round_live == 0) {
        StartRound();
    }

    if (victim >= 1 && victim <= 32) {
        alive[victim] = 0;
        if (player_side[victim] == kSideNone) {
            player_side[victim] = GetPlayerSide(victim);
            round_side[victim] = player_side[victim];
        }
    }
    if (killer >= 1 && killer <= 32 && player_side[killer] == kSideNone) {
        player_side[killer] = GetPlayerSide(killer);
        round_side[killer] = player_side[killer];
    }

    if (IsRecordingNow() != 0 && victim >= 1 && victim <= 32) {
        victim_side = round_side[victim];
        if (victim_side == kSideNone) {
            victim_side = GetPlayerSide(victim);
        }
        if (victim_side == kSideT || victim_side == kSideCt) {
            SideBucket(&players[victim], victim_side)->deaths++;
        }
    }

    enemy_kill = static_cast<int>(killer >= 1 && killer <= 32 && victim >= 1 && victim <= 32 && killer != victim &&
                                  player_side[killer] != kSideNone && player_side[victim] != kSideNone &&
                                  player_side[killer] != player_side[victim]);

    if (IsRecordingNow() != 0 && enemy_kill != 0) {
        killer_side = round_side[killer];
        if (killer_side == kSideNone) {
            killer_side = GetPlayerSide(killer);
        }
        round_kills[killer]++;
        player = &players[killer];
        CreditCurrentEnemyKill(killer, victim, headshot, weapon);
        SideBucket(player, killer_side)->kills++;
        if (headshot != 0) {
            SideBucket(player, killer_side)->headshots++;
        }
        AddWeaponKill(SideBucket(player, killer_side), weapon, headshot);

        if (kill_count < 1024) {
            event = &kills[kill_count++];
            event->killer = killer;
            event->victim = victim;
            event->killer_side = killer_side;
            event->headshot = headshot;
            CopyName(event->weapon, weapon);
            event->round_index = round_index;
        }
    }

    UpdateClutch();
}
