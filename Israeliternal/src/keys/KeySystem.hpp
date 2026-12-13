#pragma once
#include <string>
#include <vector>
#include <ctime>

enum class KeyTier {
    TEST_1MIN, // 1 minute testing
    DAY,       // 24 hours
    WEEK,      // 7 days
    MASTER     // 20 years
};

struct KeyEntry {
    const char* key;
    KeyTier     tier;
};

// -------------------------------------------------------
// ALL KEYS HARDCODED IN THE EXE
// DO NOT SHARE THIS SOURCE FILE
// -------------------------------------------------------
static const KeyEntry VALID_KEYS[] = {
    // -- 1 MINUTE TEST KEYS --
    { "TEST-1MIN-KEY1-9999", KeyTier::TEST_1MIN },
    { "TEST-1MIN-KEY2-8888", KeyTier::TEST_1MIN },

    // -- 1 DAY KEYS --
    { "DAY-A1F3-9B2E-4C7D", KeyTier::DAY },
    { "DAY-3E8C-F1A7-2D9B", KeyTier::DAY },
    { "DAY-7D2A-B4F6-8E1C", KeyTier::DAY },
    { "DAY-C9F4-1E3A-6B8D", KeyTier::DAY },
    { "DAY-5B7E-2A9C-D1F4", KeyTier::DAY },
    { "DAY-8F1D-4C6A-3E9B", KeyTier::DAY },
    { "DAY-2E9B-7D3F-A5C1", KeyTier::DAY },
    { "DAY-6A4C-1F8E-9B3D", KeyTier::DAY },
    { "DAY-D3B7-5E1A-4F9C", KeyTier::DAY },
    { "DAY-1C5F-8A2E-7D4B", KeyTier::DAY },

    // -- 1 WEEK KEYS --
    { "WEEK-B2D4-9F1E-7A3C", KeyTier::WEEK },
    { "WEEK-4E8A-C3D7-1F9B", KeyTier::WEEK },
    { "WEEK-9C1F-6B2A-D4E8", KeyTier::WEEK },
    { "WEEK-7A3E-1D9C-F6B2", KeyTier::WEEK },
    { "WEEK-F1B6-4A8D-2C3E", KeyTier::WEEK },

    // -- MASTER KEYS (20 years) --
    { "MAST-0000-F1RE-ICIT", KeyTier::MASTER },
    { "MAST-1337-DEAD-BEEF", KeyTier::MASTER },
    { "MAST-CAFE-BABE-F00D", KeyTier::MASTER },
};

namespace Keys {
    // Set a custom database API URL (e.g. "https://my-key-server.com/api/verify")
    void SetDatabaseUrl(const std::string& url);
    std::string GetDatabaseUrl();

    // Returns false if not authenticated (show key prompt)
    // Returns true if already authenticated and not expired
    bool CheckAuth();

    // Try to redeem a key via Database (or local fallback). Returns "" on success, or an error message.
    std::string RedeemKey(const std::string& input_key);

    // How long is left (in seconds). -1 if not auth.
    long long SecondsRemaining();

    // Human-readable time left string
    std::string TimeRemainingStr();
}
