// ============================================================================
//  Theme.h - Unified post-apocalyptic command palette, settings & mission data
// ============================================================================
#ifndef THEME_H
#define THEME_H

#include <SFML/Graphics.hpp>
#include <algorithm>
#include <cstdint>
#include <fstream>
#include <filesystem>
#include "../backend/SavePaths.h"
#include <string>
#include <vector>
#include "../backend/common.h"

namespace Theme {

inline sf::Color col(int r, int g, int b, int a = 255) {
    return sf::Color(
        static_cast<std::uint8_t>(std::clamp(r, 0, 255)),
        static_cast<std::uint8_t>(std::clamp(g, 0, 255)),
        static_cast<std::uint8_t>(std::clamp(b, 0, 255)),
        static_cast<std::uint8_t>(std::clamp(a, 0, 255)));
}

// Core restrained military / post-apocalyptic palette
inline const sf::Color BG_NEAR_BLACK   = col(16, 17, 22);     // #101116
inline const sf::Color BG_CHARCOAL     = col(23, 27, 34);     // #171B22
inline const sf::Color PANEL_BG        = col(32, 38, 48);     // #202630
inline const sf::Color PANEL_DARK      = col(23, 27, 34, 222);
inline const sf::Color PANEL_GLASS     = col(23, 27, 34, 198);
inline const sf::Color PANEL_ELEVATED  = col(40, 47, 58);

inline const sf::Color MIL_GREEN       = col(82, 107, 88);    // #526B58
inline const sf::Color SAFE_GREEN      = col(78, 164, 108);
inline const sf::Color BLOOD_RED       = col(184, 60, 66);    // #B83C42
inline const sf::Color DARK_RED        = col(104, 28, 34);
inline const sf::Color WARN_AMBER      = col(212, 163, 75);   // #D4A34B
inline const sf::Color HIGH_ORANGE     = col(218, 122, 50);
inline const sf::Color LIGHT_GREY      = col(230, 228, 222);  // #E6E4DE
inline const sf::Color MUTED_GREY      = col(146, 152, 161);  // #9298A1
inline const sf::Color NEUTRAL_BLUE    = col(94, 142, 178);
inline const sf::Color PROTECTED_CYAN  = col(84, 162, 206);

inline const sf::Color BORDER_SUBTLE   = col(50, 58, 70, 180);
inline const sf::Color BORDER_STRONG   = col(78, 89, 106, 210);

// Logical design canvas (scaled cleanly to any window resolution via sf::View)
constexpr float DESIGN_W = 1280.f;
constexpr float DESIGN_H = 720.f;

inline sf::Color lerpColor(sf::Color a, sf::Color b, float t) {
    t = std::clamp(t, 0.f, 1.f);
    return col(
        static_cast<int>(a.r + (b.r - a.r) * t),
        static_cast<int>(a.g + (b.g - a.g) * t),
        static_cast<int>(a.b + (b.b - a.b) * t),
        static_cast<int>(a.a + (b.a - a.a) * t));
}

} // namespace Theme

// Persistent user settings (music/sfx, display, animation, scale, mission unlock override)
struct GameSettings {
    int musicVolume = 45;         // 0..100
    int sfxVolume = 70;           // 0..100
    bool fullscreen = false;
    int resolutionIdx = 0;        // 0 = 1280x720, 1 = 1366x768, 2 = 1600x900, 3 = 1920x1080
    bool animations = true;
    int uiScaleIdx = 1;           // 0 = Compact (0.96), 1 = Standard (1.0), 2 = Large (1.04)
    bool unlockAllMissions = false;
    bool guideSeen = false;

    unsigned windowWidth() const {
        if (resolutionIdx == 1) return 1366;
        if (resolutionIdx == 2) return 1600;
        if (resolutionIdx == 3) return 1920;
        return 1280;
    }
    unsigned windowHeight() const {
        if (resolutionIdx == 1) return 768;
        if (resolutionIdx == 2) return 900;
        if (resolutionIdx == 3) return 1080;
        return 720;
    }
    std::string resolutionLabel() const {
        if (resolutionIdx == 1) return "1366 x 768";
        if (resolutionIdx == 2) return "1600 x 900";
        if (resolutionIdx == 3) return "1920 x 1080";
        return "1280 x 720";
    }
    float uiZoomFactor() const {
        if (uiScaleIdx == 0) return 0.96f;
        if (uiScaleIdx == 2) return 1.04f;
        return 1.0f;
    }

    void load(const std::filesystem::path& path = SavePaths::file("settings.txt")) {
        std::ifstream in(path);
        if (!in) return;
        int fs = 0, anim = 1, unlock = 0;
        if (in >> musicVolume >> sfxVolume >> fs >> resolutionIdx >> anim >> uiScaleIdx >> unlock) {
            fullscreen = (fs != 0);
            animations = (anim != 0);
            unlockAllMissions = (unlock != 0);
            int seen = 0;
            if (in >> seen) guideSeen = seen != 0;
        }
        musicVolume = std::clamp(musicVolume, 0, 100);
        sfxVolume = std::clamp(sfxVolume, 0, 100);
        resolutionIdx = std::clamp(resolutionIdx, 0, 3);
        uiScaleIdx = std::clamp(uiScaleIdx, 0, 2);
    }

    void save(const std::filesystem::path& path = SavePaths::file("settings.txt")) const {
        std::ofstream out(path);
        if (!out) return;
        out << musicVolume << ' ' << sfxVolume << ' ' << (fullscreen ? 1 : 0) << ' '
            << resolutionIdx << ' ' << (animations ? 1 : 0) << ' ' << uiScaleIdx << ' '
            << (unlockAllMissions ? 1 : 0) << ' ' << (guideSeen ? 1 : 0) << '\n';
    }
};

// Per-mission completion, best stars & score (persisted alongside CampaignProgress)
struct MissionStats {
    bool completed[CAMPAIGN_COUNT] = {};
    int bestStars[CAMPAIGN_COUNT] = {};
    int bestScore[CAMPAIGN_COUNT] = {};

    void load(const std::filesystem::path& path = SavePaths::file("campaign_missions.txt")) {
        std::ifstream in(path);
        if (!in) return;
        for (int i = 0; i < CAMPAIGN_COUNT; ++i) {
            int c = 0, st = 0, sc = 0;
            if (in >> c >> st >> sc) {
                completed[i] = (c != 0);
                bestStars[i] = std::clamp(st, 0, 3);
                bestScore[i] = std::max(0, sc);
            }
        }
    }

    bool save(const std::filesystem::path& path = SavePaths::file("campaign_missions.txt")) const {
        std::ofstream out(path);
        if (!out) return false;
        for (int i = 0; i < CAMPAIGN_COUNT; ++i) {
            out << (completed[i] ? 1 : 0) << ' ' << bestStars[i] << ' ' << bestScore[i] << '\n';
        }
        out.close();
        return static_cast<bool>(out);
    }

    void recordResult(int missionIdx, bool rescued, int stars, int score) {
        if (missionIdx < 0 || missionIdx >= CAMPAIGN_COUNT) return;
        if (rescued) completed[missionIdx] = true;
        if (stars > bestStars[missionIdx]) bestStars[missionIdx] = stars;
        if (rescued && score > bestScore[missionIdx]) bestScore[missionIdx] = score;
    }

    bool isUnlocked(int missionIdx, int campaignCompletedCount, bool overrideUnlock) const {
        (void)campaignCompletedCount;
        if (missionIdx < 0 || missionIdx >= CAMPAIGN_COUNT) return false;
        if (overrideUnlock || missionIdx == 0) return true;
        return completed[missionIdx - 1];
    }

    int totalStars() const {
        int s = 0;
        for (int i = 0; i < CAMPAIGN_COUNT; ++i) s += bestStars[i];
        return s;
    }
};

struct AchievementDef {
    int bit;
    const char* title;
    const char* desc;
    bool hidden = false;
};

inline const std::vector<AchievementDef>& allAchievements() {
    static const std::vector<AchievementDef> defs = {
        {0, "First Rescue", "Complete any mission and hold the Radio Tower until extraction."},
        {1, "Three-Star Commander", "Achieve a 3-star tactical rating matching or beating par."},
        {2, "Humanity First", "Rescue at least 75% of the city's total population."},
        {3, "No One Left Behind", "Finish a mission with all named specialist survivors alive."},
        {4, "Clean Line", "Complete the quarantine challenge.", true},
        {5, "Safe Passage", "Bring the convoy to the Tower.", true},
        {6, "Last Crossing", "Sacrifice a road while keeping the Hospital connected.", true},
        {7, "Everyone Aboard", "Register all three extraction sites and finish the mission.", true}
    };
    return defs;
}

#endif
