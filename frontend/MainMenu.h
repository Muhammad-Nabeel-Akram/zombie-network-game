// ============================================================================
//  MainMenu.h - AAA Cinematic Post-Apocalyptic Main Menu
//  Three-zone composition over full-bleed ruined-city environment:
//    Left (~22%):   ZOMBIE NETWORK logo + text-based vertical navigation
//    Centre (~53%): CAMPAIGN OPERATIONS feature card + 5-mission selector strip
//    Right (~25%):  Tactical Commander Profile, Network Status & Leaderboard
// ============================================================================
#ifndef MAIN_MENU_H
#define MAIN_MENU_H

#include "Backdrop.h"
#include "Draw.h"
#include "../backend/CampaignProgress.h"
#include "../backend/Leaderboard.h"
#include "../backend/Levels.h"
#include <algorithm>
#include <cctype>
#include <cmath>
#include <string>
#include <vector>

enum MenuNav {
    NAV_CAMPAIGN = 0,
    NAV_ENDLESS,
    NAV_DAILY,
    NAV_CUSTOM,
    NAV_EDITOR,
    NAV_ACHIEVEMENTS,
    NAV_LEADERBOARD,
    NAV_SETTINGS,
    NAV_GUIDE,
    NAV_EXIT,
    NAV_COUNT
};

enum class MenuAction {
    NONE,
    OPEN_CAMPAIGN_SCREEN,
    PLAY_CAMPAIGN_MISSION,
    PLAY_ENDLESS,
    PLAY_DAILY,
    PLAY_RANDOM_CITY,
    PLAY_SAMPLE_FILE,
    PLAY_CUSTOM_FILE,
    OPEN_EDITOR,
    OPEN_ACHIEVEMENTS,
    OPEN_LEADERBOARD,
    OPEN_SETTINGS,
    OPEN_GUIDE,
    EDIT_CALLSIGN,
    QUIT
};

struct MenuClickResult {
    MenuAction action = MenuAction::NONE;
    int param = 0;
};

class MainMenuUI {
public:
    MenuNav activeNav = NAV_CAMPAIGN;
    int selectedMission = 0;    // zero-based campaign index
    int stripStart = 0;
    int selectedCustomDiff = 1; // 0..3
    float navHoverAnim[NAV_COUNT]{};
    float missionBlend = 1.f;

    struct MissionMeta {
        std::string title;
        std::string fullTitle;
        std::string shortDesc;
        std::string briefing;
        std::string difficulty;
        sf::Color diffColor;
        int rescueDay = 6;
        int locations = 10;
        int totalPop = 0;
        int spread = 58;
    };

    std::vector<MissionMeta> missions;

    void initMissions() {
        missions.clear();
        const char* diffs[LEVEL_COUNT] = {"LOW", "MODERATE", "ELEVATED", "HIGH", "EXTREME",
            "MODERATE", "HIGH", "HIGH", "HIGH", "HIGH", "EXTREME", "EXTREME"};
        const sf::Color dCols[5] = {
            Theme::SAFE_GREEN, Theme::NEUTRAL_BLUE, Theme::WARN_AMBER, Theme::HIGH_ORANGE, Theme::BLOOD_RED
        };
        const char* shortDescs[LEVEL_COUNT] = {
            "Dual outbreaks erupt at the Airport and Depot. Barricade key roads and protect the School while keeping the Radio Tower online.",
            "Fires sweep the west bank. Guard the two river crossings and hold City Hospital so medics can train reinforcements.",
            "Refugee convoys arrive at the gates across a divided river city. Screen arrivals carefully before settling them.",
            "Heavy storms disrupt reconnaissance and boost infection spread. Defend the central Station hub under low visibility.",
            "Four districts, three simultaneous outbreaks, and twelve days until final extraction. Every order counts.",
            "Restore the relay before the evacuation window.",
            "Allocate the corridor's limited power each day.",
            "Isolate the infected ward while keeping residents connected.",
            "Guide a convoy along open roads to the Tower.",
            "Control a crossing and weigh the cost of closing it.",
            "Sacrifice a road while keeping the Hospital connected.",
            "Register evacuation sites before the final extraction."
        };
        for (int i = 1; i <= LEVEL_COUNT; ++i) {
            City c;
            LevelInfo L;
            buildLevel(i, c, L);
            MissionMeta m;
            m.fullTitle = L.title;
            size_t colon = L.title.find(": ");
            m.title = (colon != std::string::npos) ? L.title.substr(colon + 2) : L.title;
            m.shortDesc = shortDescs[i - 1];
            m.briefing = L.briefing;
            m.difficulty = diffs[i - 1];
            m.diffColor = dCols[std::min(4, i - 1)];
            m.rescueDay = L.rescueDay;
            m.locations = c.size();
            m.totalPop = c.totalPopulation();
            m.spread = L.baseSpread;
            missions.push_back(m);
        }
    }

    void update(float dt, sf::Vector2f m) {
        for (int i = 0; i < NAV_COUNT; ++i) {
            bool hov = navButton(i).rect.contains(m);
            float target = hov ? 1.f : 0.f;
            navHoverAnim[i] += (target - navHoverAnim[i]) * std::min(1.f, dt * 12.f);
        }
        if (missionBlend < 1.f) {
            missionBlend = std::min(1.f, missionBlend + dt * 4.5f);
        }
    }

    // ---- Hit boxes aligned to exact 22% / 53% / 25% zones ----
    static Button navButton(int idx) {
        float extraGap = (idx == NAV_EXIT) ? 16.f : 0.f;
        return makeButton(30.f, 196.f + idx * 45.f + extraGap, 224.f, 36.f, "");
    }

    static Button missionCardThumb(int i) {
        return makeButton(312.f + i * 125.f, 542.f, 117.f, 110.f, "");
    }

    static Button chapterTab(int i) { return makeButton(312.f + i * 142.f, 94.f, 136.f, 24.f, ""); }
    static Button stripArrow(bool next) { return makeButton(next ? 748.f : 710.f, 94.f, 32.f, 24.f, ""); }
    void syncStrip() {
        if (selectedMission < 5) stripStart = 0;
        else if (stripStart == 0 || selectedMission < stripStart || selectedMission >= stripStart + 5)
            stripStart = selectedMission >= 10 ? 10 : 5;
    }

    static Button startOperationButton() { return makeButton(716.f, 464.f, 196.f, 42.f, "START OPERATION"); }
    static Button allMissionsLink()      { return makeButton(784.f, 66.f, 146.f, 26.f, "ALL MISSIONS"); }
    static Button editNameButton()       { return makeButton(1188.f, 70.f, 48.f, 22.f, "EDIT"); }
    static Button modePrimaryButton()    { return makeButton(312.f, 464.f, 228.f, 44.f, ""); }
    static Button modeSecButton()        { return makeButton(554.f, 464.f, 210.f, 44.f, ""); }
    static Button modeTertButton()       { return makeButton(312.f, 404.f, 228.f, 38.f, ""); }

    static Button customDiffButton(int d) {
        return makeButton(312.f + d * 156.f, 286.f, 146.f, 48.f, "");
    }

    static void drawMissionArt(Ui& ui, int missionIdx, sf::FloatRect r, float time, bool animate) {
        if (missionIdx >= 0 && missionIdx < 5 && ui.assets.hasMissionTex[missionIdx]) {
            float zoom = animate ? (1.03f + 0.012f * std::sin(time * 0.25f + missionIdx)) : 1.02f;
            sf::Vector2f pan = animate
                ? sf::Vector2f(std::sin(time * 0.16f + missionIdx) * 8.f, 0.f)
                : sf::Vector2f(0.f, 0.f);
            ui.drawCoverTexture(ui.assets.texMissions[missionIdx], r, col(236, 238, 242), zoom, pan);
        } else if (missionIdx >= 5 && ui.assets.hasMenuBg) {
            ui.drawCoverTexture(ui.assets.texMenuBg, r, col(205, 215, 225), 1.04f, {0.f, 0.f});
        } else {
            ui.gradRectV(r.position.x, r.position.y, r.size.x, r.size.y, col(22, 26, 36), col(14, 16, 22));
        }
    }

    void draw(Ui& ui, sf::Vector2f m, float time, const GameSettings& settings,
              const std::string& playerName, const CampaignProgress& progress,
              const MissionStats& stats, const Leaderboard& board,
              const std::string& dailyDate, const std::string& menuError) {
        if (missions.empty()) initMissions();

        // 1. Full-bleed atmospheric ruined-city background
        Backdrop::drawRuinedCity(ui, time, settings.animations, 0.90f);

        // Subtle zone boundary hairlines (minimalist framing, no heavy boxes)
        ui.line({282.f, 32.f}, {282.f, 688.f}, 1.f, col(255, 255, 255, 18));

        // 2. LEFT ZONE (22%) - Brand Logo & Text-Based Navigation
        drawLeftZone(ui, m, time);

        // 3. CENTRE ZONE (53%) - Visually Dominant Mission Presentation
        if (activeNav == NAV_CAMPAIGN) {
            drawCampaignCenter(ui, m, time, settings, progress, stats);
        } else if (activeNav == NAV_ENDLESS) {
            drawModeCenter(ui, m, time, settings,
                "SURVIVAL MODE  //  UNLIMITED WAVES", "ENDLESS SURVIVAL",
                "The evacuation corridor has collapsed. There is no rescue timer—hold the Radio Tower while road spread risks escalate +2% every dawn.",
                {"20 City Locations  //  3 Districts", "Escalating +2% Road Risk Every Morning", "Dynamic Storms & Refugee Convoys", "Ranked by Survival Days & Saved Population"},
                "LAUNCH ENDLESS", "CUSTOM SCENARIO", ICON_ENDLESS, Theme::HIGH_ORANGE);
        } else if (activeNav == NAV_DAILY) {
            drawModeCenter(ui, m, time, settings,
                "SHARED SEED OPERATION  //  " + dailyDate, "DAILY CHALLENGE",
                "Every commander worldwide deploys into the exact same outbreak city, road spread layout, and event sequence generated from today's date.",
                {"Daily Seed: " + dailyDate, "Fixed Hard Difficulty Balance", "Endless Survival Scoring Rules", "Auto-Submitted to Commander Leaderboard"},
                "START CHALLENGE", "VIEW LEADERBOARD", ICON_DAILY, Theme::WARN_AMBER);
        } else if (activeNav == NAV_CUSTOM) {
            drawCustomCenter(ui, m, time, settings);
        } else if (activeNav == NAV_EDITOR) {
            drawModeCenter(ui, m, time, settings,
                "NETWORK DESIGNER  //  SANDBOX", "TACTICAL MAP EDITOR",
                "Construct custom cities interactively on the tactical canvas: place sectors, wire roads, assign Hospitals/Markets/Radio Tower, and set outbreak origins.",
                {"Interactive Node & Road Placement", "Edit Population & Building Types", "Saves to custom_city.txt", "One-Click Scenario Launch"},
                "OPEN MAP EDITOR", "LOAD CUSTOM CITY", ICON_EDITOR, Theme::PROTECTED_CYAN);
        } else if (activeNav == NAV_ACHIEVEMENTS) {
            drawModeCenter(ui, m, time, settings,
                "SERVICE CITATIONS  //  COMMENDATIONS", "ACHIEVEMENTS",
                "Track military citations earned across Campaign operations. Citations unlock permanently in your Commander Profile.",
                {"First Rescue", "Three-Star Commander", "Humanity First (75%+ Population Saved)", "No One Left Behind (All Specialists Alive)"},
                "VIEW CITATIONS", "BACK TO CAMPAIGN", ICON_TROPHY, Theme::WARN_AMBER);
        } else if (activeNav == NAV_LEADERBOARD) {
            drawModeCenter(ui, m, time, settings,
                "BINARY SEARCH TREE STANDINGS", "LEADERBOARD",
                "Inspect the top survival records across Campaign missions, Endless Survival, and Daily Challenges.",
                {"Sorted by Survival Score (BST)", "Star Ratings & Operation Titles", "Tracks Commander Best Rank", "Persists in leaderboard.txt"},
                "OPEN STANDINGS", "BACK TO CAMPAIGN", ICON_LEADERBOARD, Theme::SAFE_GREEN);
        } else if (activeNav == NAV_SETTINGS) {
            drawModeCenter(ui, m, time, settings,
                "SYSTEM CONFIGURATION", "SETTINGS",
                "Adjust ambient soundtrack and tactical SFX volume, display mode (fullscreen/windowed), resolution, animations, and UI scale.",
                {"Audio Mixer (Music & SFX)", "1280x720 / 1600x900 / 1920x1080", "Fullscreen & Windowed Toggle", "Animation & Interface Scale"},
                "OPEN SETTINGS", "BACK TO CAMPAIGN", ICON_SETTINGS, Theme::NEUTRAL_BLUE);
        }

        if (!menuError.empty()) {
            ui.rect(312.f, 666.f, 618.f, 30.f, col(78, 24, 28, 232), Theme::BLOOD_RED, 1.f);
            ui.textEx(menuError, 326.f, 673.f, 12, Theme::LIGHT_GREY, FONT_MEDIUM);
        }

        // 4. RIGHT ZONE (25%) - Commander Intelligence Panel
        drawRightZone(ui, m, playerName, progress, stats, board);
    }

    MenuClickResult handleClick(sf::Vector2f m, const CampaignProgress& progress,
                                const MissionStats& stats, const GameSettings& settings) {
        MenuClickResult res;
        for (int i = 0; i < NAV_COUNT; ++i) {
            if (navButton(i).rect.contains(m)) {
                if (i == NAV_EXIT) { res.action = MenuAction::QUIT; return res; }
                if (i == NAV_GUIDE) { res.action = MenuAction::OPEN_GUIDE; return res; }
                activeNav = static_cast<MenuNav>(i);
                if (i == NAV_ACHIEVEMENTS) { res.action = MenuAction::OPEN_ACHIEVEMENTS; return res; }
                if (i == NAV_LEADERBOARD)  { res.action = MenuAction::OPEN_LEADERBOARD; return res; }
                if (i == NAV_SETTINGS)     { res.action = MenuAction::OPEN_SETTINGS; return res; }
                if (i == NAV_EDITOR)       { res.action = MenuAction::OPEN_EDITOR; return res; }
                return res;
            }
        }

        if (editNameButton().rect.contains(m)) {
            res.action = MenuAction::EDIT_CALLSIGN;
            return res;
        }

        if (activeNav == NAV_CAMPAIGN) {
            syncStrip();
            for (int chapter = 0; chapter < 2; ++chapter) {
                if (chapterTab(chapter).rect.contains(m)) {
                    selectedMission = chapter == 0 ? 0 : 5;
                    stripStart = chapter == 0 ? 0 : 5;
                    missionBlend = 0.25f;
                    return res;
                }
            }
            if (selectedMission >= 5) {
                bool next = stripStart == 5;
                if (stripArrow(next).rect.contains(m)) {
                    stripStart = next ? 10 : 5;
                    selectedMission = next ? 10 : 5;
                    missionBlend = 0.25f;
                    return res;
                }
            }
            for (int i = 0; i < 5; ++i) {
                if (missionCardThumb(i).rect.contains(m)) {
                    int mission = stripStart + i;
                    if (mission >= LEVEL_COUNT) continue;
                    if (selectedMission != mission) missionBlend = 0.25f;
                    selectedMission = mission;
                    return res;
                }
            }
            if (allMissionsLink().rect.contains(m)) {
                res.action = MenuAction::OPEN_CAMPAIGN_SCREEN;
                return res;
            }
            bool unlocked = stats.isUnlocked(selectedMission, progress.missionsCompleted, settings.unlockAllMissions);
            if (unlocked && startOperationButton().rect.contains(m)) {
                res.action = MenuAction::PLAY_CAMPAIGN_MISSION;
                res.param = selectedMission + 1;
                return res;
            }
        } else if (activeNav == NAV_ENDLESS) {
            if (modePrimaryButton().rect.contains(m)) { res.action = MenuAction::PLAY_ENDLESS; res.param = 3; return res; }
            if (modeSecButton().rect.contains(m))     { activeNav = NAV_CUSTOM; return res; }
        } else if (activeNav == NAV_DAILY) {
            if (modePrimaryButton().rect.contains(m)) { res.action = MenuAction::PLAY_DAILY; return res; }
            if (modeSecButton().rect.contains(m))     { res.action = MenuAction::OPEN_LEADERBOARD; return res; }
        } else if (activeNav == NAV_CUSTOM) {
            for (int d = 0; d < DIFF_COUNT; ++d) {
                if (customDiffButton(d).rect.contains(m)) { selectedCustomDiff = d; return res; }
            }
            if (modePrimaryButton().rect.contains(m)) { res.action = MenuAction::PLAY_RANDOM_CITY; res.param = selectedCustomDiff; return res; }
            if (modeSecButton().rect.contains(m))     { res.action = MenuAction::PLAY_SAMPLE_FILE; return res; }
            if (modeTertButton().rect.contains(m))    { res.action = MenuAction::PLAY_CUSTOM_FILE; return res; }
        }
        return res;
    }

private:
    void drawLeftZone(Ui& ui, sf::Vector2f m, float time) {
        (void)m;
        // Brand Logo in upper-left
        ui.rect(34.f, 30.f, 34.f, 3.f, Theme::BLOOD_RED);
        ui.textEx("ZOMBIE", 34.f, 38.f, 44, Theme::LIGHT_GREY, FONT_DISPLAY, false, 0, 1.55f, true);
        ui.textEx("NETWORK", 34.f, 78.f, 44, Theme::BLOOD_RED, FONT_DISPLAY, false, 0, 1.55f, true);
        ui.textEx("THE LAST NETWORK OF HUMANITY", 35.f, 132.f, 10, Theme::MUTED_GREY, FONT_HEADING, false, 0, 1.6f);
        ui.line({34.f, 162.f}, {252.f, 162.f}, 1.f, col(255, 255, 255, 24));

        const char* navLabels[NAV_COUNT] = {
            "CAMPAIGN", "ENDLESS SURVIVAL", "DAILY CHALLENGE", "CUSTOM SCENARIO",
            "MAP EDITOR", "ACHIEVEMENTS", "LEADERBOARD", "SETTINGS", "FIELD GUIDE", "EXIT"
        };
        const IconKind navIcons[NAV_COUNT] = {
            ICON_CAMPAIGN, ICON_ENDLESS, ICON_DAILY, ICON_CUSTOM,
            ICON_EDITOR, ICON_TROPHY, ICON_LEADERBOARD, ICON_SETTINGS, ICON_HINT, ICON_EXIT
        };

        for (int i = 0; i < NAV_COUNT; ++i) {
            if (i == NAV_EXIT) {
                float y = navButton(NAV_EXIT).rect.position.y - 8.f;
                ui.line({34.f, y}, {244.f, y}, 1.f, col(255, 255, 255, 20));
            }
            Button b = navButton(i);
            bool active = (activeNav == i);
            float h = navHoverAnim[i];
            float shift = active ? 8.f : (h * 6.f);

            sf::Color indicator = (i == NAV_EXIT) ? Theme::BLOOD_RED : Theme::WARN_AMBER;
            if (active) {
                ui.gradRectH(b.rect.position.x, b.rect.position.y, b.rect.size.x, b.rect.size.y,
                             col(indicator.r, indicator.g, indicator.b, 38),
                             col(indicator.r, indicator.g, indicator.b, 0));
                ui.rect(b.rect.position.x, b.rect.position.y + 4.f, 3.f, b.rect.size.y - 8.f, indicator);
            } else if (h > 0.02f) {
                ui.gradRectH(b.rect.position.x, b.rect.position.y, b.rect.size.x, b.rect.size.y,
                             col(255, 255, 255, static_cast<int>(16 * h)),
                             col(255, 255, 255, 0));
            }

            sf::Color icCol = active ? indicator : Theme::lerpColor(Theme::MUTED_GREY, Theme::LIGHT_GREY, h);
            sf::Color txCol = active ? Theme::LIGHT_GREY : Theme::lerpColor(Theme::MUTED_GREY, Theme::LIGHT_GREY, h);

            ui.icon(navIcons[i], {b.rect.position.x + 16.f + shift, b.rect.position.y + 18.f}, 12.f, icCol);
            ui.textEx(navLabels[i], b.rect.position.x + 36.f + shift, b.rect.position.y + 9.f,
                      14, txCol, FONT_MEDIUM, false, 0, 1.25f, active);
        }

        // Subtle live uplink footer
        float pulse = 0.55f + 0.45f * std::sin(time * 2.5f);
        ui.circle({40.f, 684.f}, 3.5f, col(82, 164, 112, static_cast<int>(220 * pulse)));
        ui.textEx("COMMAND LINK ONLINE", 52.f, 677.f, 10, Theme::MUTED_GREY, FONT_MONO, false, 0, 1.15f);
    }

    void drawCampaignCenter(Ui& ui, sf::Vector2f m, float time, const GameSettings& settings,
                            const CampaignProgress& progress, const MissionStats& stats) {
        // Header floating cleanly over sky
        ui.textEx("SECTOR COMMAND  //  OPERATION BRIEFING", 312.f, 36.f, 10, Theme::WARN_AMBER, FONT_MONO, false, 0, 1.6f, true);
        ui.textEx("CAMPAIGN OPERATIONS", 312.f, 52.f, 34, Theme::LIGHT_GREY, FONT_DISPLAY, false, 0, 1.5f, true);
        syncStrip();
        for (int chapter = 0; chapter < 2; ++chapter) {
            Button tab = chapterTab(chapter);
            bool active = (selectedMission < 5) == (chapter == 0);
            ui.tacticalButton(tab, tab.rect.contains(m), active ? Theme::WARN_AMBER : Theme::MUTED_GREY, active, 11);
            ui.textCentered(chapter == 0 ? "CHAPTER 1" : "CHAPTER 2", tab.rect, 11,
                            active ? Theme::WARN_AMBER : Theme::LIGHT_GREY, false, FONT_HEADING, 1.f);
        }
        if (selectedMission >= 5) {
            Button arrow = stripArrow(stripStart == 5);
            ui.tacticalButton(arrow, arrow.rect.contains(m), Theme::NEUTRAL_BLUE, false, 12);
            ui.textCentered(stripStart == 5 ? ">" : "<", arrow.rect, 14, Theme::LIGHT_GREY, false, FONT_HEADING, 1.f);
        }

        // Subtle overview link
        Button allLink = allMissionsLink();
        bool allHov = allLink.rect.contains(m);
        ui.rect(allLink.rect.position.x, allLink.rect.position.y, allLink.rect.size.x, allLink.rect.size.y,
                col(23, 27, 34, allHov ? 225 : 165), allHov ? Theme::WARN_AMBER : Theme::BORDER_SUBTLE, 1.f);
        ui.textCentered("ALL MISSIONS >", allLink.rect, 11, allHov ? Theme::WARN_AMBER : Theme::LIGHT_GREY, false, FONT_HEADING, 1.2f);

        const MissionMeta& meta = missions[selectedMission];
        bool unlocked = stats.isUnlocked(selectedMission, progress.missionsCompleted, settings.unlockAllMissions);
        bool done = stats.completed[selectedMission];
        int stars = stats.bestStars[selectedMission];
        int best = stats.bestScore[selectedMission];

        // Large Environmental Mission Feature Card (x=312, y=126, w=618, h=394)
        const float cx = 312.f, cy = 126.f, cw = 618.f, ch = 394.f;
        ui.rect(cx + 5.f, cy + 8.f, cw, ch, col(4, 6, 10, 135)); // soft elevation shadow

        sf::FloatRect artRect({cx, cy}, {cw, ch - 68.f});
        drawMissionArt(ui, selectedMission, artRect, time, settings.animations);

        // Layered atmospheric gradients over artwork for seamless depth
        ui.gradRectV(cx, cy, cw, 90.f, col(12, 14, 19, 175), col(12, 14, 19, 0));
        ui.gradRectV(cx, cy + 120.f, cw, 206.f, col(16, 17, 22, 0), col(16, 17, 22, 244));
        ui.gradRectH(cx, cy, 340.f, ch - 68.f, col(16, 17, 22, 165), col(16, 17, 22, 0));

        // Top tags directly over artwork
        ui.rect(cx + 18.f, cy + 16.f, 74.f, 22.f, col(16, 17, 22, 210), Theme::BORDER_SUBTLE, 1.f);
        std::string number = (selectedMission + 1 < 10 ? "0" : "") + std::to_string(selectedMission + 1);
        ui.textEx("OP-" + number, cx + 55.f, cy + 20.f, 11, Theme::WARN_AMBER, FONT_MONO, false, 1, 1.2f);

        ui.rect(cx + 100.f, cy + 16.f, 132.f, 22.f, col(16, 17, 22, 210), meta.diffColor, 1.f);
        ui.textEx("THREAT: " + meta.difficulty, cx + 166.f, cy + 20.f, 10, meta.diffColor, FONT_MONO, false, 1, 1.1f);

        std::string stBadge = !unlocked ? "LOCKED" : (done ? "COMPLETED" : "READY");
        sf::Color stCol = !unlocked ? Theme::MUTED_GREY : (done ? Theme::SAFE_GREEN : Theme::WARN_AMBER);
        ui.rect(cx + cw - 122.f, cy + 16.f, 104.f, 22.f, col(16, 17, 22, 215), stCol, 1.f);
        ui.textEx(stBadge, cx + cw - 70.f, cy + 20.f, 10, stCol, FONT_MONO, false, 1, 1.2f);

        if (!unlocked) {
            ui.rect(cx, cy, cw, ch - 68.f, col(10, 12, 16, 145));
            ui.icon(ICON_LOCK, {cx + cw * 0.5f, cy + 135.f}, 32.f, Theme::MUTED_GREY);
            ui.textEx("SECTOR LOCKED // COMPLETE PREVIOUS OPERATION", cx + cw * 0.5f, cy + 165.f,
                      11, Theme::MUTED_GREY, FONT_MONO, false, 1, 1.2f);
        }

        // Mission Title & Description overlaid cleanly on gradient
        std::string upTitle = meta.title;
        for (char& ch0 : upTitle) ch0 = static_cast<char>(std::toupper(static_cast<unsigned char>(ch0)));
        ui.textEx("MISSION " + number + "  //  " + std::to_string(meta.locations) + " SECTORS",
                  cx + 22.f, cy + 216.f, 10, Theme::WARN_AMBER, FONT_MONO, false, 0, 1.4f, true);
        ui.textEx(upTitle, cx + 22.f, cy + 232.f, 34, Theme::LIGHT_GREY, FONT_DISPLAY, false, 0, 1.4f, true);

        auto desc = ui.wrap(meta.shortDesc, 13, cw - 44.f, FONT_BODY);
        for (size_t i = 0; i < desc.size() && i < 2; ++i) {
            ui.textEx(desc[i], cx + 22.f, cy + 278.f + i * 19.f, 13, col(224, 224, 220), FONT_BODY, false, 0, 1.0f, true);
        }

        // Feature card footer bar
        float fy = cy + ch - 68.f;
        ui.rect(cx, fy, cw, 68.f, col(20, 24, 31, 242));
        ui.line({cx, fy}, {cx + cw, fy}, 1.f, col(255, 255, 255, 26));

        ui.textEx("STARS", cx + 22.f, fy + 13.f, 10, Theme::MUTED_GREY, FONT_MONO, false, 0, 1.2f);
        ui.stars({cx + 50.f, fy + 41.f}, stars, 6.5f);

        ui.textEx("BEST SCORE", cx + 136.f, fy + 13.f, 10, Theme::MUTED_GREY, FONT_MONO, false, 0, 1.2f);
        ui.textEx(best > 0 ? std::to_string(best) : "--", cx + 136.f, fy + 31.f, 17, Theme::LIGHT_GREY, FONT_HEADING, false, 0, 1.1f);

        ui.textEx("EXTRACTION", cx + 258.f, fy + 13.f, 10, Theme::MUTED_GREY, FONT_MONO, false, 0, 1.2f);
        ui.textEx("DAY " + std::to_string(meta.rescueDay), cx + 258.f, fy + 31.f, 17, Theme::NEUTRAL_BLUE, FONT_HEADING, false, 0, 1.1f);

        // Prominent START OPERATION CTA
        Button startBtn = startOperationButton();
        startBtn.enabled = unlocked;
        bool sHov = startBtn.enabled && startBtn.rect.contains(m);
        sf::Color ctaFill = !startBtn.enabled
            ? col(32, 36, 44)
            : (sHov ? col(196, 70, 76) : Theme::BLOOD_RED);
        sf::Color ctaBord = !startBtn.enabled
            ? Theme::BORDER_SUBTLE
            : (sHov ? Theme::WARN_AMBER : col(225, 110, 114, 170));
        if (startBtn.enabled) {
            ui.chamferPanel(startBtn.rect.position.x - 2.f, startBtn.rect.position.y - 2.f,
                            startBtn.rect.size.x + 4.f, startBtn.rect.size.y + 4.f, 7.f,
                            col(184, 60, 66, sHov ? 55 : 22), sf::Color::Transparent, 0.f);
        }
        ui.chamferPanel(startBtn.rect.position.x, startBtn.rect.position.y,
                        startBtn.rect.size.x, startBtn.rect.size.y, 6.f, ctaFill, ctaBord, 1.2f);
        ui.icon(startBtn.enabled ? ICON_PLAY : ICON_LOCK,
                {startBtn.rect.position.x + 22.f, startBtn.rect.position.y + 21.f}, 11.f,
                startBtn.enabled ? Theme::LIGHT_GREY : Theme::MUTED_GREY);
        ui.textEx("START OPERATION", startBtn.rect.position.x + 110.f, startBtn.rect.position.y + 12.f,
                  14, startBtn.enabled ? Theme::LIGHT_GREY : Theme::MUTED_GREY, FONT_HEADING, false, 1, 1.25f);

        // Card outer border
        ui.rect(cx, cy, cw, ch, sf::Color::Transparent, Theme::BORDER_SUBTLE, 1.f);

        // Horizontal 5-mission thumbnail selector strip (y = 542..652)
        for (int i = 0; i < 5; ++i) {
            int mission = stripStart + i;
            if (mission >= LEVEL_COUNT) break;
            Button tb = missionCardThumb(i);
            bool hov = tb.rect.contains(m);
            bool sel = (selectedMission == mission);
            bool mUnl = stats.isUnlocked(mission, progress.missionsCompleted, settings.unlockAllMissions);
            bool mDone = stats.completed[mission];

            sf::FloatRect tr({tb.rect.position.x, tb.rect.position.y}, {tb.rect.size.x, 62.f});
            drawMissionArt(ui, mission, tr, time, false);
            ui.rect(tb.rect.position.x, tb.rect.position.y, tb.rect.size.x, tb.rect.size.y,
                    col(16, 17, 22, mUnl ? (sel ? 70 : (hov ? 95 : 135)) : 195));
            ui.rect(tb.rect.position.x, tb.rect.position.y + 62.f, tb.rect.size.x, 48.f,
                    sel ? col(28, 34, 44, 240) : col(19, 23, 30, 235));

            sf::Color borderC = sel ? Theme::WARN_AMBER : (hov ? Theme::BORDER_STRONG : Theme::BORDER_SUBTLE);
            ui.rect(tb.rect.position.x, tb.rect.position.y, tb.rect.size.x, tb.rect.size.y,
                    sf::Color::Transparent, borderC, sel ? 1.8f : 1.f);
            if (sel) ui.rect(tb.rect.position.x, tb.rect.position.y, tb.rect.size.x, 3.f, Theme::WARN_AMBER);

            ui.textEx((mission < 9 ? "0" : "") + std::to_string(mission + 1), tb.rect.position.x + 8.f, tb.rect.position.y + 6.f,
                      10, sel ? Theme::WARN_AMBER : Theme::LIGHT_GREY, FONT_MONO, false, 0, 1.f, true);
            if (!mUnl) {
                ui.icon(ICON_LOCK, {tb.rect.position.x + tb.rect.size.x - 14.f, tb.rect.position.y + 14.f}, 10.f, Theme::MUTED_GREY);
            } else if (mDone) {
                ui.circle({tb.rect.position.x + tb.rect.size.x - 12.f, tb.rect.position.y + 12.f}, 4.f, Theme::SAFE_GREEN);
            }

            ui.textEx(missions[mission].title, tb.rect.position.x + 8.f, tb.rect.position.y + 68.f,
                      12, mUnl ? Theme::LIGHT_GREY : Theme::MUTED_GREY, FONT_MEDIUM, false, 0, 1.02f);
            ui.stars({tb.rect.position.x + 28.f, tb.rect.position.y + 94.f}, stats.bestStars[mission], 4.2f);
        }
    }

    void drawModeCenter(Ui& ui, sf::Vector2f m, float time, const GameSettings& settings,
                        const std::string& tag, const std::string& title, const std::string& desc,
                        const std::vector<std::string>& bullets, const std::string& pLbl,
                        const std::string& sLbl, IconKind ic, sf::Color accent) {
        ui.textEx(tag, 312.f, 36.f, 10, accent, FONT_MONO, false, 0, 1.6f, true);
        ui.textEx(title, 312.f, 52.f, 34, Theme::LIGHT_GREY, FONT_DISPLAY, false, 0, 1.5f, true);

        const float cx = 312.f, cy = 126.f, cw = 618.f, ch = 404.f;
        ui.glassPanel(cx, cy, cw, ch, accent, col(20, 24, 31, 218));
        drawMissionArt(ui, 4, sf::FloatRect({cx, cy}, {cw, 130.f}), time, settings.animations);
        ui.gradRectV(cx, cy, cw, 130.f, col(16, 17, 22, 110), col(20, 24, 31, 245));
        ui.icon(ic, {cx + 46.f, cy + 68.f}, 34.f, accent);

        auto lines = ui.wrap(desc, 14, cw - 110.f, FONT_BODY);
        for (size_t i = 0; i < lines.size() && i < 3; ++i)
            ui.textEx(lines[i], cx + 92.f, cy + 36.f + i * 21.f, 14, Theme::LIGHT_GREY, FONT_BODY, false, 0, 1.f, true);

        ui.line({cx + 22.f, cy + 144.f}, {cx + cw - 22.f, cy + 144.f}, 1.f, Theme::BORDER_SUBTLE);
        ui.textEx("OPERATION PARAMETERS", cx + 22.f, cy + 158.f, 10, Theme::MUTED_GREY, FONT_MONO, false, 0, 1.4f);

        for (size_t i = 0; i < bullets.size() && i < 4; ++i) {
            float by = cy + 184.f + i * 36.f;
            ui.rect(cx + 22.f, by, 3.f, 20.f, accent);
            ui.textEx(bullets[i], cx + 36.f, by + 2.f, 13, Theme::LIGHT_GREY, FONT_BODY);
        }

        Button p = modePrimaryButton(); p.label = pLbl;
        Button s = modeSecButton(); s.label = sLbl;
        ui.tacticalButton(p, p.rect.contains(m), accent, true, 13, ICON_PLAY);
        ui.tacticalButton(s, s.rect.contains(m), Theme::NEUTRAL_BLUE, false, 12, ICON_NONE);
    }

    void drawCustomCenter(Ui& ui, sf::Vector2f m, float time, const GameSettings& settings) {
        ui.textEx("PROCEDURAL & FILE SCENARIOS", 312.f, 36.f, 10, Theme::SAFE_GREEN, FONT_MONO, false, 0, 1.6f, true);
        ui.textEx("CUSTOM SCENARIO", 312.f, 52.f, 34, Theme::LIGHT_GREY, FONT_DISPLAY, false, 0, 1.5f, true);

        const float cx = 312.f, cy = 126.f, cw = 618.f, ch = 404.f;
        ui.glassPanel(cx, cy, cw, ch, Theme::SAFE_GREEN, col(20, 24, 31, 218));
        (void)time; (void)settings;

        auto desc = ui.wrap("Deploy into a procedurally generated multi-district city network or load a custom city file from disk.", 13, cw - 44.f, FONT_BODY);
        for (size_t i = 0; i < desc.size(); ++i)
            ui.textEx(desc[i], cx + 22.f, cy + 20.f + i * 20.f, 13, Theme::LIGHT_GREY, FONT_BODY);

        ui.textEx("SELECT RANDOM CITY DIFFICULTY", cx + 22.f, cy + 84.f, 10, Theme::WARN_AMBER, FONT_MONO, false, 0, 1.4f);
        const sf::Color dCols[4] = {Theme::SAFE_GREEN, Theme::NEUTRAL_BLUE, Theme::HIGH_ORANGE, Theme::BLOOD_RED};
        for (int d = 0; d < DIFF_COUNT; ++d) {
            Button db = customDiffButton(d);
            db.label = difficultyName(d);
            ui.tacticalButton(db, db.rect.contains(m), dCols[d], selectedCustomDiff == d, 13);
        }

        ui.textEx(difficultyText(selectedCustomDiff), cx + 22.f, cy + 226.f, 13, Theme::MUTED_GREY, FONT_BODY);
        Button tc = modeTertButton(); tc.label = "LOAD CUSTOM_CITY.TXT";
        ui.tacticalButton(tc, tc.rect.contains(m), Theme::PROTECTED_CYAN, false, 12, ICON_CUSTOM);

        Button p = modePrimaryButton(); p.label = "DEPLOY RANDOM CITY";
        Button s = modeSecButton(); s.label = "LOAD SAMPLE_CITY.TXT";
        ui.tacticalButton(p, p.rect.contains(m), Theme::SAFE_GREEN, true, 13, ICON_PLAY);
        ui.tacticalButton(s, s.rect.contains(m), Theme::NEUTRAL_BLUE, false, 12, ICON_CUSTOM);
    }

    void drawRightZone(Ui& ui, sf::Vector2f m, const std::string& playerName,
                       const CampaignProgress& progress, const MissionStats& stats,
                       const Leaderboard& board) {
        const float rx = 958.f, ry = 36.f, rw = 294.f, rh = 616.f;
        ui.glassPanel(rx, ry, rw, rh, Theme::WARN_AMBER, col(21, 25, 32, 212));

        // ---- 1. COMMANDER PROFILE ----
        ui.textEx("COMMANDER PROFILE", rx + 18.f, ry + 16.f, 10, Theme::WARN_AMBER, FONT_MONO, false, 0, 1.5f);
        Button editBtn = editNameButton();
        bool eHov = editBtn.rect.contains(m);
        ui.rect(editBtn.rect.position.x, editBtn.rect.position.y, editBtn.rect.size.x, editBtn.rect.size.y,
                col(30, 36, 46, eHov ? 240 : 180), eHov ? Theme::WARN_AMBER : Theme::BORDER_SUBTLE, 1.f);
        ui.textCentered("EDIT", editBtn.rect, 10, eHov ? Theme::WARN_AMBER : Theme::MUTED_GREY, false, FONT_MONO, 1.1f);

        // Callsign & Avatar
        ui.circle({rx + 38.f, ry + 62.f}, 18.f, col(28, 35, 44), Theme::MIL_GREEN, 1.5f);
        std::string initChar = playerName.empty() ? "C" : std::string(1, static_cast<char>(std::toupper(static_cast<unsigned char>(playerName[0]))));
        ui.textEx(initChar, rx + 38.f, ry + 48.f, 18, Theme::LIGHT_GREY, FONT_DISPLAY, false, 1);
        ui.textEx(playerName.empty() ? "COMMANDER" : playerName, rx + 66.f, ry + 45.f, 18, Theme::LIGHT_GREY, FONT_HEADING, false, 0, 1.1f);
        ui.textEx("SECTOR 07 COMMAND AUTHORITY", rx + 66.f, ry + 68.f, 9, Theme::MIL_GREEN, FONT_MONO, false, 0, 1.1f);

        int doneCount = 0;
        for (int i = 0; i < LEVEL_COUNT; ++i) if (stats.completed[i]) doneCount++;
        ui.textEx("CAMPAIGN PROGRESS", rx + 18.f, ry + 96.f, 9, Theme::MUTED_GREY, FONT_MONO, false, 0, 1.2f);
        ui.textEx(std::to_string(doneCount) + " / " + std::to_string(LEVEL_COUNT), rx + rw - 18.f, ry + 95.f, 10, Theme::LIGHT_GREY, FONT_MONO, false, 2);
        ui.progressBar(rx + 18.f, ry + 114.f, rw - 36.f, 6.f, doneCount / float(LEVEL_COUNT), Theme::SAFE_GREEN);

        int highestScore = 0;
        int myRank = board.rankOf(playerName);
        auto highest = board.top(1);
        if (!highest.empty()) highestScore = highest[0].score;
        int achUnlocked = 0;
        for (const auto& a : allAchievements()) if (progress.hasAchievement(a.bit)) achUnlocked++;

        // Compact 3-cell profile telemetry
        float cW = (rw - 44.f) / 3.f;
        struct MiniStat { std::string lbl, val; sf::Color c; };
        MiniStat mStats[3] = {
            {"POINTS", std::to_string(progress.points), Theme::WARN_AMBER},
            {"HIGH SCORE", highestScore > 0 ? std::to_string(highestScore) : "--", Theme::SAFE_GREEN},
            {"MEDALS", std::to_string(achUnlocked) + "/" + std::to_string(allAchievements().size()), Theme::NEUTRAL_BLUE}
        };
        for (int i = 0; i < 3; ++i) {
            float sx = rx + 18.f + i * (cW + 4.f);
            ui.rect(sx, ry + 130.f, cW, 42.f, col(16, 19, 25, 210), col(42, 49, 60), 1.f);
            ui.textEx(mStats[i].lbl, sx + cW * 0.5f, ry + 135.f, 8, Theme::MUTED_GREY, FONT_MONO, false, 1, 1.05f);
            ui.textEx(mStats[i].val, sx + cW * 0.5f, ry + 149.f, 13, mStats[i].c, FONT_HEADING, false, 1, 1.1f);
        }

        // ---- 2. NETWORK STATUS ----
        ui.line({rx + 18.f, ry + 186.f}, {rx + rw - 18.f, ry + 186.f}, 1.f, col(255, 255, 255, 18));
        ui.textEx("NETWORK STATUS", rx + 18.f, ry + 198.f, 10, Theme::MIL_GREEN, FONT_MONO, false, 0, 1.5f);

        int popProtected = 0;
        for (int i = 0; i < LEVEL_COUNT; ++i) popProtected += stats.bestScore[i];
        if (popProtected == 0 && !missions.empty()) popProtected = missions[selectedMission].totalPop;

        std::string threatLbl = doneCount >= 4 ? "CONTAINED" : (doneCount >= 2 ? "ELEVATED" : "CRITICAL");
        sf::Color threatCol = doneCount >= 4 ? Theme::SAFE_GREEN : (doneCount >= 2 ? Theme::WARN_AMBER : Theme::BLOOD_RED);

        struct NetRow { std::string k, v; sf::Color c; };
        NetRow nRows[3] = {
            {"POP. PROTECTED", std::to_string(popProtected), Theme::LIGHT_GREY},
            {"ACTIVE SURVIVORS", "3 SPECIALISTS READY", Theme::SAFE_GREEN},
            {"THREAT LEVEL", threatLbl, threatCol}
        };
        for (int i = 0; i < 3; ++i) {
            float ny = ry + 220.f + i * 26.f;
            ui.textEx(nRows[i].k, rx + 18.f, ny + 3.f, 9, Theme::MUTED_GREY, FONT_MONO, false, 0, 1.1f);
            ui.textEx(nRows[i].v, rx + rw - 18.f, ny + 2.f, 10, nRows[i].c, FONT_MONO, false, 2, 1.05f);
        }

        // ---- 3. LEADERBOARD ----
        ui.line({rx + 18.f, ry + 308.f}, {rx + rw - 18.f, ry + 308.f}, 1.f, col(255, 255, 255, 18));
        ui.textEx("LEADERBOARD", rx + 18.f, ry + 320.f, 10, Theme::NEUTRAL_BLUE, FONT_MONO, false, 0, 1.5f);
        ui.textEx(myRank > 0 ? ("YOUR POS: #" + std::to_string(myRank)) : "UNRANKED",
                  rx + rw - 18.f, ry + 320.f, 9, myRank == 1 ? Theme::WARN_AMBER : Theme::MUTED_GREY, FONT_MONO, false, 2);

        auto top = board.top(5);
        if (top.empty()) {
            ui.textEx("No survival logs yet.", rx + rw * 0.5f, ry + 420.f, 12, Theme::MUTED_GREY, FONT_BODY, false, 1);
            ui.textEx("Complete an operation to rank.", rx + rw * 0.5f, ry + 440.f, 11, Theme::MUTED_GREY, FONT_BODY, false, 1);
        }
        bool highlightedTopMe = false;
        for (size_t i = 0; i < top.size() && i < 5; ++i) {
            float ly = ry + 346.f + static_cast<float>(i) * 48.f;
            bool isMe = (toLowerStr(top[i].name) == toLowerStr(playerName));
            bool primaryMe = isMe && !highlightedTopMe;
            if (primaryMe) highlightedTopMe = true;
            ui.rect(rx + 18.f, ly, rw - 36.f, 41.f,
                    primaryMe ? col(34, 42, 48, 220) : col(16, 19, 25, 200),
                    primaryMe ? Theme::WARN_AMBER : (isMe ? col(68, 86, 104) : col(40, 46, 58)), 1.f);
            ui.textEx("#" + std::to_string(i + 1), rx + 26.f, ly + 6.f, 11,
                      i == 0 ? Theme::WARN_AMBER : Theme::MUTED_GREY, FONT_MONO);
            std::string nm = top[i].name;
            if (nm.size() > 14) nm = nm.substr(0, 13) + ".";
            ui.textEx(nm, rx + 54.f, ly + 4.f, 12, primaryMe ? Theme::WARN_AMBER : Theme::LIGHT_GREY, FONT_MEDIUM);
            std::string lv = top[i].level;
            if (lv.size() > 22) lv = lv.substr(0, 20) + "..";
            ui.textEx(lv, rx + 54.f, ly + 22.f, 9, Theme::MUTED_GREY, FONT_BODY);

            ui.textEx(std::to_string(top[i].score), rx + rw - 26.f, ly + 4.f, 12, Theme::SAFE_GREEN, FONT_MONO, false, 2);
            ui.stars({rx + rw - 44.f, ly + 27.f}, top[i].stars, 3.8f);
        }

        // Bottom tactical footnote
        ui.line({rx + 18.f, ry + rh - 34.f}, {rx + rw - 18.f, ry + rh - 34.f}, 1.f, col(255, 255, 255, 16));
        ui.textEx("STARS EARNED: " + std::to_string(stats.totalStars()) + " / 15",
                  rx + 18.f, ry + rh - 24.f, 9, Theme::MUTED_GREY, FONT_MONO);
        ui.textEx("UPGRADES: +" + std::to_string(progress.extraStartingBarricades()) + "B +" +
                  std::to_string(progress.extraStartingSoldiers()) + "S",
                  rx + rw - 18.f, ry + rh - 24.f, 9, Theme::WARN_AMBER, FONT_MONO, false, 2);
    }
};

#endif
