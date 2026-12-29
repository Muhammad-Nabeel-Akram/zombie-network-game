// ============================================================================
//  LocationPanel.h - Left Tactical Panel: Selected Location Intel & Actions
//  Shows only valid backend actions (Protect, Block connected road, Reinforce,
//  Settle Convoy) plus road conditions, defenders & incoming threats.
// ============================================================================
#ifndef LOCATION_PANEL_H
#define LOCATION_PANEL_H

#include "Buildings.h"
#include "TacticalMap.h"
#include "../backend/Game.h"
#include <algorithm>
#include <string>
#include <vector>

enum class LocActionKind {
    NONE,
    SELECT_NODE,
    PROTECT_NODE,
    BLOCK_ROAD,
    REINFORCE_ROAD,
    SETTLE_CONVOY
};

struct LocPanelClick {
    LocActionKind kind = LocActionKind::NONE;
    int a = -1;
    int b = -1;
};

class LocationPanelUI {
public:
    static constexpr float X = 10.f;
    static constexpr float Y = 64.f;
    static constexpr float W = 242.f;
    static constexpr float H = 572.f;

    struct RoadActionSlot {
        Button btn;
        LocActionKind kind = LocActionKind::NONE;
        int a = -1;
        int b = -1;
    };

    std::vector<RoadActionSlot> quickSlots;
    Button protectBtn;
    Button settleBtn;
    bool protectVisible = false;
    bool settleVisible = false;

    void draw(Ui& ui, const Game& g, int selected, bool convoyOpen, sf::Vector2f m, float time = 0.f) {
        quickSlots.clear();
        protectVisible = false;
        settleVisible = false;

        ui.glassPanel(X, Y, W, H, Theme::NEUTRAL_BLUE, Theme::PANEL_GLASS);

        const City& c = g.getCity();
        if (selected < 0 || selected >= c.size()) {
            drawOverview(ui, g, m);
            return;
        }

        const Location& L = c.loc(selected);
        int dist[MAXLOC];
        distanceFromInfection(c, dist);
        ThreatVisual tv[MAXLOC];
        TacticalMapUI::classifyThreats(c, dist, tv);
        sf::Color stCol = threatColor(tv[selected]);

        // Header + Landmark Diorama Preview Banner
        ui.text("LOCATION INTEL", X + 14.f, Y + 10.f, 10, Theme::NEUTRAL_BLUE, true);
        ui.text(L.name, X + 14.f, Y + 25.f, 17, Theme::LIGHT_GREY, true);
        std::string bType = typeName(L.type);
        if (bType.empty()) {
            BStyle bs = buildingStyle(L.name, L.type);
            if (bs == B_POWER) bType = "Power / Utility";
            else if (bs == B_AIRPORT) bType = "Airport Facility";
            else if (bs == B_HOUSES) bType = "Residential District";
            else if (bs == B_BRIDGE) bType = "River Crossing / Bridge";
            else if (bs == B_STADIUM) bType = "Civic Venue";
            else if (bs == B_INDUSTRY) bType = "Industrial / Transit";
            else bType = "District Sector";
        }
        ui.text(bType, X + 14.f, Y + 47.f, 10, L.type == HAVEN ? Theme::WARN_AMBER : Theme::MUTED_GREY, true);

        drawBuildingPreview(ui, L.name, L.type, L.state, tv[selected],
                            sf::FloatRect({X + 14.f, Y + 66.f}, {W - 28.f, 66.f}), time);

        // Status pill
        std::string statusLbl = (tv[selected] == TV_LOST) ? "LOST"
                              : (L.state == INFECTED ? "INFECTED"
                              : (L.state == PROTECTED ? "PROTECTED"
                              : (tv[selected] == TV_HIGH_RISK ? "HIGH RISK"
                              : (tv[selected] == TV_THREATENED ? "THREATENED" : "SAFE"))));
        ui.rect(X + 14.f, Y + 138.f, W - 28.f, 22.f, col(stCol.r / 4 + 12, stCol.g / 4 + 12, stCol.b / 4 + 14), stCol, 1.f);
        ui.text(statusLbl, X + W * 0.5f, Y + 142.f, 10, stCol, true, 1);

        // Core telemetry grid
        float gy = Y + 168.f;
        drawMetricRow(ui, gy, "POPULATION", std::to_string(L.population) + (L.refugees > 0 ? (" (+" + std::to_string(L.refugees) + ")") : ""), Theme::LIGHT_GREY);
        drawMetricRow(ui, gy + 26.f, "DEFENDERS", L.state == PROTECTED ? "GARRISONED (HOLDS 2)" : "NONE (UNDEFENDED)",
                      L.state == PROTECTED ? Theme::PROTECTED_CYAN : Theme::MUTED_GREY);

        int infAdj = 0, blockedAdj = 0, openAdj = 0;
        for (EdgeNode* e = c.roads(selected); e != nullptr; e = e->next) {
            if (e->blocked) blockedAdj++;
            else {
                openAdj++;
                if (c.loc(e->to).state == INFECTED) infAdj++;
            }
        }
        drawMetricRow(ui, gy + 52.f, "INCOMING THREAT",
                      L.state == INFECTED ? "OVERRUN" : (infAdj > 0 ? (std::to_string(infAdj) + " ADJACENT OUTBREAK") : (dist[selected] > 0 ? (std::to_string(dist[selected]) + " HOPS AWAY") : "ISOLATED")),
                      infAdj > 0 ? Theme::BLOOD_RED : (dist[selected] == 2 ? Theme::WARN_AMBER : Theme::SAFE_GREEN));

        int path[MAXLOC];
        int plen = g.routeToTower(selected, path);
        drawMetricRow(ui, gy + 78.f, "EVACUATION",
                      L.state == INFECTED ? "NO SIGNAL" : (plen > 0 ? (std::to_string(plen - 1) + " HOP(S) TO TOWER") : "CUT OFF (50% SCORE)"),
                      plen > 0 ? Theme::SAFE_GREEN : Theme::BLOOD_RED);

        // Special building bonus note
        float curY = gy + 112.f;
        if (L.type != NORMAL) {
            std::string bonus = (L.type == HAVEN) ? "HQ: Mission fails if Radio Tower falls."
                              : (L.type == HOSPITAL) ? "Hospital: +1 Soldier/morning when Protected."
                              : "Market: +1 Barricade/morning when Protected.";
            auto bl = ui.wrap(bonus, 10, W - 28.f);
            for (size_t i = 0; i < bl.size() && i < 2; ++i) {
                ui.text(bl[i], X + 14.f, curY, 10, Theme::WARN_AMBER);
                curY += 14.f;
            }
            curY += 4.f;
        }

        // Valid location actions
        ui.line({X + 14.f, curY}, {X + W - 14.f, curY}, 1.f, Theme::BORDER_SUBTLE);
        curY += 8.f;
        ui.text("VALID ORDERS", X + 14.f, curY, 10, Theme::WARN_AMBER, true);
        curY += 18.f;

        if (L.state == SAFE && g.getOrdersLeft() > 0 && g.getSoldiers() > 0) {
            protectBtn = makeButton(X + 14.f, curY, W - 28.f, 34.f, "DEPLOY SOLDIERS", true);
            protectVisible = true;
            ui.tacticalButton(protectBtn, protectBtn.rect.contains(m), Theme::PROTECTED_CYAN, false, 12, ICON_SOLDIER);
            curY += 40.f;
        }

        if (convoyOpen && g.hasConvoy() && g.canSettle(selected) && g.getOrdersLeft() > 0) {
            settleBtn = makeButton(X + 14.f, curY, W - 28.f, 34.f, "SETTLE CONVOY HERE", true);
            settleVisible = true;
            ui.tacticalButton(settleBtn, settleBtn.rect.contains(m), Theme::SAFE_GREEN, true, 12, ICON_PEOPLE);
            curY += 40.f;
        }

        // Connected roads & per-road quick actions
        ui.text("CONNECTED ROADS (" + std::to_string(openAdj) + " OPEN / " + std::to_string(blockedAdj) + " BLOCKED)",
                X + 14.f, curY, 9, Theme::MUTED_GREY, true);
        curY += 16.f;

        int storm = g.stormWarning() ? STORM_BONUS : 0;
        for (EdgeNode* e = c.roads(selected); e != nullptr && curY < Y + H - 40.f; e = e->next) {
            int nb = e->to;
            const Location& NL = c.loc(nb);
            bool infNb = (NL.state == INFECTED);

            ui.rect(X + 14.f, curY, W - 28.f, 36.f, col(22, 26, 35, 220),
                    infNb && !e->blocked ? Theme::BLOOD_RED : Theme::BORDER_SUBTLE, 1.f);
            std::string rName = NL.name;
            if (rName.size() > 16) rName = rName.substr(0, 15) + ".";
            ui.text(rName, X + 20.f, curY + 3.f, 11, infNb ? Theme::BLOOD_RED : Theme::LIGHT_GREY, true);

            if (e->blocked) {
                ui.text("BARRICADE " + std::to_string(e->strength) + "/2", X + 20.f, curY + 19.f, 9, Theme::WARN_AMBER, true);
                if (e->strength < 2 && g.getOrdersLeft() > 0 && g.getSoldiers() > 0) {
                    RoadActionSlot sl;
                    sl.btn = makeButton(X + W - 76.f, curY + 5.f, 56.f, 26.f, "REINF");
                    sl.kind = LocActionKind::REINFORCE_ROAD;
                    sl.a = selected; sl.b = nb;
                    quickSlots.push_back(sl);
                    ui.tacticalButton(sl.btn, sl.btn.rect.contains(m), Theme::HIGH_ORANGE, false, 10);
                }
            } else {
                int eff = std::min(95, e->spread + storm);
                ui.text("SPREAD " + std::to_string(eff) + "%", X + 20.f, curY + 19.f, 9,
                        infNb ? Theme::BLOOD_RED : Theme::MUTED_GREY, true);
                if (g.getOrdersLeft() > 0 && g.getBarricades() > 0) {
                    RoadActionSlot sl;
                    sl.btn = makeButton(X + W - 76.f, curY + 5.f, 56.f, 26.f, "BLOCK");
                    sl.kind = LocActionKind::BLOCK_ROAD;
                    sl.a = selected; sl.b = nb;
                    quickSlots.push_back(sl);
                    ui.tacticalButton(sl.btn, sl.btn.rect.contains(m), Theme::WARN_AMBER, false, 10);
                }
            }
            curY += 40.f;
        }
    }

    LocPanelClick handleClick(sf::Vector2f m) const {
        if (protectVisible && protectBtn.rect.contains(m)) return {LocActionKind::PROTECT_NODE, -1, -1};
        if (settleVisible && settleBtn.rect.contains(m))   return {LocActionKind::SETTLE_CONVOY, -1, -1};
        for (const auto& sl : quickSlots) {
            if (sl.btn.rect.contains(m)) return {sl.kind, sl.a, sl.b};
        }
        return {};
    }

private:
    void drawOverview(Ui& ui, const Game& g, sf::Vector2f m) {
        const City& c = g.getCity();
        ui.text("SECTOR OVERVIEW", X + 14.f, Y + 14.f, 11, Theme::NEUTRAL_BLUE, true);
        ui.text("Select a location on the map", X + 14.f, Y + 34.f, 13, Theme::LIGHT_GREY, true);
        ui.line({X + 14.f, Y + 60.f}, {X + W - 14.f, Y + 60.f}, 1.f, Theme::BORDER_SUBTLE);

        drawMetricRow(ui, Y + 72.f, "SAFE SECTORS", std::to_string(c.count(SAFE)), Theme::SAFE_GREEN);
        drawMetricRow(ui, Y + 98.f, "PROTECTED", std::to_string(c.count(PROTECTED)), Theme::PROTECTED_CYAN);
        drawMetricRow(ui, Y + 124.f, "INFECTED", std::to_string(c.count(INFECTED)), Theme::BLOOD_RED);
        drawMetricRow(ui, Y + 150.f, "BARRICADES UP", std::to_string(c.blockedCount()), Theme::WARN_AMBER);
        drawMetricRow(ui, Y + 176.f, "STRANDED POP", std::to_string(g.stranded()),
                      g.stranded() > 0 ? Theme::HIGH_ORANGE : Theme::SAFE_GREEN);

        ui.line({X + 14.f, Y + 212.f}, {X + W - 14.f, Y + 212.f}, 1.f, Theme::BORDER_SUBTLE);
        ui.text("PRIORITY TARGETS (CLICK TO FOCUS)", X + 14.f, Y + 224.f, 10, Theme::WARN_AMBER, true);

        RiskEntry top[MAXLOC];
        int k = g.riskReport(top, 5);
        for (int i = 0; i < k; ++i) {
            float ry = Y + 248.f + i * 56.f;
            RoadActionSlot sl;
            sl.btn = makeButton(X + 14.f, ry, W - 28.f, 48.f, "");
            sl.kind = LocActionKind::SELECT_NODE;
            sl.a = top[i].id;
            quickSlots.push_back(sl);

            bool hov = sl.btn.rect.contains(m);
            sf::Color ac = (top[i].infectedNeighbours > 0) ? Theme::BLOOD_RED : Theme::WARN_AMBER;
            ui.rect(sl.btn.rect.position.x, ry, sl.btn.rect.size.x, 48.f,
                    hov ? col(34, 40, 54) : col(22, 26, 36), hov ? ac : Theme::BORDER_SUBTLE, 1.f);
            ui.rect(sl.btn.rect.position.x, ry, 3.f, 48.f, ac);
            ui.text("#" + std::to_string(i + 1) + "  " + c.loc(top[i].id).name,
                    X + 24.f, ry + 6.f, 12, Theme::LIGHT_GREY, true);
            ui.text("Risk " + std::to_string(top[i].score) + "  |  Pop " + std::to_string(c.loc(top[i].id).population),
                    X + 24.f, ry + 26.f, 10, Theme::MUTED_GREY);
        }
    }

    static void drawMetricRow(Ui& ui, float y, const std::string& k, const std::string& v, sf::Color vc) {
        ui.rect(X + 14.f, y, W - 28.f, 22.f, col(22, 26, 35, 190));
        ui.text(k, X + 20.f, y + 4.f, 9, Theme::MUTED_GREY, true);
        ui.text(v, X + W - 20.f, y + 4.f, 10, vc, true, 2);
    }
};

#endif
