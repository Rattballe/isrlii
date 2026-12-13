#include "Menu.hpp"

#include <unordered_map>
#include "core/engine/Engine.hpp"
#include "core/engine/cache/Cache.hpp"
#include "gui/renderer/Renderer.hpp"
#include "gui/renderer/window/Window.hpp"
#include "assets/fonts/Icons.h"
#include "keys/KeySystem.hpp"
#include "config/Config.hpp"

namespace {
	// Draw a 6-pointed Star of David in the sidebar header
	void DrawStarOfDavid(ImDrawList* dl, ImVec2 center, float radius, ImU32 col, float thickness = 2.0f) {
		const float h = radius * 0.8660254f; // sqrt(3)/2
		const float r2 = radius * 0.5f;
		// Upward triangle
		dl->AddTriangle(
			ImVec2(center.x, center.y - radius),
			ImVec2(center.x - h, center.y + r2),
			ImVec2(center.x + h, center.y + r2),
			col, thickness
		);
		// Downward triangle
		dl->AddTriangle(
			ImVec2(center.x, center.y + radius),
			ImVec2(center.x - h, center.y - r2),
			ImVec2(center.x + h, center.y - r2),
			col, thickness
		);
	}

	// Smoothly animated pill toggle switch (crimson/red theme)
	bool ToggleSwitch(const char* label, bool* v) {
		ImGui::PushID(label);
		ImGuiID id = ImGui::GetID("##toggle");
		static std::unordered_map<ImGuiID, float> anim;
		float& t = anim[id];
		float dt = ImGui::GetIO().DeltaTime;
		float target = *v ? 1.0f : 0.0f;
		t += (target - t) * (std::min)(1.0f, dt * 14.0f);

		float w = 36.0f, h = 18.0f;
		ImVec2 p = ImGui::GetCursorScreenPos();
		ImDrawList* dl = ImGui::GetWindowDrawList();
		bool clicked = ImGui::InvisibleButton("##toggle", ImVec2(w, h));
		if (clicked)
			*v = !*v;

		ImU32 bg = IM_COL32(
			(int)(42 + t * (190 - 42)),
			(int)(42 + t * (35 - 42)),
			(int)(46 + t * (50 - 46)),
			255
		);
		dl->AddRectFilled(p, ImVec2(p.x + w, p.y + h), bg, h * 0.5f);

		float r = h * 0.36f;
		float cx = p.x + h * 0.5f + t * (w - h);
		float cy = p.y + h * 0.5f;
		dl->AddCircleFilled(ImVec2(cx, cy), r, IM_COL32(245, 245, 248, 255));

		ImGui::SameLine(0, 10.0f);
		ImGui::TextUnformatted(label);

		ImGui::PopID();
		return clicked;
	}
}

bool Menu::Init() {
    return GetInstance().InitImpl();
}

void Menu::Render() {
	return GetInstance().RenderImpl();
}

void Menu::RenderStartupHelp() {
	return GetInstance().RenderStartupHelpImpl();
}

ImVec2 Menu::GetPos() {
	return GetInstance().pos;
}

ImVec2 Menu::GetSize() {
	return GetInstance().size;
}

bool Menu::InitImpl() {
	SetupStyles();
	LOGF(INFO, "Successfully initialized menu...");
	return true;
}

void Menu::RenderImpl() {
	if (!isSetup)
		return;

	static auto io = ImGui::GetIO();
	static auto screen = io.DisplaySize;

	ImGui::SetNextWindowSize(ImVec2(780, 510), ImGuiCond_FirstUseEver);
	ImGui::SetNextWindowPos(ImVec2(screen.x * 0.5f - 390, screen.y * 0.5f - 255), ImGuiCond_FirstUseEver);

	ImGuiWindowFlags win_flags = ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoTitleBar;

	if (ImGui::Begin("##israeli_cheeto_main", nullptr, win_flags)) {
		this->pos = ImGui::GetWindowPos();
		this->size = ImGui::GetWindowSize();

		static int active_tab = Tab::AIM;
		static int prev_tab = Tab::AIM;
		static float tab_alpha = 1.0f;

		if (active_tab != prev_tab) {
			tab_alpha = 0.0f;
			prev_tab = active_tab;
		}
		tab_alpha += (1.0f - tab_alpha) * (std::min)(1.0f, ImGui::GetIO().DeltaTime * 10.0f);

		ImGui::BeginChild("##main_split", ImVec2(0, 0), false, ImGuiWindowFlags_NoScrollbar);
		{
			auto size = ImGui::GetContentRegionAvail();
			const float sidebar_width = 185.0f;

			// ==========================================
			// LEFT SIDEBAR (Dark Crimson Gradient + Star of David)
			// ==========================================
			ImGui::PushStyleColor(ImGuiCol_ChildBg, ImVec4(0.06f, 0.06f, 0.07f, 1.0f));
			ImGui::BeginChild("##tab_sidebar", ImVec2(sidebar_width, size.y), true, ImGuiWindowFlags_NoScrollbar);
			{
				ImVec2 sp0 = ImGui::GetWindowPos();
				ImVec2 sp1 = ImVec2(sp0.x + sidebar_width, sp0.y + size.y);
				ImDrawList* sdl = ImGui::GetWindowDrawList();
				sdl->AddRectFilledMultiColor(
					sp0, sp1,
					IM_COL32(85, 16, 24, 110),
					IM_COL32(20, 12, 14, 220),
					IM_COL32(35, 10, 14, 220),
					IM_COL32(95, 16, 24, 130)
				);

				// Star of David Logo at top-left
				ImGui::Dummy(ImVec2(0, 52));
				DrawStarOfDavid(sdl, ImVec2(sp0.x + sidebar_width * 0.5f, sp0.y + 32.0f), 17.0f, IM_COL32(225, 65, 80, 255), 2.2f);

				auto navBtn = [&](const char* label, int tabId) {
					bool active = (active_tab == tabId);
					if (active) {
						ImGui::PushStyleColor(ImGuiCol_Button,        ImVec4(0.55f, 0.12f, 0.18f, 0.35f));
						ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.65f, 0.15f, 0.22f, 0.50f));
						ImGui::PushStyleColor(ImGuiCol_Text,          ImVec4(1.00f, 1.00f, 1.00f, 1.00f));
					} else {
						ImGui::PushStyleColor(ImGuiCol_Button,        ImVec4(0, 0, 0, 0));
						ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.25f, 0.10f, 0.13f, 0.35f));
						ImGui::PushStyleColor(ImGuiCol_Text,          ImVec4(0.65f, 0.65f, 0.70f, 1.00f));
					}
					ImGui::PushStyleVar(ImGuiStyleVar_ButtonTextAlign, ImVec2(0.10f, 0.5f));
					if (ImGui::Button(label, ImVec2(-1, 30)))
						active_tab = tabId;
					ImGui::PopStyleVar();
					ImGui::PopStyleColor(3);
				};

				ImGui::Spacing();
				navBtn("  Aimbot", Tab::AIM);
				navBtn("  Rage", Tab::RAGE);
				navBtn("  Players", Tab::ESP);
				navBtn("  World", Tab::MISC);
				navBtn("  Skins", Tab::SKINS);
				navBtn("  Misc & Config", Tab::SETTINGS);

				// Bottom User / License Card
				auto avail_y = ImGui::GetContentRegionAvail().y;
				ImGui::SetCursorPosY(ImGui::GetCursorPos().y + avail_y - 52.0f);
				ImGui::Separator();
				ImGui::SetCursorPosX(12);
				ImGui::TextColored(ImVec4(0.90f, 0.28f, 0.35f, 1.00f), "israeli cheeto");
				ImGui::SetCursorPosX(12);
				ImGui::TextDisabled("expires in: %s", Keys::TimeRemainingStr().c_str());
			}
			ImGui::EndChild();
			ImGui::PopStyleColor();

			ImGui::SameLine();

			// ==========================================
			// RIGHT CONTENT AREA (Animated Fade + Cards)
			// ==========================================
			ImGui::PushStyleVar(ImGuiStyleVar_Alpha, tab_alpha);
			ImGui::PushStyleColor(ImGuiCol_ChildBg, ImVec4(0.065f, 0.065f, 0.075f, 1.0f));
			ImGui::BeginChild("##tab_content", ImVec2(0, size.y), true);
			{
				const char* tabName = "Aimbot";
				const char* subName = "Legitbot";
				if (active_tab == Tab::RAGE)     { tabName = "Rage"; subName = "Ragebot & Anti-Aim"; }
				else if (active_tab == Tab::RAGE)
				{
					ImGui::BeginChild("##rage_left", ImVec2(ImGui::GetContentRegionAvail().x * 0.5f - 6.0f, 0), true);
					{
						ImGui::TextDisabled("Ragebot");
						ImGui::Separator();
						ToggleSwitch("Enable Ragebot", &cfg::rage::enabled);
						ImGui::SliderFloat("Rage FOV", &cfg::rage::fov, 10.0f, 180.0f, "%.0f deg");
						ToggleSwitch("Auto Fire", &cfg::rage::auto_fire);
						ToggleSwitch("Rage Visible Only", &cfg::rage::visible_only);
						static const char* target_modes[] = { "Crosshair", "Distance" };
						ImGui::Combo("Target Mode", &cfg::rage::target_mode, target_modes, IM_ARRAYSIZE(target_modes));
					}
					ImGui::EndChild();

					ImGui::SameLine(0, 12.0f);

					ImGui::BeginChild("##rage_right", ImVec2(0, 0), true);
					{
						ImGui::TextDisabled("Anti-Aim & Exploits");
						ImGui::Separator();
						ToggleSwitch("Spinbot", &cfg::misc::spinbot);
						if (cfg::misc::spinbot) {
							ImGui::SliderFloat("Spin Speed", &cfg::misc::spinbot_speed, 1.0f, 90.0f, "%.1f deg");
							static const char* pitch_modes[] = { "Off", "Down (89)", "Up (-89)" };
							ImGui::Combo("Spin Pitch", &cfg::misc::spinbot_pitch, pitch_modes, IM_ARRAYSIZE(pitch_modes));
						}
						ToggleSwitch("No Recoil (RCS)", &cfg::aim::rcs_enabled);
						ToggleSwitch("Auto Bunnyhop", &cfg::misc::bhop);
					}
					ImGui::EndChild();
				}
				else if (active_tab == Tab::ESP) { tabName = "Visuals"; subName = "Players"; }
				else if (active_tab == Tab::MISC){ tabName = "Visuals"; subName = "World"; }
				else if (active_tab == Tab::SKINS){ tabName = "Utilities"; subName = "Skins"; }
				else if (active_tab == Tab::SETTINGS){ tabName = "Misc"; subName = "Settings"; }

				ImGui::TextColored(ImVec4(0.90f, 0.28f, 0.35f, 1.0f), "%s", tabName);
				ImGui::SameLine();
				ImGui::TextDisabled(">  %s", subName);
				ImGui::Separator();
				ImGui::Spacing();

				if (active_tab == Tab::AIM)
				{
					ImGui::BeginChild("##aim_left", ImVec2(ImGui::GetContentRegionAvail().x * 0.5f - 6.0f, 0), true);
					{
						ImGui::TextDisabled("Aimbot");
						ImGui::Separator();
						ToggleSwitch("Aimbot Enable", &cfg::aim::aimbot_enabled);
						ToggleSwitch("Draw FOV Circle", &cfg::aim::draw_fov);
						ToggleSwitch("Visible Only", &cfg::aim::aimbot_visible_only);
						ImGui::Spacing();
						ImGui::TextDisabled("Ragebot");
						ImGui::Separator();
						ToggleSwitch("Enable Ragebot", &cfg::rage::enabled);
						if (cfg::rage::enabled) {
							ImGui::SliderFloat("Rage FOV", &cfg::rage::fov, 10.0f, 180.0f, "%.0f deg");
							ToggleSwitch("Auto Fire", &cfg::rage::auto_fire);
							ToggleSwitch("Rage Visible Only", &cfg::rage::visible_only);
							static const char* target_modes[] = { "Crosshair", "Distance" };
							ImGui::Combo("Target Mode", &cfg::rage::target_mode, target_modes, IM_ARRAYSIZE(target_modes));
						}
						ToggleSwitch("Enable RCS", &cfg::aim::rcs_enabled);

						ImGui::Spacing();
						ImGui::TextDisabled("Triggerbot");
						ImGui::Separator();
						ToggleSwitch("Triggerbot Enable", &cfg::aim::triggerbot::enabled);
						ToggleSwitch("Head ESP Only", &cfg::aim::triggerbot::head_only);
						ToggleSwitch("Wallbang", &cfg::aim::triggerbot::wallbang);
					}
					ImGui::EndChild();

					ImGui::SameLine(0, 12.0f);

					ImGui::BeginChild("##aim_right", ImVec2(0, 0), true);
					{
						ImGui::TextDisabled("Parameters");
						ImGui::Separator();
						ImGui::SliderFloat("Aimbot FOV", &cfg::aim::aimbot_fov, 10.f, 400.f, "%.0f px");
						ImGui::SliderFloat("Aimbot Smooth", &cfg::aim::aimbot_smooth, 1.f, 25.f, "%.1f");
						ImGui::SliderFloat("RCS Strength", &cfg::aim::rcs_strength, 0.1f, 2.0f, "%.2f");
						ImGui::SliderInt("Trigger Delay (ms)", &cfg::aim::triggerbot::delay_ms, 0, 300);
						ToggleSwitch("Humanize Delay", &cfg::aim::triggerbot::humanize);
						if (cfg::aim::triggerbot::humanize)
							ImGui::SliderInt("Variance (+/- ms)", &cfg::aim::triggerbot::humanize_range, 5, 60);
					}
					ImGui::EndChild();
				}
				else if (active_tab == Tab::RAGE)
				{
					ImGui::BeginChild("##rage_left", ImVec2(ImGui::GetContentRegionAvail().x * 0.5f - 6.0f, 0), true);
					{
						ImGui::TextDisabled("Ragebot");
						ImGui::Separator();
						ToggleSwitch("Enable Ragebot", &cfg::rage::enabled);
						ImGui::SliderFloat("Rage FOV", &cfg::rage::fov, 10.0f, 180.0f, "%.0f deg");
						ToggleSwitch("Auto Fire", &cfg::rage::auto_fire);
						ToggleSwitch("Rage Visible Only", &cfg::rage::visible_only);
						static const char* target_modes[] = { "Crosshair", "Distance" };
						ImGui::Combo("Target Mode", &cfg::rage::target_mode, target_modes, IM_ARRAYSIZE(target_modes));
					}
					ImGui::EndChild();

					ImGui::SameLine(0, 12.0f);

					ImGui::BeginChild("##rage_right", ImVec2(0, 0), true);
					{
						ImGui::TextDisabled("Anti-Aim & Exploits");
						ImGui::Separator();
						ToggleSwitch("Spinbot", &cfg::misc::spinbot);
						if (cfg::misc::spinbot) {
							ImGui::SliderFloat("Spin Speed", &cfg::misc::spinbot_speed, 1.0f, 90.0f, "%.1f deg");
							static const char* pitch_modes[] = { "Off", "Down (89)", "Up (-89)" };
							ImGui::Combo("Spin Pitch", &cfg::misc::spinbot_pitch, pitch_modes, IM_ARRAYSIZE(pitch_modes));
						}
						ToggleSwitch("No Recoil (RCS)", &cfg::aim::rcs_enabled);
						ToggleSwitch("Auto Bunnyhop", &cfg::misc::bhop);
					}
					ImGui::EndChild();
				}
				else if (active_tab == Tab::ESP)
				{
					ImGui::BeginChild("##esp_left", ImVec2(ImGui::GetContentRegionAvail().x * 0.5f - 6.0f, 0), true);
					{
						ImGui::TextDisabled("ESP");
						ImGui::Separator();
						ToggleSwitch("Only visible", &cfg::esp::spotted);
						ToggleSwitch("Name", &cfg::esp::flags::name);
						ToggleSwitch("Box", &cfg::esp::box);
						ToggleSwitch("Health", &cfg::esp::health);
						ToggleSwitch("Armor", &cfg::esp::armor);
						ToggleSwitch("Weapon icon", &cfg::esp::flags::weapon);
						ToggleSwitch("Ammo", &cfg::esp::flags::ammo);
						ToggleSwitch("Skeleton", &cfg::esp::skeleton);
						ToggleSwitch("Head Tracker", &cfg::esp::head_tracker);
					}
					ImGui::EndChild();

					ImGui::SameLine(0, 12.0f);

					ImGui::BeginChild("##esp_right", ImVec2(0, 0), true);
					{
						ImGui::TextDisabled("Extra");
						ImGui::Separator();
						ToggleSwitch("Glow", &cfg::esp::glow);
						ToggleSwitch("Chams", &cfg::esp::chams);
						ToggleSwitch("Snaplines", &cfg::esp::tracers);
						ToggleSwitch("Show Teammates", &cfg::esp::team);
						ToggleSwitch("Ping (ms)", &cfg::esp::flags::ping);
						ToggleSwitch("Money ($)", &cfg::esp::flags::money);
						ToggleSwitch("Flashed Alert", &cfg::esp::flags::flashed);
						ToggleSwitch("Reloading Alert", &cfg::esp::flags::reloading);
						ToggleSwitch("Defusing Alert", &cfg::esp::flags::defusing);
						ToggleSwitch("Scoped Alert", &cfg::esp::flags::scoped);

						ImGui::Spacing();
						ImGui::TextDisabled("Colors");
						ImGui::Separator();
						ImGui::ColorEdit4("Box Enemy", &cfg::esp::colors::box_enemy.r, ImGuiColorEditFlags_NoInputs | ImGuiColorEditFlags_AlphaBar);
						ImGui::ColorEdit4("Box Team", &cfg::esp::colors::box_team.r, ImGuiColorEditFlags_NoInputs | ImGuiColorEditFlags_AlphaBar);
						ImGui::ColorEdit4("Skeleton Enemy", &cfg::esp::colors::skeleton_enemy.r, ImGuiColorEditFlags_NoInputs | ImGuiColorEditFlags_AlphaBar);
						ImGui::ColorEdit4("Skeleton Team", &cfg::esp::colors::skeleton_team.r, ImGuiColorEditFlags_NoInputs | ImGuiColorEditFlags_AlphaBar);
						ImGui::ColorEdit4("Glow Enemy", &cfg::esp::colors::glow_enemy.r, ImGuiColorEditFlags_NoInputs | ImGuiColorEditFlags_AlphaBar);
						ImGui::ColorEdit4("Glow Team", &cfg::esp::colors::glow_team.r, ImGuiColorEditFlags_NoInputs | ImGuiColorEditFlags_AlphaBar);
						ImGui::ColorEdit4("Chams Enemy", &cfg::esp::colors::chams_enemy.r, ImGuiColorEditFlags_NoInputs | ImGuiColorEditFlags_AlphaBar);
						ImGui::ColorEdit4("Chams Team", &cfg::esp::colors::chams_team.r, ImGuiColorEditFlags_NoInputs | ImGuiColorEditFlags_AlphaBar);
						ImGui::ColorEdit4("Head Tracker Enemy", &cfg::esp::colors::tracker_enemy.r, ImGuiColorEditFlags_NoInputs | ImGuiColorEditFlags_AlphaBar);
						ImGui::ColorEdit4("Head Tracker Team", &cfg::esp::colors::tracker_team.r, ImGuiColorEditFlags_NoInputs | ImGuiColorEditFlags_AlphaBar);
						ImGui::ColorEdit4("Snaplines Enemy", &cfg::esp::colors::tracer_enemy.r, ImGuiColorEditFlags_NoInputs | ImGuiColorEditFlags_AlphaBar);
						ImGui::ColorEdit4("Snaplines Team", &cfg::esp::colors::tracer_team.r, ImGuiColorEditFlags_NoInputs | ImGuiColorEditFlags_AlphaBar);
					}
					ImGui::EndChild();
				}
				else if (active_tab == Tab::MISC)
				{
					ImGui::BeginChild("##misc_left", ImVec2(ImGui::GetContentRegionAvail().x * 0.5f - 6.0f, 0), true);
					{
						ImGui::TextDisabled("World");
						ImGui::Separator();
						ToggleSwitch("3D Bomb Box", &cfg::esp::bomb);
						ToggleSwitch("Bomb Location", &cfg::world::bomb::location);
						ToggleSwitch("Bomb Timer", &cfg::world::bomb::timer);
						ToggleSwitch("Spectator List", &cfg::world::spectators::enabled);
						ToggleSwitch("2D Radar", &cfg::world::radar::enabled);
						if (cfg::world::radar::enabled)
							ImGui::SliderFloat("Radar Range", &cfg::world::radar::range, 500.f, 6000.f, "%.0f");
					}
					ImGui::EndChild();

					ImGui::SameLine(0, 12.0f);

					ImGui::BeginChild("##misc_right", ImVec2(0, 0), true);
					{
						ImGui::TextDisabled("Local Player");
						ImGui::Separator();
						ToggleSwitch("Auto Bunnyhop", &cfg::misc::bhop);
						ToggleSwitch("No Flash (Internal)", &cfg::misc::no_flash);
						ToggleSwitch("FOV Changer (Internal)", &cfg::misc::fov_changer);
						if (cfg::misc::fov_changer)
							ImGui::SliderInt("Camera FOV", &cfg::misc::fov_value, 60, 130);
						ToggleSwitch("Sniper Crosshair", &cfg::world::crosshair::enabled);
						ToggleSwitch("Velocity Graph", &cfg::world::velocity::enabled);
						ImGui::Spacing();
						ImGui::TextDisabled("Atmosphere & Audio");
						ImGui::Separator();
						ToggleSwitch("Sky Color", &cfg::misc::sky_changer);
						if (cfg::misc::sky_changer)
							ImGui::ColorEdit3("Sky Tint", cfg::misc::sky_col, ImGuiColorEditFlags_NoInputs);
						ToggleSwitch("Fog Color", &cfg::misc::fog_changer);
						if (cfg::misc::fog_changer)
							ImGui::ColorEdit3("Fog Tint", cfg::misc::fog_col, ImGuiColorEditFlags_NoInputs);
						ToggleSwitch("Hit Sound", &cfg::misc::hit_sound);
						if (cfg::misc::hit_sound) {
							static const char* hit_sounds[] = { "Hit Sound 1", "Hit Sound 2", "Custom" };
							ImGui::Combo("Sound Type", &cfg::misc::hit_sound_type, hit_sounds, IM_ARRAYSIZE(hit_sounds));
							if (cfg::misc::hit_sound_type == 2) {
								ImGui::InputText("Custom Path (.mp3/.wav)", cfg::misc::hit_sound_custom_path, sizeof(cfg::misc::hit_sound_custom_path));
							}
						}
						ToggleSwitch("Hit Effect (Damage)", &cfg::misc::hit_effect);
						ToggleSwitch("Third Person", &cfg::misc::thirdperson);
						ImGui::Spacing();
						ImGui::TextDisabled("Spinbot");
						ImGui::Separator();
						ToggleSwitch("Spinbot", &cfg::misc::spinbot);
						if (cfg::misc::spinbot) {
							ImGui::SliderFloat("Spin Speed", &cfg::misc::spinbot_speed, 1.0f, 90.0f, "%.1f deg");
							static const char* pitch_modes[] = { "Off", "Down (89)", "Up (-89)" };
							ImGui::Combo("Spin Pitch", &cfg::misc::spinbot_pitch, pitch_modes, IM_ARRAYSIZE(pitch_modes));
						}
					}
					ImGui::EndChild();
				}
				else if (active_tab == Tab::SKINS)
				{
					ImGui::BeginChild("##skins_left", ImVec2(ImGui::GetContentRegionAvail().x * 0.5f - 6.0f, 0), true);
					{
						ToggleSwitch("Enable Skin Changer", &cfg::skins::enabled);
						static const char* weapons[] = { "AK-47", "M4A4", "M4A1-S", "AWP", "Desert Eagle", "USP-S", "Glock-18", "Karambit", "Butterfly", "M9 Bayonet" };
						ImGui::Combo("Weapon", &cfg::skins::selected_weapon, weapons, IM_ARRAYSIZE(weapons));
						ImGui::InputInt("Paint Kit ID", &cfg::skins::paint_kit);
						ImGui::SliderFloat("Wear", &cfg::skins::wear, 0.0001f, 1.0f, "%.4f");
						ImGui::InputInt("Seed", &cfg::skins::seed);
					}
					ImGui::EndChild();

					ImGui::SameLine(0, 12.0f);

					ImGui::BeginChild("##skins_right", ImVec2(0, 0), true);
					{
						ToggleSwitch("StatTrak", &cfg::skins::stattrak);
						if (cfg::skins::stattrak)
							ImGui::InputInt("Kills", &cfg::skins::stattrak_count);
						ImGui::Spacing();
						if (ImGui::Button("Fade (38)", ImVec2(-1, 28))) cfg::skins::paint_kit = 38;
						if (ImGui::Button("Doppler (418)", ImVec2(-1, 28))) cfg::skins::paint_kit = 418;
						if (ImGui::Button("Dragon Lore (344)", ImVec2(-1, 28))) cfg::skins::paint_kit = 344;
						if (ImGui::Button("Asiimov (279)", ImVec2(-1, 28))) cfg::skins::paint_kit = 279;
					}
					ImGui::EndChild();
				}
				else if (active_tab == Tab::SETTINGS)
				{
					ImGui::BeginChild("##sett_left", ImVec2(ImGui::GetContentRegionAvail().x * 0.5f - 6.0f, 0), true);
					{
						if (ToggleSwitch("OBS Streamproof", &cfg::settings::streamproof))
							Window::SetAffinity(Window::hwnd, cfg::settings::streamproof ? WindowAffinity::Invisible : WindowAffinity::Disabled);
						if (ToggleSwitch("VSync", &cfg::settings::vsync))
							Window::vsync = cfg::settings::vsync;
						ToggleSwitch("Free CPU", &cfg::settings::free_cpu);
					}
					ImGui::EndChild();

					ImGui::SameLine(0, 12.0f);

					ImGui::BeginChild("##sett_right", ImVec2(0, 0), true);
					{
						static std::vector<std::string> config_list = Config::GetConfigFiles();
						static int selected_cfg = 0;
						if (!config_list.empty()) {
							if (selected_cfg >= (int)config_list.size()) selected_cfg = 0;
							if (ImGui::BeginCombo("Config (.isrl)", config_list[selected_cfg].c_str())) {
								for (int i = 0; i < (int)config_list.size(); i++) {
									if (ImGui::Selectable(config_list[i].c_str(), selected_cfg == i)) selected_cfg = i;
								}
								ImGui::EndCombo();
							}
						}
						if (ImGui::Button("Load Config", ImVec2(-1, 28)) && !config_list.empty())
							Config::Read(config_list[selected_cfg]);
						if (ImGui::Button("Save Config", ImVec2(-1, 28)) && !config_list.empty())
							Config::Write(config_list[selected_cfg]);
						if (ImGui::Button("Refresh", ImVec2(-1, 26)))
							config_list = Config::GetConfigFiles();
					}
					ImGui::EndChild();
				}
			}
			ImGui::EndChild();
			ImGui::PopStyleColor();
			ImGui::PopStyleVar();
		}
		ImGui::EndChild();
	}

	ImGui::End();
}

void Menu::SetupStyles() {
	ImGuiStyle& style = ImGui::GetStyle();
	style.Colors[ImGuiCol_Text]                 = ImVec4(0.92f, 0.92f, 0.94f, 1.00f);
	style.Colors[ImGuiCol_TextDisabled]         = ImVec4(0.48f, 0.48f, 0.52f, 1.00f);
	style.Colors[ImGuiCol_WindowBg]             = ImVec4(0.055f, 0.055f, 0.065f, 0.98f);
	style.Colors[ImGuiCol_ChildBg]              = ImVec4(0.080f, 0.080f, 0.092f, 1.00f);
	style.Colors[ImGuiCol_Border]               = ImVec4(0.15f, 0.15f, 0.18f, 0.85f);
	style.Colors[ImGuiCol_FrameBg]              = ImVec4(0.12f, 0.12f, 0.14f, 1.00f);
	style.Colors[ImGuiCol_FrameBgHovered]       = ImVec4(0.18f, 0.14f, 0.16f, 1.00f);
	style.Colors[ImGuiCol_FrameBgActive]        = ImVec4(0.24f, 0.16f, 0.18f, 1.00f);
	style.Colors[ImGuiCol_CheckMark]            = ImVec4(0.85f, 0.22f, 0.30f, 1.00f);
	style.Colors[ImGuiCol_SliderGrab]           = ImVec4(0.85f, 0.22f, 0.30f, 1.00f);
	style.Colors[ImGuiCol_SliderGrabActive]     = ImVec4(0.95f, 0.32f, 0.40f, 1.00f);
	style.Colors[ImGuiCol_Button]               = ImVec4(0.14f, 0.14f, 0.16f, 1.00f);
	style.Colors[ImGuiCol_ButtonHovered]        = ImVec4(0.30f, 0.12f, 0.16f, 1.00f);
	style.Colors[ImGuiCol_ButtonActive]         = ImVec4(0.45f, 0.14f, 0.20f, 1.00f);
	style.Colors[ImGuiCol_Separator]            = ImVec4(0.15f, 0.15f, 0.18f, 0.75f);

	style.FrameBorderSize   = 1.0f;
	style.WindowBorderSize  = 1.0f;
	style.ChildBorderSize   = 1.0f;
	style.WindowRounding    = 8.0f;
	style.ChildRounding     = 6.0f;
	style.FrameRounding     = 5.0f;
	style.GrabRounding      = 4.0f;
	style.WindowPadding     = ImVec2(10, 10);
	style.FramePadding      = ImVec2(8, 5);
	style.ItemSpacing       = ImVec2(8, 8);

	auto& io = ImGui::GetIO();
	io.Fonts->AddFontFromFileTTF("C:\\Windows\\Fonts\\segoeui.ttf", 15.5f);
}

void Menu::RenderStartupHelpImpl() {
	static bool has_opened_menu = false;
	if (has_opened_menu) return;
	auto& io = ImGui::GetIO();
	auto screen = io.DisplaySize;
	auto d = ImGui::GetBackgroundDrawList();
	if (Renderer::IsOpen()) has_opened_menu = true;

	auto help = "To OPEN the menu, Use Insert or Right Shift keys\nTo CLOSE, press the End key";
	auto size = ImGui::CalcTextSize(help);
	d->AddText(ImVec2(screen.x * 0.5f - size.x * 0.5f, 80), IM_COL32(255, 255, 255, 255), help);
}
