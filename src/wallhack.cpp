#include "pch.h"
#include <array>
#include <demo_api.h>
#include "con_vars.h"
#include "dllmain.h"
#include "helpers.h"
#include "snabbmakaroner.h"
#include "wallhack.h"

namespace {
    using StudioDrawPlayerFn = int (*)(int flags, entity_state_s *player);
    StudioDrawPlayerFn original_studio_draw_player = nullptr;

    constexpr int kStudioRender = 1; // STUDIO_RENDER
    constexpr int kMaxPlayers = 32;

    // death1 .. crouch_die in the CS 1.6 player models
    constexpr int kFirstDeathSequence = 101;
    constexpr int kLastDeathSequence = 110;

    // The engine draws the first-person weapon in the nearest 30% of the depth range. Players go right behind it.
    constexpr GLclampd kPlayerDepthNear = 0.3;
    constexpr GLclampd kPlayerDepthFar = 0.4;

    // Broadcast aid only: never active while playing on or spectating a game server directly.
    auto IsBroadcast() -> bool { return ENGINE.IsSpectateOnly() != 0 || ENGINE.pDemoAPI->IsPlayingback() != 0; }

    auto IsLivingPlayer(cl_entity_s *ent) -> bool {
        if (ent == nullptr || ent->player == 0 || ent->index < 1 || ent->index > kMaxPlayers) {
            return false;
        }

        // Corpses are separate client entities that reuse a player index.
        if (ent != ENGINE.GetEntityByIndex(ent->index) || ent == ENGINE.GetLocalPlayer()) {
            return false;
        }

        const entity_state_s &state = ent->curstate;
        if ((state.effects & EF_NODRAW) != 0 || state.renderfx == kRenderFxDeadPlayer) {
            return false;
        }
        if (state.sequence >= kFirstDeathSequence && state.sequence <= kLastDeathSequence) {
            return false;
        }

        char *model = Helpers::GetPlayerModel(ent->index);
        return model != nullptr && Helpers::GetTeam(model) != 0;
    }

    auto DrawPlayer(int flags, entity_state_s *player) -> int {
        if ((flags & kStudioRender) == 0 || ConVars::GetConVarFloat("draw_wallhack") != 1.F || !IsBroadcast() ||
            !IsLivingPlayer(STUDIO->GetCurrentEntity())) {
            return original_studio_draw_player(flags, player);
        }

        // A narrow range in front of the world keeps the model's own surfaces and other players sorted correctly.
        std::array<GLdouble, 2> range{};
        glGetDoublev(GL_DEPTH_RANGE, range.data());
        glDepthRange(kPlayerDepthNear, kPlayerDepthFar);
        const int result = original_studio_draw_player(flags, player);
        glDepthRange(range[0], range[1]);
        return result;
    }
} // namespace

void HookStudioDrawPlayer() {
    original_studio_draw_player = studio_interface->StudioDrawPlayer;
    studio_interface->StudioDrawPlayer = DrawPlayer;
}
