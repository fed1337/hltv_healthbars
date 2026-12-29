#pragma once

#define SCOREBOARD_MAX_INDEX 32

// In addition to these, the scoreboard also shows defkit/bomb status and health,
// but these are not stored here. Indices 1..32 match engine player indices.
struct scoreboard_entry_s {
    int id;
    int score;
    int frags;
    int deaths;
    int headshots;
    int teamId;
};

extern scoreboard_entry_s g_ScoreboardData[SCOREBOARD_MAX_INDEX + 1];

// Recorded overlay snapshot. Match total is bank plus the current recorded half.
struct scoreboard_record_s {
    char name[64];
    int side;
    int frags;
    int deaths;
    int headshots;
    int bankFrags;
    int bankDeaths;
    int bankHeadshots;
    int seenFrags;
    int seenDeaths;
    int seen;
};

extern scoreboard_record_s g_ScoreboardRecord[SCOREBOARD_MAX_INDEX + 1];

class CScoreboard {
public:
    CScoreboard();
    static void DrawHalf();
    static void DrawTotal();
    static void OnScoreInfo(int playerID, int frags, int deaths, int teamID);
    static void OnDeath(int killer, int victim, int headshot);
    static void SyncRecordState();
    static int SaveTotals();
    static void ClearMatchTotals();
    void setVisible(bool value);

private:
    bool bIsVisible;
};
