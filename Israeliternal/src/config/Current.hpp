#pragma once

namespace cfg {
	inline bool enabled = true;
	inline bool show_menu = true;

	namespace esp {
		inline bool team = true;

		inline bool box = true;
		inline bool armor = true;
		inline bool health = true;
		inline bool skeleton = true;
		inline bool head_tracker = true;
		inline bool glow = false;
		inline bool chams = false;
		inline bool health_number = false;

		inline bool spotted = false;

		inline bool tracers = false;
		
		inline bool bomb = true;

		namespace flags {
			inline bool name = true;
			inline bool ping = true;
			inline bool weapon = false;
			inline bool ammo = false;
			inline bool reloading = false;
			inline bool defusing = false;
			inline bool money = false;
			inline bool flashed = false;
			inline bool scoped = false;
			inline bool has_c4 = false;
		}

		namespace colors {
			inline color_t box_team{ 0.f, 1.f, 0.29f, 0.5f };
			inline color_t box_enemy{ 1.f, 0.f, 0.f, 0.5f };

			inline color_t skeleton_team{ 0.f, 1.f, 0.f, 0.5f };
			inline color_t skeleton_enemy{ 1.f, 0.f, 0.f, 0.5f };

			inline color_t glow_team{ 1.0f, 0.07f, 0.57f, 0.6f };  // Neon Pink / Magenta
			inline color_t glow_enemy{ 0.62f, 0.12f, 0.94f, 0.6f }; // Neon Purple / Violet

			inline color_t chams_team{ 0.0f, 0.6f, 1.0f, 1.0f };
			inline color_t chams_enemy{ 1.0f, 0.2f, 0.2f, 1.0f };

			inline color_t tracker_team{ 1.f, 1.f, 1.f, 0.3f };
			inline color_t tracker_enemy{ 1.f, 1.f, 1.f, 0.3f };

			inline color_t tracer_team{ 0.f, 1.f, 0.f, 0.5f };
			inline color_t tracer_enemy{ 1.f, 0.f, 0.f, 0.5f };

			inline color_t bomb{ 1.f, 0.84f, 0.f, 1.f };
			
			namespace flags {
				inline color_t flashed_team{ 1.f, 1.f, 1.f, 0.5f };
				inline color_t flashed_enemy{ 1.f, 1.f, 1.f, 0.8f };

				inline color_t reloading_team{ 1.f, 1.f, 1.f, 0.5f };
				inline color_t reloading_enemy{ 1.f, 1.f, 1.f, 0.8f };

				inline color_t defusing_team{ 1.f, 1.f, 1.f, 0.5f };
				inline color_t defusing_enemy{ 1.f, 1.f, 1.f, 0.8f };

				inline color_t scoped_team{ 1.f, 1.f, 1.f, 0.5f };
				inline color_t scoped_enemy{ 1.f, 1.f, 1.f, 0.8f };

				inline color_t c4_team{ 1.f, 0.84f, 0.f, 1.f };
				inline color_t c4_enemy{ 1.f, 0.84f, 0.f, 1.f };
			}
			
		}

	}

	namespace world {
		namespace spectators {
			inline bool enabled = false;

			inline bool detailed = false;
			inline bool self_only = true;

			inline Vec2_t pos{ 10.f, 100.f };
		}

		namespace bomb {
			inline bool location = true;
			inline bool timer = true;
			inline Vec2_t pos{ 10.f, 300.f };
		}

		namespace crosshair {
			inline bool enabled = false;
		}

		namespace radar {
			inline bool enabled = true;
			inline bool no_rotate = false;
			inline float range = 2000.f;
			inline Vec2_t pos{ 10.f, 10.f };
			inline Vec2_t size{ 200.f, 200.f };
		}

		namespace velocity {
			inline bool enabled = false;
			inline int sample_rate = 35;
			inline float sample_length = 5.f;

			inline Vec2_t size{ 400.f, 100.f };
			inline Vec2_t pos{ 10.f, 400.f };
		}

		namespace skybox {
			inline bool enabled = false;
			inline color_t color{ 0.4f, 0.1f, 0.8f, 1.0f };
		}

		namespace fog {
			inline bool enabled = false;
			inline color_t color{ 0.1f, 0.6f, 0.9f, 1.0f };
		}
	}

	namespace aim {
		inline bool aimbot_enabled = false;
		inline bool aimbot_visible_only = false; // Disable aimbot when enemy is behind a wall
		inline float aimbot_fov = 100.f;        // FOV radius in pixels
		inline float aimbot_smooth = 5.f;       // Strength / Smoothness (1.0 = instant, 20.0 = smooth)
		inline bool draw_fov = false;            // Draw FOV circle
		inline color_t fov_color{ 1.0f, 1.0f, 1.0f, 0.4f };
		inline bool rcs_enabled = false;
		inline float rcs_strength = 1.0f;

		namespace triggerbot {
			inline bool enabled          = false;
			inline bool visible_only     = true;   // Disable triggerbot when enemy is behind a wall
			inline int  delay_ms         = 150;    // Base delay in ms (e.g. 150ms)
			inline bool humanize         = true;   // Randomize humanized variations
			inline int  humanize_range   = 25;     // Variation +/- ms (e.g. 150 +/- 25 => 125ms - 175ms)
			inline bool head_only        = false;  // Only shoot when crosshair is on Head ESP
			inline bool wallbang         = false;  // true = shoot through walls
		}
	}




	namespace misc {
		inline bool bhop = false;
		inline bool no_flash = false;
		inline bool no_smoke = false;
		inline bool fov_changer = false;
		inline int fov_value = 90;
		inline bool thirdperson = false;
		inline bool spinbot = false;
		inline float spinbot_speed = 30.0f;
		inline int spinbot_pitch = 0; // 0 = Off, 1 = Down (89), 2 = Up (-89)
		inline bool sky_changer = false;
		inline float sky_col[3] = { 0.8f, 0.1f, 0.15f };
		inline bool fog_changer = false;
		inline float fog_col[3] = { 0.2f, 0.05f, 0.1f };
		inline bool hit_sound = false;
		inline int hit_sound_type = 0; // 0 = Sound 1, 1 = Sound 2, 2 = Custom
		inline char hit_sound_custom_path[260] = "";
		inline bool hit_effect = false;
	}

	namespace rage {
		inline bool enabled = false;
		inline float fov = 180.0f;
		inline bool auto_fire = true;
		inline bool visible_only = true;
		inline int target_mode = 0; // 0 = Crosshair, 1 = Distance
	}

	namespace skins {
		inline bool enabled = false;
		inline int selected_weapon = 0;
		inline int paint_kit = 38;     // Fade
		inline float wear = 0.001f;
		inline int seed = 0;
		inline bool stattrak = false;
		inline int stattrak_count = 1337;
	}

	namespace settings {
		inline bool watermark = false;
		inline bool streamproof = false;
		inline bool vsync = false;
		inline bool free_cpu = true;
	}

	// Not stored, just for testing
	namespace dev {
		inline bool console = true;
		inline int open_menu_key = false;
		inline int cache_refresh_rate = 5;
		inline bool force_show_flags = false;
	}
}