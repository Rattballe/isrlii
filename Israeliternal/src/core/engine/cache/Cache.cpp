#include "Cache.hpp"

#include "core/engine/Engine.hpp" // Circular dep
#include "core/offsets/Dumper.hpp"

#define MAX_CLIENTS 64

bool Cache::Refresh() {
    return Get().RefreshImpl();
}

Snapshot Cache::CopySnapshot() {
    std::lock_guard<std::mutex> lock(Get().mtx);
    return {
        Get().game,
        Get().bomb,
        Get().local,
        Get().globals,
        Get().players
    };
}

bool Cache::RefreshImpl() {
    auto p = Engine::GetProcess();
    auto client = Engine::GetClient();

    if (!p)
        return false;

    auto now = steady_clock::now();

    // Without this, we are pointless :c
    // Its just calling game.UpdateMatrix() which has to bee updated as fast as possible
    if (!game.Update())
        return false;

#ifdef _DEBUG
    // Testing performance
    if (now - last < (cfg::dev::cache_refresh_rate * 1ms)) 
        return true;
#else
    // Just refresh every 5ms good for most people
    if (now - last < 5ms) 
        return true; // All good
#endif

    game.UpdateEntityList();
    globals.Update();
    bomb.Update();

    std::vector<Player> scan;
    scan.reserve(MAX_CLIENTS);
    for (int i = 0; i < MAX_CLIENTS; i++) {
        auto player = Player(i, game.entity_list, game.list_entry);

        if (!player.Update())
            continue;

        if (player.localplayer)
            this->local = player;

        player.has_c4 = (bomb.carrier != 0 && (uintptr_t)player.pawn_controller_addr == bomb.carrier);

        scan.push_back(player);
    }

    // Internal Engine Glow ESP (CGlowProperty)
    for (auto& player : scan) {
        if (player.localplayer || !player.alive)
            continue;

        uintptr_t pawn = player.GetPawnAddr();
        if (!pawn || !offsets::pawn::m_Glow)
            continue;

        bool mate = (player.team == this->local.team);
        uintptr_t glow_property = pawn + offsets::pawn::m_Glow;

        if (cfg::enabled && cfg::esp::glow) {
            auto color = mate ? cfg::esp::colors::glow_team : cfg::esp::colors::glow_enemy;
            p->write<int>(glow_property + offsets::glow::m_iGlowType, 3);
            p->write<int>(glow_property + offsets::glow::m_nGlowRange, 0);
            p->write<uint8_t>(glow_property + offsets::glow::m_glowColorOverride + 0, static_cast<uint8_t>(color.r * 255.f));
            p->write<uint8_t>(glow_property + offsets::glow::m_glowColorOverride + 1, static_cast<uint8_t>(color.g * 255.f));
            p->write<uint8_t>(glow_property + offsets::glow::m_glowColorOverride + 2, static_cast<uint8_t>(color.b * 255.f));
            p->write<uint8_t>(glow_property + offsets::glow::m_glowColorOverride + 3, static_cast<uint8_t>(color.a * 255.f));
            p->write<bool>(glow_property + offsets::glow::m_bEligibleForScreenHighlight, true);
            p->write<bool>(glow_property + offsets::glow::m_bGlowing, true);
        } else {
            p->write<bool>(glow_property + offsets::glow::m_bEligibleForScreenHighlight, false);
            p->write<bool>(glow_property + offsets::glow::m_bGlowing, false);
        }
    }

    // Internal Local Player Misc (No Flash, FOV Changer, Thirdperson)
    uintptr_t local_pawn = this->local.GetPawnAddr();
    if (cfg::enabled && local_pawn) {
        if (cfg::misc::no_flash) {
            if (offsets::pawn::m_flFlashMaxAlpha)
                p->write<float>(local_pawn + offsets::pawn::m_flFlashMaxAlpha, 0.0f);
            if (offsets::pawn::m_flFlashDuration)
                p->write<float>(local_pawn + offsets::pawn::m_flFlashDuration, 0.0f);
        }

        if (cfg::misc::fov_changer) {
            uintptr_t cam_services = p->read<uintptr_t>(local_pawn + 0x11E0); // m_pCameraServices
            if (cam_services) {
                p->write<uint32_t>(cam_services + 0x210, static_cast<uint32_t>(cfg::misc::fov_value)); // m_iFOV
            }
        }
    }

    {
        std::lock_guard<std::mutex> lock(mtx);
        players = std::move(scan);

        duration = duration_cast<std::chrono::milliseconds>(last - now);
        last = now;
    }

    return true;
}
