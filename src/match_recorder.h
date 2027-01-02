#pragma once

constexpr int kMaxPlayers = 32;

struct WeaponStat {
    char name[32]; // NOLINT(modernize-avoid-c-arrays)
    int kills;
    int headshots;
};

struct StatBucket {
    int kills;
    int headshots;
    int deaths;
    int multi_kills[4]; // NOLINT(modernize-avoid-c-arrays)
    int clutch_wins[5]; // NOLINT(modernize-avoid-c-arrays)
    WeaponStat weapons[32]; // NOLINT(modernize-avoid-c-arrays)
    int weapon_count;
};

// Indices 1..32 match engine player indices. Match total is bank plus the current recorded half.
struct PlayerRecord {
    char name[64]; // NOLINT(modernize-avoid-c-arrays)
    int side;
    // current and bank: kills and deaths are ScoreInfo deltas, so kills is the frag count.
    StatBucket current;
    StatBucket bank;
    // as_t and as_ct: kills and deaths are DeathMsg events, enemy kills only.
    StatBucket as_t;
    StatBucket as_ct;
    // Last ScoreInfo values, the baseline for the next delta
    int seen_frags;
    int seen_deaths;
    int seen;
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
    static int SaveTotals();
    static void SyncRecordState();
    static void RefreshPlayers();

    static void OnGameCommencing();
    static void OnRoundTime(int time);
    static void OnTeamScore(int side, int score);
    static void OnScoreInfo(int player, int frags, int deaths, int team_id);
    static void OnDeath(int killer, int victim, int headshot, char *weapon);
    static void OnOverlaySwap();

    static int IsRecording();
    static int GetTeam1Side();
    static int IsOverlaySwapped();
    static int GetPlayerSide(int index);

    static const PlayerRecord &GetPlayer(int index);
    static StatBucket GetSlice(int player, int match_total);
    static int GetPairKills(int killer, int victim, int match_total);
    static void AddStats(StatBucket *into, const StatBucket &from);
};
