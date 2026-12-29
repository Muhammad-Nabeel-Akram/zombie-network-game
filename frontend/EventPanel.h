// ============================================================================
//  EventPanel.h - Story Events, Refugee Convoys, Cutoff Warning & Mission Briefing
// ============================================================================
#ifndef EVENT_PANEL_H
#define EVENT_PANEL_H

#include "Backdrop.h"
#include "Draw.h"
#include "../backend/Game.h"
#include <algorithm>
#include <string>
#include <vector>

class EventPanelUI {
public:
    // ---- Convoy Decision Panel (overlays top-left of map or right edge without hiding green nodes!) ----
    static Button cvClose()      { return makeButton(590.f, 76.f, 30.f, 26.f, "X"); }
    static Button cvQuarantine() { return makeButton(284.f, 206.f, 158.f, 32.f, "QUARANTINE"); }
    static Button cvTurnAway()   { return makeButton(452.f, 206.f, 158.f, 32.f, "TURN AWAY"); }

    static void drawConvoyCard(Ui& ui, const Game& g, sf::Vector2f m) {
        Convoy cv = g.currentConvoy();
        ui.glassPanel(272.f, 72.f, 356.f, 178.f, Theme::SAFE_GREEN, col(18, 28, 26, 240));
        ui.icon(ICON_PEOPLE, {292.f, 90.f}, 14.f, Theme::SAFE_GREEN);
        ui.text("REFUGEE CONVOY AT GATES", 310.f, 82.f, 12, Theme::SAFE_GREEN, true);
        Button x = cvClose();
        ui.tacticalButton(x, x.rect.contains(m), Theme::MUTED_GREY, false, 11);

        ui.text(std::to_string(cv.size) + " Refugees  //  " + convoyTypeName(cv.type), 284.f, 108.f, 15, Theme::LIGHT_GREY, true);
        sf::Color cc = cv.clue == CLUE_HEALTHY ? Theme::SAFE_GREEN : (cv.clue == CLUE_COUGHING ? Theme::BLOOD_RED : Theme::WARN_AMBER);
        std::string clue = cv.cleared ? "Quarantine verified: HEALTHY." : convoyClueText(cv.clue);
        auto w = ui.wrap(clue, 12, 332.f);
        for (size_t i = 0; i < w.size() && i < 2; ++i)
            ui.text(w[i], 284.f, 132.f + i * 16.f, 12, cv.cleared ? Theme::SAFE_GREEN : cc, true);

        ui.text("Reward: " + convoyRewardText(cv.type) + "  |  Click green node to settle", 284.f, 174.f, 11, Theme::PROTECTED_CYAN);

        Button q = cvQuarantine(), t = cvTurnAway();
        q.enabled = g.getOrdersLeft() > 0 && g.getSoldiers() > 0 && !cv.cleared;
        t.enabled = true;
        ui.tacticalButton(q, q.rect.contains(m), Theme::PROTECTED_CYAN, false, 11, ICON_SHIELD);
        ui.tacticalButton(t, t.rect.contains(m), Theme::HIGH_ORANGE, false, 11);
    }

    // ---- Barricade Cut-Off Warning Modal ----
    static Button confirmYes() { return makeButton(420.f, 404.f, 200.f, 44.f, "BLOCK ANYWAY"); }
    static Button confirmNo()  { return makeButton(660.f, 404.f, 200.f, 44.f, "CANCEL"); }

    static void drawCutoffModal(Ui& ui, sf::Vector2f m, int extraStranded) {
        ui.rect(0.f, 0.f, Theme::DESIGN_W, Theme::DESIGN_H, col(8, 10, 14, 190));
        ui.glassPanel(370.f, 250.f, 540.f, 224.f, Theme::BLOOD_RED, col(22, 26, 35, 248));
        ui.icon(ICON_ALERT, {408.f, 286.f}, 20.f, Theme::BLOOD_RED);
        ui.text("STRATEGIC WARNING", 436.f, 274.f, 20, Theme::BLOOD_RED, true);
        auto w = ui.wrap("Barricading this road will cut off " + std::to_string(extraStranded) +
                         " survivors from the Radio Tower. Cut-off survivors count only 50% in final rescue score. Proceed?",
                         14, 480.f);
        for (size_t i = 0; i < w.size(); ++i)
            ui.text(w[i], 400.f, 318.f + i * 22.f, 14, Theme::LIGHT_GREY);

        Button y = confirmYes(), n = confirmNo();
        ui.tacticalButton(y, y.rect.contains(m), Theme::BLOOD_RED, false, 13);
        ui.tacticalButton(n, n.rect.contains(m), Theme::SAFE_GREEN, false, 13);
    }

    // ---- Redesigned Mission Briefing / Intro Screen ----
    struct BriefingLine {
        std::string text;
        sf::Color color;
    };

    static Button briefingLaunchBtn() { return makeButton(490.f, 616.f, 300.f, 48.f, "ASSUME COMMAND"); }

    static void drawBriefing(Ui& ui, const Game& g, sf::Vector2f m, float time,
                             const GameSettings& settings, const std::vector<BriefingLine>& lines,
                             float introTimer, int introChars) {
        Backdrop::drawRuinedCity(ui, time, settings.animations, 0.92f);
        ui.glassPanel(170.f, 54.f, 940.f, 622.f, Theme::BLOOD_RED, col(18, 21, 29, 238));

        ui.text("TACTICAL BRIEFING  //  ENCRYPTED CHANNEL", 210.f, 74.f, 11, Theme::WARN_AMBER, true);
        ui.text(g.level().title, 210.f, 94.f, 28, Theme::LIGHT_GREY, true);
        ui.line({210.f, 136.f}, {1070.f, 136.f}, 1.f, Theme::BORDER_SUBTLE);

        int chars = static_cast<int>(introTimer * 85.f);
        float y = 156.f;
        for (size_t i = 0; i < lines.size(); ++i) {
            const std::string& line = lines[i].text;
            int take = std::min(static_cast<int>(line.size()), chars);
            ui.text(line.substr(0, take), 210.f, y, 16, lines[i].color);
            chars -= static_cast<int>(line.size()) + 1;
            y += 24.f;
            if (chars <= 0) break;
        }

        Button lb = briefingLaunchBtn();
        if (static_cast<int>(introTimer * 85.f) < introChars) {
            lb.label = "SKIP BRIEFING";
            ui.tacticalButton(lb, lb.rect.contains(m), Theme::NEUTRAL_BLUE, false, 13);
        } else {
            ui.tacticalButton(lb, lb.rect.contains(m), Theme::BLOOD_RED, true, 14, ICON_PLAY);
        }
    }
};

#endif
