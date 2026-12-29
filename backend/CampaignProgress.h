// CampaignProgress.h - persistent campaign rewards and lightweight upgrades.
#ifndef CAMPAIGN_PROGRESS_H
#define CAMPAIGN_PROGRESS_H
#include <fstream>
#include <filesystem>
#include <string>
#include <algorithm>
struct CampaignProgress {
    int points, missionsCompleted, bestStars, achievementMask;
    int decisions = 0;
    enum Decision { MARKET_SAVED = 1, ENGINEER_SAVED = 2, HOSPITAL_SAVED = 4, CORRIDOR_RECORDED = 8,
                    QUARANTINE_CLEARED = 16, SACRIFICE_COMPLETED = 32 };
    CampaignProgress() : points(0), missionsCompleted(0), bestStars(0), achievementMask(0) {}
    void load(const std::filesystem::path& path) {
        std::ifstream in(path);
        if (in) {
            in >> points >> missionsCompleted >> bestStars >> achievementMask;
            if (!(in >> decisions)) decisions = 0; // older four-value saves
        }
        if (points < 0) points = 0;
        if (missionsCompleted < 0) missionsCompleted = 0;
        if (bestStars < 0) bestStars = 0;
        if (bestStars > 3) bestStars = 3;
        if (achievementMask < 0) achievementMask = 0;
    }
    bool save(const std::filesystem::path& path) const {
        std::ofstream out(path);
        if (out) out << points << ' ' << missionsCompleted << ' ' << bestStars << ' ' << achievementMask << ' ' << decisions << '\n';
        out.close();
        return static_cast<bool>(out);
    }
    int award(int stars, bool rescued) {
        if (!rescued) return 0;
        int earned = 1 + stars * 2;
        points += earned; missionsCompleted++;
        if (stars > bestStars) bestStars = stars;
        return earned;
    }
    bool hasAchievement(int bit) const { return (achievementMask & (1 << bit)) != 0; }
    bool hasDecision(int flag) const { return (decisions & flag) != 0; }
    void recordCorridor(bool market, bool engineer, bool hospital) {
        if (hasDecision(CORRIDOR_RECORDED)) return;
        decisions |= CORRIDOR_RECORDED | (market ? MARKET_SAVED : 0) |
            (engineer ? ENGINEER_SAVED : 0) | (hospital ? HOSPITAL_SAVED : 0);
    }
    void recordDecision(Decision flag) { decisions |= flag; }
    bool unlockAchievement(int bit) { int flag = 1 << bit; if (achievementMask & flag) return false; achievementMask |= flag; return true; }
    int extraStartingBarricades() const { return std::min(2, points / 8); }
    int extraStartingSoldiers() const { return points >= 20 ? 1 : 0; }
    int extraDailyOrders() const { return points >= 35 ? 1 : 0; }
};
#endif
