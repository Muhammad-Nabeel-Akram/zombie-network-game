// ============================================================================
//  ZOMBIE NETWORK - SFML 3 TACTICAL COMMAND FRONTEND
//  Modular UI driving the existing C++17 graph & simulation engine (backend/Game.h).
// ============================================================================
#include <SFML/Graphics.hpp>
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <ctime>
#include <fstream>
#include <iostream>
#include <optional>
#include <sstream>
#include <string>
#include <vector>

#include "backend/CampaignProgress.h"
#include "backend/SaveStorage.h"
#include "backend/Game.h"
#include "frontend/Assets.h"
#include "frontend/AudioEngine.h"
#include "frontend/Backdrop.h"
#include "frontend/Buildings.h"
#include "frontend/Draw.h"
#include "frontend/EventPanel.h"
#include "frontend/FieldGuide.h"
#include "frontend/GameHUD.h"
#include "frontend/LocationPanel.h"
#include "frontend/MainMenu.h"
#include "frontend/MapEditorScreen.h"
#include "frontend/MissionSelect.h"
#include "frontend/NightAnimation.h"
#include "frontend/ResultsScreen.h"
#include "frontend/SettingsScreen.h"
#include "frontend/SubScreens.h"
#include "frontend/SurvivorPanel.h"
#include "frontend/TacticalMap.h"
#include "frontend/Theme.h"
#include "frontend/ThreatPanel.h"

using namespace std;

enum Screen {
    SCR_NAME,
    SCR_MENU,
    SCR_CAMPAIGN,
    SCR_ACHIEVEMENTS,
    SCR_LEADERBOARD,
    SCR_SETTINGS,
    SCR_EDITOR,
    SCR_INTRO,
    SCR_PLAY,
    SCR_SURVIVORS,
    SCR_GUIDE,
    SCR_REPORT
};

enum Mode { MODE_NONE = 0, MODE_BLOCK = 1, MODE_REINFORCE = 2, MODE_PROTECT = 3, MODE_DEMOLISH = 4 };

// Daily seed derived from local calendar date
inline int dailyChallengeSeed() {
    std::time_t now = std::time(nullptr);
    std::tm local{};
    if (localtime_s(&local, &now) != 0) return 20261224;
    return (local.tm_year + 1900) * 10000 + (local.tm_mon + 1) * 100 + local.tm_mday;
}

inline string dailyChallengeDate() {
    int seed = dailyChallengeSeed();
    return to_string(seed / 10000) + "-" +
           (seed / 100 % 100 < 10 ? "0" : "") + to_string(seed / 100 % 100) + "-" +
           (seed % 100 < 10 ? "0" : "") + to_string(seed % 100);
}

class App {
private:
    sf::RenderWindow win;
    Ui ui;
    Leaderboard board;
    bool leaderboardSaveFailed = false;
    bool campaignSaveFailed = false;

    Screen screen = SCR_NAME;
    Screen guideReturn = SCR_MENU;
    int guidePage = 0;
    int leaderboardPage = 0;
    string playerName;
    Game* game = nullptr;
    int lastChoice = 1;
    int lastDiff = 1;
    string menuError;

    CampaignProgress campaignProgress;
    MissionStats missionStats;
    GameSettings settings;
    AudioEngine audio;

    MainMenuUI mainMenuUI;
    MissionSelectUI missionSelectUI;
    SettingsScreenUI settingsUI;
    LocationPanelUI locationPanelUI;
    MapEditorUI mapEditorUI;
    TacticalMapUI tacticalMapUI;
    NightAnimationController nightAnim;

    int lastReward = 0;
    string optionalObjective;
    bool optionalObjectiveDone = false;
    vector<string> newAchievements;
    City editorCity;
    float time = 0.f;

    // Gameplay screen state
    vector<sf::Vector2f> npos;
    float bScale = 1.f;
    int selected = -1;
    int hoveredNode = -1;
    Mode mode = MODE_NONE;
    vector<RadioLogRow> logRows;
    vector<RadioLogRow> pending;
    float pendingTimer = 0.f;
    int logScroll = 0;
    string status;
    sf::Color statusColor = Theme::MUTED_GREY;
    float flash[MAXLOC]{};
    vector<MapFx> fx;
    bool hintShown = false;
    Plan hintPlan{};
    bool showForecast = true;
    bool showChoke = false;
    int chokeA[MAX_ROADS]{}, chokeB[MAX_ROADS]{}, nChoke = 0;
    bool confirming = false;
    int cA = -1, cB = -1, cExtra = 0;
    bool demolitionPanel = false, demolitionReport = false;
    bool operationsPanel = false;
    int demolitionA = -1, demolitionB = -1, demolitionScroll = 0;
    DemolitionPreview demolitionPreview;
    bool convoyOpen = false;
    int convoyKey = -1;
    int hoverA = -1, hoverB = -1;
    int tipA = -1, tipB = -1;
    bool panDragging = false;
    bool panSuppressClick = false;
    sf::Vector2f panStart{0.f, 0.f};
    sf::Vector2f panLast{0.f, 0.f};
    float panDist = 0.f;
    bool overNoticed = false;
    bool recorded = false;
    bool chapterPrompt = false;

    // Intro briefing lines
    vector<EventPanelUI::BriefingLine> introLines;
    float introTimer = 0.f;
    int introChars = 0;

public:
    App() : win(sf::VideoMode({1280, 720}), "Zombie Network", sf::Style::Default, sf::State::Windowed),
            ui(win) {
        settings.load();
        missionStats.load();
        campaignProgress.load(SavePaths::file("campaign_progress.txt"));
        board.load(SavePaths::file("leaderboard.txt"));

        applyVideoSettings(false);
        win.setFramerateLimit(60);

        mainMenuUI.initMissions();
        // Bring the next chapter into view for players who completed Level 5
        // before the chapter transition prompt was added.
        if (missionStats.completed[4] && !missionStats.completed[5]) {
            mainMenuUI.selectedMission = 5;
            missionSelectUI.selected = 5;
        }
        audio.init();
        audio.applyVolumes(settings.musicVolume, settings.sfxVolume);
        for (int i = 0; i < MAXLOC; ++i) flash[i] = 0.f;
        hintPlan.count = 0;
        hintPlan.score = 0;
    }

    ~App() { delete game; }

    bool init() {
        if (!ui.loadFont()) {
            cout << "Could not load a font. Edit Ui::loadFont() in frontend/Draw.h.\n";
            return false;
        }
        return true;
    }

    void run() {
        sf::Clock clock;
        while (win.isOpen()) {
            float dt = std::min(0.1f, clock.restart().asSeconds());
            time += dt;
            handleEvents();
            update(dt);
            draw();
        }
    }

private:
    // ======================================================================
    //  Viewport, Input & Logging Helpers
    // ======================================================================
    void updateView(unsigned w, unsigned h) {
        if (w == 0 || h == 0) return;
        float winRatio = static_cast<float>(w) / static_cast<float>(h);
        float designRatio = Theme::DESIGN_W / Theme::DESIGN_H;
        sf::FloatRect vp({0.f, 0.f}, {1.f, 1.f});
        if (winRatio > designRatio) {
            float vw = designRatio / winRatio;
            vp = sf::FloatRect({(1.f - vw) * 0.5f, 0.f}, {vw, 1.f});
        } else if (winRatio < designRatio) {
            float vh = winRatio / designRatio;
            vp = sf::FloatRect({0.f, (1.f - vh) * 0.5f}, {1.f, vh});
        }
        float z = settings.uiZoomFactor();
        float vw = Theme::DESIGN_W / z;
        float vh = Theme::DESIGN_H / z;
        sf::View view(sf::FloatRect({(Theme::DESIGN_W - vw) * 0.5f, (Theme::DESIGN_H - vh) * 0.5f}, {vw, vh}));
        view.setViewport(vp);
        win.setView(view);
    }

    void applyVideoSettings(bool recreate) {
        if (recreate) {
            if (settings.fullscreen) {
                win.create(sf::VideoMode::getDesktopMode(), "Zombie Network", sf::State::Fullscreen);
            } else {
                win.create(sf::VideoMode({settings.windowWidth(), settings.windowHeight()}),
                           "Zombie Network", sf::Style::Default, sf::State::Windowed);
            }
            win.setFramerateLimit(60);
        } else if (settings.fullscreen) {
            win.create(sf::VideoMode::getDesktopMode(), "Zombie Network", sf::State::Fullscreen);
            win.setFramerateLimit(60);
        } else if (settings.windowWidth() != 1280 || settings.windowHeight() != 720) {
            win.setSize({settings.windowWidth(), settings.windowHeight()});
        }
        auto sz = win.getSize();
        updateView(sz.x, sz.y);
    }

    sf::Vector2f mousePos() {
        return win.mapPixelToCoords(sf::Mouse::getPosition(win));
    }

    void setStatus(const string& s, sf::Color c) {
        status = s;
        statusColor = c;
    }

    void addPending(const string& text, sf::Color c) {
        pending.push_back({text, c});
    }

    void logNow(const string& text, sf::Color c) {
        auto w = ui.wrap(text, 12, ThreatPanelUI::W - 26.f);
        for (const auto& line : w) logRows.push_back({line, c});
        logRows.push_back({"", Theme::LIGHT_GREY});
        logScroll = 0;
    }

    void flushPending() {
        while (!pending.empty()) {
            RadioLogRow r = pending.front();
            pending.erase(pending.begin());
            logNow(r.text, r.color);
        }
    }

    void pullMessages() {
        Message m;
        while (game->nextMessage(m)) {
            sf::Color cl = Theme::PROTECTED_CYAN;
            if (m.kind == MSG_ADVISOR) cl = Theme::WARN_AMBER;
            else if (m.kind == MSG_EVENT) cl = Theme::HIGH_ORANGE;
            else if (m.kind == MSG_CONVOY) cl = Theme::SAFE_GREEN;
            addPending(m.sender + ": " + m.text, cl);
        }
    }

    void drawLoading() {
        win.clear(Theme::BG_NEAR_BLACK);
        Backdrop::drawRuinedCity(ui, time, settings.animations, 0.9f);
        ui.glassPanel(390.f, 290.f, 500.f, 130.f, Theme::WARN_AMBER, Theme::PANEL_DARK);
        ui.text("PREPARING OPERATION...", 640.f, 326.f, 24, Theme::WARN_AMBER, true, 1);
        ui.text("Simulating city graph & computing tactical par score", 640.f, 366.f, 13, Theme::MUTED_GREY, false, 1);
        win.display();
    }

    void addIntro(const string& text, sf::Color c) {
        auto w = ui.wrap(text, 16, 860.f);
        for (const auto& line : w) introLines.push_back({line, c});
        introLines.push_back({"", c});
    }

    void initPlaySession(const City& city, const LevelInfo& info, int choice, int diff) {
        drawLoading();
        delete game;
        game = new Game(city, info, playerName);
        lastChoice = choice;
        lastDiff = diff;

        npos = TacticalMapUI::computeLayout(game->getCity());
        bScale = TacticalMapUI::computeScale(npos);
        tacticalMapUI.fitToNodes(npos);

        selected = -1;
        hoveredNode = -1;
        mode = MODE_NONE;
        logRows.clear();
        pending.clear();
        fx.clear();
        nightAnim.reset();
        pendingTimer = 0.5f;
        logScroll = 0;
        hintShown = false;
        showForecast = true;
        showChoke = false;
        nChoke = 0;
        confirming = false;
        demolitionPanel = demolitionReport = operationsPanel = false;
        convoyOpen = false;
        convoyKey = -1;
        hoverA = hoverB = tipA = tipB = -1;
        overNoticed = false;
        recorded = false;
        chapterPrompt = false;
        leaderboardSaveFailed = false;
        campaignSaveFailed = false;
        for (int i = 0; i < MAXLOC; ++i) flash[i] = 0.f;

        setStatus("Click a location to inspect it. Use the command bar below to issue tactical orders.", Theme::MUTED_GREY);
        pullMessages();

        introLines.clear();
        addIntro(game->intro(), Theme::LIGHT_GREY);
        addIntro(info.briefing, Theme::PROTECTED_CYAN);
        if (info.endlessMode) {
            addIntro("OBJECTIVE: Hold the Radio Tower as long as possible. Outbreak pressure rises each dawn.", Theme::SAFE_GREEN);
        } else {
            addIntro("OBJECTIVE: Hold the city until extraction at the end of DAY " + to_string(info.rescueDay) +
                     ". If the Radio Tower falls, the mission fails.", Theme::SAFE_GREEN);
        }
        addIntro("INTEL TIP: " + info.tip, Theme::WARN_AMBER);
        introTimer = 0.f;
        introChars = 0;
        for (const auto& l : introLines) introChars += static_cast<int>(l.text.size()) + 1;
        screen = SCR_INTRO;
        if (!settings.guideSeen && campaignProgress.missionsCompleted == 0) openGuide();
    }

    void openGuide() {
        guideReturn = screen;
        guidePage = 0;
        screen = SCR_GUIDE;
    }

    void closeGuide() {
        screen = guideReturn;
        if (!settings.guideSeen) {
            settings.guideSeen = true;
            settings.save();
        }
    }

    // Campaign uses 1..12. Other modes use 101..105.
    void startGame(int choice, int diff) {
        City city;
        LevelInfo info;
        menuError.clear();

        if (choice == 104) {
            srand(static_cast<unsigned>(dailyChallengeSeed()));
            buildRandomLevel(2, city, info);
            info.title = "DAILY CHALLENGE " + dailyChallengeDate();
            info.intro = "Today's outbreak is identical for every commander.\n"
                         "The city, starting supplies, and random event sequence share one daily seed.\n\n"
                         "There is no extraction. Hold the Radio Tower for as many days as you can.";
            info.briefing = "Daily Challenge: fixed city, fixed difficulty, shared seed. Compete for top rank.";
            info.tip = "Everyone faces the exact same outbreak. Your decisions determine the leaderboard.";
            info.endlessMode = true;
            info.rescueDay = 999999;
            info.eventChance = min(85, info.eventChance + 10);
            info.convoyChance = min(70, info.convoyChance + 5);
        } else if (choice >= 1 && choice <= LEVEL_COUNT) {
            buildLevel(choice, city, info);
            info.startBarricades += campaignProgress.extraStartingBarricades();
            info.startSoldiers += campaignProgress.extraStartingSoldiers();
            if (choice >= 6) {
                info.engineerTraining = campaignProgress.hasDecision(CampaignProgress::ENGINEER_SAVED);
                if (info.engineerTraining)
                    info.briefing += " Faraz's training strengthens your first barricade each mission.";
                if (campaignProgress.hasDecision(CampaignProgress::CORRIDOR_RECORDED)) {
                    bool market = campaignProgress.hasDecision(CampaignProgress::MARKET_SAVED);
                    info.script.insert(info.script.begin(), {1, "RADIO CONTROL", market
                        ? "The Market corridor held. Its traders are helping supply the evacuation."
                        : "The Market corridor was lost. Supply teams are still rebuilding."});
                    if (choice == 7 && !market) info.dailyBarricades = max(0, info.dailyBarricades - 1);
                }
                if (choice == 12) {
                    if (campaignProgress.hasDecision(CampaignProgress::QUARANTINE_CLEARED) &&
                        campaignProgress.hasDecision(CampaignProgress::SACRIFICE_COMPLETED) &&
                        campaignProgress.hasDecision(CampaignProgress::ENGINEER_SAVED) &&
                        campaignProgress.hasDecision(CampaignProgress::HOSPITAL_SAVED))
                        info.endingText = "The medics and engineers reach the last convoy. The corridor becomes a permanent refuge.";
                    else if (campaignProgress.hasDecision(CampaignProgress::QUARANTINE_CLEARED))
                        info.endingText = "The quarantine line holds long enough for the last convoy to carry the isolated wards to safety.";
                    else if (campaignProgress.hasDecision(CampaignProgress::MARKET_SAVED))
                        info.endingText = "The traders organize the survivors. The evacuation succeeds, and the supply network moves with them.";
                    else info.endingText = "The last convoy escapes. With the corridor abandoned, the survivors must rebuild elsewhere.";
                }
            }
        } else if (choice == 101 || choice == 103) {
            buildRandomLevel(diff, city, info);
            if (choice == 103) {
                info.title = "ENDLESS SURVIVAL";
                info.intro = "The evacuation network has collapsed. Hold the Radio Tower for as long as possible.";
                info.endlessMode = true;
                info.rescueDay = 999999;
                info.eventChance = min(85, info.eventChance + 10);
                info.convoyChance = min(70, info.convoyChance + 5);
            }
        } else if (choice == 105) {
            string err;
            if (!buildFileLevel("custom_city.txt", city, info, err)) {
                menuError = err;
                screen = SCR_MENU;
                return;
            }
            info.title = "CUSTOM CITY";
        } else {
            string err;
            if (!buildFileLevel("sample_city.txt", city, info, err)) {
                menuError = err;
                screen = SCR_MENU;
                return;
            }
        }

        initPlaySession(city, info, choice, diff);
    }

    // ======================================================================
    //  Events
    // ======================================================================
    void handleEvents() {
        while (const optional<sf::Event> ev = win.pollEvent()) {
            if (ev->is<sf::Event::Closed>()) {
                win.close();
            } else if (const auto* rs = ev->getIf<sf::Event::Resized>()) {
                updateView(rs->size.x, rs->size.y);
            } else if (const auto* te = ev->getIf<sf::Event::TextEntered>()) {
                unsigned u = te->unicode;
                if (screen == SCR_NAME) {
                    if (u == 8) {
                        if (!playerName.empty()) playerName.pop_back();
                    } else if (u >= 32 && u < 127 && u != '|' && playerName.size() < 16) {
                        playerName += static_cast<char>(u);
                    }
                } else if (screen == SCR_EDITOR) {
                    if (u == 8) {
                        if (!mapEditorUI.input.empty()) mapEditorUI.input.pop_back();
                    } else if (u >= 32 && u < 127 && mapEditorUI.input.size() < 90) {
                        mapEditorUI.input += static_cast<char>(u);
                    }
                }
            } else if (const auto* kp = ev->getIf<sf::Event::KeyPressed>()) {
                onKey(kp->code);
            } else if (const auto* mp = ev->getIf<sf::Event::MouseButtonPressed>()) {
                sf::Vector2f pos = win.mapPixelToCoords(mp->position);
                if (screen == SCR_PLAY && TacticalMapUI::inMapViewport(pos) && !confirming && !demolitionPanel && !demolitionReport) {
                    if (mp->button == sf::Mouse::Button::Right || mp->button == sf::Mouse::Button::Middle) {
                        panDragging = true;
                        panStart = panLast = pos;
                        panDist = 0.f;
                    } else if (mp->button == sf::Mouse::Button::Left && !TacticalMapUI::overMapControls(pos)) {
                        panDragging = true;
                        panStart = panLast = pos;
                        panDist = 0.f;
                    }
                }
            } else if (const auto* mm = ev->getIf<sf::Event::MouseMoved>()) {
                if (panDragging && screen == SCR_PLAY) {
                    sf::Vector2f pos = win.mapPixelToCoords(mm->position);
                    sf::Vector2f delta = pos - panLast;
                    panDist += std::hypot(delta.x, delta.y);
                    if (panDist > 5.f) {
                        tacticalMapUI.panByScreenDelta(delta);
                    }
                    panLast = pos;
                }
            } else if (const auto* mr = ev->getIf<sf::Event::MouseButtonReleased>()) {
                sf::Vector2f pos = win.mapPixelToCoords(mr->position);
                if (mr->button == sf::Mouse::Button::Right || mr->button == sf::Mouse::Button::Middle) {
                    panDragging = false;
                } else if (mr->button == sf::Mouse::Button::Left) {
                    bool wasDrag = panDragging && (panDist > 6.f);
                    panDragging = false;
                    if (!wasDrag) onClick(pos);
                }
            } else if (const auto* ms = ev->getIf<sf::Event::MouseWheelScrolled>()) {
                if (screen == SCR_LEADERBOARD) {
                    leaderboardPage = std::clamp(leaderboardPage + (ms->delta < 0 ? 1 : -1),
                        0, SubScreensUI::leaderboardPages(board) - 1);
                    continue;
                }
                if (screen == SCR_PLAY && (demolitionPanel || demolitionReport)) {
                    demolitionScroll = std::clamp(demolitionScroll - (ms->delta > 0 ? 2 : -2), 0, 100);
                    continue;
                }
                if (screen == SCR_PLAY) {
                    sf::Vector2f pos = win.mapPixelToCoords(ms->position);
                    if (TacticalMapUI::inMapViewport(pos) && !confirming) {
                        tacticalMapUI.zoomAt(pos, ms->delta > 0 ? 1.15f : 0.87f);
                    } else {
                        logScroll += (ms->delta > 0) ? 2 : -2;
                        if (logScroll < 0) logScroll = 0;
                    }
                }
            }
        }
    }

    void onKey(sf::Keyboard::Key k) {
        if (screen == SCR_REPORT && chapterPrompt && k == sf::Keyboard::Key::Escape) {
            chapterPrompt = false;
            return;
        }
        if (screen == SCR_LEADERBOARD && (k == sf::Keyboard::Key::Left || k == sf::Keyboard::Key::Right)) {
            leaderboardPage = std::clamp(leaderboardPage + (k == sf::Keyboard::Key::Right ? 1 : -1),
                0, SubScreensUI::leaderboardPages(board) - 1);
            return;
        }
        if (screen == SCR_GUIDE && (k == sf::Keyboard::Key::Escape || k == sf::Keyboard::Key::F1)) {
            closeGuide();
            return;
        }
        if (k == sf::Keyboard::Key::F1 &&
            (screen == SCR_MENU || screen == SCR_PLAY || screen == SCR_INTRO || screen == SCR_SURVIVORS)) {
            openGuide();
            return;
        }
        if (screen == SCR_PLAY && operationsPanel && k == sf::Keyboard::Key::Escape) {
            operationsPanel = false;
            return;
        }
        if (screen == SCR_PLAY && k == sf::Keyboard::Key::Escape && (demolitionPanel || demolitionReport || mode == MODE_DEMOLISH)) {
            demolitionPanel = demolitionReport = false;
            mode = MODE_NONE;
            return;
        }
        if (screen == SCR_NAME && k == sf::Keyboard::Key::Enter) {
            if (!trimStr(playerName).empty()) {
                playerName = trimStr(playerName);
                audio.playConfirm();
                screen = SCR_MENU;
            }
        } else if (screen == SCR_EDITOR && k == sf::Keyboard::Key::Enter) {
            runEditorCommand();
        } else if (screen == SCR_INTRO && (k == sf::Keyboard::Key::Space || k == sf::Keyboard::Key::Enter)) {
            advanceIntro();
        } else if (screen == SCR_PLAY && k == sf::Keyboard::Key::Space) {
            flushPending();
        } else if (screen == SCR_SURVIVORS && k == sf::Keyboard::Key::Escape) {
            screen = SCR_PLAY;
        } else if ((screen == SCR_PLAY || screen == SCR_EDITOR || screen == SCR_CAMPAIGN ||
                    screen == SCR_ACHIEVEMENTS || screen == SCR_LEADERBOARD || screen == SCR_SETTINGS) &&
                   k == sf::Keyboard::Key::Escape) {
            screen = SCR_MENU;
        }
    }

    void advanceIntro() {
        if (static_cast<int>(introTimer * 85.f) < introChars) {
            introTimer = 1000.f;
        } else {
            audio.playConfirm();
            screen = SCR_PLAY;
        }
    }

    void onClick(sf::Vector2f m) {
        if (screen == SCR_GUIDE) {
            int result = FieldGuideUI::handleClick(m, guidePage);
            if (result < 0) closeGuide();
            else guidePage = result;
            audio.playClick();
        } else if (screen == SCR_NAME) {
            if (SubScreensUI::callsignConfirmBtn().rect.contains(m) && !trimStr(playerName).empty()) {
                playerName = trimStr(playerName);
                audio.playConfirm();
                screen = SCR_MENU;
            }
        } else if (screen == SCR_MENU) {
            clickMenu(m);
        } else if (screen == SCR_CAMPAIGN) {
            clickCampaign(m);
        } else if (screen == SCR_LEADERBOARD) {
            if (SubScreensUI::subBackBtn().rect.contains(m)) { audio.playClick(); screen = SCR_MENU; }
            else if (SubScreensUI::leaderboardPrev().rect.contains(m) && leaderboardPage > 0) {
                --leaderboardPage; audio.playClick();
            } else if (SubScreensUI::leaderboardNext().rect.contains(m) &&
                       leaderboardPage + 1 < SubScreensUI::leaderboardPages(board)) {
                ++leaderboardPage; audio.playClick();
            }
        } else if (screen == SCR_ACHIEVEMENTS) {
            if (SubScreensUI::subBackBtn().rect.contains(m)) { audio.playClick(); screen = SCR_MENU; }
        } else if (screen == SCR_SETTINGS) {
            clickSettings(m);
        } else if (screen == SCR_EDITOR) {
            clickEditor(m);
        } else if (screen == SCR_INTRO) {
            advanceIntro();
        } else if (screen == SCR_SURVIVORS) {
            int res = SurvivorPanelUI::handleClick(*game, m);
            if (res == -1) { audio.playClick(); screen = SCR_PLAY; }
            else if (res >= 0 && res < game->getSurvivorCount()) {
                SurvivorProfile sp = game->getSurvivor(res);
                const City& c = game->getCity();
                for (int i = 0; i < c.size(); ++i) {
                    if (c.loc(i).name == sp.location) {
                        selected = i;
                        tacticalMapUI.focusOn(npos[i]);
                        break;
                    }
                }
                audio.playClick();
                screen = SCR_PLAY;
            }
        } else if (screen == SCR_PLAY) {
            clickPlay(m);
        } else if (screen == SCR_REPORT) {
            if (chapterPrompt) {
                if (ResultsScreenUI::chapterContinue().rect.contains(m)) {
                    chapterPrompt = false;
                    audio.playConfirm();
                    mainMenuUI.selectedMission = 5;
                    missionSelectUI.selected = 5;
                    startGame(6, 1);
                } else if (ResultsScreenUI::chapterLater().rect.contains(m)) {
                    chapterPrompt = false;
                    audio.playClick();
                }
                return;
            }
            if (ResultsScreenUI::retryBtn().rect.contains(m)) { audio.playConfirm(); startGame(lastChoice, lastDiff); }
            else if (ResultsScreenUI::menuBtn().rect.contains(m)) { audio.playClick(); screen = SCR_MENU; }
        }
    }

    void clickCampaign(sf::Vector2f m) {
        int res = missionSelectUI.handleClick(m, campaignProgress, missionStats, settings);
        if (res == -1) { audio.playClick(); screen = SCR_MENU; }
        else if (res == -2) {
            audio.playClick();
            settings.unlockAllMissions = !settings.unlockAllMissions;
            settings.save();
        } else if (res >= 1 && res <= LEVEL_COUNT) {
            audio.playConfirm();
            mainMenuUI.selectedMission = res - 1;
            startGame(res, 1);
        } else {
            audio.playClick();
        }
    }

    void clickSettings(sf::Vector2f m) {
        SettingsResult sr = settingsUI.handleClick(m, settings);
        if (sr.audioChanged) audio.applyVolumes(settings.musicVolume, settings.sfxVolume);
        if (sr.videoChanged) applyVideoSettings(true);
        if (sr.audioChanged || sr.videoChanged || sr.settingsSaved) audio.playClick();
        if (sr.goBack) { audio.playClick(); screen = SCR_MENU; }
    }

    void clickMenu(sf::Vector2f m) {
        MenuClickResult res = mainMenuUI.handleClick(m, campaignProgress, missionStats, settings);
        if (res.action == MenuAction::NONE) { audio.playClick(); return; }
        switch (res.action) {
            case MenuAction::OPEN_CAMPAIGN_SCREEN:
                audio.playClick();
                missionSelectUI.selected = mainMenuUI.selectedMission;
                screen = SCR_CAMPAIGN;
                break;
            case MenuAction::PLAY_CAMPAIGN_MISSION:
                audio.playConfirm();
                startGame(res.param, 1);
                break;
            case MenuAction::PLAY_ENDLESS:
                audio.playConfirm();
                startGame(103, res.param);
                break;
            case MenuAction::PLAY_DAILY:
                audio.playConfirm();
                startGame(104, 2);
                break;
            case MenuAction::PLAY_RANDOM_CITY:
                audio.playConfirm();
                startGame(101, res.param);
                break;
            case MenuAction::PLAY_SAMPLE_FILE:
                audio.playConfirm();
                startGame(102, 1);
                break;
            case MenuAction::PLAY_CUSTOM_FILE:
                audio.playConfirm();
                startGame(105, 1);
                break;
            case MenuAction::OPEN_EDITOR:
                audio.playClick();
                mapEditorUI.reset(editorCity);
                screen = SCR_EDITOR;
                break;
            case MenuAction::OPEN_ACHIEVEMENTS:
                audio.playClick();
                screen = SCR_ACHIEVEMENTS;
                break;
            case MenuAction::OPEN_LEADERBOARD:
                audio.playClick();
                leaderboardPage = 0;
                screen = SCR_LEADERBOARD;
                break;
            case MenuAction::OPEN_SETTINGS:
                audio.playClick();
                screen = SCR_SETTINGS;
                break;
            case MenuAction::OPEN_GUIDE:
                audio.playClick();
                openGuide();
                break;
            case MenuAction::EDIT_CALLSIGN:
                audio.playClick();
                screen = SCR_NAME;
                break;
            case MenuAction::QUIT:
                win.close();
                break;
            default: break;
        }
    }

    // ---- Visual Map Editor ----
    void launchEditorScenario() {
        City custom = editorCity;
        LevelInfo info;
        setDifficultyInfo(info, mapEditorUI.difficulty);
        if (custom.havenId() < 0) {
            int tower = custom.addLocation("Radio Tower", 150, HAVEN, 0, 0);
            if (tower < 0) { mapEditorUI.status = "No room to add required Radio Tower."; return; }
            for (int i = 0; i < tower; ++i) if (!custom.hasRoad(tower, i)) custom.addRoad(tower, i);
        }
        assignSpread(custom, info.baseSpread, info.spreadVar);
        bool hasOutbreak = false;
        for (int i = 0; i < custom.size(); ++i) if (custom.loc(i).state == INFECTED) hasOutbreak = true;
        if (!hasOutbreak) placeOutbreaks(custom, 2);
        info.title = "CUSTOM CITY - " + difficultyName(mapEditorUI.difficulty);
        info.intro = "Your custom city is under attack. Every road is a vector for infection. Protect the Radio Tower.";
        info.briefing = "Player-designed network. Hold the Radio Tower until extraction.";
        info.tip = "Your custom building types, outbreaks, and road topology define this scenario.";
        initPlaySession(custom, info, 105, mapEditorUI.difficulty);
    }

    void clickEditor(sf::Vector2f m) {
        int res = mapEditorUI.handleClick(m, editorCity);
        audio.playClick();
        if (res == 1) screen = SCR_MENU;
        else if (res == 2) launchEditorScenario();
    }

    void runEditorCommand() {
        string command = trimStr(mapEditorUI.input);
        mapEditorUI.input.clear();
        if (command.empty()) return;
        string low = toLowerStr(command);
        if (low == "help") {
            mapEditorUI.status = "ADD name|pop | TYPE id|normal/hospital/market/tower | OUTBREAK id | ROAD a b | DELROAD a b | CLEAR | SAVE | PLAY";
            return;
        }
        if (low == "clear") { mapEditorUI.reset(editorCity); return; }
        if (low == "save")  { mapEditorUI.saveCity(editorCity); return; }
        if (low == "play")  {
            if (mapEditorUI.saveCity(editorCity) && editorCity.size() >= 2 && editorCity.roadCount() > 0)
                launchEditorScenario();
            return;
        }
        if (low.rfind("add ", 0) == 0) {
            string payload = trimStr(command.substr(4));
            size_t bar = payload.find('|');
            if (bar == string::npos) { mapEditorUI.status = "Format: ADD name|population"; return; }
            string name = trimStr(payload.substr(0, bar));
            string popText = trimStr(payload.substr(bar + 1));
            if (!isNumberStr(popText) || popText.size() > 7 || stoi(popText) <= 0) {
                mapEditorUI.status = "Population must be a positive whole number.";
                return;
            }
            int id = editorCity.addLocation(name, stoi(popText), NORMAL, editorCity.size() / 5, editorCity.size() % 5);
            if (id < 0) mapEditorUI.status = "Could not add place (duplicate or limit reached).";
            else {
                mapEditorUI.syncPositions(editorCity);
                mapEditorUI.selected = id;
                mapEditorUI.status = "Added " + name + " (#" + to_string(id + 1) + ").";
            }
            return;
        }
        if (low.rfind("type ", 0) == 0) {
            istringstream in(command.substr(5)); int id; char sep = 0; string type;
            if (!(in >> id >> sep) || sep != '|') { mapEditorUI.status = "Use TYPE id|normal/hospital/market/tower"; return; }
            getline(in, type); type = toLowerStr(trimStr(type));
            if (!editorCity.valid(id - 1)) { mapEditorUI.status = "Unknown location number."; return; }
            LocType chosen = NORMAL;
            if (type == "hospital") chosen = HOSPITAL;
            else if (type == "market") chosen = MARKET;
            else if (type == "tower" || type == "radio tower") chosen = HAVEN;
            else if (type != "normal") { mapEditorUI.status = "Unknown type."; return; }
            if (!editorCity.setLocationType(id - 1, chosen)) mapEditorUI.status = "Only one Radio Tower allowed.";
            else mapEditorUI.status = "Updated building type.";
            return;
        }
        if (low.rfind("outbreak ", 0) == 0) {
            string v = trimStr(command.substr(9));
            if (!isNumberStr(v)) { mapEditorUI.status = "Use OUTBREAK id"; return; }
            int id = stoi(v) - 1;
            if (!editorCity.valid(id) || editorCity.loc(id).type == HAVEN) { mapEditorUI.status = "Choose a valid non-Tower node."; return; }
            editorCity.loc(id).state = INFECTED;
            mapEditorUI.status = "Outbreak placed at " + editorCity.loc(id).name + ".";
            return;
        }
        if (low.rfind("pop ", 0) == 0) {
            istringstream in(command.substr(4)); int id, pop; char sep = 0;
            if (!(in >> id >> sep >> pop) || sep != '|' || !editorCity.valid(id - 1) || pop <= 0)
                mapEditorUI.status = "Use POP id|population";
            else { editorCity.loc(id - 1).population = pop; mapEditorUI.status = "Population updated."; }
            return;
        }
        if (low.rfind("road ", 0) == 0) {
            istringstream in(command.substr(5)); int a, b;
            if (!(in >> a >> b) || !editorCity.addRoad(a - 1, b - 1)) mapEditorUI.status = "Invalid ROAD command.";
            else mapEditorUI.status = "Connected road.";
            return;
        }
        if (low.rfind("delroad ", 0) == 0) {
            istringstream in(command.substr(8)); int a, b;
            if (!(in >> a >> b) || !editorCity.removeRoad(a - 1, b - 1)) mapEditorUI.status = "No road found.";
            else mapEditorUI.status = "Road removed.";
            return;
        }
        mapEditorUI.status = "Unknown command. Type HELP for list.";
    }

    // ======================================================================
    //  Gameplay Actions
    // ======================================================================
    void setMode(Mode m, const string& msg) {
        mode = (mode == m) ? MODE_NONE : m;
        convoyOpen = false;
        if (mode == MODE_NONE) setStatus("Order cancelled.", Theme::MUTED_GREY);
        else setStatus(msg, Theme::WARN_AMBER);
    }

    void afterOrder() {
        if (game->getOrdersLeft() == 0) mode = MODE_NONE;
    }

    void tryBlockRoad(int a, int b) {
        int extra = game->previewBlock(a, b);
        if (extra > 0) {
            confirming = true;
            cA = a; cB = b; cExtra = extra;
            audio.playAlarm();
        } else {
            doBlock(a, b);
        }
    }

    void doBlock(int a, int b) {
        Result r = game->blockRoad(a, b);
        hintShown = false;
        const City& c = game->getCity();
        if (r == OK) {
            audio.playConfirm();
            setStatus("Road " + c.loc(a).name + " - " + c.loc(b).name + " barricaded.", Theme::SAFE_GREEN);
        } else {
            setStatus(resultText(r), Theme::BLOOD_RED);
        }
        afterOrder();
    }

    void doReinforce(int a, int b) {
        Result r = game->reinforce(a, b);
        hintShown = false;
        const City& c = game->getCity();
        if (r == OK) {
            audio.playConfirm();
            setStatus("Barricade " + c.loc(a).name + " - " + c.loc(b).name + " reinforced.", Theme::SAFE_GREEN);
        } else {
            setStatus(resultText(r), Theme::BLOOD_RED);
        }
        afterOrder();
    }

    void doProtect(int node) {
        Result r = game->protect(node);
        hintShown = false;
        const City& c = game->getCity();
        if (r == OK) {
            audio.playConfirm();
            setStatus("Soldiers deployed to hold " + c.loc(node).name + ".", Theme::SAFE_GREEN);
        } else {
            setStatus(resultText(r), Theme::BLOOD_RED);
        }
        afterOrder();
        selected = node;
    }

    void selectDemolition(int a, int b) {
        DemolitionPreview p = game->previewDemolition(a, b);
        if (!p.valid) return;
        demolitionA = a; demolitionB = b;
        demolitionPreview = p;
        demolitionScroll = 0;
        demolitionPanel = true;
        audio.playClick();
    }

    static Button demolitionConfirmButton() { return makeButton(618.f, 574.f, 202.f, 44.f, "CONFIRM DEMOLITION"); }
    static Button demolitionCancelButton() { return makeButton(826.f, 574.f, 116.f, 44.f, "CANCEL"); }
    static Button demolitionOtherButton() { return makeButton(948.f, 574.f, 170.f, 44.f, "SELECT ANOTHER"); }

    vector<string> demolitionLines() const {
        vector<string> lines;
        const City& c = game->getCity();
        const auto& p = demolitionPreview;
        auto names = [&](const vector<int>& ids) {
            string s;
            for (int id : ids) { if (!s.empty()) s += ", "; s += c.loc(id).name; }
            return s.empty() ? string("None") : s;
        };
        lines.push_back("ROAD  |  " + c.loc(demolitionA).name + " - " + c.loc(demolitionB).name);
        lines.push_back("Cost: 1 order + 1 mission demolition. Remaining: " + to_string(game->getDemolitionsLeft()));
        lines.push_back("Condition: " + string(p.blocked ? "Barricaded (strength " + to_string(p.strength) + ")" : "Open") +
                        "  |  Base spread: " + to_string(p.spread) + "%");
        if (game->stormWarning())
            lines.push_back("Storm spread chance: " + to_string(std::min(95, p.spread + STORM_BONUS)) + "%");
        lines.push_back("");
        lines.push_back("NETWORK");
        lines.push_back(p.componentsAdded ? "Separates the road network into an additional component." : "No physical network split.");
        lines.push_back("Newly cut off from Tower: " + names(p.strandedLocations));
        for (LocType type : {HAVEN, HOSPITAL, MARKET}) {
            bool present = false, cut = false;
            for (int i = 0; i < c.size(); ++i) if (c.loc(i).type == type) {
                present = true;
                if (std::find(p.strandedLocations.begin(), p.strandedLocations.end(), i) != p.strandedLocations.end())
                    cut = true;
            }
            if (present) lines.push_back(typeName(type) + ": " + (cut ? "newly inaccessible from Tower" : "no new loss of Tower access"));
        }
        lines.push_back("Population newly cut off: " + to_string(p.strandedPopulation));
        if (p.towerIsolated) lines.push_back("The Radio Tower will lose all other safe routes.");
        string survivors;
        for (const auto& name : p.strandedSurvivors) { if (!survivors.empty()) survivors += ", "; survivors += name; }
        lines.push_back("Named survivors affected: " + (survivors.empty() ? string("None") : survivors));
        lines.push_back("Evacuation before removal: " + string(p.evacuationPossible ? "A safe route currently exists." : "No newly cut-off routes."));
        lines.push_back("");
        lines.push_back("STRATEGIC BENEFIT");
        lines.push_back("Direct infection links removed: " + to_string(p.infectionLinksRemoved));
        lines.push_back("Outside infection forecast after removal: " + names(p.protectedLocations));
        lines.push_back("Forecast treats garrisons as barriers. Multiple attackers can still overrun them.");
        if (!p.isolatedLocations.empty()) {
            bool infected = false;
            for (int id : p.isolatedLocations) if (c.loc(id).state == INFECTED) infected = true;
            lines.push_back(infected ? "Separated district contains infected locations." : "Separated district has no infected locations.");
            lines.push_back("Population on separated side: " + to_string(p.newlyIsolatedPopulation));
        }
        lines.push_back("Undo is available until the day ends.");
        return lines;
    }

    void drawDemolitionPanel(sf::Vector2f m) {
        ui.glassPanel(604.f, 64.f, 532.f, 574.f, Theme::BLOOD_RED, col(22, 26, 35, 252));
        ui.text(demolitionReport ? "ROAD DEMOLISHED" : "ROAD DEMOLITION PREVIEW", 620.f, 77.f, 20, Theme::WARN_AMBER, true);
        ui.line({620.f, 108.f}, {1120.f, 108.f}, 1.f, Theme::BORDER_SUBTLE);
        vector<string> lines;
        if (demolitionReport) {
            lines.push_back(game->getCity().loc(demolitionA).name + " - " + game->getCity().loc(demolitionB).name);
            lines.push_back("Road removed from the network.");
            lines.push_back("People newly cut off: " + to_string(demolitionPreview.strandedPopulation));
            lines.push_back("Direct infection links removed: " + to_string(demolitionPreview.infectionLinksRemoved));
            lines.push_back("Locations no longer reachable from infection: " + to_string(demolitionPreview.protectedLocations.size()));
            lines.push_back("Undo is available until the day ends.");
        } else lines = demolitionLines();
        vector<string> wrapped;
        for (const auto& line : lines) {
            if (line.empty()) { wrapped.push_back(""); continue; }
            auto parts = ui.wrap(line, 14, 492.f);
            wrapped.insert(wrapped.end(), parts.begin(), parts.end());
        }
        int offset = std::clamp(demolitionScroll, 0, std::max(0, static_cast<int>(wrapped.size()) - 20));
        for (int i = offset; i < static_cast<int>(wrapped.size()) && i < offset + 20; ++i)
            ui.text(wrapped[i], 620.f, 120.f + (i - offset) * 21.f, 14, Theme::LIGHT_GREY);
        if (!demolitionReport) {
            ui.text("Map: amber cut off  /  red infected  /  green forecast clear", 620.f, 542.f, 11, Theme::MUTED_GREY);
            if (wrapped.size() > 20) ui.text("Scroll for details", 1004.f, 556.f, 11, Theme::WARN_AMBER);
        }
        if (demolitionReport) {
            Button b = demolitionCancelButton(); b.label = "CLOSE";
            ui.tacticalButton(b, b.rect.contains(m), Theme::SAFE_GREEN, false, 12);
        } else {
            Button a = demolitionConfirmButton(), b = demolitionCancelButton(), d = demolitionOtherButton();
            a.enabled = game->getOrdersLeft() > 0 && game->getDemolitionsLeft() > 0;
            ui.tacticalButton(a, a.rect.contains(m), Theme::BLOOD_RED, false, 11);
            ui.tacticalButton(b, b.rect.contains(m), Theme::MUTED_GREY, false, 11);
            ui.tacticalButton(d, d.rect.contains(m), Theme::WARN_AMBER, false, 11);
        }
    }

    static Button operationButton(int index) {
        return makeButton(640.f, 238.f + index * 48.f, 450.f, 40.f, "");
    }
    static Button operationClose() { return makeButton(820.f, 556.f, 270.f, 44.f, "CLOSE"); }

    void drawOperations(sf::Vector2f m) {
        ui.glassPanel(614.f, 92.f, 502.f, 528.f, Theme::MIL_GREEN, col(22, 26, 35, 252));
        ui.text("MISSION OPERATIONS", 640.f, 112.f, 22, Theme::WARN_AMBER, true);
        auto lines = ui.wrap(game->chapterStatus(), 15, 450.f);
        for (size_t i = 0; i < lines.size() && i < 2; ++i)
            ui.text(lines[i], 640.f, 150.f + i * 22.f, 15, Theme::LIGHT_GREY);
        ui.text("Orders remaining: " + to_string(game->getOrdersLeft()), 640.f, 204.f, 12, Theme::PROTECTED_CYAN);
        auto opts = game->operationOptions();
        for (int i = 0; i < static_cast<int>(opts.size()) && i < 6; ++i) {
            Button b = operationButton(i); b.label = opts[i].label; b.enabled = opts[i].enabled;
            ui.tacticalButton(b, b.rect.contains(m), Theme::MIL_GREEN, false, 14);
        }
        if (opts.empty()) ui.text("Use DEMOLISH or map commands to act on this objective.", 640.f, 246.f, 13, Theme::MUTED_GREY);
        Button close = operationClose();
        ui.tacticalButton(close, close.rect.contains(m), Theme::MUTED_GREY, false, 13);
    }

    void doHint() {
        hintPlan = game->hint();
        hintShown = true;
        audio.playStatic();
        const City& c = game->getCity();
        string s = "SGT. RAZA: ";
        if (hintPlan.count == 0) {
            s += "No order today improves the worst-case outcome. Save supplies.";
        } else {
            s += "Recommend: ";
            for (int i = 0; i < hintPlan.count; ++i) {
                if (i) s += " + ";
                const Move& mv = hintPlan.moves[i];
                if (mv.type == ACTION_BLOCK) s += "Barricade " + c.loc(mv.a).name + "-" + c.loc(mv.b).name;
                else s += "Deploy soldiers to " + c.loc(mv.a).name;
            }
            s += " (cyan highlight, -1 star)";
        }
        setStatus(s, Theme::PROTECTED_CYAN);
    }

    void doEndDay() {
        flushPending();
        const City& c = game->getCity();
        int before[MAXLOC]{};
        for (int i = 0; i < c.size(); ++i) before[i] = static_cast<int>(c.loc(i).state);
        int dayNow = game->getDay();

        vector<string> lines = game->endDay();
        if (game->isOver()) recordOutcome();
        for (int i = 0; i < c.size(); ++i) {
            if (before[i] != INFECTED && c.loc(i).state == INFECTED) flash[i] = 1.0f;
        }

        for (const string& s : lines) {
            sf::Color cl = Theme::LIGHT_GREY;
            if (s.find("went silent") != string::npos || s.find("Lost tonight") != string::npos ||
                s.find("is lost") != string::npos || s.find("FALLEN") != string::npos ||
                s.find("torn down") != string::npos) cl = Theme::BLOOD_RED;
            else if (s.find("cracking") != string::npos || s.find("storm") != string::npos) cl = Theme::HIGH_ORANGE;
            else if (s.find("quiet night") != string::npos || s.find("rescue helicopters") != string::npos ||
                     s.find("medics") != string::npos || s.find("traders") != string::npos) cl = Theme::SAFE_GREEN;
            else if (s.find("DAY ") == 0) cl = Theme::WARN_AMBER;
            else if (s.find("NIGHT") == 0) cl = Theme::MUTED_GREY;
            else if (s.find("convoy") != string::npos) cl = Theme::HIGH_ORANGE;

            bool dup = (s.find("A hidden carrier") == 0 || s.find("A supply drop") == 0 ||
                        s.find("A squad of stray") == 0 || s.find("A storm is coming") == 0 ||
                        s.find("Looters") == 0 || s.find("Quarantine lifted") == 0 ||
                        s.find("The quarantined refugees") == 0);
            if (!dup) addPending(s, cl);
        }
        pullMessages();

        const vector<RoadHit>& hits = game->lastRoadHits();
        for (const auto& h : hits) {
            MapFx f;
            f.p = {(npos[h.a].x + npos[h.b].x) * 0.5f, (npos[h.a].y + npos[h.b].y) * 0.5f};
            f.t = 1.8f;
            f.maxT = 1.8f;
            f.broken = h.broken;
            fx.push_back(f);
        }

        nightAnim.beginNight(dayNow, c, before, hits, audio, settings.animations);
        mode = MODE_NONE;
        hintShown = false;
        confirming = false;
        convoyOpen = false;
        logScroll = 0;
        setStatus("Night falls across the city network...", Theme::BLOOD_RED);
    }

    void recordOutcome() {
        if (!game->isOver()) return;
        if (!recorded) {
            bool dailyRun = game->level().title.find("DAILY CHALLENGE ") == 0;
            if ((!game->towerHasFallen() && !game->operationFailed()) || dailyRun) {
                board.add(game->makeRecord());
                leaderboardSaveFailed = !board.save(SavePaths::file("leaderboard.txt"));
            }
            lastReward = campaignProgress.award(game->stars(), game->wasRescued());
            optionalObjective.clear();
            optionalObjectiveDone = false;
            newAchievements.clear();

            int target = -1;
            const City& finalCity = game->getCity();
            if (lastChoice == 2 && game->wasRescued()) {
                bool market = false, hospital = false, engineer = false;
                for (int i = 0; i < finalCity.size(); ++i) {
                    bool connected = game->operationReach(finalCity.havenId(), i);
                    if (finalCity.loc(i).type == MARKET && connected) market = true;
                    if (finalCity.loc(i).type == HOSPITAL && connected) hospital = true;
                }
                for (int i = 0; i < game->getSurvivorCount(); ++i) {
                    auto s = game->getSurvivor(i);
                    if (s.role == "Engineer" && s.alive) {
                        int id = finalCity.findByName(s.location);
                        engineer = finalCity.valid(id) && game->operationReach(finalCity.havenId(), id);
                    }
                }
                campaignProgress.recordCorridor(market, engineer, hospital);
            }
            for (int i = 0; i < finalCity.size(); ++i) if (finalCity.loc(i).type == HOSPITAL) { target = i; break; }
            if (target == -1) for (int i = 0; i < finalCity.size(); ++i) if (finalCity.loc(i).type == MARKET) { target = i; break; }
            if (target == -1) {
                int largest = -1;
                for (int i = 0; i < finalCity.size(); ++i) {
                    if (finalCity.loc(i).type != HAVEN && finalCity.loc(i).population > largest) {
                        largest = finalCity.loc(i).population;
                        target = i;
                    }
                }
            }
            if (game->chapterMission() != CH_NONE) {
                optionalObjective = string(game->chapterRequired() ? "Required: " : "Challenge: ") + game->chapterObjectiveName();
                optionalObjectiveDone = game->wasRescued() && game->chapterObjectiveMet();
                if (optionalObjectiveDone) { campaignProgress.points += 3; lastReward += 3; }
                if (game->wasRescued() && game->hasShelterRescue()) {
                    campaignProgress.points += 2; lastReward += 2;
                }
                if (game->wasRescued() && game->chapterObjectiveMet()) {
                    if (game->chapterMission() == CH_QUARANTINE) campaignProgress.recordDecision(CampaignProgress::QUARANTINE_CLEARED);
                    if (game->chapterMission() == CH_SACRIFICE) campaignProgress.recordDecision(CampaignProgress::SACRIFICE_COMPLETED);
                }
            } else if (target != -1) {
                optionalObjective = "Optional: keep " + finalCity.loc(target).name + " safe";
                optionalObjectiveDone = game->wasRescued() && finalCity.loc(target).state != INFECTED;
                if (optionalObjectiveDone) { campaignProgress.points += 3; lastReward += 3; }
            }
            if (game->wasRescued() && campaignProgress.unlockAchievement(0)) newAchievements.push_back("First Rescue");
            if (game->wasRescued() && game->stars() == 3 && campaignProgress.unlockAchievement(1)) newAchievements.push_back("Three-Star Commander");
            if (game->wasRescued() && game->getTotalPopulation() > 0 && game->finalScore() * 100 >= game->getTotalPopulation() * 75 &&
                campaignProgress.unlockAchievement(2)) newAchievements.push_back("Humanity First - 75% population saved");
            bool allSurvivors = game->getSurvivorCount() > 0;
            for (int i = 0; i < game->getSurvivorCount(); ++i) if (!game->getSurvivor(i).alive) allSurvivors = false;
            if (game->wasRescued() && allSurvivors && campaignProgress.unlockAchievement(3)) newAchievements.push_back("No One Left Behind");
            if (game->wasRescued() && game->chapterObjectiveMet()) {
                int bit = game->chapterMission() == CH_QUARANTINE ? 4 : game->chapterMission() == CH_ESCORT ? 5 :
                          game->chapterMission() == CH_SACRIFICE ? 6 : game->chapterMission() == CH_EXTRACTION && game->registeredCount() >= 3 ? 7 : -1;
                if (bit >= 0 && campaignProgress.unlockAchievement(bit))
                    newAchievements.push_back(allAchievements()[bit].title);
            }

            if (lastChoice >= 1 && lastChoice <= LEVEL_COUNT) {
                missionStats.recordResult(lastChoice - 1, game->wasRescued(), game->stars(), game->finalScore());
                campaignSaveFailed = !missionStats.save();
            }
            if (!campaignProgress.save(SavePaths::file("campaign_progress.txt"))) campaignSaveFailed = true;
            recorded = true;
        }
    }

    void toReport() {
        if (!game->isOver()) return;
        recordOutcome();
        screen = SCR_REPORT;
        chapterPrompt = lastChoice == 5 && game->wasRescued();
    }

    void clickPlay(sf::Vector2f m) {
        if (game->isOver() && pending.empty()) { toReport(); return; }
        if (game->isOver()) { flushPending(); return; }

        if (operationsPanel) {
            if (operationClose().rect.contains(m)) { operationsPanel = false; audio.playClick(); return; }
            auto opts = game->operationOptions();
            for (int i = 0; i < static_cast<int>(opts.size()) && i < 6; ++i) {
                if (operationButton(i).rect.contains(m) && opts[i].enabled) {
                    Result r = game->performOperation(opts[i].id);
                    if (r == OK) {
                        audio.playConfirm(); hintShown = false;
                        logNow(game->chapterStatus(), Theme::SAFE_GREEN);
                        setStatus(game->chapterStatus(), Theme::SAFE_GREEN);
                    } else setStatus(resultText(r), Theme::BLOOD_RED);
                    return;
                }
            }
            return;
        }
        if (demolitionReport) {
            if (demolitionCancelButton().rect.contains(m)) {
                demolitionReport = false;
                audio.playClick();
            }
            return;
        }
        if (demolitionPanel) {
            if (demolitionConfirmButton().rect.contains(m)) {
                Result r = game->demolishRoad(demolitionA, demolitionB);
                demolitionPanel = false;
                if (r == OK) {
                    demolitionReport = true;
                    demolitionScroll = 0;
                    mode = MODE_NONE;
                    hintShown = false;
                    audio.playConfirm();
                    string report = "Road demolished. " + to_string(demolitionPreview.strandedPopulation) +
                        " people newly cut off from the Radio Tower.";
                    logNow(report, Theme::WARN_AMBER);
                    setStatus(report, Theme::WARN_AMBER);
                } else setStatus(resultText(r), Theme::BLOOD_RED);
            } else if (demolitionCancelButton().rect.contains(m)) {
                demolitionPanel = false;
                mode = MODE_NONE;
                audio.playClick();
            } else if (demolitionOtherButton().rect.contains(m)) {
                demolitionPanel = false;
                audio.playClick();
            }
            return;
        }

        if (confirming) {
            if (EventPanelUI::confirmYes().rect.contains(m)) { confirming = false; doBlock(cA, cB); }
            else if (EventPanelUI::confirmNo().rect.contains(m)) {
                confirming = false; audio.playClick(); setStatus("Barricade cancelled.", Theme::MUTED_GREY);
            }
            return;
        }

        // Top HUD utility buttons
        if (GameHUDUI::btnGuide().rect.contains(m)) { audio.playClick(); openGuide(); return; }
        if (GameHUDUI::btnHudMenu().rect.contains(m)) { audio.playClick(); screen = SCR_MENU; return; }
        if (GameHUDUI::btnHudSurvivors().rect.contains(m)) { audio.playClick(); screen = SCR_SURVIVORS; return; }
        if (GameHUDUI::btnHudForecast().rect.contains(m)) {
            audio.playClick();
            showForecast = !showForecast;
            setStatus(showForecast ? "Danger Forecast overlay enabled." : "Danger Forecast overlay hidden.", Theme::WARN_AMBER);
            return;
        }

        // Right radio log click reveals pending lines
        if (ThreatPanelUI::survivorScreenBtn().rect.contains(m)) { audio.playClick(); screen = SCR_SURVIVORS; return; }
        if (ThreatPanelUI::radioRect().contains(m)) { flushPending(); return; }

        // Convoy decision card buttons
        if (convoyOpen && game->hasConvoy()) {
            if (EventPanelUI::cvClose().rect.contains(m)) { convoyOpen = false; audio.playClick(); return; }
            if (EventPanelUI::cvQuarantine().rect.contains(m)) {
                Result r = game->quarantineConvoy();
                if (r == OK) { audio.playConfirm(); logNow(game->note(), Theme::SAFE_GREEN); setStatus(game->note(), Theme::SAFE_GREEN); convoyOpen = false; }
                else setStatus(resultText(r), Theme::BLOOD_RED);
                return;
            }
            if (EventPanelUI::cvTurnAway().rect.contains(m)) {
                Result r = game->turnAwayConvoy();
                if (r == OK) { audio.playStatic(); logNow(game->note(), Theme::HIGH_ORANGE); setStatus(game->note(), Theme::HIGH_ORANGE); convoyOpen = false; }
                else setStatus(resultText(r), Theme::BLOOD_RED);
                return;
            }
        }

        // Left Location Panel actions
        LocPanelClick lc = locationPanelUI.handleClick(m);
        if (lc.kind == LocActionKind::SELECT_NODE && lc.a >= 0) {
            selected = lc.a;
            tacticalMapUI.focusOn(npos[lc.a]);
            audio.playClick();
            return;
        }
        if (lc.kind == LocActionKind::PROTECT_NODE && selected >= 0) { doProtect(selected); return; }
        if (lc.kind == LocActionKind::SETTLE_CONVOY && selected >= 0) {
            Result r = game->settleConvoy(selected);
            if (r == OK) { audio.playConfirm(); logNow(game->note(), Theme::SAFE_GREEN); setStatus(game->note(), Theme::SAFE_GREEN); convoyOpen = false; }
            else setStatus(resultText(r), Theme::BLOOD_RED);
            return;
        }
        if (lc.kind == LocActionKind::BLOCK_ROAD)     { tryBlockRoad(lc.a, lc.b); return; }
        if (lc.kind == LocActionKind::REINFORCE_ROAD) { doReinforce(lc.a, lc.b); return; }

        // Bottom Tactical Command Bar
        Button b = GameHUDUI::btnBlock(*game);
        if (b.rect.contains(m)) {
            if (b.enabled) setMode(MODE_BLOCK, "BLOCK: click an open road on the map to barricade it.");
            else setStatus("No orders or barricades remaining.", Theme::BLOOD_RED);
            audio.playClick(); return;
        }
        b = GameHUDUI::btnProtect(*game);
        if (b.rect.contains(m)) {
            if (b.enabled) setMode(MODE_PROTECT, "SOLDIERS: click a SAFE location to garrison soldiers (holds vs 2 attackers).");
            else setStatus("No orders or soldiers remaining.", Theme::BLOOD_RED);
            audio.playClick(); return;
        }
        b = GameHUDUI::btnReinforce(*game);
        if (b.rect.contains(m)) {
            if (b.enabled) setMode(MODE_REINFORCE, "REINFORCE: click a strength-1 barricade to strengthen it.");
            else setStatus("Need a strength-1 barricade, an order, and a soldier.", Theme::BLOOD_RED);
            audio.playClick(); return;
        }
        b = GameHUDUI::btnDemolish(*game);
        if (b.rect.contains(m)) {
            if (b.enabled) setMode(MODE_DEMOLISH, "DEMOLISH: select a road to preview its consequences.");
            else setStatus("Need an order and a remaining mission demolition.", Theme::BLOOD_RED);
            audio.playClick();
            return;
        }
        if (GameHUDUI::btnChokes().rect.contains(m)) {
            showChoke = !showChoke; audio.playClick();
            setStatus(showChoke ? "Choke points highlighted in purple (DFS articulation roads)." : "Choke points hidden.", Theme::PROTECTED_CYAN);
            return;
        }
        if (game->chapterMission() != CH_NONE && GameHUDUI::btnOperations().rect.contains(m)) {
            operationsPanel = true; mode = MODE_NONE; convoyOpen = false; audio.playClick(); return;
        }
        if (game->chapterMission() == CH_NONE && GameHUDUI::btnSurvivors().rect.contains(m)) {
            audio.playClick(); screen = SCR_SURVIVORS; return;
        }
        if (GameHUDUI::btnHint().rect.contains(m)) { doHint(); return; }
        if (GameHUDUI::btnUndo().rect.contains(m)) {
            Action a;
            Result r = game->undo(a);
            hintShown = false;
            audio.playClick();
            setStatus(r == OK ? "Last order undone. Supplies refunded." : resultText(r),
                      r == OK ? Theme::SAFE_GREEN : Theme::BLOOD_RED);
            return;
        }
        b = GameHUDUI::btnConvoy(*game);
        if (b.rect.contains(m)) {
            if (b.enabled) {
                convoyOpen = !convoyOpen; mode = MODE_NONE; audio.playClick();
                if (convoyOpen) setStatus("Click a GREEN location to settle convoy, or Quarantine / Turn Away.", Theme::SAFE_GREEN);
            }
            return;
        }
        b = GameHUDUI::btnEndDay(*game);
        if (b.rect.contains(m) && b.enabled) { doEndDay(); return; }

        // Map camera controls (+ / - / FIT / Mini-map)
        if (TacticalMapUI::inMapViewport(m) && tacticalMapUI.handleOverlayClick(m)) {
            audio.playClick();
            return;
        }

        // Map interactions (world coordinates)
        sf::Vector2f wm = tacticalMapUI.screenToWorld(m);
        const City& c = game->getCity();
        int node = -1;
        if (TacticalMapUI::inMapViewport(m)) {
            for (int i = 0; i < c.size(); ++i) {
                if (TacticalMapUI::overNode(wm, c, npos, bScale, i) && (node == -1 || npos[i].y > npos[node].y)) {
                    node = i;
                }
            }
        }

        if (convoyOpen && game->hasConvoy() && node != -1) {
            Result r = game->settleConvoy(node);
            if (r == OK) {
                audio.playConfirm();
                logNow(game->note(), Theme::SAFE_GREEN);
                setStatus(game->note(), Theme::SAFE_GREEN);
                convoyOpen = false;
                selected = node;
            } else {
                setStatus(resultText(r), Theme::BLOOD_RED);
            }
        } else if (mode == MODE_PROTECT && node != -1) {
            doProtect(node);
        } else if (mode == MODE_DEMOLISH) {
            int a, b;
            if (TacticalMapUI::inMapViewport(m) && roadAt(wm, false, false, a, b)) selectDemolition(a, b);
        } else if (mode == MODE_BLOCK) {
            if (hoverA != -1) tryBlockRoad(hoverA, hoverB);
            else if (node != -1) { selected = node; audio.playClick(); }
        } else if (mode == MODE_REINFORCE) {
            if (hoverA != -1) doReinforce(hoverA, hoverB);
            else if (node != -1) { selected = node; audio.playClick(); }
        } else {
            selected = node;
            if (node != -1) audio.playClick();
        }
    }

    // ======================================================================
    //  Update & Draw
    // ======================================================================
    bool roadAt(sf::Vector2f worldPt, bool wantOpen, bool wantWeak, int& ra, int& rb) {
        const City& c = game->getCity();
        for (int i = 0; i < c.size(); ++i) {
            if (TacticalMapUI::overNode(worldPt, c, npos, bScale, i, 6.f)) return false;
        }
        float best = 16.f / std::max(0.5f, tacticalMapUI.camZoom);
        bool found = false;
        for (int i = 0; i < c.size(); ++i) {
            for (EdgeNode* e = c.roads(i); e != nullptr; e = e->next) {
                if (e->to < i) continue;
                if (wantOpen && e->blocked) continue;
                if (wantWeak && (!e->blocked || e->strength >= 2)) continue;
                float d = distToSegment(worldPt, npos[i], npos[e->to]);
                if (d < best) { best = d; ra = i; rb = e->to; found = true; }
            }
        }
        return found;
    }

    void update(float dt) {
        if (screen == SCR_MENU) mainMenuUI.update(dt, mousePos());
        if (screen == SCR_INTRO) introTimer += dt;
        if (screen != SCR_PLAY) return;

        for (int i = 0; i < MAXLOC; ++i) {
            if (flash[i] > 0.f) flash[i] = max(0.f, flash[i] - dt * 0.6f);
        }
        nightAnim.update(dt, game, audio);
        for (size_t i = 0; i < fx.size(); ++i) fx[i].t -= dt;
        while (!fx.empty() && fx.front().t <= 0.f) fx.erase(fx.begin());

        if (!pending.empty()) {
            pendingTimer -= dt;
            if (pendingTimer <= 0.f) {
                RadioLogRow r = pending.front();
                pending.erase(pending.begin());
                logNow(r.text, r.color);
                pendingTimer = 0.42f + 0.006f * static_cast<float>(r.text.size());
            }
        }

        if (game->isOver()) {
            if (lastChoice == 5 && game->wasRescued() && pending.empty() && nightAnim.progress() <= 0.f) {
                toReport();
                return;
            }
            if (pending.empty() && !overNoticed) {
                overNoticed = true;
                setStatus("Operation concluded. Click anywhere to inspect Mission Report.", Theme::WARN_AMBER);
            }
            return;
        }

        if (!game->hasConvoy()) {
            convoyOpen = false;
        } else if (pending.empty()) {
            Convoy cv = game->currentConvoy();
            int key = cv.id * 2 + (cv.cleared ? 1 : 0);
            if (key != convoyKey) {
                convoyKey = key;
                convoyOpen = true;
                mode = MODE_NONE;
                audio.playAlarm();
                setStatus("Refugee convoy at gates! Click a GREEN location to settle or choose an option.", Theme::SAFE_GREEN);
            }
        }

        if (showChoke) nChoke = game->chokes(chokeA, chokeB);

        hoverA = hoverB = tipA = tipB = hoveredNode = -1;
        sf::Vector2f m = mousePos();
        if (TacticalMapUI::inMapViewport(m) && !TacticalMapUI::overMapControls(m) && !confirming && !demolitionPanel && !demolitionReport) {
            sf::Vector2f wm = tacticalMapUI.screenToWorld(m);
            const City& c = game->getCity();
            for (int i = 0; i < c.size(); ++i) {
                if (TacticalMapUI::overNode(wm, c, npos, bScale, i) &&
                    (hoveredNode == -1 || npos[i].y > npos[hoveredNode].y)) {
                    hoveredNode = i;
                }
            }
            int a, b;
            if (mode == MODE_BLOCK && roadAt(wm, true, false, a, b)) { hoverA = a; hoverB = b; }
            if (mode == MODE_DEMOLISH && roadAt(wm, false, false, a, b)) { hoverA = a; hoverB = b; }
            if (mode == MODE_REINFORCE && roadAt(wm, false, true, a, b)) { hoverA = a; hoverB = b; }
            if (roadAt(wm, false, false, a, b)) { tipA = a; tipB = b; }
        }
    }

    void draw() {
        sf::Vector2f m = mousePos();
        win.clear(Theme::BG_NEAR_BLACK);

        if (screen == SCR_NAME) {
            SubScreensUI::drawCallsign(ui, m, time, settings, playerName);
        } else if (screen == SCR_MENU) {
            mainMenuUI.draw(ui, m, time, settings, playerName, campaignProgress, missionStats, board, dailyChallengeDate(), menuError);
        } else if (screen == SCR_CAMPAIGN) {
            missionSelectUI.draw(ui, m, time, settings, campaignProgress, missionStats, mainMenuUI);
        } else if (screen == SCR_ACHIEVEMENTS) {
            SubScreensUI::drawAchievements(ui, m, time, settings, campaignProgress);
        } else if (screen == SCR_LEADERBOARD) {
            SubScreensUI::drawLeaderboard(ui, m, time, settings, board, playerName, leaderboardPage);
        } else if (screen == SCR_SETTINGS) {
            settingsUI.draw(ui, m, time, settings);
        } else if (screen == SCR_EDITOR) {
            mapEditorUI.draw(ui, editorCity, m, time, settings.animations);
        } else if (screen == SCR_INTRO) {
            EventPanelUI::drawBriefing(ui, *game, m, time, settings, introLines, introTimer, introChars);
        } else if (screen == SCR_GUIDE) {
            FieldGuideUI::draw(ui, m, time, settings.animations, guidePage);
        } else if (screen == SCR_PLAY || screen == SCR_SURVIVORS) {
            float nightProg = nightAnim.progress();
            sf::Vector2f shake = settings.animations ? nightAnim.shakeOffset(time) : sf::Vector2f{0.f, 0.f};

            GameHUDUI::drawTopHUD(ui, *game, m, nightProg > 0.f, showForecast);
            tacticalMapUI.draw(ui, *game, npos, bScale, m, shake, time, settings.animations,
                               selected, hoveredNode, hoverA, hoverB,
                               showForecast, showChoke, chokeA, chokeB, nChoke,
                               hintShown, hintPlan, convoyOpen, flash, fx,
                               nightProg, nightAnim.waves, tipA, tipB, mode == MODE_DEMOLISH,
                               demolitionA, demolitionB, demolitionPanel ? &demolitionPreview : nullptr);
            Button guide = GameHUDUI::btnGuide();
            ui.tacticalButton(guide, guide.rect.contains(m), Theme::NEUTRAL_BLUE, false, 10);
            locationPanelUI.draw(ui, *game, selected, convoyOpen, m, time);
            ThreatPanelUI::draw(ui, *game, m, logRows, logScroll, !pending.empty());
            GameHUDUI::drawBottomBar(ui, *game, m, static_cast<int>(mode), showForecast, showChoke,
                                     status, statusColor, time);

            NightAnimationController::drawNightOverlay(ui, *game, nightProg, nightAnim.nightLabel);
            if (convoyOpen && game->hasConvoy()) EventPanelUI::drawConvoyCard(ui, *game, m);
            if (confirming) EventPanelUI::drawCutoffModal(ui, m, cExtra);
            if (demolitionPanel || demolitionReport) drawDemolitionPanel(m);
            if (operationsPanel) drawOperations(m);
            if (screen == SCR_SURVIVORS) SurvivorPanelUI::draw(ui, *game, m);
        } else if (screen == SCR_REPORT) {
            ResultsScreenUI::draw(ui, *game, m, time, settings, campaignProgress, board,
                                  lastReward, optionalObjective, optionalObjectiveDone, newAchievements,
                                  leaderboardSaveFailed, campaignSaveFailed);
            if (chapterPrompt) ResultsScreenUI::drawChapterPrompt(ui, m);
        }

        win.display();
    }
};

int main() {
    srand(static_cast<unsigned>(std::time(nullptr)));
    try {
        if (!SaveStorage::initialize()) {
            std::cerr << "Could not initialize the shared save folder. Check access to LocalAppData.\n";
            return 1;
        }
        App app;
        if (!app.init()) return 1;
        app.run();
    } catch (const std::exception& e) {
        std::cerr << "Unable to start Zombie Network: " << e.what() << '\n';
        return 1;
    }
    return 0;
}
