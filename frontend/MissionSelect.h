// ============================================================================
//  MissionSelect.h - Dedicated Campaign Selection Screen
//  Displays all 5 original campaign missions as distinct cards + detailed
//  tactical mission briefing panel on the right.
// ============================================================================
#ifndef MISSION_SELECT_H
#define MISSION_SELECT_H

#include "MainMenu.h"

class MissionSelectUI {
public:
    int selected = 0; // 0..4

    static Button cardButton(int i) {
        return makeButton(36.f, 114.f + i * 74.f, 680.f, 66.f, "");
    }
    static Button chapterButton(int chapter) { return makeButton(492.f + chapter * 116.f, 48.f, 108.f, 32.f, chapter ? "CHAPTER 2" : "CHAPTER 1"); }
    static Button deployButton() { return makeButton(748.f, 592.f, 264.f, 48.f, "DEPLOY TO SECTOR"); }
    static Button backButton()   { return makeButton(1026.f, 592.f, 214.f, 48.f, "BACK TO MENU"); }
    static Button unlockButton() { return makeButton(1020.f, 46.f, 224.f, 34.f, ""); }

    void draw(Ui& ui, sf::Vector2f m, float time, const GameSettings& settings,
              const CampaignProgress& progress, const MissionStats& stats,
              const MainMenuUI& menu) {
        Backdrop::drawRuinedCity(ui, time, settings.animations, 0.92f);

        // Top header strip
        ui.rect(0.f, 0.f, Theme::DESIGN_W, 92.f, col(14, 16, 22, 236));
        ui.line({0.f, 92.f}, {Theme::DESIGN_W, 92.f}, 1.f, Theme::BORDER_SUBTLE);
        ui.rect(0.f, 0.f, Theme::DESIGN_W, 3.f, Theme::BLOOD_RED);
        ui.text("CAMPAIGN SELECTION", 36.f, 22.f, 28, Theme::LIGHT_GREY, true);
        ui.text("12 MISSIONS  //  CAMPAIGN", 38.f, 58.f, 11, Theme::WARN_AMBER, true);
        int chapter = selected >= 5 ? 1 : 0;
        for (int i = 0; i < 2; ++i) {
            Button b = chapterButton(i);
            ui.tacticalButton(b, b.rect.contains(m), Theme::WARN_AMBER, chapter == i, 11);
        }

        Button ub = unlockButton();
        ub.label = settings.unlockAllMissions ? "UNLOCK ALL: ON" : "UNLOCK ALL: OFF";
        ui.tacticalButton(ub, ub.rect.contains(m), Theme::WARN_AMBER, settings.unlockAllMissions, 11,
                          settings.unlockAllMissions ? ICON_NONE : ICON_LOCK);

        // Left: 5 distinct mission cards
        for (int slot = 0; slot < (chapter ? 7 : 5); ++slot) {
            int i = slot + (chapter ? 5 : 0);
            if (i >= static_cast<int>(menu.missions.size())) break;
            const auto& meta = menu.missions[i];
            Button b = cardButton(slot);
            bool hover = b.rect.contains(m);
            bool sel = (selected == i);
            bool unlocked = stats.isUnlocked(i, progress.missionsCompleted, settings.unlockAllMissions);
            bool done = stats.completed[i];

            sf::Color fill = !unlocked
                ? col(16, 18, 24, 215)
                : (sel ? col(34, 41, 56, 242) : (hover ? col(29, 35, 47, 236) : col(21, 25, 34, 228)));
            sf::Color border = !unlocked
                ? col(40, 44, 56)
                : (sel ? Theme::BLOOD_RED : (hover ? Theme::BORDER_STRONG : Theme::BORDER_SUBTLE));

            ui.chamferPanel(b.rect.position.x, b.rect.position.y, b.rect.size.x, b.rect.size.y, 8.f,
                            fill, border, sel ? 2.f : 1.f);
            ui.rect(b.rect.position.x, b.rect.position.y + 6.f, 4.f, b.rect.size.y - 12.f,
                    !unlocked ? col(58, 62, 74) : (done ? Theme::SAFE_GREEN : meta.diffColor));

            // Mission number box
            ui.rect(b.rect.position.x + 18.f, b.rect.position.y + 9.f, 48.f, 48.f,
                    col(15, 18, 25), !unlocked ? col(46, 50, 62) : meta.diffColor, 1.f);
            if (!unlocked) {
                ui.icon(ICON_LOCK, {b.rect.position.x + 42.f, b.rect.position.y + 33.f}, 18.f, Theme::MUTED_GREY);
            } else {
                ui.text((i < 9 ? "0" : "") + std::to_string(i + 1), b.rect.position.x + 42.f, b.rect.position.y + 20.f, 18, Theme::LIGHT_GREY, true, 1);
            }

            // Title & description
            ui.text(meta.title, b.rect.position.x + 82.f, b.rect.position.y + 6.f, 17,
                    unlocked ? Theme::LIGHT_GREY : Theme::MUTED_GREY, true);
            auto desc = ui.wrap(meta.shortDesc, 12, 385.f);
            if (!desc.empty())
                ui.text(desc[0], b.rect.position.x + 82.f, b.rect.position.y + 28.f, 11, Theme::MUTED_GREY);
            ui.text("DIFFICULTY: " + meta.difficulty, b.rect.position.x + 82.f, b.rect.position.y + 46.f, 10,
                    unlocked ? meta.diffColor : Theme::MUTED_GREY, true);

            // Right status column inside card
            std::string st = !unlocked ? "LOCKED" : (done ? "COMPLETED" : "READY");
            sf::Color sc = !unlocked ? Theme::MUTED_GREY : (done ? Theme::SAFE_GREEN : Theme::WARN_AMBER);
            ui.text(st, b.rect.position.x + 660.f, b.rect.position.y + 14.f, 11, sc, true, 2);
            ui.stars({b.rect.position.x + 625.f, b.rect.position.y + 34.f}, stats.bestStars[i], 6.5f);
            ui.text(stats.bestScore[i] > 0 ? ("BEST: " + std::to_string(stats.bestScore[i])) : "BEST: --",
                    b.rect.position.x + 660.f, b.rect.position.y + 48.f, 11, Theme::LIGHT_GREY, true, 2);
        }

        // Right: Selected Mission Detailed Briefing Panel
        const auto& selMeta = menu.missions[selected];
        bool unlocked = stats.isUnlocked(selected, progress.missionsCompleted, settings.unlockAllMissions);
        ui.glassPanel(734.f, 114.f, 514.f, 542.f, unlocked ? Theme::BLOOD_RED : Theme::BORDER_SUBTLE, col(18, 21, 29, 232));

        ui.text("MISSION DOSSIER  //  OP-" + std::string(selected < 9 ? "0" : "") + std::to_string(selected + 1), 754.f, 130.f, 11, Theme::WARN_AMBER, true);
        ui.text(selMeta.title, 754.f, 148.f, 24, Theme::LIGHT_GREY, true);

        MainMenuUI::drawMissionArt(ui, selected, sf::FloatRect({754.f, 190.f}, {474.f, 148.f}), time, settings.animations);

        // Tactical metrics
        ui.rect(754.f, 352.f, 474.f, 58.f, col(24, 28, 38), Theme::BORDER_SUBTLE, 1.f);
        ui.text("LOCATIONS", 772.f, 360.f, 10, Theme::MUTED_GREY, true);
        ui.text(std::to_string(selMeta.locations), 772.f, 378.f, 16, Theme::LIGHT_GREY, true);

        ui.text("EXTRACTION", 894.f, 360.f, 10, Theme::MUTED_GREY, true);
        ui.text("DAY " + std::to_string(selMeta.rescueDay), 894.f, 378.f, 16, Theme::PROTECTED_CYAN, true);

        ui.text("AVG SPREAD", 1018.f, 360.f, 10, Theme::MUTED_GREY, true);
        ui.text(std::to_string(selMeta.spread) + "%", 1018.f, 378.f, 16, Theme::HIGH_ORANGE, true);

        ui.text("STATUS", 1134.f, 360.f, 10, Theme::MUTED_GREY, true);
        ui.text(!unlocked ? "LOCKED" : (stats.completed[selected] ? "DONE" : "OPEN"), 1134.f, 378.f, 15,
                !unlocked ? Theme::MUTED_GREY : (stats.completed[selected] ? Theme::SAFE_GREEN : Theme::WARN_AMBER), true);

        ui.text("TACTICAL BRIEFING", 754.f, 424.f, 11, Theme::WARN_AMBER, true);
        auto bLines = ui.wrap(selMeta.briefing, 13, 474.f);
        for (size_t i = 0; i < bLines.size() && i < 6; ++i)
            ui.text(bLines[i], 754.f, 446.f + i * 20.f, 13, Theme::LIGHT_GREY);

        Button dep = deployButton();
        dep.enabled = unlocked;
        ui.tacticalButton(dep, dep.rect.contains(m), Theme::BLOOD_RED, unlocked, 14, ICON_PLAY);

        Button bk = backButton();
        ui.tacticalButton(bk, bk.rect.contains(m), Theme::NEUTRAL_BLUE, false, 13);
    }

    // Returns the selected mission number, -1 to go back, -2 to toggle unlock override.
    int handleClick(sf::Vector2f m, const CampaignProgress& progress, const MissionStats& stats,
                    const GameSettings& settings) {
        if (unlockButton().rect.contains(m)) return -2;
        if (backButton().rect.contains(m)) return -1;
        for (int i = 0; i < 2; ++i) if (chapterButton(i).rect.contains(m)) {
            if ((selected >= 5 ? 1 : 0) != i) selected = i ? 5 : 0;
            return 0;
        }
        int chapter = selected >= 5 ? 1 : 0;
        for (int slot = 0; slot < (chapter ? 7 : 5); ++slot) {
            if (cardButton(slot).rect.contains(m)) {
                selected = slot + (chapter ? 5 : 0);
                return 0;
            }
        }
        bool unlocked = stats.isUnlocked(selected, progress.missionsCompleted, settings.unlockAllMissions);
        if (unlocked && deployButton().rect.contains(m)) return selected + 1;
        return 0;
    }
};

#endif
