// ============================================================================
//  GameHUD.h - Top Resource/Day HUD and Bottom Tactical Command Bar
// ============================================================================
#ifndef GAME_HUD_H
#define GAME_HUD_H

#include "Draw.h"
#include "../backend/Game.h"
#include <algorithm>
#include <string>

class GameHUDUI {
public:
    static Button btnGuide() { return makeButton(484.f, 74.f, 104.f, 24.f, "FIELD GUIDE"); }
    // Top HUD utility buttons
    static Button btnHudSurvivors() { return makeButton(994.f, 12.f, 96.f, 34.f, "SURVIVORS"); }
    static Button btnHudForecast()  { return makeButton(1096.f, 12.f, 92.f, 34.f, "FORECAST"); }
    static Button btnHudMenu()      { return makeButton(1194.f, 12.f, 76.f, 34.f, "MENU"); }

    // Bottom Command Bar buttons (y = 656, h = 46)
    static Button cmdButton(int idx, float x, float w, const std::string& label, bool enabled = true) {
        (void)idx;
        return makeButton(x, 660.f, w, 44.f, label, enabled);
    }

    static Button btnBlock(const Game& g) {
        return cmdButton(0, 12.f, 134.f, "BARRICADE (" + std::to_string(g.getBarricades()) + ")",
                         g.getOrdersLeft() > 0 && g.getBarricades() > 0);
    }
    static Button btnProtect(const Game& g) {
        return cmdButton(1, 152.f, 134.f, "SOLDIERS (" + std::to_string(g.getSoldiers()) + ")",
                         g.getOrdersLeft() > 0 && g.getSoldiers() > 0);
    }
    static Button btnReinforce(const Game& g) {
        return cmdButton(2, 292.f, 114.f, "REINFORCE",
                         g.getOrdersLeft() > 0 && g.getSoldiers() > 0 && g.getCity().blockedCount() > 0);
    }
    static Button btnForecast() {
        return cmdButton(3, 412.f, 108.f, "FORECAST", true);
    }
    static Button btnDemolish(const Game& g) {
        return cmdButton(3, 412.f, 108.f, "DEMOLISH (" + std::to_string(g.getDemolitionsLeft()) + ")",
                         !g.isOver() && g.getOrdersLeft() > 0 && g.getDemolitionsLeft() > 0);
    }
    static Button btnChokes() {
        return cmdButton(4, 526.f, 96.f, "CHOKES", true);
    }
    static Button btnSurvivors() {
        return cmdButton(5, 628.f, 108.f, "SURVIVORS", true);
    }
    static Button btnOperations() { return cmdButton(5, 628.f, 108.f, "OPERATIONS", true); }
    static Button btnHint() {
        return cmdButton(6, 742.f, 94.f, "HINT (-1)", true);
    }
    static Button btnUndo() {
        return cmdButton(7, 842.f, 84.f, "UNDO", true);
    }
    static Button btnConvoy(const Game& g) {
        return cmdButton(8, 932.f, 108.f, g.hasConvoy() ? "CONVOY!" : "CONVOY", g.hasConvoy());
    }
    static Button btnEndDay(const Game& g) {
        return makeButton(1050.f, 656.f, 218.f, 48.f, "END DAY", !g.isOver());
    }

    static std::string computeThreatLabel(const Game& g, sf::Color& outCol) {
        const City& c = g.getCity();
        int inf = c.count(INFECTED);
        float ratio = static_cast<float>(inf) / std::max(1, c.size());
        if (g.stormWarning() || ratio >= 0.35f) { outCol = Theme::BLOOD_RED; return "CRITICAL"; }
        if (ratio >= 0.20f) { outCol = Theme::HIGH_ORANGE; return "HIGH"; }
        if (inf > 0) { outCol = Theme::WARN_AMBER; return "ELEVATED"; }
        outCol = Theme::SAFE_GREEN;
        return "LOW";
    }

    static void drawTopHUD(Ui& ui, const Game& g, sf::Vector2f m, bool isNightPhase, bool showForecast) {
        ui.rect(0.f, 0.f, Theme::DESIGN_W, 56.f, col(16, 19, 27, 248));
        ui.line({0.f, 56.f}, {Theme::DESIGN_W, 56.f}, 1.f, Theme::BORDER_SUBTLE);
        ui.rect(0.f, 0.f, Theme::DESIGN_W, 2.f, isNightPhase ? Theme::BLOOD_RED : Theme::MIL_GREEN);

        // Mission & Day / Phase block
        std::string title = g.level().title;
        if (title.size() > 24) title = title.substr(0, 22) + "..";
        ui.text(title, 14.f, 8.f, 14, Theme::WARN_AMBER, true);
        std::string rescueTxt = g.isEndlessMode()
            ? ("ENDLESS DAY " + std::to_string(g.getDay()))
            : ("RESCUE IN " + std::to_string(std::max(0, g.daysLeft() - 1)) + " NIGHT(S)");
        if (!g.isEndlessMode() && g.daysLeft() <= 1) rescueTxt = "RESCUE TONIGHT";
        ui.text(rescueTxt, 14.f, 29.f, 11, g.daysLeft() <= 1 ? Theme::SAFE_GREEN : Theme::MUTED_GREY, true);

        // Day / Night Phase Pill
        ui.chamferPanel(236.f, 9.f, 144.f, 38.f, 6.f, col(25, 30, 41),
                        isNightPhase ? Theme::BLOOD_RED : Theme::WARN_AMBER, 1.2f);
        ui.icon(isNightPhase ? ICON_MOON : ICON_SUN, {254.f, 28.f}, 14.f,
                isNightPhase ? Theme::BLOOD_RED : Theme::WARN_AMBER);
        std::string dayStr = g.isEndlessMode()
            ? ("DAY " + std::to_string(g.getDay()))
            : ("DAY " + std::to_string(g.getDay()) + "/" + std::to_string(g.getRescueDay()));
        ui.text(dayStr, 272.f, 11.f, 13, Theme::LIGHT_GREY, true);
        ui.text(isNightPhase ? "NIGHT PHASE" : "DAY PHASE", 272.f, 29.f, 9,
                isNightPhase ? Theme::BLOOD_RED : Theme::WARN_AMBER, true);

        // Resource Badges
        drawResourceChip(ui, 392.f, ICON_PEOPLE, "ALIVE",
                         std::to_string(g.currentScore()) + "/" + std::to_string(g.getTotalPopulation()),
                         Theme::SAFE_GREEN);
        drawResourceChip(ui, 524.f, ICON_SOLDIER, "SOLDIERS",
                         std::to_string(g.getSoldiers()), Theme::PROTECTED_CYAN);
        drawResourceChip(ui, 636.f, ICON_BARRICADE, "BARRICADES",
                         std::to_string(g.getBarricades()), Theme::WARN_AMBER);

        // Orders / Radio Supplies chip
        ui.rect(752.f, 9.f, 116.f, 38.f, col(22, 26, 36), Theme::BORDER_SUBTLE, 1.f);
        ui.text("ORDERS", 762.f, 12.f, 9, Theme::MUTED_GREY, true);
        int maxOrd = std::max(1, g.getOrdersToday());
        for (int i = 0; i < maxOrd && i < 6; ++i) {
            ui.circle({768.f + i * 16.f, 33.f}, 5.f,
                      i < g.getOrdersLeft() ? Theme::WARN_AMBER : col(46, 52, 66));
        }

        // Threat Level chip
        sf::Color thCol;
        std::string thLbl = computeThreatLabel(g, thCol);
        ui.rect(876.f, 9.f, 108.f, 38.f, col(22, 26, 36), thCol, 1.f);
        ui.text("THREAT", 886.f, 12.f, 9, Theme::MUTED_GREY, true);
        ui.text(thLbl, 886.f, 26.f, 12, thCol, true);

        // Top HUD utility buttons
        Button bs = btnHudSurvivors(), bf = btnHudForecast(), bm = btnHudMenu();
        ui.tacticalButton(bs, bs.rect.contains(m), Theme::MIL_GREEN, false, 11);
        ui.tacticalButton(bf, bf.rect.contains(m), Theme::HIGH_ORANGE, showForecast, 11);
        ui.tacticalButton(bm, bm.rect.contains(m), Theme::BLOOD_RED, false, 11);
    }

    static void drawBottomBar(Ui& ui, const Game& g, sf::Vector2f m, int mode,
                              bool showForecast, bool showChoke, const std::string& status,
                              sf::Color statusColor, float time) {
        ui.rect(0.f, 639.f, Theme::DESIGN_W, 81.f, col(15, 18, 25, 248));
        ui.line({0.f, 639.f}, {Theme::DESIGN_W, 639.f}, 1.f, Theme::BORDER_SUBTLE);

        // Status ticker strip along top of command bar
        if (!status.empty()) {
            ui.text(status, 14.f, 643.f, 10, statusColor, true);
        }

        Button b1 = btnBlock(g);     ui.tacticalButton(b1, b1.rect.contains(m), Theme::WARN_AMBER, mode == 1, 11, ICON_BARRICADE);
        Button b2 = btnProtect(g);   ui.tacticalButton(b2, b2.rect.contains(m), Theme::PROTECTED_CYAN, mode == 3, 11, ICON_SOLDIER);
        Button b3 = btnReinforce(g); ui.tacticalButton(b3, b3.rect.contains(m), Theme::HIGH_ORANGE, mode == 2, 11, ICON_SHIELD);
        Button b4 = btnDemolish(g); ui.tacticalButton(b4, b4.rect.contains(m), Theme::BLOOD_RED, mode == 4, 10, ICON_ALERT);
        Button b5 = btnChokes();     ui.tacticalButton(b5, b5.rect.contains(m), col(185, 115, 230), showChoke, 11, ICON_CHOKES);
        Button b6 = g.chapterMission() == CH_NONE ? btnSurvivors() : btnOperations();
        ui.tacticalButton(b6, b6.rect.contains(m), Theme::SAFE_GREEN, false, 11, ICON_PEOPLE);
        Button b7 = btnHint();       ui.tacticalButton(b7, b7.rect.contains(m), Theme::NEUTRAL_BLUE, false, 11, ICON_HINT);
        Button b8 = btnUndo();       ui.tacticalButton(b8, b8.rect.contains(m), Theme::MUTED_GREY, false, 11, ICON_UNDO);

        Button b9 = btnConvoy(g);
        bool cvPulse = g.hasConvoy() && (static_cast<int>(time * 3.f) % 2 == 0);
        ui.tacticalButton(b9, b9.rect.contains(m), Theme::SAFE_GREEN, cvPulse, 11, ICON_RADIO);

        Button bend = btnEndDay(g);
        ui.tacticalButton(bend, bend.rect.contains(m), Theme::BLOOD_RED, !g.isOver(), 15, ICON_MOON);
    }

private:
    static void drawResourceChip(Ui& ui, float x, IconKind ic, const std::string& lbl,
                                 const std::string& val, sf::Color c) {
        float w = (lbl == "ALIVE") ? 124.f : 106.f;
        ui.rect(x, 9.f, w, 38.f, col(22, 26, 36), Theme::BORDER_SUBTLE, 1.f);
        ui.icon(ic, {x + 17.f, 28.f}, 14.f, c);
        ui.text(lbl, x + 32.f, 11.f, 9, Theme::MUTED_GREY, true);
        ui.text(val, x + 32.f, 24.f, 13, Theme::LIGHT_GREY, true);
    }
};

#endif
