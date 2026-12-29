#pragma once

struct weapon_stat_s {
    char name[32];
    int kills;
    int headshots;
};

struct side_stat_s {
    int kills;
    int headshots;
    int deaths;
    int multiKills[4];
    int clutchWins[5];
    weapon_stat_s weapons[32];
    int weaponCount;
};

struct player_record_s {
    side_stat_s total;
    side_stat_s asT;
    side_stat_s asCT;
};

struct kill_event_s {
    int killer;
    int victim;
    int killerSide;
    int headshot;
    char weapon[32];
    int roundIndex;
};

struct round_record_s {
    int index;
    int winnerSide;
    int liveScoreT;
    int liveScoreCT;
    int team1Score;
    int team2Score;
    int recording;
};

class MatchRecorder {
public:
    static void Clear();
    static void OnGameCommencing();
    static void OnRoundTime(int time);
    static void OnTeamScore(int side, int score);
    static void OnDeath(int killer, int victim, int headshot, char *weapon);
    static void OnOverlaySwap();
    static int IsRecording();
    static int GetTeam1Side();
    static int IsOverlaySwapped();
    static player_record_s *GetPlayerRecord(int index);
    static int GetRoundCount();
    static round_record_s *GetRound(int index);
    static int GetKillCount();
    static kill_event_s *GetKill(int index);
};
