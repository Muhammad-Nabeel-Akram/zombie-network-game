// ============================================================================
//  ThreatPanel.h - Right Panel: Danger Forecast, Survivors & Radio Log
//  Uses real backend RiskHeap, BFS distances, Choke points & MessageQueue.
// ============================================================================
#ifndef THREAT_PANEL_H
#define THREAT_PANEL_H

#include "Draw.h"
#include "../backend/Game.h"
#include <algorithm>
#include <string>
#include <vector>

struct RadioLogRow {
    std::string text;
    sf::Color color;
};

class ThreatPanelUI {
public:
    static constexpr float X = 1002.f;
    static constexpr float Y = 64.f;
    static constexpr float W = 268.f;
    static constexpr float H = 572.f;

    static Button survivorScreenBtn() { return makeButton(X + 12.f, Y + 324.f, W - 24.f, 28.f, "MANAGE SURVIVORS"); }
    static sf::FloatRect radioRect()  { return sf::FloatRect({X, Y + 362.f}, {W, H - 362.f}); }

    static void draw(Ui& ui, const Game& g, sf::Vector2f m,
                     const std::vector<RadioLogRow>& logRows, int logScroll, bool hasPending) {
        const City& c = g.getCity();

        // 1. Danger Forecast & Threat Intel Box (Top half)
        ui.glassPanel(X, Y, W, 224.f, Theme::BLOOD_RED, Theme::PANEL_GLASS);
        ui.text("TACTICAL INTEL", X + 12.f, Y + 10.f, 11, Theme::BLOOD_RED, true);
        ui.text("TONIGHT'S FORECAST", X + W - 12.f, Y + 11.f, 9, Theme::WARN_AMBER, true, 2);

        if (g.stormWarning()) {
            ui.rect(X + 12.f, Y + 32.f, W - 24.f, 20.f, col(78, 36, 20), Theme::HIGH_ORANGE, 1.f);
            ui.text("STORM WARNING: +20% SPREAD & BREAK", X + W * 0.5f, Y + 36.f, 9, Theme::WARN_AMBER, true, 1);
        } else {
            int savePct = static_cast<int>(100.f * g.currentScore() / std::max(1, g.getTotalPopulation()));
            ui.text("POPULATION SAVED: " + std::to_string(savePct) + "%", X + 12.f, Y + 33.f, 10, Theme::SAFE_GREEN, true);
            ui.progressBar(X + 12.f, Y + 48.f, W - 24.f, 6.f, savePct / 100.f, Theme::SAFE_GREEN);
        }

        // Vulnerable locations + infection probability from backend RiskHeap & edges
        RiskEntry top[MAXLOC];
        int k = g.riskReport(top, 3);
        int storm = g.stormWarning() ? STORM_BONUS : 0;
        ui.text("VULNERABLE LOCATIONS", X + 12.f, Y + 64.f, 9, Theme::MUTED_GREY, true);
        if (k == 0) {
            ui.text("No safe locations reachable by outbreak.", X + 12.f, Y + 86.f, 11, Theme::SAFE_GREEN);
        }
        for (int i = 0; i < k; ++i) {
            float ry = Y + 82.f + i * 38.f;
            int id = top[i].id;
            int maxProb = 0;
            for (EdgeNode* e = c.roads(id); e != nullptr; e = e->next) {
                if (!e->blocked && c.loc(e->to).state == INFECTED) {
                    maxProb = std::max(maxProb, std::min(95, e->spread + storm));
                }
            }
            sf::Color rc = (maxProb > 0) ? Theme::BLOOD_RED : Theme::WARN_AMBER;
            ui.rect(X + 12.f, ry, W - 24.f, 32.f, col(23, 27, 37), col(44, 52, 68), 1.f);
            ui.rect(X + 12.f, ry, 3.f, 32.f, rc);
            ui.text(c.loc(id).name, X + 20.f, ry + 3.f, 11, Theme::LIGHT_GREY, true);
            std::string sub = (maxProb > 0)
                ? ("Direct attack prob: " + std::to_string(maxProb) + "%")
                : (std::to_string(top[i].hops) + " hop(s) | Risk " + std::to_string(top[i].score));
            ui.text(sub, X + 20.f, ry + 18.f, 9, rc, true);
        }

        int ca[MAX_ROADS], cb[MAX_ROADS];
        int nc = g.chokes(ca, cb);
        ui.text("CHOKE ROADS: " + std::to_string(nc) + "   |   STRANDED: " + std::to_string(g.stranded()),
                X + 12.f, Y + 202.f, 10, nc > 0 ? Theme::PROTECTED_CYAN : Theme::MUTED_GREY, true);

        // 2. Specialist Survivors Summary Strip
        ui.glassPanel(X, Y + 232.f, W, 126.f, Theme::SAFE_GREEN, Theme::PANEL_GLASS);
        ui.text("SPECIALIST SURVIVORS", X + 12.f, Y + 242.f, 10, Theme::SAFE_GREEN, true);
        for (int i = 0; i < g.getSurvivorCount() && i < 3; ++i) {
            SurvivorProfile sp = g.getSurvivor(i);
            float sy = Y + 262.f + i * 20.f;
            sf::Color sc = sp.alive ? Theme::SAFE_GREEN : Theme::BLOOD_RED;
            ui.circle({X + 18.f, sy + 7.f}, 4.f, sc);
            ui.text(sp.name, X + 28.f, sy, 11, sp.alive ? Theme::LIGHT_GREY : Theme::MUTED_GREY, true);
            ui.text(sp.alive ? sp.role : "LOST", X + W - 12.f, sy + 1.f, 9, sc, true, 2);
        }
        Button sb = survivorScreenBtn();
        ui.tacticalButton(sb, sb.rect.contains(m), Theme::MIL_GREEN, false, 10, ICON_PEOPLE);

        // 3. Tactical Radio & Transmission Log
        ui.glassPanel(X, Y + 366.f, W, 206.f, Theme::WARN_AMBER, Theme::PANEL_GLASS);
        ui.text("RADIO TRANSMISSIONS", X + 12.f, Y + 376.f, 10, Theme::WARN_AMBER, true);
        if (hasPending) {
            ui.text("SPACE / CLICK", X + W - 12.f, Y + 376.f, 9, Theme::SAFE_GREEN, true, 2);
        }
        ui.line({X + 12.f, Y + 394.f}, {X + W - 12.f, Y + 394.f}, 1.f, Theme::BORDER_SUBTLE);

        const int rowH = 16;
        int visible = 164 / rowH;
        int total = static_cast<int>(logRows.size());
        int maxScroll = std::max(0, total - visible);
        int clampedScroll = std::min(logScroll, maxScroll);
        int end = total - clampedScroll;
        int start = std::max(0, end - visible);
        float ly = Y + 400.f;
        for (int i = start; i < end; ++i) {
            ui.text(logRows[i].text, X + 12.f, ly, 12, logRows[i].color);
            ly += rowH;
        }
        if (logRows.empty() && !hasPending) {
            ui.text("Monitoring emergency bands...", X + 12.f, Y + 408.f, 12, Theme::MUTED_GREY);
        }
    }
};

#endif
