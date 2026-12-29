// CampaignProgress.h - persistent campaign rewards and lightweight upgrades.
#ifndef CAMPAIGN_PROGRESS_H
#define CAMPAIGN_PROGRESS_H
#include <fstream>
#include <string>
#include <algorithm>
struct CampaignProgress {
    int points, missionsCompleted, bestStars, achievementMask;
    CampaignProgress() : points(0), missionsCompleted(0), bestStars(0), achievementMask(0) {}
    void load(const std::string& path) {
        std::ifstream in(path.c_str());
        if (in) in >> points >> missionsCompleted >> bestStars >> achievementMask;
        if (points < 0) points = 0;
        if (missionsCompleted < 0) missionsCompleted = 0;
        if (bestStars < 0) bestStars = 0;
        if (bestStars > 3) bestStars = 3;
        if (achievementMask < 0) achievementMask = 0;
    }
    void save(const std::string& path) const {
        std::ofstream out(path.c_str());
        if (out) out << points << ' ' << missionsCompleted << ' ' << bestStars << ' ' << achievementMask << '\n';
    }
    int award(int stars, bool rescued) {
        if (!rescued) return 0;
        int earned = 1 + stars * 2;
        points += earned; missionsCompleted++;
        if (stars > bestStars) bestStars = stars;
        return earned;
    }
    bool hasAchievement(int bit) const { return (achievementMask & (1 << bit)) != 0; }
    bool unlockAchievement(int bit) { int flag = 1 << bit; if (achievementMask & flag) return false; achievementMask |= flag; return true; }
    int extraStartingBarricades() const { return std::min(2, points / 8); }
    int extraStartingSoldiers() const { return points >= 20 ? 1 : 0; }
    int extraDailyOrders() const { return points >= 35 ? 1 : 0; }
};
#endif
