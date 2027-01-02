#include "pch.h"
#include <array>
#include "helpers.h"
#include "dllmain.h"
#include "snabbmakaroner.h"
#include "sprite.h"
#include "weapon_icons.h"

auto Helpers::HasKitOrBomb(cl_entity_s *ent) -> bool { return (ent->curstate.body == 1); }

auto Helpers::GetPlayerHP(int index) -> int {
    auto address = ((static_cast<DWORD>(index) * static_cast<DWORD>(0x68)) +
                    static_cast<DWORD>(reinterpret_cast<std::uintptr_t>(client_module)) + hltv_offset);

    return *AddressPtr<int>(address);
}

auto Helpers::IsValidEnt(cl_entity_s *ent) -> bool {
    return ((ent != nullptr) && ((ent->curstate.effects & EF_NODRAW) == 0) &&
            (ent->player != 0)
            //&& !ent->curstate.spectator
            && !(ent->curstate.messagenum < original_engine.GetLocalPlayer()->curstate.messagenum));
}

auto Helpers::GetPlayerModel(int player_num) -> char * {
    return const_cast<char *>(ENGINE.PlayerInfo_ValueForKey(player_num, "model"));
}
auto Helpers::GetPlayerName(int player_num) -> char * {
    return const_cast<char *>(ENGINE.PlayerInfo_ValueForKey(player_num, "name"));
}

// c&p from this tutorial by boecke, also credited P47R!CK & Sruh.
// http://www.gamedeception.net/threads/5594-Weapon-ESP
auto Helpers::GetWeaponName(int weapon_model) -> char * {
    static char weapon[50]; // NOLINT(modernize-avoid-c-arrays)
    weapon[0] = 0;

    model_s *mdl = STUDIO->GetModelByIndex(weapon_model);
    if (mdl == nullptr) {
        return weapon;
    }

    // models/p_ak47.mdl, models/shield/p_shield_deagle.mdl
    const char *name = strrchr(mdl->name, '/');
    name = name == nullptr ? mdl->name : name + 1;
    if (strncmp(name, "p_", 2) == 0) {
        name += 2;
    }
    if (strncmp(name, "shield_", 7) == 0) {
        name += 7;
    }

    snprintf(weapon, sizeof(weapon), "%s", name);
    char *extension = strrchr(weapon, '.');
    if (extension != nullptr) {
        *extension = 0;
    }

    return weapon;
}
auto Helpers::GetTeam(char *model) -> int {
    if ((strstr(model, "arc") != nullptr) || (strstr(model, "gue") != nullptr) || (strstr(model, "lee") != nullptr) ||
        (strstr(model, "ter") != nullptr)) {
        return 1;
    }
    if ((strstr(model, "gig") != nullptr) || (strstr(model, "gsg") != nullptr) || (strstr(model, "sas") != nullptr) ||
        (strstr(model, "urb") != nullptr) || (strstr(model, "vip") != nullptr)) {
        return 2;
    }

    return 0;
}

// also posted by boecke,
// credited people P47R!CK & Sruh
// http://www.gamedeception.net/threads/5572-Sequence-ESP
// Indexes match the sequences in the CS 1.6 player models:
// 83-98 shield, 99-100 flinch, 101-110 death.
const std::array<int, 111> kSequenceInfo = {
        0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 2, 0, 1, 2, 0, 1, 2, 0, 1, 2, 0, 1, 1, 2, 0, 1, 1, 2, 0, 1, 2, 0, 1, 2, 0,
        1, 2, 0, 1, 2, 0, 1, 2, 0, 1, 2, 0, 1, 2, 0, 1, 2, 0, 0, 0, 4, 0, 4, 0, 5, 0, 5, 0, 0, 1, 1, 2, 0, 1, 1, 2, 0,
        1, 0, 1, 0, 1, 2, 0, 1, 2, 0, 4, 0, 4, 0, 1, 0, 1, 0, 1, 2, 0, 1, 2, 0, 0, 0, 0, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3};
auto Helpers::TranslateSequence(int sequence) -> int {
    if (sequence < 0 || sequence >= static_cast<int>(kSequenceInfo.size())) {
        return 0;
    }
    return kSequenceInfo[sequence];
}

auto Helpers::FileExists(char *file_name) -> bool {
    FILE *fp = fopen(file_name, "r");
    if (fp != nullptr) {
        fclose(fp);
        return true;
    }
    return false;
}

auto Helpers::DirectoryExists(char *directory) -> bool {
    return (GetFileAttributesA(directory) != INVALID_FILE_ATTRIBUTES);
}

void Helpers::DrawSprite(int x, int y, char *weapon, bool reversed, Dim *dim, int r, int g, int b, int height) {
    if (weapon == nullptr || weapon[0] == 0) {
        return;
    }

    const char *icon = ResolveWeaponIcon(weapon);
    if (DrawWeaponIcon(icon, x, y, height, reversed, r, g, b)) {
        return;
    }

    // Stock sprites from sprites.txt
    std::array<char, 256> buffer{};
    if (strcmp(icon, "hegrenade") == 0 || strcmp(icon, "smokegrenade") == 0) {
        snprintf(buffer.data(), buffer.size(), "d_grenade");
    } else if (strcmp(weapon, "smallskull") == 0 || strcmp(icon, "c4") == 0 || strcmp(icon, "defuser") == 0) {
        snprintf(buffer.data(), buffer.size(), "%s", weapon);
    } else if (strcmp(icon, "mp5") == 0) {
        snprintf(buffer.data(), buffer.size(), "d_mp5navy");
    } else if (strcmp(icon, "shield") == 0) {
        snprintf(buffer.data(), buffer.size(), "d_skull");
    } else {
        snprintf(buffer.data(), buffer.size(), "d_%s", icon);
    }

    const int index = GetSpriteIndex(buffer.data());
    if (index == -1) {
        return;
    }

    glPushMatrix();
    if (reversed) {
        glScalef(-1.F, 1.F, 1.F);
        x *= -1;
    }

    ENGINE.pfnSPR_Set(sprites[index].sprite_handle, r, g, b);
    const int width = sprites[index].rc.right - sprites[index].rc.left;
    const int sprite_height = sprites[index].rc.bottom - sprites[index].rc.top;
    ENGINE.pfnSPR_DrawAdditive(0, x - (width / 2), y - (sprite_height / 2), &(sprites[index].rc));

    if (dim != nullptr) {
        dim->width = ENGINE.pfnSPR_Width(sprites[index].sprite_handle, 0);
        dim->height = ENGINE.pfnSPR_Height(sprites[index].sprite_handle, 0);
    }

    glPopMatrix();
}
