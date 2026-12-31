#include "pch.h"
#include "classic_health_bar.h"
#include "health_bars.h"
#include "helpers.h"
#include "dllmain.h"
#include "positions.h"
#include "snabbmakaroner.h"

void HealthBars::Draw() {
    if ((positions.ct_positions == nullptr) || (positions.t_positions == nullptr)) {
        return;
    }

    int added_t = 0;
    int added_ct = 0;

    // Max players in GoldSrc is 32, but index 0 is world, so 1-32.
    for (int i = 1; i <= 32; i++) {
        cl_entity_s *ent = ENGINE.GetEntityByIndex(i);

        if (!Helpers::IsValidEnt(ent)) {
            continue;
        }

        // Populate player info
        PlayerInfo info = {}; // Initialize to zero

        info.name = Helpers::GetPlayerName(i);
        info.model = Helpers::GetPlayerModel(i);
        info.weapon = Helpers::GetWeaponName(ent->curstate.weaponmodel);

        // Null checks
        if (info.name == nullptr) {
            info.name = "unknown";
        }
        if (info.model == nullptr) {
            info.model = "unknown";
        }
        if (info.weapon == nullptr) {
            info.weapon = "unknown";
        }

        info.team = Helpers::GetTeam(info.model);
        info.hp = Helpers::GetPlayerHP(i);
        info.sequence = Helpers::TranslateSequence(ent->curstate.sequence);
        info.kit_bomb = Helpers::HasKitOrBomb(ent);

        // Position and Draw
        if (info.team == 1 && added_t < 5) {
            ClassicHealthBar card(positions.t_positions[added_t].x, positions.t_positions[added_t].y, 192, 32, info);
            card.Draw();
            added_t++;
        } else if (info.team == 2 && added_ct < 5) {
            ClassicHealthBar card(positions.ct_positions[added_ct].x, positions.ct_positions[added_ct].y, 192, 32,
                                  info);
            card.Draw();
            added_ct++;
        }
    }
}
