// ============================================================================
//  MapEditorScreen.h - Visual Interactive Tactical Map Editor
//  Supports: Add location (click canvas or command), Select location,
//  Connect roads, Remove roads, Delete location, Edit population,
//  Change building type, Toggle initial outbreak, Change difficulty,
//  Save custom city (custom_city.txt), Play custom scenario.
// ============================================================================
#ifndef MAP_EDITOR_SCREEN_H
#define MAP_EDITOR_SCREEN_H

#include "Backdrop.h"
#include "Buildings.h"
#include "Draw.h"
#include "../backend/City.h"
#include "../backend/Levels.h"
#include <algorithm>
#include <cmath>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

enum EditorTool {
    ED_SELECT = 0,
    ED_ADD_LOC,
    ED_CONNECT_ROAD,
    ED_REMOVE_ROAD
};

class MapEditorUI {
public:
    static constexpr float CX = 24.f;
    static constexpr float CY = 92.f;
    static constexpr float CW = 740.f;
    static constexpr float CH = 508.f;

    EditorTool tool = ED_SELECT;
    int selected = -1;
    int roadStart = -1;
    int difficulty = 1;
    int serial = 1;
    std::string input;
    std::string status = "Select a tool on the right or click canvas to build your network.";
    std::vector<sf::Vector2f> customPos; // visual canvas positions for placed nodes

    void reset(City& city) {
        city = City();
        customPos.clear();
        tool = ED_ADD_LOC;
        selected = -1;
        roadStart = -1;
        difficulty = 1;
        serial = 1;
        input.clear();
        status = "ADD LOCATION active: click anywhere on the canvas to place a location.";
    }

    sf::Vector2f nodePos(const City& c, int i) const {
        if (i >= 0 && i < static_cast<int>(customPos.size())) return customPos[i];
        float angle = 2.f * PI_F * i / std::max(1, c.size());
        return {CX + CW * 0.5f + std::cos(angle) * 230.f, CY + CH * 0.5f + std::sin(angle) * 180.f};
    }

    // Tool palette & inspector buttons (Right panel x: 780..1256)
    static Button toolBtn(int i) { return makeButton(796.f + (i % 2) * 224.f, 112.f + (i / 2) * 44.f, 214.f, 36.f, ""); }
    static Button popMinusBtn()  { return makeButton(796.f, 336.f, 102.f, 34.f, "-100 POP"); }
    static Button popPlusBtn()   { return makeButton(908.f, 336.f, 102.f, 34.f, "+100 POP"); }
    static Button popBigBtn()    { return makeButton(1020.f, 336.f, 102.f, 34.f, "+500 POP"); }
    static Button delNodeBtn()   { return makeButton(1132.f, 336.f, 108.f, 34.f, "DELETE"); }

    static Button typeBtn(int i) { return makeButton(796.f + i * 112.f, 398.f, 106.f, 34.f, ""); }
    static Button outbreakBtn()  { return makeButton(796.f, 444.f, 214.f, 36.f, "TOGGLE OUTBREAK"); }
    static Button diffBtn()      { return makeButton(1020.f, 444.f, 220.f, 36.f, ""); }

    static Button clearBtn()     { return makeButton(796.f, 500.f, 140.f, 38.f, "CLEAR ALL"); }
    static Button saveBtn()      { return makeButton(946.f, 500.f, 144.f, 38.f, "SAVE CITY"); }
    static Button playBtn()      { return makeButton(1100.f, 500.f, 140.f, 38.f, "PLAY MAP"); }
    static Button backBtn()      { return makeButton(24.f, 658.f, 200.f, 44.f, "BACK TO MENU"); }
    static Button savePlayBtn()  { return makeButton(1036.f, 658.f, 220.f, 44.f, "SAVE & PLAY"); }

    void syncPositions(const City& c) {
        while (static_cast<int>(customPos.size()) < c.size()) {
            int i = static_cast<int>(customPos.size());
            float angle = 2.f * PI_F * i / std::max(1, c.size() + 2);
            customPos.push_back({CX + CW * 0.5f + std::cos(angle) * 200.f, CY + CH * 0.5f + std::sin(angle) * 165.f});
        }
        if (static_cast<int>(customPos.size()) > c.size()) {
            customPos.resize(c.size());
        }
    }

    bool saveCity(const City& city) {
        if (city.size() < 2) {
            status = "Add at least two locations before saving.";
            return false;
        }
        std::ofstream out("custom_city.txt");
        if (!out) {
            status = "Could not write custom_city.txt.";
            return false;
        }
        out << city.size() << '\n';
        for (int i = 0; i < city.size(); ++i)
            out << city.loc(i).name << "|" << city.loc(i).population << '\n';
        out << city.roadCount() << '\n';
        for (int i = 0; i < city.size(); ++i)
            for (EdgeNode* e = city.roads(i); e; e = e->next)
                if (e->to > i) out << i + 1 << " " << e->to + 1 << '\n';
        status = "Saved custom_city.txt (" + std::to_string(city.size()) + " locations, " + std::to_string(city.roadCount()) + " roads).";
        return true;
    }

    void draw(Ui& ui, const City& city, sf::Vector2f m, float time, bool animate) {
        syncPositions(city);
        Backdrop::drawRuinedCity(ui, time, animate, 0.94f);

        // Top Header
        ui.rect(0.f, 0.f, Theme::DESIGN_W, 76.f, col(15, 18, 25, 240));
        ui.line({0.f, 76.f}, {Theme::DESIGN_W, 76.f}, 1.f, Theme::BORDER_SUBTLE);
        ui.rect(0.f, 0.f, Theme::DESIGN_W, 3.f, Theme::PROTECTED_CYAN);
        ui.text("TACTICAL MAP EDITOR", 24.f, 16.f, 26, Theme::LIGHT_GREY, true);
        ui.text("Click canvas to place locations, wire roads, configure buildings & outbreaks.", 26.f, 48.f, 12, Theme::MUTED_GREY);
        ui.text("NODES: " + std::to_string(city.size()) + "/" + std::to_string(MAXLOC - 1) +
                "   |   ROADS: " + std::to_string(city.roadCount()), 1254.f, 30.f, 13, Theme::PROTECTED_CYAN, true, 2);

        // Left Interactive Network Canvas
        ui.glassPanel(CX, CY, CW, CH, Theme::PROTECTED_CYAN, col(17, 21, 29, 236));
        for (float gx = CX + 40.f; gx < CX + CW; gx += 60.f)
            ui.line({gx, CY}, {gx, CY + CH}, 1.f, col(255, 255, 255, 7));
        for (float gy = CY + 40.f; gy < CY + CH; gy += 60.f)
            ui.line({CX, gy}, {CX + CW, gy}, 1.f, col(255, 255, 255, 7));

        if (city.size() == 0) {
            ui.text("Canvas empty. Click anywhere here to place Location #1.", CX + CW * 0.5f, CY + CH * 0.5f - 10.f, 15, Theme::MUTED_GREY, false, 1);
        }

        // Draw roads
        for (int i = 0; i < city.size(); ++i) {
            for (EdgeNode* e = city.roads(i); e; e = e->next) {
                if (e->to < i) continue;
                sf::Vector2f pa = nodePos(city, i), pb = nodePos(city, e->to);
                ui.line(pa, pb, 4.f, col(82, 98, 122));
            }
        }
        if ((tool == ED_CONNECT_ROAD || tool == ED_REMOVE_ROAD) && roadStart >= 0 && city.valid(roadStart)) {
            if (sf::FloatRect({CX, CY}, {CW, CH}).contains(m)) {
                ui.dashedLine(nodePos(city, roadStart), m, 2.5f,
                              tool == ED_CONNECT_ROAD ? Theme::SAFE_GREEN : Theme::BLOOD_RED, 8.f, 5.f);
            }
        }

        // Draw nodes
        for (int i = 0; i < city.size(); ++i) {
            sf::Vector2f p = nodePos(city, i);
            const Location& L = city.loc(i);
            ThreatVisual tv = (L.state == INFECTED) ? TV_INFECTED : TV_SAFE;
            drawTacticalNode(ui, L.name, L.type, L.state, tv, L.population, i, p, 17.f, time,
                             i == selected || i == roadStart, std::hypot(m.x - p.x, m.y - p.y) <= 22.f, false);
            ui.text(std::to_string(i + 1) + ". " + L.name + " (" + std::to_string(L.population) + ")",
                    p.x, p.y + 22.f, 11, Theme::LIGHT_GREY, true, 1);
        }

        // Right Control Panel
        ui.glassPanel(780.f, CY, 476.f, CH, Theme::WARN_AMBER, col(18, 22, 30, 238));
        ui.text("EDITOR TOOLS", 796.f, 102.f, 10, Theme::WARN_AMBER, true);

        const char* tLabels[4] = {"SELECT / EDIT", "ADD LOCATION", "CONNECT ROAD", "REMOVE ROAD"};
        const IconKind tIcons[4] = {ICON_CAMPAIGN, ICON_PEOPLE, ICON_EDITOR, ICON_EXIT};
        const sf::Color tCols[4] = {Theme::NEUTRAL_BLUE, Theme::SAFE_GREEN, Theme::PROTECTED_CYAN, Theme::BLOOD_RED};
        for (int i = 0; i < 4; ++i) {
            Button tb = toolBtn(i); tb.label = tLabels[i];
            ui.tacticalButton(tb, tb.rect.contains(m), tCols[i], tool == i, 11, tIcons[i]);
        }

        ui.line({796.f, 206.f}, {1240.f, 206.f}, 1.f, Theme::BORDER_SUBTLE);
        ui.text("SELECTED LOCATION PROPERTIES", 796.f, 218.f, 10, Theme::NEUTRAL_BLUE, true);

        bool hasSel = (selected >= 0 && city.valid(selected));
        if (hasSel) {
            const Location& SL = city.loc(selected);
            ui.rect(796.f, 240.f, 444.f, 84.f, col(24, 28, 38), Theme::BORDER_SUBTLE, 1.f);
            ui.text("#" + std::to_string(selected + 1) + "  " + SL.name, 810.f, 248.f, 17, Theme::LIGHT_GREY, true);
            std::string tname = typeName(SL.type).empty() ? "Standard Sector" : typeName(SL.type);
            ui.text("Type: " + tname + "   |   Pop: " + std::to_string(SL.population), 810.f, 274.f, 12, Theme::MUTED_GREY);
            ui.text(SL.state == INFECTED ? "INITIAL OUTBREAK ORIGIN" : "SAFE AT START",
                    810.f, 296.f, 11, SL.state == INFECTED ? Theme::BLOOD_RED : Theme::SAFE_GREEN, true);
        } else {
            ui.rect(796.f, 240.f, 444.f, 84.f, col(22, 25, 34), Theme::BORDER_SUBTLE, 1.f);
            ui.text("No location selected. Click a node on the canvas.", 810.f, 272.f, 12, Theme::MUTED_GREY);
        }

        Button pm = popMinusBtn(); pm.enabled = hasSel;
        Button pp = popPlusBtn();  pp.enabled = hasSel;
        Button pb = popBigBtn();   pb.enabled = hasSel;
        Button dn = delNodeBtn();  dn.enabled = hasSel;
        ui.tacticalButton(pm, pm.rect.contains(m), Theme::HIGH_ORANGE, false, 11);
        ui.tacticalButton(pp, pp.rect.contains(m), Theme::SAFE_GREEN, false, 11);
        ui.tacticalButton(pb, pb.rect.contains(m), Theme::SAFE_GREEN, false, 11);
        ui.tacticalButton(dn, dn.rect.contains(m), Theme::BLOOD_RED, false, 11);

        ui.text("BUILDING TYPE", 796.f, 380.f, 10, Theme::MUTED_GREY, true);
        const char* typeLbls[4] = {"NORMAL", "HOSPITAL", "MARKET", "TOWER"};
        const LocType types[4] = {NORMAL, HOSPITAL, MARKET, HAVEN};
        for (int i = 0; i < 4; ++i) {
            Button b = typeBtn(i); b.label = typeLbls[i]; b.enabled = hasSel;
            bool act = hasSel && city.loc(selected).type == types[i];
            ui.tacticalButton(b, b.rect.contains(m), i == 3 ? Theme::WARN_AMBER : Theme::PROTECTED_CYAN, act, 10);
        }

        Button ob = outbreakBtn(); ob.enabled = hasSel && city.loc(selected).type != HAVEN;
        bool isInf = hasSel && city.loc(selected).state == INFECTED;
        ui.tacticalButton(ob, ob.rect.contains(m), Theme::BLOOD_RED, isInf, 11, ICON_BIOHAZARD);

        Button db = diffBtn(); db.label = "DIFFICULTY: " + difficultyName(difficulty);
        ui.tacticalButton(db, db.rect.contains(m), Theme::WARN_AMBER, false, 11);

        ui.line({796.f, 488.f}, {1240.f, 488.f}, 1.f, Theme::BORDER_SUBTLE);
        ui.tacticalButton(clearBtn(), clearBtn().rect.contains(m), Theme::MUTED_GREY, false, 11);
        ui.tacticalButton(saveBtn(), saveBtn().rect.contains(m), Theme::SAFE_GREEN, false, 11);
        ui.tacticalButton(playBtn(), playBtn().rect.contains(m), Theme::BLOOD_RED, true, 11, ICON_PLAY);

        // Status line
        auto stLines = ui.wrap(status, 11, 444.f);
        for (size_t i = 0; i < stLines.size() && i < 2; ++i)
            ui.text(stLines[i], 796.f, 550.f + i * 16.f, 11, Theme::WARN_AMBER, true);

        // Bottom optional command bar + Back / Save & Play
        ui.rect(24.f, 612.f, 1232.f, 34.f, col(16, 19, 27, 235), Theme::BORDER_SUBTLE, 1.f);
        std::string shown = "CMD (optional)> " + input + ((static_cast<int>(time * 2.f) % 2 == 0) ? "|" : "");
        ui.text(shown, 36.f, 619.f, 14, Theme::LIGHT_GREY);

        ui.tacticalButton(backBtn(), backBtn().rect.contains(m), Theme::NEUTRAL_BLUE, false, 13);
        ui.tacticalButton(savePlayBtn(), savePlayBtn().rect.contains(m), Theme::SAFE_GREEN, true, 13, ICON_PLAY);
    }

    // Returns: 0 = stayed in editor, 1 = back to menu, 2 = launch custom play
    int handleClick(sf::Vector2f m, City& city) {
        syncPositions(city);
        if (backBtn().rect.contains(m)) return 1;
        if (playBtn().rect.contains(m) || savePlayBtn().rect.contains(m)) {
            if (!saveCity(city)) return 0;
            if (city.size() < 2 || city.roadCount() == 0) {
                status = "Add 2+ locations and at least 1 road before launching.";
                return 0;
            }
            return 2;
        }
        if (saveBtn().rect.contains(m)) { saveCity(city); return 0; }
        if (clearBtn().rect.contains(m)) { reset(city); return 0; }

        for (int i = 0; i < 4; ++i) {
            if (toolBtn(i).rect.contains(m)) {
                tool = static_cast<EditorTool>(i);
                roadStart = -1;
                if (tool == ED_ADD_LOC) status = "Click anywhere on the map canvas to add a location.";
                else if (tool == ED_CONNECT_ROAD) status = "Click location A, then click location B to connect a road.";
                else if (tool == ED_REMOVE_ROAD) status = "Click location A, then click location B to remove their road.";
                else status = "Click any location to inspect and edit its properties.";
                return 0;
            }
        }

        if (diffBtn().rect.contains(m)) {
            difficulty = (difficulty + 1) % DIFF_COUNT;
            status = "Scenario difficulty set to " + difficultyName(difficulty) + ".";
            return 0;
        }

        if (selected >= 0 && city.valid(selected)) {
            if (popMinusBtn().rect.contains(m)) {
                city.loc(selected).population = std::max(100, city.loc(selected).population - 100);
                status = "Population set to " + std::to_string(city.loc(selected).population) + ".";
                return 0;
            }
            if (popPlusBtn().rect.contains(m)) {
                city.loc(selected).population += 100;
                status = "Population set to " + std::to_string(city.loc(selected).population) + ".";
                return 0;
            }
            if (popBigBtn().rect.contains(m)) {
                city.loc(selected).population += 500;
                status = "Population set to " + std::to_string(city.loc(selected).population) + ".";
                return 0;
            }
            if (delNodeBtn().rect.contains(m)) {
                std::string nm = city.loc(selected).name;
                int oldIdx = selected;
                if (city.removeLocation(selected)) {
                    if (oldIdx < static_cast<int>(customPos.size())) customPos.erase(customPos.begin() + oldIdx);
                    selected = -1; roadStart = -1;
                    status = "Deleted " + nm + " and connected roads.";
                }
                return 0;
            }
            const LocType types[4] = {NORMAL, HOSPITAL, MARKET, HAVEN};
            for (int i = 0; i < 4; ++i) {
                if (typeBtn(i).rect.contains(m)) {
                    if (!city.setLocationType(selected, types[i])) {
                        status = "Only one Radio Tower is allowed per city.";
                    } else {
                        if (types[i] == HAVEN) city.loc(selected).state = SAFE;
                        status = city.loc(selected).name + " type updated.";
                    }
                    return 0;
                }
            }
            if (outbreakBtn().rect.contains(m) && city.loc(selected).type != HAVEN) {
                city.loc(selected).state = (city.loc(selected).state == INFECTED) ? SAFE : INFECTED;
                status = city.loc(selected).name + (city.loc(selected).state == INFECTED ? " set as Outbreak origin." : " cleared to SAFE.");
                return 0;
            }
        }

        // Canvas click
        if (sf::FloatRect({CX, CY}, {CW, CH}).contains(m)) {
            int hitNode = -1;
            for (int i = 0; i < city.size(); ++i) {
                sf::Vector2f p = nodePos(city, i);
                if (std::hypot(m.x - p.x, m.y - p.y) <= 22.f) { hitNode = i; break; }
            }
            if (tool == ED_ADD_LOC && hitNode < 0) {
                static const char* sectorNames[] = {
                    "Sector", "Hospital", "Market", "Suburb", "Airport",
                    "Station", "Power Plant", "Harbor", "School", "Bridge"
                };
                std::string name = std::string(sectorNames[(serial - 1) % 10]) + " " + std::to_string(serial);
                int pop = 600 + ((serial * 200) % 1400);
                int id = city.addLocation(name, pop, NORMAL,
                                          static_cast<int>((m.y - CY) / 80.f),
                                          static_cast<int>((m.x - CX) / 100.f));
                if (id >= 0) {
                    if (id < static_cast<int>(customPos.size())) customPos[id] = m;
                    else customPos.push_back(m);
                    selected = id;
                    serial++;
                    status = "Added " + name + " (" + std::to_string(pop) + " pop).";
                } else {
                    status = "City limit reached (" + std::to_string(MAXLOC - 1) + " locations).";
                }
                return 0;
            }
            if (hitNode >= 0) {
                if (tool == ED_CONNECT_ROAD) {
                    if (roadStart < 0 || roadStart == hitNode) {
                        roadStart = hitNode; selected = hitNode;
                        status = "Road start: " + city.loc(hitNode).name + ". Click destination node.";
                    } else {
                        if (city.addRoad(roadStart, hitNode)) status = "Connected " + city.loc(roadStart).name + " <-> " + city.loc(hitNode).name + ".";
                        else status = "Road already exists.";
                        roadStart = -1; selected = hitNode;
                    }
                } else if (tool == ED_REMOVE_ROAD) {
                    if (roadStart < 0 || roadStart == hitNode) {
                        roadStart = hitNode; selected = hitNode;
                        status = "Remove road from " + city.loc(hitNode).name + ". Click connected node.";
                    } else {
                        if (city.removeRoad(roadStart, hitNode)) status = "Removed road.";
                        else status = "No direct road between those two locations.";
                        roadStart = -1; selected = hitNode;
                    }
                } else {
                    selected = hitNode;
                    status = "Selected " + city.loc(hitNode).name + ".";
                }
            }
        }
        return 0;
    }
};

#endif
