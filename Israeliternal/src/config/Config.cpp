#include "Config.hpp"
#include <filesystem>

bool Config::Read() {
	return GetInstance().ReadImpl("default.isrl");
}

bool Config::Read(const std::string& filename) {
	return GetInstance().ReadImpl(filename);
}

bool Config::Write() {
	return GetInstance().WriteImpl("default.isrl");
}

bool Config::Write(const std::string& filename) {
	return GetInstance().WriteImpl(filename);
}

std::vector<std::string> Config::GetConfigFiles() {
	std::vector<std::string> configs;
	try {
		for (const auto& entry : std::filesystem::directory_iterator(".")) {
			if (entry.is_regular_file() && entry.path().extension() == ".isrl") {
				configs.push_back(entry.path().filename().string());
			}
		}
	} catch (...) {}

	if (configs.empty()) {
		configs.push_back("default.isrl");
	}
	return configs;
}

bool Config::ReadImpl(const std::string& filename) {
	std::string path = filename;
	if (path.find(".isrl") == std::string::npos)
		path += ".isrl";

	std::ifstream f(path);

	if (!f.good()) {
		// Fallback check for old config.json if default.isrl doesn't exist yet
		if (path == "default.isrl") {
			std::ifstream old_f("config.json");
			if (old_f.good()) {
				path = "config.json";
				f.open(path);
			}
		}

		if (!f.good()) {
			LOGF(INFO, "Configuration file does not exist, creating default: {}", path);
			WriteImpl(filename);
			return false;
		}
	}

	json data;
	try {
		data = json::parse(f);
	}
	catch (const std::exception&) {
		LOGF(WARNING, "Failed to parse configuration file {}", path);
		WriteImpl(filename);
		return false;
	}

	if (data.empty())
		return false;

	try {
		// general
		cfg::enabled = data.value("enabled", true);

		// esp
		if (data.contains("esp")) {
			cfg::esp::box = data["esp"].value("box", true);
			cfg::esp::team = data["esp"].value("team", true);
			cfg::esp::armor = data["esp"].value("armor", true);
			cfg::esp::health = data["esp"].value("health", true);
			cfg::esp::spotted = data["esp"].value("spotted", false);
			cfg::esp::skeleton = data["esp"].value("skeleton", true);
			cfg::esp::head_tracker = data["esp"].value("head_tracker", true);
			cfg::esp::health_number = data["esp"].value("health_number", false);
			cfg::esp::tracers = data["esp"].value("tracers", false);
			cfg::esp::bomb = data["esp"].value("bomb", true);
			
			// flags
			if (data["esp"].contains("flags")) {
				cfg::esp::flags::name = data["esp"]["flags"].value("name", true);
				cfg::esp::flags::ping = data["esp"]["flags"].value("ping", false);
				cfg::esp::flags::money = data["esp"]["flags"].value("money", false);
				cfg::esp::flags::weapon = data["esp"]["flags"].value("weapon", false);
				cfg::esp::flags::ammo = data["esp"]["flags"].value("ammo", false);
				cfg::esp::flags::reloading = data["esp"]["flags"].value("reloading", false);
				cfg::esp::flags::scoped = data["esp"]["flags"].value("scoped", false);
				cfg::esp::flags::defusing = data["esp"]["flags"].value("defusing", false);
				cfg::esp::flags::flashed = data["esp"]["flags"].value("flashed", false);
				cfg::esp::flags::has_c4 = data["esp"]["flags"].value("has_c4", false);
			}

			// colors
			if (data["esp"].contains("colors")) {
				auto& col = data["esp"]["colors"];
				cfg::esp::colors::box_team = JsonToColor(col, "box_team", cfg::esp::colors::box_team);
				cfg::esp::colors::box_enemy = JsonToColor(col, "box_enemy", cfg::esp::colors::box_enemy);

				cfg::esp::colors::skeleton_team = JsonToColor(col, "skeleton_team", cfg::esp::colors::skeleton_team);
				cfg::esp::colors::skeleton_enemy = JsonToColor(col, "skeleton_enemy", cfg::esp::colors::skeleton_enemy);

				cfg::esp::colors::tracker_team = JsonToColor(col, "tracker_team", cfg::esp::colors::tracker_team);
				cfg::esp::colors::tracker_enemy = JsonToColor(col, "tracker_enemy", cfg::esp::colors::tracker_enemy);

				cfg::esp::colors::tracer_team = JsonToColor(col, "tracer_team", cfg::esp::colors::tracer_team);
				cfg::esp::colors::tracer_enemy = JsonToColor(col, "tracer_enemy", cfg::esp::colors::tracer_enemy);

				cfg::esp::colors::bomb = JsonToColor(col, "bomb", cfg::esp::colors::bomb);

				// flag colors
				if (col.contains("flags")) {
					auto& fcol = col["flags"];
					cfg::esp::colors::flags::flashed_team = JsonToColor(fcol, "blinded_team", cfg::esp::colors::flags::flashed_team);
					cfg::esp::colors::flags::flashed_enemy = JsonToColor(fcol, "blinded_enemy", cfg::esp::colors::flags::flashed_enemy);

					cfg::esp::colors::flags::reloading_team = JsonToColor(fcol, "reloading_team", cfg::esp::colors::flags::reloading_team);
					cfg::esp::colors::flags::reloading_enemy = JsonToColor(fcol, "reloading_enemy", cfg::esp::colors::flags::reloading_enemy);

					cfg::esp::colors::flags::defusing_team = JsonToColor(fcol, "defusing_team", cfg::esp::colors::flags::defusing_team);
					cfg::esp::colors::flags::defusing_enemy = JsonToColor(fcol, "defusing_enemy", cfg::esp::colors::flags::defusing_enemy);

					cfg::esp::colors::flags::scoped_team = JsonToColor(fcol, "scoped_team", cfg::esp::colors::flags::scoped_team);
					cfg::esp::colors::flags::scoped_enemy = JsonToColor(fcol, "scoped_enemy", cfg::esp::colors::flags::scoped_enemy);

					cfg::esp::colors::flags::c4_team = JsonToColor(fcol, "c4_team", cfg::esp::colors::flags::c4_team);
					cfg::esp::colors::flags::c4_enemy = JsonToColor(fcol, "c4_enemy", cfg::esp::colors::flags::c4_enemy);
				}
			}
		}

		// world
		if (data.contains("world")) {
			if (data["world"].contains("spectators")) {
				cfg::world::spectators::enabled = data["world"]["spectators"].value("enabled", false);
				cfg::world::spectators::detailed = data["world"]["spectators"].value("detailed", false);
				cfg::world::spectators::self_only = data["world"]["spectators"].value("self_only", true);
				cfg::world::spectators::pos = JsonToVec2(data["world"]["spectators"], "pos", { 10.f, 100.f });
			}

			if (data["world"].contains("bomb")) {
				cfg::world::bomb::location = data["world"]["bomb"].value("location", true);
				cfg::world::bomb::timer = data["world"]["bomb"].value("timer", true);
				cfg::world::bomb::pos = JsonToVec2(data["world"]["bomb"], "pos", { 10.f, 300.f });
			}

			if (data["world"].contains("crosshair")) {
				cfg::world::crosshair::enabled = data["world"]["crosshair"].value("enabled", false); 
			}

			if (data["world"].contains("radar")) {
				cfg::world::radar::enabled = data["world"]["radar"].value("enabled", true);
				cfg::world::radar::no_rotate = data["world"]["radar"].value("no_rotate", false);
				cfg::world::radar::range = data["world"]["radar"].value("range", 2000.f);
				cfg::world::radar::pos = JsonToVec2(data["world"]["radar"], "pos", { 10.f, 10.f });
				cfg::world::radar::size = JsonToVec2(data["world"]["radar"], "size", { 200.f, 200.f });
			}

			if (data["world"].contains("velocity")) {
				cfg::world::velocity::enabled = data["world"]["velocity"].value("enabled", false);
				cfg::world::velocity::sample_rate = data["world"]["velocity"].value("sample_rate", 10);
				cfg::world::velocity::sample_length = data["world"]["velocity"].value("sample_length", 5.f);
				cfg::world::velocity::pos = JsonToVec2(data["world"]["velocity"], "pos", { 10.f, 400.f });
				cfg::world::velocity::size = JsonToVec2(data["world"]["velocity"], "size", { 400.f, 100.f });
			}
		}

		// utils
		if (data.contains("utils")) {
			cfg::settings::watermark = data["utils"].value("watermark", false);
			cfg::settings::streamproof = data["utils"].value("streamproof", false);
			cfg::settings::vsync = data["utils"].value("vsync", true);
			cfg::settings::free_cpu = data["utils"].value("free_cpu", true);
		}

		// aim
		if (data.contains("aim")) {
			cfg::aim::aimbot_enabled      = data["aim"].value("enabled", false);
			cfg::aim::aimbot_visible_only = data["aim"].value("visible_only", true);
			cfg::aim::aimbot_fov          = data["aim"].value("fov", 100.f);
			cfg::aim::aimbot_smooth       = data["aim"].value("smooth", 5.f);
			cfg::aim::draw_fov            = data["aim"].value("draw_fov", false);
			cfg::aim::fov_color           = JsonToColor(data["aim"], "fov_color", { 1.0f, 0.55f, 0.0f, 0.8f });

			if (data["aim"].contains("triggerbot")) {
				cfg::aim::triggerbot::enabled        = data["aim"]["triggerbot"].value("enabled",        false);
				cfg::aim::triggerbot::visible_only   = data["aim"]["triggerbot"].value("visible_only",   true);
				cfg::aim::triggerbot::delay_ms       = data["aim"]["triggerbot"].value("delay_ms",       30);
				cfg::aim::triggerbot::humanize       = data["aim"]["triggerbot"].value("humanize",       true);
				cfg::aim::triggerbot::humanize_range = data["aim"]["triggerbot"].value("humanize_range", 25);
				cfg::aim::triggerbot::head_only      = data["aim"]["triggerbot"].value("head_only",      false);
				cfg::aim::triggerbot::wallbang       = data["aim"]["triggerbot"].value("wallbang",       false);
			}
		}

		if (data.contains("misc")) {
			cfg::misc::bhop = data["misc"].value("bhop", false);
		}
	}
	catch (const std::exception&) {
		LOGF(FATAL, "Failed to parse configuration {}", path);
		return false;
	}

	LOGF(INFO, "Successfully loaded configuration: {}", path);
	return true;
}

bool Config::WriteImpl(const std::string& filename) {
	std::string path = filename;
	if (path.find(".isrl") == std::string::npos)
		path += ".isrl";

	std::ofstream f(path);
	if (!f.is_open())
		return false;

	json data;

	data["enabled"] = cfg::enabled;

	// esp
	data["esp"]["box"] = cfg::esp::box;
	data["esp"]["team"] = cfg::esp::team;
	data["esp"]["armor"] = cfg::esp::armor;
	data["esp"]["health"] = cfg::esp::health;
	data["esp"]["health_number"] = cfg::esp::health_number;
	data["esp"]["skeleton"] = cfg::esp::skeleton;
	data["esp"]["head_tracker"] = cfg::esp::head_tracker;
	data["esp"]["spotted"] = cfg::esp::spotted;
	data["esp"]["tracers"] = cfg::esp::tracers;
	data["esp"]["bomb"] = cfg::esp::bomb;

	// flags
	data["esp"]["flags"]["name"] = cfg::esp::flags::name;
	data["esp"]["flags"]["ping"] = cfg::esp::flags::ping;
	data["esp"]["flags"]["money"] = cfg::esp::flags::money;
	data["esp"]["flags"]["scoped"] = cfg::esp::flags::scoped;
	data["esp"]["flags"]["weapon"] = cfg::esp::flags::weapon;
	data["esp"]["flags"]["ammo"] = cfg::esp::flags::ammo;
	data["esp"]["flags"]["reloading"] = cfg::esp::flags::reloading;
	data["esp"]["flags"]["flashed"] = cfg::esp::flags::flashed;
	data["esp"]["flags"]["defusing"] = cfg::esp::flags::defusing;
	data["esp"]["flags"]["has_c4"] = cfg::esp::flags::has_c4;

	// world
	data["world"]["spectators"]["enabled"] = cfg::world::spectators::enabled;
	data["world"]["spectators"]["detailed"] = cfg::world::spectators::detailed;
	data["world"]["spectators"]["self_only"] = cfg::world::spectators::self_only;
	Vec2ToJson(data["world"]["spectators"], "pos", cfg::world::spectators::pos);

	data["world"]["bomb"]["location"] = cfg::world::bomb::location;
	data["world"]["bomb"]["timer"] = cfg::world::bomb::timer;
	Vec2ToJson(data["world"]["bomb"], "pos", cfg::world::bomb::pos);

	data["world"]["crosshair"]["enabled"] = cfg::world::crosshair::enabled;

	data["world"]["radar"]["enabled"] = cfg::world::radar::enabled;
	data["world"]["radar"]["no_rotate"] = cfg::world::radar::no_rotate;
	data["world"]["radar"]["range"] = cfg::world::radar::range;
	Vec2ToJson(data["world"]["radar"], "pos", cfg::world::radar::pos);
	Vec2ToJson(data["world"]["radar"], "size", cfg::world::radar::size);

	data["world"]["velocity"]["enabled"] = cfg::world::velocity::enabled;
	data["world"]["velocity"]["sample_rate"] = cfg::world::velocity::sample_rate;
	data["world"]["velocity"]["sample_length"] = cfg::world::velocity::sample_length;
	Vec2ToJson(data["world"]["velocity"], "pos", cfg::world::velocity::pos);
	Vec2ToJson(data["world"]["velocity"], "size", cfg::world::velocity::size);

	// colors
	auto& col = data["esp"]["colors"];
	ColorToJson(col, "box_team", cfg::esp::colors::box_team);
	ColorToJson(col, "box_enemy", cfg::esp::colors::box_enemy);

	ColorToJson(col, "skeleton_team", cfg::esp::colors::skeleton_team);
	ColorToJson(col, "skeleton_enemy", cfg::esp::colors::skeleton_enemy);

	ColorToJson(col, "tracker_team", cfg::esp::colors::tracker_team);
	ColorToJson(col, "tracker_enemy", cfg::esp::colors::tracker_enemy);

	ColorToJson(col, "tracer_team", cfg::esp::colors::tracer_team);
	ColorToJson(col, "tracer_enemy", cfg::esp::colors::tracer_enemy);

	ColorToJson(col, "bomb", cfg::esp::colors::bomb);

	// flag colors
	auto& fcol = col["flags"];
	ColorToJson(fcol, "blinded_team", cfg::esp::colors::flags::flashed_team);
	ColorToJson(fcol, "blinded_enemy", cfg::esp::colors::flags::flashed_enemy);

	ColorToJson(fcol, "reloading_team", cfg::esp::colors::flags::reloading_team);
	ColorToJson(fcol, "reloading_enemy", cfg::esp::colors::flags::reloading_enemy);

	ColorToJson(fcol, "defusing_team", cfg::esp::colors::flags::defusing_team);
	ColorToJson(fcol, "defusing_enemy", cfg::esp::colors::flags::defusing_enemy);

	ColorToJson(fcol, "scoped_team", cfg::esp::colors::flags::scoped_team);
	ColorToJson(fcol, "scoped_enemy", cfg::esp::colors::flags::scoped_enemy);

	ColorToJson(fcol, "c4_team", cfg::esp::colors::flags::c4_team);
	ColorToJson(fcol, "c4_enemy", cfg::esp::colors::flags::c4_enemy);

	// aim
	data["aim"]["enabled"] = cfg::aim::aimbot_enabled;
	data["aim"]["visible_only"] = cfg::aim::aimbot_visible_only;
	data["aim"]["fov"] = cfg::aim::aimbot_fov;
	data["aim"]["smooth"] = cfg::aim::aimbot_smooth;
	data["aim"]["draw_fov"] = cfg::aim::draw_fov;
	ColorToJson(data["aim"], "fov_color", cfg::aim::fov_color);

	data["aim"]["triggerbot"]["enabled"] = cfg::aim::triggerbot::enabled;
	data["aim"]["triggerbot"]["visible_only"] = cfg::aim::triggerbot::visible_only;
	data["aim"]["triggerbot"]["delay_ms"] = cfg::aim::triggerbot::delay_ms;
	data["aim"]["triggerbot"]["humanize"] = cfg::aim::triggerbot::humanize;
	data["aim"]["triggerbot"]["humanize_range"] = cfg::aim::triggerbot::humanize_range;
	data["aim"]["triggerbot"]["head_only"] = cfg::aim::triggerbot::head_only;
	data["aim"]["triggerbot"]["wallbang"] = cfg::aim::triggerbot::wallbang;

	// misc
	data["misc"]["bhop"] = cfg::misc::bhop;

	// utils
	data["utils"]["watermark"] = cfg::settings::watermark;
	data["utils"]["streamproof"] = cfg::settings::streamproof;
	data["utils"]["vsync"] = cfg::settings::vsync;
	data["utils"]["free_cpu"] = cfg::settings::free_cpu;

	f << std::setw(4) << data << std::endl;
	f.close();

	LOGF(INFO, "Wrote configuration to: {}", path);
	return true;
}

color_t Config::JsonToColor(const json& parent, const std::string& key, const color_t& def) {
	if (!parent.contains(key))
		return def;

	auto item = parent[key];
	if (!item.is_array() || item.size() < 4)
		return def;

	return { item[0], item[1], item[2], item[3] };
}

void Config::ColorToJson(json& parent, const std::string& key, const color_t& color) {
	parent[key] = { color.r, color.g, color.b, color.a };
}

void Config::Vec2ToJson(json& parent, const std::string& key, const Vec2_t& vec) {
	parent[key] = { vec.x, vec.y };
}

Vec2_t Config::JsonToVec2(const json& parent, const std::string& key, const Vec2_t& def) {
	if (!parent.contains(key))
		return def;

	auto item = parent[key];
	if (!item.is_array() || item.size() < 2)
		return def;

	return { item[0], item[1] };
}