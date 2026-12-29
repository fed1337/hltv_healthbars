#include "pch.h"
#include "CConVars.h"
#include "CHelpers.h"
#include "CScoreboard.h"
#include "MatchRecorder.h"
#include "dllmain.h"
#include "snabbmakaroner.h"

enum { SIDE_NONE = 0, SIDE_T = 1, SIDE_CT = 2 };

static int g_seededT = 0;
static int g_seededCT = 0;
static int g_liveScoreT = 0;
static int g_liveScoreCT = 0;
static int g_roundLive = 0;
static int g_roundIndex = 0;
static int g_lastRoundTime = 0;
static int g_team1Side = SIDE_T;
static int g_overlaySwapped = 0;
static int g_playerSide[33];
static int g_prevRoundSide[33];
static int g_alive[33];
static int g_roundKills[33];
static int g_roundSide[33];
static int g_clutchPlayerT = 0;
static int g_clutchPlayerCT = 0;
static int g_clutchEnemiesT = 0;
static int g_clutchEnemiesCT = 0;

static player_record_s g_players[33];
static round_record_s g_rounds[128];
static int g_roundCount = 0;
static kill_event_s g_kills[1024];
static int g_killCount = 0;

static void CopyName(char *dst, char *src) {
    int i;
    if (src == 0) {
        dst[0] = 0;
        return;
    }
    for (i = 0; i < 31 && src[i] != 0; i++) {
        dst[i] = src[i];
    }
    dst[i] = 0;
}

static int IsRecordingNow() { return CConVars::getConVarFloat("record") != 0.0f; }

static int GetPlayerSide(int index) {
    char *model;
    int team;
    int teamId;

    if (index < 1 || index > 32) {
        return SIDE_NONE;
    }

    model = CHelpers::szGetPlayerModel(index);
    if (model != 0 && model[0] != 0) {
        team = CHelpers::iGetTeam(model);
        if (team == SIDE_T || team == SIDE_CT) {
            return team;
        }
    }

    teamId = g_ScoreboardData[index].teamId;
    if (teamId == 1) {
        return SIDE_T;
    }
    if (teamId == 2) {
        return SIDE_CT;
    }
    return SIDE_NONE;
}

static int IsActivePlayer(int index) {
    hud_player_info_t info;
    ZeroMemory(&info, sizeof(info));
    ENGINE.pfnGetPlayerInfo(index, &info);
    if (info.name == 0 || info.name[0] == 0 || info.spectator != 0) {
        return 0;
    }
    return GetPlayerSide(index) != SIDE_NONE;
}

static int CountAlive(int side) {
    int i;
    int count = 0;
    for (i = 1; i <= 32; i++) {
        if (g_alive[i] && g_playerSide[i] == side) {
            count++;
        }
    }
    return count;
}

static int LastAlive(int side) {
    int i;
    int found = 0;
    for (i = 1; i <= 32; i++) {
        if (g_alive[i] && g_playerSide[i] == side) {
            if (found != 0) {
                return 0;
            }
            found = i;
        }
    }
    return found;
}

static int TeamForSide(int side) {
    if (g_team1Side == side) {
        return 1;
    }
    return 2;
}

static int OverlaySlotForSide(int side) {
    int team = TeamForSide(side);
    if (g_overlaySwapped) {
        team = 3 - team;
    }
    return team;
}

static side_stat_s *SideBucket(player_record_s *player, int side) {
    if (side == SIDE_T) {
        return &player->asT;
    }
    if (side == SIDE_CT) {
        return &player->asCT;
    }
    return &player->total;
}

static void ResetLiveState() {
    g_seededT = 0;
    g_seededCT = 0;
    g_liveScoreT = 0;
    g_liveScoreCT = 0;
    g_roundLive = 0;
    g_lastRoundTime = 0;
    g_clutchPlayerT = 0;
    g_clutchPlayerCT = 0;
    g_clutchEnemiesT = 0;
    g_clutchEnemiesCT = 0;
    ZeroMemory(g_alive, sizeof(g_alive));
    ZeroMemory(g_roundKills, sizeof(g_roundKills));
}

static void RefreshTeamMapping() {
    int i;
    int swappedTtoCT = 0;
    int swappedCTtoT = 0;
    int currentSide[33];
    int havePrevious = 0;

    ZeroMemory(currentSide, sizeof(currentSide));

    for (i = 1; i <= 32; i++) {
        if (g_prevRoundSide[i] == SIDE_T || g_prevRoundSide[i] == SIDE_CT) {
            havePrevious = 1;
            break;
        }
    }

    for (i = 1; i <= 32; i++) {
        if (!IsActivePlayer(i)) {
            continue;
        }
        currentSide[i] = GetPlayerSide(i);
        if (!havePrevious) {
            continue;
        }
        if (g_prevRoundSide[i] == SIDE_T && currentSide[i] == SIDE_CT) {
            swappedTtoCT++;
        } else if (g_prevRoundSide[i] == SIDE_CT && currentSide[i] == SIDE_T) {
            swappedCTtoT++;
        }
    }

    if (havePrevious && swappedTtoCT >= 2 && swappedCTtoT >= 2) {
        if (g_team1Side == SIDE_T) {
            g_team1Side = SIDE_CT;
        } else {
            g_team1Side = SIDE_T;
        }
    }

    for (i = 1; i <= 32; i++) {
        if (currentSide[i] != SIDE_NONE) {
            g_prevRoundSide[i] = currentSide[i];
        }
    }
}

static void SnapshotPlayers() {
    int i;
    int side;

    RefreshTeamMapping();
    for (i = 1; i <= 32; i++) {
        g_playerSide[i] = SIDE_NONE;
        g_alive[i] = 0;
        g_roundKills[i] = 0;
        g_roundSide[i] = SIDE_NONE;
        if (!IsActivePlayer(i)) {
            continue;
        }
        side = GetPlayerSide(i);
        g_playerSide[i] = side;
        g_roundSide[i] = side;
        g_alive[i] = 1;
    }
}

static void UpdateClutch() {
    int aliveT = CountAlive(SIDE_T);
    int aliveCT = CountAlive(SIDE_CT);

    if (g_clutchPlayerT == 0 && aliveT == 1 && aliveCT >= 1 && aliveCT <= 5) {
        g_clutchPlayerT = LastAlive(SIDE_T);
        g_clutchEnemiesT = aliveCT;
    }
    if (g_clutchPlayerCT == 0 && aliveCT == 1 && aliveT >= 1 && aliveT <= 5) {
        g_clutchPlayerCT = LastAlive(SIDE_CT);
        g_clutchEnemiesCT = aliveT;
    }
}

static void StartRound() {
    if (g_roundLive) {
        return;
    }
    SnapshotPlayers();
    g_roundLive = 1;
    g_clutchPlayerT = 0;
    g_clutchPlayerCT = 0;
    g_clutchEnemiesT = 0;
    g_clutchEnemiesCT = 0;
    UpdateClutch();
}

static void AddWeaponKill(side_stat_s *bucket, char *weapon, int headshot) {
    int i;
    char name[32];

    CopyName(name, weapon);
    if (name[0] == 0) {
        CopyName(name, "unknown");
    }

    for (i = 0; i < bucket->weaponCount; i++) {
        if (strcmp(bucket->weapons[i].name, name) == 0) {
            bucket->weapons[i].kills++;
            if (headshot) {
                bucket->weapons[i].headshots++;
            }
            return;
        }
    }

    if (bucket->weaponCount >= 32) {
        return;
    }

    CopyName(bucket->weapons[bucket->weaponCount].name, name);
    bucket->weapons[bucket->weaponCount].kills = 1;
    bucket->weapons[bucket->weaponCount].headshots = headshot ? 1 : 0;
    bucket->weaponCount++;
}

static void CreditRoundStats(int winnerSide) {
    int i;
    int kills;
    int slot;
    int clutchPlayer;
    int clutchEnemies;

    for (i = 1; i <= 32; i++) {
        kills = g_roundKills[i];
        if (kills >= 2 && kills <= 5) {
            slot = kills - 2;
            g_players[i].total.multiKills[slot]++;
            if (g_roundSide[i] == SIDE_T || g_roundSide[i] == SIDE_CT) {
                SideBucket(&g_players[i], g_roundSide[i])->multiKills[slot]++;
            }
        }
    }

    if (winnerSide == SIDE_T) {
        clutchPlayer = g_clutchPlayerT;
        clutchEnemies = g_clutchEnemiesT;
    } else {
        clutchPlayer = g_clutchPlayerCT;
        clutchEnemies = g_clutchEnemiesCT;
    }

    if (clutchPlayer >= 1 && clutchEnemies >= 1 && clutchEnemies <= 5) {
        slot = clutchEnemies - 1;
        g_players[clutchPlayer].total.clutchWins[slot]++;
        SideBucket(&g_players[clutchPlayer], winnerSide)->clutchWins[slot]++;
    }
}

static void FinishRound(int winnerSide) {
    int slot;
    round_record_s *round;

    if (!g_roundLive) {
        StartRound();
    }

    if (IsRecordingNow()) {
        slot = OverlaySlotForSide(winnerSide);
        if (slot == 1) {
            CConVars::setValue("team_1_score", CConVars::getConVarFloat("team_1_score") + 1);
        } else {
            CConVars::setValue("team_2_score", CConVars::getConVarFloat("team_2_score") + 1);
        }

        CreditRoundStats(winnerSide);

        if (g_roundCount < 128) {
            round = &g_rounds[g_roundCount++];
            round->index = g_roundIndex;
            round->winnerSide = winnerSide;
            round->liveScoreT = g_liveScoreT + ((winnerSide == SIDE_T) ? 1 : 0);
            round->liveScoreCT = g_liveScoreCT + ((winnerSide == SIDE_CT) ? 1 : 0);
            round->team1Score = (int) CConVars::getConVarFloat("team_1_score");
            round->team2Score = (int) CConVars::getConVarFloat("team_2_score");
            round->recording = 1;
        }
        g_roundIndex++;
    }

    g_roundLive = 0;
    g_clutchPlayerT = 0;
    g_clutchPlayerCT = 0;
    g_clutchEnemiesT = 0;
    g_clutchEnemiesCT = 0;
}

int MatchRecorder::IsRecording() { return IsRecordingNow(); }

int MatchRecorder::GetTeam1Side() { return g_team1Side; }

int MatchRecorder::IsOverlaySwapped() { return g_overlaySwapped; }

void MatchRecorder::Clear() {
    CConVars::setValue("team_1_score", 0);
    CConVars::setValue("team_2_score", 0);
    ZeroMemory(g_players, sizeof(g_players));
    ZeroMemory(g_rounds, sizeof(g_rounds));
    ZeroMemory(g_kills, sizeof(g_kills));
    ZeroMemory(g_prevRoundSide, sizeof(g_prevRoundSide));
    g_roundCount = 0;
    g_killCount = 0;
    g_roundIndex = 0;
    g_team1Side = SIDE_T;
    ResetLiveState();
}

void MatchRecorder::OnGameCommencing() {
    g_team1Side = SIDE_T;
    ZeroMemory(g_prevRoundSide, sizeof(g_prevRoundSide));
    ResetLiveState();
}

void MatchRecorder::OnOverlaySwap() { g_overlaySwapped = !g_overlaySwapped; }

void MatchRecorder::OnRoundTime(int time) {
    if (time > g_lastRoundTime) {
        StartRound();
    }
    g_lastRoundTime = time;
}

void MatchRecorder::OnTeamScore(int side, int score) {
    int *seeded;
    int *liveScore;
    int previous;

    if (side == SIDE_T) {
        seeded = &g_seededT;
        liveScore = &g_liveScoreT;
    } else if (side == SIDE_CT) {
        seeded = &g_seededCT;
        liveScore = &g_liveScoreCT;
    } else {
        return;
    }

    if (!*seeded) {
        *liveScore = score;
        *seeded = 1;
        return;
    }

    previous = *liveScore;
    if (score == previous + 1) {
        FinishRound(side);
        *liveScore = score;
        return;
    }
    if (score == 0 && previous > 0) {
        ResetLiveState();
        *liveScore = score;
        *seeded = 1;
        return;
    }
    if (score != previous) {
        *liveScore = score;
        *seeded = 1;
        return;
    }

    *liveScore = score;
}

void MatchRecorder::OnDeath(int killer, int victim, int headshot, char *weapon) {
    int victimSide;
    int killerSide;
    int enemyKill;
    kill_event_s *event;
    player_record_s *player;

    if (!g_roundLive) {
        StartRound();
    }

    if (victim >= 1 && victim <= 32) {
        g_alive[victim] = 0;
        if (g_playerSide[victim] == SIDE_NONE) {
            g_playerSide[victim] = GetPlayerSide(victim);
            g_roundSide[victim] = g_playerSide[victim];
        }
    }
    if (killer >= 1 && killer <= 32 && g_playerSide[killer] == SIDE_NONE) {
        g_playerSide[killer] = GetPlayerSide(killer);
        g_roundSide[killer] = g_playerSide[killer];
    }

    if (IsRecordingNow() && victim >= 1 && victim <= 32) {
        victimSide = g_roundSide[victim];
        if (victimSide == SIDE_NONE) {
            victimSide = GetPlayerSide(victim);
        }
        player = &g_players[victim];
        player->total.deaths++;
        if (victimSide == SIDE_T || victimSide == SIDE_CT) {
            SideBucket(player, victimSide)->deaths++;
        }
    }

    enemyKill = killer >= 1 && killer <= 32 && victim >= 1 && victim <= 32 && killer != victim &&
                g_playerSide[killer] != SIDE_NONE && g_playerSide[victim] != SIDE_NONE &&
                g_playerSide[killer] != g_playerSide[victim];

    if (IsRecordingNow() && enemyKill) {
        killerSide = g_roundSide[killer];
        if (killerSide == SIDE_NONE) {
            killerSide = GetPlayerSide(killer);
        }
        g_roundKills[killer]++;
        player = &g_players[killer];
        player->total.kills++;
        if (headshot) {
            player->total.headshots++;
        }
        AddWeaponKill(&player->total, weapon, headshot);
        SideBucket(player, killerSide)->kills++;
        if (headshot) {
            SideBucket(player, killerSide)->headshots++;
        }
        AddWeaponKill(SideBucket(player, killerSide), weapon, headshot);

        if (g_killCount < 1024) {
            event = &g_kills[g_killCount++];
            event->killer = killer;
            event->victim = victim;
            event->killerSide = killerSide;
            event->headshot = headshot;
            CopyName(event->weapon, weapon);
            event->roundIndex = g_roundIndex;
        }
    }

    UpdateClutch();
}

player_record_s *MatchRecorder::GetPlayerRecord(int index) {
    if (index < 1 || index > 32) {
        return 0;
    }
    return &g_players[index];
}

int MatchRecorder::GetRoundCount() { return g_roundCount; }

round_record_s *MatchRecorder::GetRound(int index) {
    if (index < 0 || index >= g_roundCount) {
        return 0;
    }
    return &g_rounds[index];
}

int MatchRecorder::GetKillCount() { return g_killCount; }

kill_event_s *MatchRecorder::GetKill(int index) {
    if (index < 0 || index >= g_killCount) {
        return 0;
    }
    return &g_kills[index];
}
