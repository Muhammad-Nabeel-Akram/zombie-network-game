#ifndef SAVE_STORAGE_H
#define SAVE_STORAGE_H
#include "SavePaths.h"
#include "CampaignProgress.h"
#include "Leaderboard.h"
#include <map>
#include <tuple>
#include <vector>

class SaveStorage {
public:
    static std::vector<std::filesystem::path> legacyDirectories() {
        namespace fs = std::filesystem;
        std::vector<fs::path> dirs;
        auto add = [&](const fs::path& p) {
            std::error_code ec;
            auto normalized = fs::weakly_canonical(p, ec);
            if (ec || normalized.empty()) return;
            if (std::find(dirs.begin(), dirs.end(), normalized) == dirs.end()) dirs.push_back(normalized);
        };
        std::error_code ec;
        fs::path cwd = fs::current_path(ec);
        if (!ec) add(cwd);
        fs::path exe = SavePaths::executableDirectory();
        add(exe);
        for (fs::path start : {cwd, exe}) {
            for (int depth = 0; !start.empty() && depth < 7; ++depth) {
                ec.clear();
                if (fs::exists(start / "Zombie Network.vcxproj", ec)) {
                    add(start);
                    add(start / "x64" / "Debug");
                    add(start / "x64" / "Release");
                    add(start / "Debug");
                    add(start / "Release");
                    break;
                }
                auto parent = start.parent_path();
                if (parent == start) break;
                start = parent;
            }
        }
        return dirs;
    }

    // Import once. Originals are left untouched. The explicit root and directories
    // also allow migration to be tested in a temporary workspace.
    static bool initializeAt(const std::filesystem::path& root,
                             std::vector<std::filesystem::path> dirs) {
        namespace fs = std::filesystem;
        if (root.empty()) return false;
        std::error_code ec;
        fs::create_directories(root, ec);
        if (ec) return false;
        SavePaths::setRoot(root);
        fs::path marker = root / "migration-v1.done";
        if (fs::exists(marker, ec)) return true;
        if (ec) return false;
        dirs.insert(dirs.begin(), root);
        std::vector<fs::path> unique;
        for (const auto& dir : dirs) {
            ec.clear();
            auto p = fs::weakly_canonical(dir, ec);
            if (!ec && std::find(unique.begin(), unique.end(), p) == unique.end()) unique.push_back(p);
        }
        auto exists = [](const fs::path& p) {
            std::error_code e;
            return fs::is_regular_file(p, e);
        };

        // Merge per-mission bests and completion flags.
        struct Mission { int complete = 0, stars = 0, score = 0; };
        std::vector<Mission> missions(CAMPAIGN_COUNT);
        bool haveMissions = false;
        for (const auto& dir : unique) {
            fs::path p = dir / "campaign_missions.txt";
            if (!exists(p)) continue;
            std::ifstream in(p);
            if (!in) return false;
            haveMissions = true;
            for (auto& m : missions) {
                int complete, stars, score;
                if (!(in >> complete >> stars >> score)) break;
                m.complete = std::max(m.complete, complete != 0 ? 1 : 0);
                m.stars = std::max(m.stars, std::clamp(stars, 0, 3));
                m.score = std::max(m.score, score);
            }
        }
        if (haveMissions) {
            std::ofstream out(root / "campaign_missions.txt");
            if (!out) return false;
            for (const auto& m : missions) out << m.complete << ' ' << m.stars << ' ' << m.score << '\n';
            out.close();
            if (!out) return false;
        }

        // Scores and points may overlap between copies, so take the largest totals.
        CampaignProgress merged;
        bool haveProgress = false;
        int corridor = 0;
        fs::file_time_type corridorTime = fs::file_time_type::min();
        for (const auto& dir : unique) {
            fs::path p = dir / "campaign_progress.txt";
            if (!exists(p)) continue;
            std::ifstream in(p);
            int points, completed, stars, achievements, decisions = 0;
            if (!(in >> points >> completed >> stars >> achievements)) continue;
            in >> decisions;
            haveProgress = true;
            merged.points = std::max(merged.points, points);
            merged.missionsCompleted = std::max(merged.missionsCompleted, completed);
            merged.bestStars = std::max(merged.bestStars, std::clamp(stars, 0, 3));
            merged.achievementMask |= std::max(0, achievements);
            merged.decisions |= decisions & (CampaignProgress::QUARANTINE_CLEARED | CampaignProgress::SACRIFICE_COMPLETED);
            if (decisions & CampaignProgress::CORRIDOR_RECORDED) {
                auto t = fs::last_write_time(p, ec);
                if (!ec && t >= corridorTime) {
                    corridorTime = t;
                    corridor = decisions & (CampaignProgress::CORRIDOR_RECORDED | CampaignProgress::MARKET_SAVED |
                                           CampaignProgress::ENGINEER_SAVED | CampaignProgress::HOSPITAL_SAVED);
                }
            }
        }
        if (haveProgress) {
            int completed = 0;
            for (const auto& m : missions) completed += m.complete;
            merged.missionsCompleted = std::max(merged.missionsCompleted, completed);
            merged.decisions |= corridor;
            if (!merged.save(root / "campaign_progress.txt")) return false;
        }

        // Keep all distinct leaderboard runs. Identical rows may occur more than
        // once in a single save, so retain the largest multiplicity across copies.
        using Key = std::tuple<std::string, std::string, int, int>;
        std::map<Key, int> runs;
        bool haveBoard = false;
        for (const auto& dir : unique) {
            fs::path p = dir / "leaderboard.txt";
            if (!exists(p)) continue;
            Leaderboard source;
            if (!source.load(p)) return false;
            haveBoard = true;
            std::map<Key, int> counts;
            for (const auto& r : source.page(0, source.size())) ++counts[{r.name, r.level, r.score, r.stars}];
            for (const auto& item : counts) runs[item.first] = std::max(runs[item.first], item.second);
        }
        if (haveBoard) {
            Leaderboard board;
            for (const auto& item : runs) {
                const auto& [name, level, score, stars] = item.first;
                for (int i = 0; i < item.second; ++i) board.add({name, level, score, stars});
            }
            if (!board.save(root / "leaderboard.txt")) return false;
        }

        // Settings are preferences. Keep the most recently modified copy.
        fs::path newest;
        auto newestTime = fs::file_time_type::min();
        for (const auto& dir : unique) {
            fs::path p = dir / "settings.txt";
            if (!exists(p)) continue;
            auto t = fs::last_write_time(p, ec);
            if (!ec && (newest.empty() || t > newestTime)) { newest = p; newestTime = t; }
        }
        fs::path settings = root / "settings.txt";
        if (!newest.empty() && newest != settings) {
            ec.clear();
            fs::copy_file(newest, settings, fs::copy_options::overwrite_existing, ec);
            if (ec) return false;
        }
        std::ofstream done(marker);
        if (!done) return false;
        done << "Imported legacy saves without modifying their originals.\n";
        done.close();
        return static_cast<bool>(done);
    }

    static bool initialize() {
        return initializeAt(SavePaths::userRoot(), legacyDirectories());
    }
};
#endif
