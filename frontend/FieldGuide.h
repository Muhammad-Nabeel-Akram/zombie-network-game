#ifndef FIELD_GUIDE_H
#define FIELD_GUIDE_H

#include "Draw.h"
#include "Backdrop.h"
#include <array>

class FieldGuideUI {
    struct Entry { const char* title; const char* detail; };
    struct Page { const char* tab; const char* title; std::array<Entry, 4> entries; };
    static const std::array<Page, 5>& pages() {
        static const std::array<Page, 5> data = {{
            {"BASICS", "How a day works", {{
                {"Your goal", "Keep the Radio Tower safe until extraction. If it becomes infected, the mission ends. Each location has a population worth protecting."},
                {"Daily orders and yellow dots", "Easy and Moderate: 2 orders. Hard: 2, or 3 with the bonus. Extreme: 3, or 4 with the bonus. For the bonus, keep the Hospital protected and connected to the Radio Tower at dawn, with the Radio Operator alive. Each yellow dot is one remaining order."},
                {"End the day", "Infection spreads one road per night, based on each road's chance. Storms increase risk. Barricades near infection can break."},
                {"Read the map", "Select a location to inspect it. Hover over a road for its spread chance. Forecast highlights threats and Chokes shows important connections."}
            }}},
            {"LOCATIONS", "What locations do", {{
                {"Radio Tower", "Your command base. It must survive. People connected to it by open, safe roads count fully toward your score."},
                {"Hospital", "Garrison the Hospital with soldiers to train one extra soldier each morning. In Power Failure, it also needs the daily power allocation."},
                {"Market", "A garrisoned Market produces one extra barricade each morning. In Power Failure, it also needs the daily power allocation."},
                {"Other locations", "Population matters even without a special bonus. SAFE locations can fall after one successful attack. PROTECTED locations hold against two attackers and fall to three in one night."}
            }}},
            {"SURVIVORS", "Meet your specialists", {{
                {"Doctor  |  Dr. Amina Shah", "While alive, the Doctor helps screen incoming convoys. An infected convoy has a 50% chance of being caught when the Doctor, a protected Hospital, or a medical team is available."},
                {"Engineer  |  Faraz Malik", "While alive, Faraz supplies one extra barricade each morning. Saving him in Hospital Hill can strengthen your first barricade in later campaign missions."},
                {"Radio Operator  |  Hassan Qureshi", "On Hard and Extreme, keep the Hospital protected and connected to the Radio Tower. If Hassan is alive, this grants one extra order at the next morning's supply phase. Maintain the link for later bonuses."},
                {"Check their status", "Open Survivors to see each specialist's location and status. A lost specialist stops providing their bonus. Cut-off and threatened locations are flagged in the roster."}
            }}},
            {"ORDERS", "Actions and consequences", {{
                {"Barricade and reinforce", "A barricade costs one order and one barricade. Reinforce a weak barricade for one order and one soldier. Roads can still break under infection pressure."},
                {"Protect a location", "Spend one order and one soldier to garrison a safe location. Three simultaneous successful attacks can overwhelm the defenders."},
                {"Demolish and undo", "Demolish a road only after reviewing and confirming its preview. It costs one order and one limited mission demolition. Undo restores your last order before the night ends."},
                {"Refugee convoys", "Settle a convoy in a safe location connected to the Tower, quarantine it for a night using an order and soldier, or turn it away. Some carry infection. Unanswered convoys leave at night."}
            }}},
            {"CAMPAIGN", "Missions and rewards", {{
                {"Chapter 1", "Learn barricades, garrisons, road connections and changing threats. Complete each mission to unlock the next one."},
                {"Chapter 2 operations", "Open Operations during play for mission-specific actions. Restore the relay, allocate power, move the convoy, control the crossing or register evacuation sites as instructed."},
                {"Score and stars", "Connected survivors count fully and cut-off survivors count half. Three stars reach the par survival share, two reach 90% of par, and one beats the doing-nothing baseline. Each hint costs one star, with a minimum of one for a positive rating."},
                {"Persistent choices", "Mission rewards unlock supply upgrades. Saving the Market and Engineer in Hospital Hill affects later supplies and training. Challenges and major decisions can change the final ending."}
            }}}
        }};
        return data;
    }
public:
    static int pageCount() { return static_cast<int>(pages().size()); }
    static Button tab(int i) { return makeButton(160.f + i * 194.f, 144.f, 184.f, 38.f, pages()[i].tab); }
    static Button closeButton() { return makeButton(510.f, 628.f, 260.f, 42.f, "RETURN"); }
    static int handleClick(sf::Vector2f m, int page) {
        if (closeButton().rect.contains(m)) return -1;
        for (int i = 0; i < pageCount(); ++i) if (tab(i).rect.contains(m)) return i;
        return page;
    }
    static void draw(Ui& ui, sf::Vector2f m, float time, bool animations, int page) {
        Backdrop::drawRuinedCity(ui, time, animations, 0.92f);
        ui.glassPanel(132.f, 36.f, 1016.f, 652.f, Theme::MIL_GREEN, col(18, 22, 30, 248));
        ui.text("COMMAND REFERENCE", 160.f, 54.f, 11, Theme::WARN_AMBER, true);
        ui.text("FIELD GUIDE", 160.f, 73.f, 30, Theme::LIGHT_GREY, true);
        ui.text("F1  /  ESC TO RETURN", 1120.f, 86.f, 11, Theme::MUTED_GREY, true, 2);
        for (int i = 0; i < pageCount(); ++i) {
            Button b = tab(i);
            ui.tacticalButton(b, b.rect.contains(m), Theme::MIL_GREEN, i == page, 12);
        }
        const Page& p = pages()[page];
        ui.text(p.title, 160.f, 194.f, 20, Theme::WARN_AMBER, true);
        for (int i = 0; i < 4; ++i) {
            float y = 226.f + i * 96.f;
            ui.rect(160.f, y, 960.f, 88.f, col(24, 29, 39), Theme::BORDER_SUBTLE, 1.f);
            ui.text("0" + std::to_string(i + 1), 176.f, y + 14.f, 12, Theme::PROTECTED_CYAN, true);
            ui.text(p.entries[i].title, 216.f, y + 8.f, 17, Theme::LIGHT_GREY, true);
            auto lines = ui.wrap(p.entries[i].detail, 14, 878.f);
            for (size_t j = 0; j < lines.size() && j < 3; ++j)
                ui.text(lines[j], 216.f, y + 33.f + j * 17.f, 14, Theme::LIGHT_GREY);
        }
        Button b = closeButton();
        ui.tacticalButton(b, b.rect.contains(m), Theme::NEUTRAL_BLUE, false, 13);
    }
};
#endif
