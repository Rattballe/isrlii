#include "Engine.hpp"
#pragma comment(lib, "winmm.lib")

#include "core/offsets/Dumper.hpp"
#include "core/engine/cache/Cache.hpp"
#include "gui/renderer/window/Window.hpp"
#include <unordered_map>

namespace {
    std::mutex g_hit_mutex;
    std::vector<HitMarker> g_hit_markers;
}

std::vector<HitMarker> Engine::GetHitMarkers() {
    std::lock_guard<std::mutex> lock(g_hit_mutex);
    auto now = std::chrono::steady_clock::now();
    std::erase_if(g_hit_markers, [&](const HitMarker& m) {
        return std::chrono::duration<float>(now - m.timestamp).count() > 1.0f;
    });
    return g_hit_markers;
}

bool Engine::Init() {
    return GetInstance().InitImpl();
}

ProcessModule Engine::GetClient() {
    return GetInstance().client;
}

ProcessModule Engine::GetEngine() {
    return GetInstance().engine;
}

std::shared_ptr<pProcess> Engine::GetProcess() {
    return GetInstance().process;
}

bool Engine::InitImpl() {
    process = std::make_shared<pProcess>();

    if (!this->AwaitProcess()) {
        LOGF(FATAL, "Could not find process, please make sure the game is open");
        return false;
    }

    if (!this->AwaitModules()) {
        LOGF(FATAL, "Game took too long to load, please open me again once its fully loaded");
        return false;
    }

    if (!Dumper::Init()) {
        LOGF(FATAL, "Failed to dump game offsets");
        return false;
    }

    if (!Config::Read())
        LOGF(WARNING, "Failed to parse config, using default values");

#ifdef _DEBUG
    if (!cfg::dev::console)
        LogHelper::Free();
#endif

    std::thread(&Engine::Thread, this).detach();
    std::thread(&Engine::TriggerbotThread, this).detach();
    std::thread(&Engine::AimbotThread, this).detach();
    std::thread(&Engine::SpinbotThread, this).detach();
    std::thread(&Engine::HitDetectThread, this).detach();

    LOGF(INFO, "Successfully initialized engine...");
    return true;
}

void Engine::Thread() {
    // TODO: Check build number 
    // uintptr_t number = process->read<uintptr_t>(base_engine.base + offsets::buildNumber);
    static bool was_glow_enabled = false;
    static bool was_chams_enabled = false;
    static bool was_fov_enabled = false;
    static bool was_thirdperson_enabled = false;
    static bool was_menu_open = false;
    static Vec3_t locked_angles{ 0.f, 0.f, 0.f };
    static bool bhop_key_down = false;

    while (true) {
        auto start = steady_clock::now();

        Cache::Refresh();

        auto p = Engine::GetProcess();
        if (p) {
            bool glow_active = cfg::enabled && cfg::esp::glow;
            bool chams_active = cfg::enabled && cfg::esp::chams;
            if (glow_active || was_glow_enabled || chams_active || was_chams_enabled) {
                auto snapshot = Cache::CopySnapshot();
                for (auto& player : snapshot.players) {
                    if (player.localplayer || !player.alive)
                        continue;

                    uintptr_t pawn = player.GetPawnAddr();
                    if (!pawn)
                        continue;

                    bool mate = (player.team == snapshot.local.team);

                    if (glow_active || was_glow_enabled) {
                        uintptr_t glow_prop = pawn + offsets::pawn::m_Glow;
                        if (!glow_active || (mate && !cfg::esp::team)) {
                            p->write<uint8_t>(glow_prop + offsets::glow::m_bGlowing, 0);
                        } else {
                            const auto& col = mate ? cfg::esp::colors::glow_team : cfg::esp::colors::glow_enemy;
                            uint32_t r = static_cast<uint32_t>(std::clamp(col.r, 0.0f, 1.0f) * 255.0f);
                            uint32_t g = static_cast<uint32_t>(std::clamp(col.g, 0.0f, 1.0f) * 255.0f);
                            uint32_t b = static_cast<uint32_t>(std::clamp(col.b, 0.0f, 1.0f) * 255.0f);
                            uint32_t a = static_cast<uint32_t>(std::clamp(col.a, 0.0f, 1.0f) * 255.0f);
                            uint32_t packed = (a << 24) | (b << 16) | (g << 8) | r;

                            p->write<int>(glow_prop + offsets::glow::m_iGlowType, 3);
                            p->write<int>(glow_prop + offsets::glow::m_nGlowRange, 99999);
                            p->write<uint32_t>(glow_prop + offsets::glow::m_glowColorOverride, packed);
                            p->write<uint8_t>(glow_prop + offsets::glow::m_bEligibleForScreenHighlight, 1);
                            p->write<uint8_t>(glow_prop + offsets::glow::m_bGlowing, 1);
                        }
                    }

                    if (chams_active || was_chams_enabled) {
                        if (!chams_active || (mate && !cfg::esp::team)) {
                            p->write<uint32_t>(pawn + offsets::pawn::m_clrRender, 0xFFFFFFFF);
                        } else {
                            const auto& col = mate ? cfg::esp::colors::chams_team : cfg::esp::colors::chams_enemy;
                            uint32_t r = static_cast<uint32_t>(std::clamp(col.r, 0.0f, 1.0f) * 255.0f);
                            uint32_t g = static_cast<uint32_t>(std::clamp(col.g, 0.0f, 1.0f) * 255.0f);
                            uint32_t b = static_cast<uint32_t>(std::clamp(col.b, 0.0f, 1.0f) * 255.0f);
                            uint32_t a = static_cast<uint32_t>(std::clamp(col.a, 0.0f, 1.0f) * 255.0f);
                            uint32_t packed = (a << 24) | (b << 16) | (g << 8) | r;
                            p->write<uint32_t>(pawn + offsets::pawn::m_clrRender, packed);
                        }
                    }
                }
                was_glow_enabled = glow_active;
                was_chams_enabled = chams_active;
            }

            // Lock camera when menu is open
            if (Window::renderMenu) {
                if (!was_menu_open) {
                    if (offsets::viewAngles)
                        locked_angles = p->read<Vec3_t>(Engine::GetClient().base + offsets::viewAngles);
                    was_menu_open = true;
                }
                if (offsets::viewAngles)
                    p->write<Vec3_t>(Engine::GetClient().base + offsets::viewAngles, locked_angles);
            } else {
                was_menu_open = false;
            }

            // Bhop & FOV Changer
            uintptr_t local_pawn = p->read<uintptr_t>(Engine::GetClient().base + offsets::localPlayerPawn);
            if (local_pawn) {
                if (cfg::enabled && cfg::misc::bhop && !Window::renderMenu) {
                    bool space_held = (GetAsyncKeyState(VK_SPACE) & 0x8000) != 0;
                    uint32_t flags = p->read<uint32_t>(local_pawn + offsets::pawn::m_fFlags);
                    bool on_ground = (flags & 1) != 0;

                    if (space_held && on_ground && !bhop_key_down) {
                        UINT scan = MapVirtualKeyA(VK_SPACE, MAPVK_VK_TO_VSC);
                        INPUT in{};
                        in.type = INPUT_KEYBOARD;
                        in.ki.wVk = VK_SPACE;
                        in.ki.wScan = static_cast<WORD>(scan);
                        SendInput(1, &in, sizeof(INPUT));
                        bhop_key_down = true;
                    } else if ((!space_held || !on_ground) && bhop_key_down) {
                        UINT scan = MapVirtualKeyA(VK_SPACE, MAPVK_VK_TO_VSC);
                        INPUT in{};
                        in.type = INPUT_KEYBOARD;
                        in.ki.wVk = VK_SPACE;
                        in.ki.wScan = static_cast<WORD>(scan);
                        in.ki.dwFlags = KEYEVENTF_KEYUP;
                        SendInput(1, &in, sizeof(INPUT));
                        bhop_key_down = false;
                    }
                } else if (bhop_key_down) {
                    UINT scan = MapVirtualKeyA(VK_SPACE, MAPVK_VK_TO_VSC);
                    INPUT in{};
                    in.type = INPUT_KEYBOARD;
                    in.ki.wVk = VK_SPACE;
                    in.ki.wScan = static_cast<WORD>(scan);
                    in.ki.dwFlags = KEYEVENTF_KEYUP;
                    SendInput(1, &in, sizeof(INPUT));
                    bhop_key_down = false;
                }

                bool tp_active = cfg::enabled && cfg::misc::thirdperson;
                if (tp_active || was_thirdperson_enabled) {
                    uintptr_t obs = p->read<uintptr_t>(local_pawn + offsets::pawn::m_pObserverServices);
                    if (obs) {
                        p->write<int>(obs + offsets::observerServices::m_iObserverMode, tp_active ? 3 : 0);
                    }
                    was_thirdperson_enabled = tp_active;
                }

                bool fov_active = cfg::enabled && cfg::misc::fov_changer;
                if (fov_active || was_fov_enabled) {
                    uint32_t target_fov = fov_active ? static_cast<uint32_t>(cfg::misc::fov_value) : 90u;
                    uintptr_t local_controller = p->read<uintptr_t>(Engine::GetClient().base + offsets::localPlayerController);
                    if (local_controller) {
                        p->write<uint32_t>(local_controller + offsets::controller::m_iDesiredFOV, target_fov);
                    }
                    uintptr_t cam_services = p->read<uintptr_t>(local_pawn + offsets::pawn::m_pCameraServices);
                    if (cam_services) {
                        p->write<uint32_t>(cam_services + offsets::cameraServices::m_iFOV, target_fov);
                    }
                    was_fov_enabled = fov_active;
                }
            }
        }

        if (cfg::settings::free_cpu)
            std::this_thread::sleep_until(start + 1ms);
    }
}

void Engine::TriggerbotThread() {
    while (true) {
        if (!cfg::enabled || !cfg::aim::triggerbot::enabled) {
            std::this_thread::sleep_for(std::chrono::milliseconds(15));
            continue;
        }

        auto p = Engine::GetProcess();
        if (!p) {
            std::this_thread::sleep_for(std::chrono::milliseconds(50));
            continue;
        }

        auto snapshot = Cache::CopySnapshot();
        uintptr_t local_pawn = p->read<uintptr_t>(Engine::GetClient().base + offsets::localPlayerPawn);
        if (!local_pawn)
            local_pawn = snapshot.local.GetPawnAddr();

        if (!local_pawn) {
            std::this_thread::sleep_for(std::chrono::milliseconds(10));
            continue;
        }

        int screen_w = GetSystemMetrics(SM_CXSCREEN);
        int screen_h = GetSystemMetrics(SM_CYSCREEN);
        Vec2_t screen_center{ (float)screen_w * 0.5f, (float)screen_h * 0.5f };
        Vec2_t screen_size{ (float)screen_w, (float)screen_h };

        bool target_detected = false;

        // 1. Check crosshair entity index (unless head_only is enabled)
        if (!cfg::aim::triggerbot::head_only) {
            int crosshair_id = p->read<int>(local_pawn + offsets::pawn::m_iIDEntIndex);
            if (crosshair_id > 0) {
                uintptr_t ent_list = p->read<uintptr_t>(Engine::GetClient().base + offsets::entityList);
                if (ent_list) {
                    uintptr_t list_entry = p->read<uintptr_t>(ent_list + 0x8 * ((crosshair_id & 0x7FFF) >> 9) + 0x10);
                    if (list_entry) {
                        uintptr_t target_pawn = p->read<uintptr_t>(list_entry + 0x70 * (crosshair_id & 0x1FF));
                        if (target_pawn && target_pawn != local_pawn) {
                            int health = p->read<int>(target_pawn + offsets::pawn::m_iHealth);
                            int team = p->read<int>(target_pawn + offsets::pawn::m_iTeamNum);
                            if (health > 0 && (cfg::esp::team || team != snapshot.local.team)) {
                                target_detected = true;
                            }
                        }
                    }
                }
            }
        }

        // 2. Check if crosshair is on enemy Head ESP or inside their upper-body hitbox
        if (!target_detected) {
            for (auto& player : snapshot.players) {
                if (player.localplayer || !player.alive)
                    continue;
                if (!cfg::esp::team && player.team == snapshot.local.team)
                    continue;
                if (cfg::aim::triggerbot::visible_only && !cfg::aim::triggerbot::wallbang && !player.spotted)
                    continue;

                if (player.bone_list.size() > bone_index::head) {
                    Vec2_t head_screen;
                    if (snapshot.game.view_matrix.wts(player.bone_list[bone_index::head].pos, screen_size, head_screen)) {
                        if (std::hypot(head_screen.x - screen_center.x, head_screen.y - screen_center.y) <= 20.0f) {
                            target_detected = true;
                            break;
                        }
                    }
                }

                if (!cfg::aim::triggerbot::head_only) {
                    std::pair<Vec2_t, Vec2_t> bounds;
                    if (player.GetBounds(snapshot.game.view_matrix, screen_size, bounds)) {
                        if (screen_center.x >= bounds.first.x && screen_center.x <= bounds.second.x &&
                            screen_center.y >= bounds.first.y && screen_center.y <= bounds.second.y) {
                            target_detected = true;
                            break;
                        }
                    }
                }
            }
        }

        if (target_detected) {
            int delay = cfg::aim::triggerbot::delay_ms;
            if (cfg::aim::triggerbot::humanize && cfg::aim::triggerbot::humanize_range > 0) {
                int range = cfg::aim::triggerbot::humanize_range;
                int offset = (std::rand() % (range * 2 + 1)) - range;
                delay = (std::max)(0, delay + offset);
            }
            if (delay > 0)
                std::this_thread::sleep_for(std::chrono::milliseconds(delay));

            INPUT in[2]{};
            in[0].type = INPUT_MOUSE;
            in[0].mi.dwFlags = MOUSEEVENTF_LEFTDOWN;
            in[1].type = INPUT_MOUSE;
            in[1].mi.dwFlags = MOUSEEVENTF_LEFTUP;
            SendInput(1, &in[0], sizeof(INPUT));
            std::this_thread::sleep_for(std::chrono::milliseconds(25));
            SendInput(1, &in[1], sizeof(INPUT));

            std::this_thread::sleep_for(std::chrono::milliseconds(40));
        } else {
            std::this_thread::sleep_for(std::chrono::milliseconds(4));
        }
    }
}

void Engine::AimbotThread() {
    while (true) {
        if (!cfg::enabled || (!cfg::aim::aimbot_enabled && !cfg::rage::enabled)) {
            std::this_thread::sleep_for(std::chrono::milliseconds(10));
            continue;
        }

        auto p = Engine::GetProcess();
        if (!p) {
            std::this_thread::sleep_for(std::chrono::milliseconds(50));
            continue;
        }

        int screen_w = GetSystemMetrics(SM_CXSCREEN);
        int screen_h = GetSystemMetrics(SM_CYSCREEN);
        Vec2_t screen_center{ (float)screen_w * 0.5f, (float)screen_h * 0.5f };
        Vec2_t screen_size{ (float)screen_w, (float)screen_h };

        auto snapshot = Cache::CopySnapshot();
        auto& local = snapshot.local;

        Vec3_t local_pos = local.pos;
        if (local.index == -1 || !local.alive) {
            uintptr_t local_pawn = p->read<uintptr_t>(Engine::GetClient().base + offsets::localPlayerPawn);
            if (!local_pawn) {
                std::this_thread::sleep_for(std::chrono::milliseconds(5));
                continue;
            }
            local_pos = p->read<Vec3_t>(local_pawn + offsets::pawn::m_vOldOrigin);
        }

        bool rage = cfg::rage::enabled;
        float best_dist = rage ? 1e9f : cfg::aim::aimbot_fov;
        Vec2_t best_target_screen{ 0.f, 0.f };
        bool found_target = false;

        for (auto& player : snapshot.players) {
            if (player.localplayer || !player.alive)
                continue;
            if (!cfg::esp::team && player.team == local.team)
                continue;
            if ((rage ? cfg::rage::visible_only : cfg::aim::aimbot_visible_only) && !player.spotted)
                continue;

            Vec2_t target_screen{};
            bool has_target = false;

            if (cfg::esp::head_tracker && player.bone_list.size() > bone_index::head) {
                auto head_bone = player.bone_list[bone_index::head];
                if (head_bone.pos.x != 0.f || head_bone.pos.y != 0.f || head_bone.pos.z != 0.f) {
                    has_target = snapshot.game.view_matrix.wts(head_bone.pos, screen_size, target_screen);
                }
            } else {
                std::pair<Vec2_t, Vec2_t> bounds;
                if (player.GetBounds(snapshot.game.view_matrix, screen_size, bounds)) {
                    target_screen.x = (bounds.first.x + bounds.second.x) * 0.5f;
                    target_screen.y = bounds.first.y + (bounds.second.y - bounds.first.y) * 0.25f;
                    has_target = true;
                } else if (player.bone_list.size() > bone_index::head) {
                    has_target = snapshot.game.view_matrix.wts(player.bone_list[bone_index::head].pos, screen_size, target_screen);
                }
            }

            if (!has_target)
                continue;

            float dist = std::hypot(target_screen.x - screen_center.x, target_screen.y - screen_center.y);
            if (dist < best_dist) {
                best_dist = dist;
                best_target_screen = target_screen;
                found_target = true;
            }
        }

        if (found_target) {
            float smooth = rage ? 1.0f : (std::max)(1.0f, cfg::aim::aimbot_smooth);
            float dx = (best_target_screen.x - screen_center.x) / smooth;
            float dy = (best_target_screen.y - screen_center.y) / smooth;

            if (std::abs(dx) > 0.2f && std::abs(dx) < 1.0f) dx = (dx > 0.f) ? 1.0f : -1.0f;
            if (std::abs(dy) > 0.2f && std::abs(dy) < 1.0f) dy = (dy > 0.f) ? 1.0f : -1.0f;

            INPUT in{};
            in.type = INPUT_MOUSE;
            in.mi.dwFlags = MOUSEEVENTF_MOVE;
            in.mi.dx = static_cast<LONG>(std::round(dx));
            in.mi.dy = static_cast<LONG>(std::round(dy));
            if (in.mi.dx != 0 || in.mi.dy != 0)
                SendInput(1, &in, sizeof(INPUT));
        }

        std::this_thread::sleep_for(std::chrono::milliseconds(4));
    }
}

bool Engine::AwaitProcess() {
    if (!process || process->handle_) // Process not initialized, or already attached
        return false;

    do {
        if (process->AttachProcess("cs2.exe"))
            break;

        if (process->pid_ && !process->handle_) {
            LOGF(FATAL, "Insufficient permissions to open a handle to the process. Try running as Administrator.");
            return false;
        }

        static int attempts = 0;

        if (!attempts)
            LOGF(INFO, "Waiting 50s for the game to open...");

        if (attempts > 10)
            return false;
        attempts++;

        std::this_thread::sleep_for(5s);
    } while (true);

    return true;
}

bool Engine::AwaitModules() {
    if (!process || !process->handle_) // Process not initialized, or not attached
        return false;

    LOGF(INFO, "Waiting for the game to open...");

    do {
        this->client = process->GetModule("client.dll");
        this->engine = process->GetModule("engine2.dll");

        if (this->client.base && this->engine.base)
            break;

        static int attempts = 0;
        if (attempts > 10)
            return false;
        attempts++;

        std::this_thread::sleep_for(5s);
    } while (true);

    return true;
}

void Engine::SpinbotThread() {
    float current_yaw = 0.0f;

    while (true) {
        if (!cfg::enabled) {
            std::this_thread::sleep_for(std::chrono::milliseconds(10));
            continue;
        }

        auto p = Engine::GetProcess();
        auto client_mod = Engine::GetClient();
        if (!p || !client_mod.base) {
            std::this_thread::sleep_for(std::chrono::milliseconds(50));
            continue;
        }

        // Bhop: spam jump while Space is held, stop as soon as Space is released
        static bool was_space_held = false;
        static bool jump_toggle = false;
        if (cfg::misc::bhop) {
            bool space_held = (GetAsyncKeyState(VK_SPACE) & 0x8000) != 0;
            if (space_held) {
                was_space_held = true;
                jump_toggle = !jump_toggle;
                if (offsets::jump) {
                    p->write<int>(client_mod.base + offsets::jump, jump_toggle ? 65537 : 256);
                } else {
                    HWND hwnd = FindWindowA(nullptr, "Counter-Strike 2");
                    if (hwnd) {
                        PostMessageA(hwnd, jump_toggle ? WM_KEYDOWN : WM_KEYUP, VK_SPACE,
                            jump_toggle ? 0x00390001 : 0xC0390001);
                    }
                }
            } else if (was_space_held) {
                was_space_held = false;
                jump_toggle = false;
                if (offsets::jump)
                    p->write<int>(client_mod.base + offsets::jump, 256);
            }
        }

        if (!cfg::misc::spinbot || !offsets::viewAngles) {
            std::this_thread::sleep_for(std::chrono::milliseconds(cfg::misc::bhop ? 1 : 5));
            continue;
        }

        // Pause while shooting
        if (GetAsyncKeyState(VK_LBUTTON) & 0x8000) {
            std::this_thread::sleep_for(std::chrono::milliseconds(2));
            continue;
        }

        auto snapshot = Cache::CopySnapshot();
        if (!snapshot.local.alive) {
            std::this_thread::sleep_for(std::chrono::milliseconds(10));
            continue;
        }

        Vec3_t view_angles = p->read<Vec3_t>(client_mod.base + offsets::viewAngles);
        current_yaw += cfg::misc::spinbot_speed;
        while (current_yaw > 180.0f) current_yaw -= 360.0f;
        while (current_yaw < -180.0f) current_yaw += 360.0f;
        view_angles.y = current_yaw;

        if (cfg::misc::spinbot_pitch == 1)
            view_angles.x = 89.0f;
        else if (cfg::misc::spinbot_pitch == 2)
            view_angles.x = -89.0f;

        if (view_angles.x > 89.0f) view_angles.x = 89.0f;
        if (view_angles.x < -89.0f) view_angles.x = -89.0f;
        view_angles.z = 0.0f;

        p->write<Vec3_t>(client_mod.base + offsets::viewAngles, view_angles);
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }
}

void Engine::HitDetectThread() {
    std::unordered_map<uintptr_t, int> prev_hp;

    while (true) {
        std::this_thread::sleep_for(std::chrono::milliseconds(15));

        if (!cfg::enabled || (!cfg::misc::hit_sound && !cfg::misc::hit_effect)) {
            prev_hp.clear();
            continue;
        }

        auto snapshot = Cache::CopySnapshot();
        if (!snapshot.local.alive) {
            prev_hp.clear();
            continue;
        }

        bool any_hit = false;
        std::unordered_map<uintptr_t, int> cur_hp;

        for (const auto& pl : snapshot.players) {
            if (pl.localplayer || pl.team == snapshot.local.team)
                continue;

            uintptr_t pawn = pl.GetPawnAddr();
            if (!pawn)
                continue;

            int hp = pl.alive ? pl.health : 0;
            cur_hp[pawn] = hp;
            auto it = prev_hp.find(pawn);
            if (it != prev_hp.end() && it->second > 0 && hp < it->second) {
                int dmg = it->second - hp;
                any_hit = true;

                if (cfg::misc::hit_effect) {
                    Vec3_t hit_pos = (pl.bone_list.size() > bone_index::head)
                        ? pl.bone_list[bone_index::head].pos
                        : (pl.pos + Vec3_t(0.f, 0.f, 64.f));

                    std::lock_guard<std::mutex> lock(g_hit_mutex);
                    g_hit_markers.push_back({ hit_pos, dmg, std::chrono::steady_clock::now() });
                }
            }
        }

        prev_hp = std::move(cur_hp);

        if (any_hit && cfg::misc::hit_sound) {
            int type = cfg::misc::hit_sound_type;
            std::string custom_path = cfg::misc::hit_sound_custom_path;
            std::thread([type, custom_path]() {
                std::string path;
                if (type == 2 && !custom_path.empty()) {
                    path = custom_path;
                    if (path.size() >= 2 && path.front() == '"' && path.back() == '"')
                        path = path.substr(1, path.size() - 2);
                } else {
                    char mod_path[MAX_PATH]{};
                    HMODULE hMod = nullptr;
                    GetModuleHandleExA(
                        GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                        reinterpret_cast<LPCSTR>(&Engine::Init),
                        &hMod
                    );
                    std::string dir = "C:\\Users\\leonl\\Downloads\\Israeliternal\\Israeliternal\\bin\\Release";
                    if (hMod && GetModuleFileNameA(hMod, mod_path, MAX_PATH) > 0) {
                        std::string full(mod_path);
                        size_t pos = full.find_last_of("\\/");
                        if (pos != std::string::npos)
                            dir = full.substr(0, pos);
                    }
                    path = dir + ((type == 1) ? "\\sounds\\hitsound2.mp3" : "\\sounds\\hitsound1.mp3");
                }

                if (path.size() >= 4 && _stricmp(path.c_str() + path.size() - 4, ".wav") == 0) {
                    PlaySoundA(path.c_str(), nullptr, SND_FILENAME | SND_ASYNC);
                } else {
                    mciSendStringA("close hitsound", nullptr, 0, nullptr);
                    std::string open_cmd = "open \"" + path + "\" alias hitsound";
                    if (mciSendStringA(open_cmd.c_str(), nullptr, 0, nullptr) == 0) {
                        mciSendStringA("setaudio hitsound volume to 1000", nullptr, 0, nullptr);
                        mciSendStringA("play hitsound", nullptr, 0, nullptr);
                    }
                }
            }).detach();
        }
    }
}
