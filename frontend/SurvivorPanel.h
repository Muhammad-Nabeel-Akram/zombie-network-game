// ============================================================================
//  SurvivorPanel.h - Dedicated Survivor Management Interface
//  Displays specialist character cards with procedural portraits, role,
//  location, ability, and real backend status (Healthy / Injured / Missing / Dead).
// ============================================================================
#ifndef SURVIVOR_PANEL_H
#define SURVIVOR_PANEL_H

#include "Draw.h"
#include "../backend/Game.h"
#include <string>

enum SurvivorStatusKind { SV_HEALTHY, SV_INJURED, SV_MISSING, SV_DEAD };

class SurvivorPanelUI {
public:
    static Button closeBtn() { return makeButton(520.f, 616.f, 240.f, 44.f, "RETURN TO COMMAND"); }
    static Button focusBtn(int idx) {
        float x = 92.f + idx * 380.f;
        return makeButton(x + 24.f, 524.f, 288.f, 36.f, "FOCUS ON MAP");
    }

    static SurvivorStatusKind classifyStatus(const Game& g, const SurvivorProfile& sp,
                                             const bool reach[], const int dist[], int& siteId) {
        siteId = -1;
        const City& c = g.getCity();
        for (int i = 0; i < c.size(); ++i) {
            if (c.loc(i).name == sp.location) { siteId = i; break; }
        }
        if (!sp.alive || siteId < 0 || c.loc(siteId).state == INFECTED) return SV_DEAD;
        if (!reach[siteId]) return SV_MISSING;
        if (dist[siteId] == 1) return SV_INJURED;
        return SV_HEALTHY;
    }

    static void drawPortrait(Ui& ui, int idx, sf::Vector2f c, float r, sf::Color accent, bool dead) {
        ui.circle(c, r, col(18, 22, 31), accent, 2.f);
        sf::Color skin = dead ? col(96, 86, 88) : col(196, 166, 142);
        sf::Color coat = dead ? col(52, 46, 52) : col(46, 58, 72);
        if (idx == 0 && !dead) coat = col(210, 218, 228); // Doctor coat
        if (idx == 1 && !dead) coat = col(186, 124, 54);  // Engineer vest
        if (idx == 2 && !dead) coat = col(64, 102, 84);   // Radio operator jacket

        // Shoulders & head
        ui.poly({{c.x - r * 0.62f, c.y + r * 0.72f}, {c.x - r * 0.45f, c.y + r * 0.16f},
                 {c.x + r * 0.45f, c.y + r * 0.16f}, {c.x + r * 0.62f, c.y + r * 0.72f}}, coat);
        ui.circle({c.x, c.y - r * 0.14f}, r * 0.30f, skin);

        if (idx == 0) {
            // Medical cross on collar
            ui.icon(ICON_HOSPITAL, {c.x, c.y + r * 0.46f}, 11.f, dead ? Theme::MUTED_GREY : Theme::BLOOD_RED);
        } else if (idx == 1) {
            // Engineer hard hat
            ui.poly({{c.x - r * 0.34f, c.y - r * 0.22f}, {c.x - r * 0.24f, c.y - r * 0.50f},
                     {c.x + r * 0.24f, c.y - r * 0.50f}, {c.x + r * 0.34f, c.y - r * 0.22f}},
                    dead ? col(90, 80, 60) : Theme::WARN_AMBER);
        } else {
            // Radio headset arc & mic
            ui.circle({c.x - r * 0.30f, c.y - r * 0.14f}, 5.f, dead ? Theme::MUTED_GREY : Theme::PROTECTED_CYAN);
            ui.line({c.x - r * 0.28f, c.y - r * 0.08f}, {c.x - r * 0.04f, c.y + r * 0.06f}, 2.f, Theme::LIGHT_GREY);
        }

        if (dead) {
            ui.line({c.x - r * 0.55f, c.y - r * 0.55f}, {c.x + r * 0.55f, c.y + r * 0.55f}, 3.f, Theme::BLOOD_RED);
            ui.line({c.x + r * 0.55f, c.y - r * 0.55f}, {c.x - r * 0.55f, c.y + r * 0.55f}, 3.f, Theme::BLOOD_RED);
        }
    }

    static void draw(Ui& ui, const Game& g, sf::Vector2f m) {
        ui.rect(0.f, 0.f, Theme::DESIGN_W, Theme::DESIGN_H, col(10, 12, 17, 218));
        ui.glassPanel(60.f, 44.f, 1160.f, 632.f, Theme::SAFE_GREEN, col(18, 22, 30, 245));

        ui.text("PERSONNEL ROSTER", 92.f, 64.f, 11, Theme::SAFE_GREEN, true);
        ui.text("SURVIVOR MANAGEMENT", 92.f, 82.f, 26, Theme::LIGHT_GREY, true);
        ui.text("Named specialists grant passive city-wide bonuses while their sector holds.", 92.f, 116.f, 13, Theme::MUTED_GREY);
        ui.line({92.f, 144.f}, {1188.f, 144.f}, 1.f, Theme::BORDER_SUBTLE);

        const City& c = g.getCity();
        bool reach[MAXLOC];
        int dist[MAXLOC];
        reachFromHaven(c, reach);
        distanceFromInfection(c, dist);

        int n = g.getSurvivorCount();
        if (n == 0) {
            ui.text("No named specialist survivors are stationed in this custom sector.", 640.f, 340.f, 18, Theme::MUTED_GREY, false, 1);
        }

        const char* bioNotes[3] = {
            "Coordinates triage screening at the gates. When active, refugees have a 50% chance to be screened before settling.",
            "Organizes salvage crews across district workshops. Supplies +1 bonus barricade every morning.",
            "Maintains encrypted repeater relays across the city. Grants +1 extra command order every morning."
        };

        for (int i = 0; i < n && i < 3; ++i) {
            SurvivorProfile sp = g.getSurvivor(i);
            int siteId = -1;
            SurvivorStatusKind sk = classifyStatus(g, sp, reach, dist, siteId);

            std::string stLabel = "HEALTHY";
            sf::Color stCol = Theme::SAFE_GREEN;
            if (sk == SV_INJURED) { stLabel = "THREATENED / INJURED"; stCol = Theme::HIGH_ORANGE; }
            else if (sk == SV_MISSING) { stLabel = "CUT OFF / MISSING"; stCol = Theme::WARN_AMBER; }
            else if (sk == SV_DEAD) { stLabel = "DEAD / LOST"; stCol = Theme::BLOOD_RED; }

            float x = 92.f + i * 380.f;
            float y = 166.f;
            sf::Color cardBg = (sk == SV_DEAD) ? col(26, 17, 20, 235) : col(22, 27, 37, 235);
            ui.chamferPanel(x, y, 336.f, 412.f, 10.f, cardBg, stCol, 1.4f);
            ui.rect(x, y, 336.f, 4.f, stCol);

            drawPortrait(ui, i, {x + 62.f, y + 66.f}, 38.f, stCol, sk == SV_DEAD);

            ui.text(sp.role, x + 114.f, y + 28.f, 10, stCol, true);
            ui.text(sp.name, x + 114.f, y + 46.f, 18, Theme::LIGHT_GREY, true);
            ui.rect(x + 114.f, y + 76.f, 202.f, 22.f, col(stCol.r / 4 + 12, stCol.g / 4 + 12, stCol.b / 4 + 14), stCol, 1.f);
            ui.text(stLabel, x + 215.f, y + 80.f, 10, stCol, true, 1);

            ui.line({x + 24.f, y + 120.f}, {x + 312.f, y + 120.f}, 1.f, Theme::BORDER_SUBTLE);
            ui.text("ASSIGNED LOCATION", x + 24.f, y + 132.f, 9, Theme::MUTED_GREY, true);
            ui.text(sp.location, x + 24.f, y + 148.f, 15, Theme::LIGHT_GREY, true);

            ui.text("SPECIALIST ABILITY", x + 24.f, y + 184.f, 9, Theme::WARN_AMBER, true);
            auto abLines = ui.wrap(sp.ability, 12, 288.f);
            for (size_t li = 0; li < abLines.size() && li < 3; ++li) {
                ui.text(abLines[li], x + 24.f, y + 202.f + li * 18.f, 12,
                        sk == SV_DEAD ? Theme::MUTED_GREY : Theme::LIGHT_GREY);
            }

            ui.text("DOSSIER", x + 24.f, y + 266.f, 9, Theme::MUTED_GREY, true);
            int bioIdx = (sp.role == "Doctor") ? 0 : (sp.role == "Engineer" ? 1 : 2);
            auto bioLines = ui.wrap(bioNotes[bioIdx], 11, 288.f);
            for (size_t li = 0; li < bioLines.size() && li < 4; ++li) {
                ui.text(bioLines[li], x + 24.f, y + 284.f + li * 16.f, 11, Theme::MUTED_GREY);
            }

            Button fb = focusBtn(i);
            fb.enabled = (siteId >= 0);
            ui.tacticalButton(fb, fb.rect.contains(m), Theme::NEUTRAL_BLUE, false, 12, ICON_CAMPAIGN);
        }

        Button cb = closeBtn();
        ui.tacticalButton(cb, cb.rect.contains(m), Theme::BLOOD_RED, false, 13);
    }

    // Returns -1 to close, 0..2 to focus survivor's location, -99 for nothing
    static int handleClick(const Game& g, sf::Vector2f m) {
        if (closeBtn().rect.contains(m)) return -1;
        for (int i = 0; i < g.getSurvivorCount() && i < 3; ++i) {
            if (focusBtn(i).rect.contains(m)) return i;
        }
        return -99;
    }
};

#endif
