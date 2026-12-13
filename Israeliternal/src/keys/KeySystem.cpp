#include "KeySystem.hpp"

#include <fstream>
#include <sstream>
#include <iomanip>
#include <cstring>
#include <map>

#include "updater/http/HttpHelper.hpp"

// Store activation history: <key>|<first_activated_unix_timestamp>
static const char* KEY_HISTORY_FILE = "ic_key_history.dat";
static const uint8_t XOR_KEY = 0xA7;

// Supabase API Credentials
static std::string g_database_url = "https://koixtomxvezvfyyohsxb.supabase.co/rest/v1/";
static const std::string SUPABASE_ANON_KEY = "sb_publishable_H1YEE6XGJJyGo4J4USMuwg_ro4bihe_";

void Keys::SetDatabaseUrl(const std::string& url) {
    g_database_url = url;
}

std::string Keys::GetDatabaseUrl() {
    return g_database_url;
}

static std::string XorString(const std::string& s) {
    std::string out = s;
    for (auto& c : out) c ^= XOR_KEY;
    return out;
}

// Map of key -> first activation timestamp
static std::map<std::string, long long> LoadHistory() {
    std::map<std::string, long long> history;
    std::ifstream f(KEY_HISTORY_FILE, std::ios::binary);
    if (!f.good()) return history;

    std::string raw((std::istreambuf_iterator<char>(f)),
                     std::istreambuf_iterator<char>());
    std::string plain = XorString(raw);

    std::istringstream ss(plain);
    std::string line;
    while (std::getline(ss, line)) {
        auto sep = line.find('|');
        if (sep != std::string::npos) {
            std::string k = line.substr(0, sep);
            try {
                long long t = std::stoll(line.substr(sep + 1));
                history[k] = t;
            } catch (...) {}
        }
    }
    return history;
}

static void SaveHistory(const std::map<std::string, long long>& history) {
    std::ostringstream ss;
    for (const auto& kv : history) {
        ss << kv.first << "|" << kv.second << "\n";
    }
    std::string encoded = XorString(ss.str());

    std::ofstream f(KEY_HISTORY_FILE, std::ios::binary | std::ios::trunc);
    f.write(encoded.c_str(), encoded.size());
}

static long long g_session_expiry = 0;

// Always return false at startup so it asks for key every single launch!
bool Keys::CheckAuth() {
    return false;
}

std::string Keys::RedeemKey(const std::string& input) {
    // Trim whitespace
    std::string key = input;
    key.erase(0, key.find_first_not_of(" \t\r\n"));
    key.erase(key.find_last_not_of(" \t\r\n") + 1);

    if (key.empty())
        return "Please enter a key.";

    // -------------------------------------------------------
    // SUPABASE / ONLINE DATABASE MODE
    // -------------------------------------------------------
    if (!g_database_url.empty()) {
        std::vector<std::string> headers = {
            "apikey: " + SUPABASE_ANON_KEY,
            "Authorization: Bearer " + SUPABASE_ANON_KEY
        };

        // Query Supabase REST endpoint: /keys?key=eq.USER_KEY
        std::string query_url = g_database_url;
        if (query_url.back() != '/') query_url += '/';
        query_url += "keys?key=eq." + key;

        json res;
        int status = HttpHelper::GetWithHeaders(query_url, headers, res);

        if (status == 200 && res.is_array() && !res.empty()) {
            auto& key_data = res[0];
            long long now = (long long)std::time(nullptr);
            long long duration = key_data.value("duration_sec", 86400LL);

            // Handle first time activation
            long long activated_at = key_data.value("activated_at", 0LL);
            if (activated_at == 0) {
                activated_at = now;
                json patch_body;
                patch_body["activated_at"] = activated_at;

                std::string patch_url = g_database_url;
                if (patch_url.back() != '/') patch_url += '/';
                patch_url += "keys?key=eq." + key;
                
                json patch_res;
                HttpHelper::PatchWithHeaders(patch_url, headers, patch_body, patch_res);
            }

            long long expiry = activated_at + duration;
            if (now >= expiry) {
                return "This key has expired on Supabase database!";
            }

            g_session_expiry = expiry;
            return ""; // Supabase authentication successful!
        }
        else if (status == 200 && res.is_object()) {
            // Generic custom API server format
            bool is_valid = res.value("valid", false) || res.value("success", false);
            if (is_valid) {
                long long remaining_sec = res.value("seconds_remaining", 86400LL);
                long long now = (long long)std::time(nullptr);
                g_session_expiry = now + remaining_sec;
                return "";
            }
        }
    }

    // Find in valid keys list
    const KeyEntry* found = nullptr;
    for (const auto& e : VALID_KEYS) {
        if (key == e.key) { found = &e; break; }
    }

    if (!found)
        return "Invalid key.";

    auto history = LoadHistory();
    long long now = (long long)std::time(nullptr);
    long long first_used = 0;

    auto it = history.find(key);
    if (it == history.end()) {
        // First time redeeming this key! Record activation time
        first_used = now;
        history[key] = first_used;
        SaveHistory(history);
    } else {
        first_used = it->second;
    }

    // Determine duration
    long long duration = 0;
    switch (found->tier) {
        case KeyTier::TEST_1MIN: duration = 60LL;                        break; // 60 seconds
        case KeyTier::DAY:       duration = 60LL * 60 * 24;              break; // 1 day
        case KeyTier::WEEK:      duration = 60LL * 60 * 24 * 7;          break; // 7 days
        case KeyTier::MASTER:    duration = 60LL * 60 * 24 * 365 * 20;   break; // 20 years
    }

    long long expiry = first_used + duration;
    if (now >= expiry) {
        return "This key has expired!";
    }

    g_session_expiry = expiry;
    return ""; // Success!
}

long long Keys::SecondsRemaining() {
    if (g_session_expiry == 0) return -1;
    long long now = (long long)std::time(nullptr);
    long long rem = g_session_expiry - now;
    return rem > 0 ? rem : 0;
}

std::string Keys::TimeRemainingStr() {
    long long rem = SecondsRemaining();
    if (rem < 0) return "Not authenticated";
    if (rem == 0) return "Expired";

    long long days    = rem / 86400;
    long long hours   = (rem % 86400) / 3600;
    long long minutes = (rem % 3600)  / 60;

    if (days >= 365 * 5)
        return "Master (20 years)";

    std::ostringstream ss;
    if (days > 0)    ss << days    << "d ";
    if (hours > 0)   ss << hours   << "h ";
    if (minutes > 0) ss << minutes << "m";
    else             ss << rem % 60 << "s";
    return ss.str();
}
