#pragma once

constexpr int kScoreboardMaxIndex = 32;

// In addition to these, the scoreboard also shows defkit/bomb status and health,
// but these are not stored here. Indices 1..32 match engine player indices.
struct ScoreboardEntry {
    int id;
    int score;
    int frags;
    int deaths;
    int headshots;
    int team_id;
};

extern ScoreboardEntry scoreboard_data[kScoreboardMaxIndex + 1]; // NOLINT(modernize-avoid-c-arrays)

struct ScoreboardWeapon {
    char name[32]; // NOLINT(modernize-avoid-c-arrays)
    int kills;
    int headshots;
};

// Recorded overlay snapshot. Match total is bank plus the current recorded half.
struct ScoreboardRecord {
    char name[64]; // NOLINT(modernize-avoid-c-arrays)
    int side;
    int frags;
    int deaths;
    int headshots;
    int bank_frags;
    int bank_deaths;
    int bank_headshots;
    int multi_kills[4]; // NOLINT(modernize-avoid-c-arrays)
    int clutch_wins[5]; // NOLINT(modernize-avoid-c-arrays)
    int bank_multi_kills[4]; // NOLINT(modernize-avoid-c-arrays)
    int bank_clutch_wins[5]; // NOLINT(modernize-avoid-c-arrays)
    ScoreboardWeapon weapons[32]; // NOLINT(modernize-avoid-c-arrays)
    int weapon_count;
    ScoreboardWeapon bank_weapons[32]; // NOLINT(modernize-avoid-c-arrays)
    int bank_weapon_count;
    int seen_frags;
    int seen_deaths;
    int seen;
};

extern ScoreboardRecord scoreboard_record[kScoreboardMaxIndex + 1]; // NOLINT(modernize-avoid-c-arrays)

class Scoreboard {
public:
    static void DrawHalf();
    static void DrawTotal();
    static void DrawHalfClutch();
    static void DrawTotalClutch();
    static void DrawHalfWeapons();
    static void DrawTotalWeapons();
    static void DrawHalfDominance();
    static void DrawTotalDominance();
    static void OnMultiKill(int player, int kills);
    static void OnClutchWin(int player, int enemies);
    static void OnWeaponKill(int player, char *weapon, int headshot);
    static void OnPairKill(int killer, int victim);
    static void OnScoreInfo(int player_id, int frags, int deaths, int team_id);
    static void OnDeath(int killer, int victim, int headshot);
    static void SyncRecordState();
    static int SaveTotals();
    static void ClearMatchTotals();
};
