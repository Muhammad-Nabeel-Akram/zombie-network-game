// Run with a new, nonexistent scratch directory as the first argument.
#include "SaveStorage.h"
#include <cassert>
#include <iostream>

int main(int argc, char** argv) {
    namespace fs = std::filesystem;
    if (argc != 2 || fs::exists(argv[1])) return 1;
    fs::path root = fs::absolute(argv[1]), a = root / "legacy-a", b = root / "legacy-b", dest = root / "shared";
    fs::create_directories(a); fs::create_directories(b);
    auto write = [](const fs::path& p, const char* text) {
        std::ofstream out(p); out << text; out.close(); assert(out);
    };
    write(a / "campaign_missions.txt", "1 3 100\n0 0 0\n1 1 50\n");
    write(b / "campaign_missions.txt", "1 1 80\n1 2 120\n");
    write(a / "campaign_progress.txt", "12 2 3 1 9\n");
    write(b / "campaign_progress.txt", "20 2 2 2 24\n");
    write(a / "leaderboard.txt", "Alex|One|100|3\nAlex|One|100|3\n");
    write(b / "leaderboard.txt", "Alex|One|100|3\nSam|Two|120|2\n");
    write(a / "settings.txt", "1 2 0 0 1 1 0 0\n");
    write(b / "settings.txt", "3 4 0 0 1 1 0 0\n");
    fs::last_write_time(a / "settings.txt", fs::file_time_type::clock::now() - std::chrono::hours(2));
    assert(SaveStorage::initializeAt(dest, {a, b}));
    CampaignProgress progress; progress.load(dest / "campaign_progress.txt");
    assert(progress.points == 20 && progress.achievementMask == 3);
    assert(progress.hasDecision(CampaignProgress::CORRIDOR_RECORDED));
    assert(progress.hasDecision(CampaignProgress::QUARANTINE_CLEARED));
    std::ifstream missions(dest / "campaign_missions.txt");
    int c, stars, score;
    missions >> c >> stars >> score; assert(c == 1 && stars == 3 && score == 100);
    missions >> c >> stars >> score; assert(c == 1 && stars == 2 && score == 120);
    Leaderboard board;
    assert(board.load(dest / "leaderboard.txt") && board.size() == 3);
    assert(board.top(1)[0].name == "Sam");
    std::ifstream settings(dest / "settings.txt"); int volume; settings >> volume; assert(volume == 3);
    // Once imported, old copies must never overwrite newer shared progress.
    write(a / "campaign_progress.txt", "999 99 3 15 15\n");
    assert(SaveStorage::initializeAt(dest, {a, b}));
    progress.load(dest / "campaign_progress.txt");
    assert(progress.points == 20);
    std::cout << "Save migration checks passed.\n";
}
