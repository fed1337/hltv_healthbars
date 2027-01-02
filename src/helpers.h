#pragma once

#include "pch.h"

template<class T>
void swap(T &a, T &b) noexcept {
    T c(a);
    a = b;
    b = c;
}

struct Dim {
    int width;
    int height;
};

class Helpers {
public:
    // Getting player data
    static auto HasKitOrBomb(cl_entity_s *ent) -> bool;
    static auto GetPlayerHP(int index) -> int;
    static auto IsValidEnt(cl_entity_s *ent) -> bool;
    static auto GetTeam(char *model) -> int;
    static auto GetWeaponName(int weapon_model) -> char *;
    static auto TranslateSequence(int sequence) -> int; //
    static auto GetPlayerModel(int player_num) -> char *;
    static auto GetPlayerName(int player_num) -> char *;
    // Drawing
    static void DrawSprite(int x, int y, char *weapon, bool reversed, Dim *dim, int r, int g, int b, int height = 32);
    // Misc
    static auto FileExists(char *file_name) -> bool;
    static auto DirectoryExists(char *directory) -> bool;
};

enum Sequence { kSequenceShoot = 1, kSequenceReload = 2, kSequenceDie = 3, kSequenceThrow = 4, kSequenceArmC4 = 5 };
