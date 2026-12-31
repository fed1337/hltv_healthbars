#pragma once

struct WeaponStat {
    char name[32]; // NOLINT(modernize-avoid-c-arrays)
    int kills;
    int headshots;
};

struct SideStat {
    int kills;
    int headshots;
    int deaths;
    int multi_kills[4]; // NOLINT(modernize-avoid-c-arrays)
    int clutch_wins[5]; // NOLINT(modernize-avoid-c-arrays)
    WeaponStat weapons[32]; // NOLINT(modernize-avoid-c-arrays)
    int weapon_count;
};

struct PlayerRecord {
    SideStat total;
    SideStat as_t;
    SideStat as_ct;
};

struct KillEvent {
    int killer;
    int victim;
    int killer_side;
    int headshot;
    char weapon[32]; // NOLINT(modernize-avoid-c-arrays)
    int round_index;
};

struct RoundRecord {
    int index;
    int winner_side;
    int live_score_t;
    int live_score_ct;
    int team1_score;
    int team2_score;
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
};
