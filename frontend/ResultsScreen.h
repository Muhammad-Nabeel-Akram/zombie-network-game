// ============================================================================
//  ResultsScreen.h - Redesigned Victory & Mission Failed Report Screens
// ============================================================================
#ifndef RESULTS_SCREEN_H
#define RESULTS_SCREEN_H

#include "Backdrop.h"
#include "Draw.h"
#include "../backend/CampaignProgress.h"
#include "../backend/Game.h"
#include "../backend/Leaderboard.h"
#include <algorithm>
#include <string>
#include <vector>

class ResultsScreenUI {
public:
    static Button retryBtn() { return makeButton(380.f, 622.f, 240.f, 48.f, ""); }
    static Button menuBtn()  { return makeButton(660.f, 622.f, 240.f, 48.f, "RETURN TO MENU"); }
    static Button chapterContinue() { return makeButton(410.f, 410.f, 252.f, 46.f, "START CHAPTER 2"); }
    static Button chapterLater() { return makeButton(674.f, 410.f, 196.f, 46.f, "VIEW REPORT"); }

    static void drawChapterPrompt(Ui& ui, sf::Vector2f m) {
        ui.rect(0.f, 0.f, Theme::DESIGN_W, Theme::DESIGN_H, col(8, 10, 14, 205));
        ui.glassPanel(350.f, 238.f, 580.f, 246.f, Theme::SAFE_GREEN, col(22, 26, 35, 250));
        ui.text("CHAPTER 1 COMPLETE", 382.f, 260.f, 13, Theme::SAFE_GREEN, true);
        ui.text("BEYOND THE WALLS", 382.f, 284.f, 25, Theme::LIGHT_GREY, true);
        ui.text("Chapter 2 is unlocked. Continue to Level 6: Dead Signal?", 382.f, 338.f, 16, Theme::LIGHT_GREY);
        Button a = chapterContinue(), b = chapterLater();
        ui.tacticalButton(a, a.rect.contains(m), Theme::SAFE_GREEN, false, 13);
        ui.tacticalButton(b, b.rect.contains(m), Theme::NEUTRAL_BLUE, false, 13);
    }

    static void draw(Ui& ui, const Game& g, sf::Vector2f m, float time, const GameSettings& settings,
                     const CampaignProgress& progress, const Leaderboard& board,
                     int lastReward, const std::string& optionalObjective, bool optionalObjectiveDone,
                     const std::vector<std::string>& newAchievements, bool leaderboardSaveFailed, bool campaignSaveFailed) {
        bool lost = g.towerHasFallen() || g.operationFailed();
        Backdrop::drawRuinedCity(ui, time, settings.animations, 0.92f,
                                 lost ? Theme::BLOOD_RED : Theme::SAFE_GREEN);

        ui.glassPanel(110.f, 34.f, 1060.f, 650.f, lost ? Theme::BLOOD_RED : Theme::SAFE_GREEN, col(18, 21, 29, 238));

        // Header banner
        std::string headline = g.isEndlessMode()
            ? "ENDLESS SURVIVAL COMPLETE"
            : (lost ? "MISSION FAILED" : "RESCUE SUCCESSFUL");
        sf::Color headCol = lost ? Theme::BLOOD_RED : Theme::SAFE_GREEN;
        ui.text(g.level().title, 640.f, 52.f, 13, Theme::WARN_AMBER, true, 1);
        ui.text(headline, 640.f, 70.f, 38, headCol, true, 1);

        if (g.operationFailed()) {
            ui.text("FAILURE REASON: Required operation incomplete. " + g.chapterStatus(),
                    640.f, 118.f, 14, Theme::LIGHT_GREY, true, 1);
        } else if (lost) {
            ui.text("FAILURE REASON: The Radio Tower fell to the outbreak on Day " + std::to_string(g.getDay()) + ".",
                    640.f, 118.f, 14, Theme::LIGHT_GREY, true, 1);
        } else if (g.isEndlessMode()) {
            ui.text("Held the Radio Tower for " + std::to_string(g.getDay()) + " days under escalating outbreak pressure.",
                    640.f, 118.f, 14, Theme::LIGHT_GREY, false, 1);
        } else {
            ui.text("Extraction helicopters arrived on Day " + std::to_string(g.getDay()) + ". The city network held.",
                    640.f, 118.f, 14, Theme::LIGHT_GREY, false, 1);
        }

        ui.stars({640.f, 162.f}, g.stars(), 20.f);
        auto vLines = ui.wrap(g.verdict(), 15, 920.f);
        for (size_t i = 0; i < vLines.size() && i < 2; ++i)
            ui.text(vLines[i], 640.f, 194.f + i * 20.f, 15, lost ? Theme::BLOOD_RED : Theme::LIGHT_GREY, true, 1);
        if (leaderboardSaveFailed)
            ui.text("Leaderboard could not be saved. Check access to leaderboard.txt.",
                    640.f, 222.f, 12, Theme::WARN_AMBER, true, 1);
        if (campaignSaveFailed)
            ui.text("Campaign progress could not be saved. Check access to the save folder.",
                    640.f, 222.f, 12, Theme::BLOOD_RED, true, 1);

        // Statistics Cards (Left column)
        const City& c = g.getCity();
        int popSaved = g.finalScore();
        int popTotal = g.getTotalPopulation();
        int popLost = std::max(0, popTotal - popSaved);
        int aliveSurv = 0;
        for (int i = 0; i < g.getSurvivorCount(); ++i) if (g.getSurvivor(i).alive) aliveSurv++;

        ui.glassPanel(146.f, 240.f, 470.f, 356.f, Theme::BORDER_STRONG, col(22, 26, 35, 225));
        ui.text("MISSION TELEMETRY", 166.f, 254.f, 11, Theme::WARN_AMBER, true);
        ui.line({166.f, 276.f}, {596.f, 276.f}, 1.f, Theme::BORDER_SUBTLE);

        struct Row { std::string k, v; sf::Color c; };
        std::vector<Row> rows = {
            {"FINAL SCORE", std::to_string(popSaved), Theme::SAFE_GREEN},
            {"POPULATION SAVED", std::to_string(popSaved) + " / " + std::to_string(popTotal), Theme::LIGHT_GREY},
            {"POPULATION LOST / CUT-OFF", std::to_string(popLost), popLost > 0 ? Theme::BLOOD_RED : Theme::SAFE_GREEN},
            {"LOCATIONS LOST", std::to_string(c.count(INFECTED)) + " / " + std::to_string(c.size()), c.count(INFECTED) > 0 ? Theme::HIGH_ORANGE : Theme::SAFE_GREEN},
            {"SURVIVORS RESCUED", std::to_string(aliveSurv) + " / " + std::to_string(g.getSurvivorCount()), Theme::PROTECTED_CYAN},
            {"DAYS SURVIVED", std::to_string(g.getDay()), Theme::LIGHT_GREY},
            {"PAR TARGET / HINTS USED", std::to_string(g.getParScore()) + "  /  " + std::to_string(g.getHintsUsed()), Theme::MUTED_GREY},
            {"CAMPAIGN POINTS EARNED", lost ? "+0 (Total " + std::to_string(progress.points) + ")" : ("+" + std::to_string(lastReward) + " (Total " + std::to_string(progress.points) + ")"), Theme::WARN_AMBER}
        };
        for (size_t i = 0; i < rows.size(); ++i) {
            float ry = 288.f + static_cast<float>(i) * 32.f;
            ui.rect(166.f, ry, 430.f, 26.f, col(17, 20, 28));
            ui.text(rows[i].k, 178.f, ry + 6.f, 10, Theme::MUTED_GREY, true);
            ui.text(rows[i].v, 584.f, ry + 5.f, 12, rows[i].c, true, 2);
        }

        if (!optionalObjective.empty()) {
            ui.text(optionalObjective + (optionalObjectiveDone ? " - COMPLETED (+3 pts)" : " - FAILED"),
                    166.f, 550.f, 11, optionalObjectiveDone ? Theme::SAFE_GREEN : Theme::MUTED_GREY, true);
        }
        std::string achStr = newAchievements.empty()
            ? "Achievements: no new unlocks this run"
            : ("Unlocked: " + newAchievements[0]);
        ui.text(achStr, 166.f, 570.f, 11, Theme::WARN_AMBER, true);
        if (g.wasRescued() && g.hasShelterRescue())
            ui.text("Shelter rescue completed (+2 pts)", 166.f, 585.f, 11, Theme::SAFE_GREEN, true);

        // Leaderboard & Standings (Right column)
        ui.glassPanel(644.f, 240.f, 490.f, 356.f, Theme::SAFE_GREEN, col(22, 26, 35, 225));
        ui.text("COMMANDER RANKINGS", 664.f, 254.f, 11, Theme::SAFE_GREEN, true);
        ui.line({664.f, 276.f}, {1114.f, 276.f}, 1.f, Theme::BORDER_SUBTLE);

        auto top = board.top(6);
        for (size_t i = 0; i < top.size(); ++i) {
            float ry = 290.f + static_cast<float>(i) * 44.f;
            bool me = (top[i].name == g.playerName() && top[i].score == g.finalScore() && top[i].level == g.level().title);
            ui.rect(664.f, ry, 450.f, 38.f, me ? col(34, 46, 44) : col(17, 20, 28),
                    me ? Theme::WARN_AMBER : col(40, 46, 60), 1.f);
            ui.text("#" + std::to_string(i + 1) + "  " + top[i].name, 676.f, ry + 4.f, 13, me ? Theme::WARN_AMBER : Theme::LIGHT_GREY, true);
            ui.text(top[i].level, 676.f, ry + 21.f, 10, Theme::MUTED_GREY);
            ui.text(std::to_string(top[i].score), 1020.f, ry + 9.f, 13, Theme::SAFE_GREEN, true, 2);
            ui.stars({1078.f, ry + 19.f}, top[i].stars, 5.5f);
        }

        Button rb = retryBtn();
        rb.label = lost ? "RETRY MISSION" : "PLAY AGAIN";
        ui.tacticalButton(rb, rb.rect.contains(m), lost ? Theme::BLOOD_RED : Theme::SAFE_GREEN, true, 14, ICON_PLAY);
        Button mb = menuBtn();
        ui.tacticalButton(mb, mb.rect.contains(m), Theme::NEUTRAL_BLUE, false, 14);
    }
};

#endif
