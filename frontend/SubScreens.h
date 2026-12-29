// ============================================================================
//  SubScreens.h - Redesigned Callsign, Achievements & Leaderboard screens
// ============================================================================
#ifndef SUB_SCREENS_H
#define SUB_SCREENS_H

#include "Backdrop.h"
#include "Draw.h"
#include "../backend/CampaignProgress.h"
#include "../backend/Leaderboard.h"

class SubScreensUI {
public:
    // ---- Callsign / Commander Name Screen ----
    static Button callsignConfirmBtn() { return makeButton(490.f, 476.f, 300.f, 48.f, "ESTABLISH COMMAND"); }

    static void drawCallsign(Ui& ui, sf::Vector2f m, float time, const GameSettings& s,
                             const std::string& playerName) {
        Backdrop::drawRuinedCity(ui, time, s.animations, 0.92f);

        // Minimalist cinematic command authentication overlay (no heavy boxy borders)
        ui.gradRectH(0.f, 150.f, Theme::DESIGN_W, 410.f, col(12, 14, 19, 215), col(16, 17, 22, 185));
        ui.line({240.f, 150.f}, {1040.f, 150.f}, 1.f, col(255, 255, 255, 24));
        ui.line({240.f, 560.f}, {1040.f, 560.f}, 1.f, col(255, 255, 255, 24));

        ui.icon(ICON_RADIO, {640.f, 198.f}, 24.f, Theme::BLOOD_RED);
        ui.textEx("ZOMBIE NETWORK", 640.f, 228.f, 54, Theme::LIGHT_GREY, FONT_DISPLAY, false, 1, 1.8f, true);
        ui.textEx("THE LAST NETWORK OF HUMANITY  //  RADIO TOWER 01", 640.f, 290.f, 11, Theme::WARN_AMBER, FONT_MONO, false, 1, 1.6f);
        ui.textEx("\"Is anyone still alive at the Tower? State your callsign, Commander.\"",
                  640.f, 326.f, 14, Theme::MUTED_GREY, FONT_BODY, false, 1);

        ui.rect(420.f, 374.f, 440.f, 48.f, col(16, 18, 24, 232), Theme::BORDER_STRONG, 1.f);
        ui.rect(420.f, 374.f, 3.f, 48.f, Theme::BLOOD_RED);
        std::string shown = playerName;
        if (static_cast<int>(time * 2.f) % 2 == 0) shown += "|";
        ui.textEx(shown.empty() ? "|" : shown, 440.f, 384.f, 22, Theme::LIGHT_GREY, FONT_HEADING, false, 0, 1.2f);
        ui.textEx("Enter commander callsign (max 16 chars) and press ENTER", 640.f, 434.f, 11, Theme::MUTED_GREY, FONT_BODY, false, 1);

        Button btn = callsignConfirmBtn();
        btn.enabled = !trimStr(playerName).empty();
        ui.tacticalButton(btn, btn.rect.contains(m), Theme::BLOOD_RED, btn.enabled, 13, ICON_PLAY);
    }

    // ---- Achievements Screen ----
    static Button subBackBtn() { return makeButton(520.f, 616.f, 240.f, 46.f, "RETURN TO MENU"); }

    static void drawAchievements(Ui& ui, sf::Vector2f m, float time, const GameSettings& s,
                                 const CampaignProgress& progress) {
        Backdrop::drawRuinedCity(ui, time, s.animations, 0.94f);
        ui.glassPanel(210.f, 56.f, 860.f, 622.f, Theme::WARN_AMBER, col(18, 21, 29, 236));

        ui.text("SERVICE CITATIONS", 248.f, 76.f, 11, Theme::WARN_AMBER, true);
        ui.text("COMMANDER ACHIEVEMENTS", 248.f, 94.f, 26, Theme::LIGHT_GREY, true);
        ui.line({248.f, 134.f}, {1032.f, 134.f}, 1.f, Theme::BORDER_SUBTLE);

        const auto& defs = allAchievements();
        for (size_t i = 0; i < defs.size(); ++i) {
            bool unlocked = progress.hasAchievement(defs[i].bit);
            float y = 144.f + static_cast<float>(i) * 58.f;
            sf::Color fill = unlocked ? col(26, 36, 34, 235) : col(20, 23, 30, 225);
            sf::Color bord = unlocked ? Theme::SAFE_GREEN : Theme::BORDER_SUBTLE;
            ui.chamferPanel(248.f, y, 784.f, 52.f, 8.f, fill, bord, 1.2f);
            ui.rect(248.f, y + 6.f, 4.f, 40.f, unlocked ? Theme::WARN_AMBER : Theme::MUTED_GREY);

            ui.circle({286.f, y + 26.f}, 18.f, col(16, 18, 25), unlocked ? Theme::WARN_AMBER : Theme::BORDER_SUBTLE, 1.5f);
            ui.icon(unlocked ? ICON_TROPHY : ICON_LOCK, {286.f, y + 26.f}, 16.f,
                    unlocked ? Theme::WARN_AMBER : Theme::MUTED_GREY);

            bool secret = defs[i].hidden && !unlocked;
            ui.text(secret ? "Hidden achievement" : defs[i].title, 318.f, y + 4.f, 16, unlocked ? Theme::LIGHT_GREY : Theme::MUTED_GREY, true);
            ui.text(secret ? "Discover this citation during a mission." : defs[i].desc, 318.f, y + 28.f, 12, unlocked ? Theme::LIGHT_GREY : Theme::MUTED_GREY);
            ui.text(unlocked ? "UNLOCKED" : "LOCKED", 1006.f, y + 18.f, 12,
                    unlocked ? Theme::SAFE_GREEN : Theme::MUTED_GREY, true, 2);
        }

        ui.tacticalButton(subBackBtn(), subBackBtn().rect.contains(m), Theme::BLOOD_RED, false, 13);
    }

    // ---- Leaderboard Screen ----
    static constexpr int LEADERBOARD_PAGE_SIZE = 10;
    static int leaderboardPages(const Leaderboard& board) {
        return board.size() == 0 ? 1 : 1 + (board.size() - 1) / LEADERBOARD_PAGE_SIZE;
    }
    static Button leaderboardPrev() { return makeButton(208.f, 616.f, 190.f, 46.f, "PREVIOUS"); }
    static Button leaderboardNext() { return makeButton(882.f, 616.f, 190.f, 46.f, "NEXT"); }
    static void drawLeaderboard(Ui& ui, sf::Vector2f m, float time, const GameSettings& s,
                                const Leaderboard& board, const std::string& playerName, int page) {
        page = std::clamp(page, 0, leaderboardPages(board) - 1);
        Backdrop::drawRuinedCity(ui, time, s.animations, 0.94f);
        ui.glassPanel(170.f, 52.f, 940.f, 626.f, Theme::SAFE_GREEN, col(18, 21, 29, 236));

        ui.text("BINARY SEARCH TREE STANDINGS", 208.f, 72.f, 11, Theme::SAFE_GREEN, true);
        ui.text("COMMANDER LEADERBOARD", 208.f, 90.f, 26, Theme::LIGHT_GREY, true);
        ui.text("Total Records: " + std::to_string(board.size()), 1072.f, 98.f, 12, Theme::MUTED_GREY, true, 2);
        ui.line({208.f, 130.f}, {1072.f, 130.f}, 1.f, Theme::BORDER_SUBTLE);

        // Table header
        ui.rect(208.f, 144.f, 864.f, 30.f, col(26, 30, 40));
        ui.text("RANK", 224.f, 151.f, 11, Theme::MUTED_GREY, true);
        ui.text("COMMANDER", 300.f, 151.f, 11, Theme::MUTED_GREY, true);
        ui.text("OPERATION", 520.f, 151.f, 11, Theme::MUTED_GREY, true);
        ui.text("SCORE", 870.f, 151.f, 11, Theme::MUTED_GREY, true, 2);
        ui.text("RATING", 1046.f, 151.f, 11, Theme::MUTED_GREY, true, 2);

        auto top = board.page(page * LEADERBOARD_PAGE_SIZE, LEADERBOARD_PAGE_SIZE);
        if (top.empty()) {
            ui.text("No survival records recorded yet.", 640.f, 350.f, 18, Theme::MUTED_GREY, false, 1);
            ui.text("Complete a mission or Daily Challenge to claim the top rank.", 640.f, 382.f, 13, Theme::MUTED_GREY, false, 1);
        }
        for (size_t i = 0; i < top.size(); ++i) {
            float y = 184.f + static_cast<float>(i) * 41.f;
            bool isMe = (toLowerStr(top[i].name) == toLowerStr(playerName));
            int rank = page * LEADERBOARD_PAGE_SIZE + static_cast<int>(i) + 1;
            sf::Color rowBg = (rank == 1) ? col(46, 40, 26, 220) : (isMe ? col(28, 42, 46, 220) : col(22, 26, 35, 200));
            ui.rect(208.f, y, 864.f, 35.f, rowBg, isMe ? Theme::PROTECTED_CYAN : col(38, 44, 58), 1.f);
            ui.text("#" + std::to_string(rank), 224.f, y + 8.f, 13,
                    rank == 1 ? Theme::WARN_AMBER : Theme::MUTED_GREY, true);
            ui.text(top[i].name, 300.f, y + 8.f, 14, isMe ? Theme::PROTECTED_CYAN : Theme::LIGHT_GREY, true);
            ui.text(top[i].level, 520.f, y + 9.f, 13, Theme::MUTED_GREY);
            ui.text(std::to_string(top[i].score), 870.f, y + 8.f, 14, Theme::SAFE_GREEN, true, 2);
            ui.stars({1006.f, y + 17.f}, top[i].stars, 6.f);
        }

        Button prev = leaderboardPrev(), next = leaderboardNext();
        prev.enabled = page > 0;
        next.enabled = page + 1 < leaderboardPages(board);
        ui.tacticalButton(prev, prev.rect.contains(m), Theme::NEUTRAL_BLUE, false, 12);
        ui.tacticalButton(next, next.rect.contains(m), Theme::NEUTRAL_BLUE, false, 12);
        ui.text("Page " + std::to_string(page + 1) + " / " + std::to_string(leaderboardPages(board)),
                640.f, 595.f, 11, Theme::MUTED_GREY, false, 1);
        ui.tacticalButton(subBackBtn(), subBackBtn().rect.contains(m), Theme::BLOOD_RED, false, 13);
    }
};

#endif
