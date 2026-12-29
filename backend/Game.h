// ============================================================================
//  Game.h - the GAME ENGINE (backend)
//  Holds the whole state of one game and the rules. It never prints:
//  it returns results, messages and story lines that the frontend shows.
//
//    city ............ graph (adjacency lists)        - City.h
//    undoStack ....... stack of today's orders        - ActionStack.h
//    radio ........... queue of radio messages        - MessageQueue.h
//    convoys ......... queue of refugee convoys       - ConvoyQueue.h
//    journal ......... doubly linked list of events   - EventLog.h
//    hints / par ..... recursive what-if solver       - Simulation.h
//
//  THE RULES IN SHORT
//    * Hold the city until the rescue arrives at the end of day 'rescueDay'.
//      If the Radio Tower is infected, the mission is lost.
//    * Each day you have a few orders: BLOCK a road (barricade), REINFORCE a
//      barricade, PROTECT a location (soldiers), or answer a refugee convoy.
//    * Each night the infection spreads at random along open roads, and
//      barricades next to it may break.
//    * Random events strike in the morning; refugee convoys ask to enter.
// ============================================================================
#ifndef GAME_H
#define GAME_H

#include <vector>
#include "ActionStack.h"
#include "ConvoyQueue.h"
#include "EventLog.h"
#include "Leaderboard.h"
#include "Levels.h"
#include "MessageQueue.h"
#include "Simulation.h"
using namespace std;

enum Result {
    OK, GAME_OVER, NO_ORDERS, NO_BARRICADES, NO_SOLDIERS,
    BAD_LOCATION, NO_ROAD, ALREADY_BLOCKED, NOT_BLOCKED, ALREADY_STRONG,
    NOT_SAFE, NOTHING_TO_UNDO, NO_CONVOY, CANT_SETTLE, NO_DEMOLITIONS, CONTROLLED_GATE
};

inline string resultText(Result r) {
    switch (r) {
        case OK: return "Order confirmed.";
        case GAME_OVER: return "The game is over.";
        case NO_ORDERS: return "No radio time left today. End the day to continue.";
        case NO_BARRICADES: return "You have no barricades left.";
        case NO_SOLDIERS: return "You have no soldiers left.";
        case BAD_LOCATION: return "Unknown location.";
        case NO_ROAD: return "There is no road between those two locations.";
        case ALREADY_BLOCKED: return "That road is already barricaded.";
        case NOT_BLOCKED: return "There is no barricade on that road.";
        case ALREADY_STRONG: return "That barricade is already reinforced.";
        case NOT_SAFE: return "Only a SAFE location can be protected.";
        case NOTHING_TO_UNDO: return "There is nothing to undo today.";
        case NO_CONVOY: return "No convoy is waiting.";
        case CANT_SETTLE: return "They can only settle in a location that is not infected and still connected to the Radio Tower by open roads.";
        case NO_DEMOLITIONS: return "No demolition actions remain this mission.";
        case CONTROLLED_GATE: return "Use Operations to control this crossing.";
    }
    return "";
}

struct DemolitionPreview {
    bool valid = false;
    bool blocked = false;
    int strength = 0, spread = 0;
    int componentsAdded = 0;
    int strandedPopulation = 0;
    int newlyIsolatedPopulation = 0;
    bool towerIsolated = false;
    vector<int> strandedLocations, isolatedLocations, protectedLocations;
    vector<string> strandedSurvivors;
    int infectionLinksRemoved = 0;
    bool evacuationPossible = false;
};

struct OperationOption {
    int id;
    string label;
    bool enabled;
};

// Morning supplies: base supply + bonuses from protected Hospitals / Markets
inline void morningSupply(const City& c, const LevelInfo& L, int& barricades, int& soldiers,
                          int& bonusBar, int& bonusSol) {
    bonusBar = 0;
    bonusSol = 0;
    for (int i = 0; i < c.size(); i++) {
        if (c.loc(i).state != PROTECTED) continue;
        if (c.loc(i).type == HOSPITAL) bonusSol++;
        if (c.loc(i).type == MARKET) bonusBar++;
    }
    barricades += L.dailyBarricades + bonusBar;
    soldiers += L.dailySoldiers + bonusSol;
}

// Plays one whole mission with the real random rules (no events, no convoys).
//   mode 0 = no orders, 1 = the what-if solver gives the orders,
//   mode 2 = a simple bot: protect the riskiest location, else block the front line.
inline int playOut(City c, const LevelInfo& L, int mode) {
    int bar = L.startBarricades, sol = L.startSoldiers;
    int newly[MAXLOC];
    RoadHit hits[MAX_ROADS];
    for (int day = 1; day <= L.rescueDay; day++) {
        if (mode == 1) {
            Plan p = bestPlan(c, L.ordersPerDay, bar, sol, L.rescueDay - day + 1);
            for (int i = 0; i < p.count; i++) {
                applyMove(c, p.moves[i]);
                if (p.moves[i].type == ACTION_BLOCK) bar--;
                else sol--;
            }
        } else if (mode == 2) {
            for (int o = 0; o < L.ordersPerDay; o++) {
                RiskEntry top[MAXLOC];
                int k = topRisk(c, top, 1);
                if (k > 0 && sol > 0) {
                    c.loc(top[0].id).state = PROTECTED;
                    sol--;
                } else if (bar > 0) {
                    Move cand[MAX_CAND];
                    int nc = findCandidates(c, true, false, cand);
                    if (nc > 0) { applyMove(c, cand[0]); bar--; }
                }
            }
        }
        spreadOneTurn(c, 0, false, newly);
        breakBarricades(c, 0, hits);
        if (towerFallen(c)) break;
        int bb, bs;
        morningSupply(c, L, bar, sol, bb, bs);
    }
    return evaluateScore(c);
}

// Average over several runs (the infection is random)
inline int averageScore(const City& c, const LevelInfo& L, int mode, int runs) {
    long long sum = 0;
    for (int i = 0; i < runs; i++) sum += playOut(c, L, mode);
    return (int)(sum / runs);
}

struct SurvivorProfile {
    string name;
    string role;
    string location;
    string ability;
    bool alive;
};

class Game {
private:
    City city;
    LevelInfo info;
    string player;
    int day;
    int ordersLeft;
    int ordersToday;
    int barricades;
    int soldiers;
    int demolitionsLeft;
    bool signalRestored = false;
    bool engineerUpgradeUsed = false;
    bool shelterRescued = false;
    bool sacrificeCut = false;
    int powerChoice = 0, powerDay = 0, escortPosition = -1, registeredSites = 0;
    int hintsUsed;
    bool finished;
    bool towerFell;
    bool rescued;
    int initialPop;       // population at the start
    int totalPop;         // grows when refugees settle
    int doNothingScore;   // average score if the player never gives an order
    int parScore;         // average score of the solver playing by itself

    bool stormTonight;
    bool pendingInfect[MAXLOC];   // refugees carrying the infection (strike tonight)
    bool medicalTeam;             // medics screen future convoys
    int lastConvoyDay;
    int convoySerial;
    int acceptedPeople, turnedPeople;
    string lastNote;

    ActionStack undoStack;
    MessageQueue radio;
    ConvoyQueue convoys;
    bool inQuarantine;
    Convoy quarantined;
    EventLog journal;
    vector<RoadHit> lastHits;     // barricades attacked last night
    SurvivorProfile survivors[3];
    int survivorCount;
    bool survivorStorySeen[3];

    // fake but consistent night-time clock for the story ("02:14 AM")
    string nightTime(int i) const {
        int h = 1 + (day * 3 + i * 2) % 5;
        int m = (day * 17 + i * 23) % 60;
        string hs = (h < 10 ? "0" : "") + to_string(h);
        string ms = (m < 10 ? "0" : "") + to_string(m);
        return hs + ":" + ms + " AM";
    }

    bool protectedHospital() const {
        for (int i = 0; i < city.size(); i++)
            if (city.loc(i).type == HOSPITAL && city.loc(i).state == PROTECTED) return true;
        return false;
    }

    // One-time survivor story beats. These react to the commander's existing
    // decisions, so the story is driven by gameplay rather than random flavor.
    void survivorStory(int index, const string& text) {
        if (index < 0 || index >= survivorCount || survivorStorySeen[index]) return;
        survivorStorySeen[index] = true;
        radio.enqueue(survivors[index].name, text, MSG_SURVIVOR);
        journal.add(day, survivors[index].name + ": " + text);
    }

    // ---- morning messages ---------------------------------------------------
    void queueMorningMessages() {
        // 1) scripted radio calls for this day
        for (int i = 0; i < (int)info.script.size(); i++)
            if (info.script[i].day == day) {
                int kind = (info.script[i].sender == "SGT. RAZA") ? MSG_ADVISOR : MSG_SURVIVOR;
                radio.enqueue(info.script[i].sender, insertName(info.script[i].text, player), kind);
            }

        // A survivor speaks up when their own workplace is directly threatened.
        for (int i = 0; i < survivorCount; i++) {
            int site = survivorLocation(i);
            if (site < 0 || survivors[i].alive == false || survivorStorySeen[i]) continue;
            bool threatenedSite = false;
            for (EdgeNode* e = city.roads(site); e != nullptr; e = e->next)
                if (!e->blocked && city.loc(e->to).state == INFECTED) threatenedSite = true;
            if (threatenedSite) {
                string plea = "Commander " + player + ", the infected are closing in on " +
                    survivors[i].location + ". I can still help, but I need you to hold this place.";
                survivorStory(i, plea);
            }
        }

        // 2) a desperate call from the biggest crowd that is next to the infection
        int pleaId = -1;
        for (int i = 0; i < city.size(); i++) {
            if (city.loc(i).state != SAFE || city.loc(i).type == HAVEN) continue;
            bool threatened = false;
            for (EdgeNode* e = city.roads(i); e != nullptr; e = e->next)
                if (!e->blocked && city.loc(e->to).state == INFECTED) threatened = true;
            if (threatened && (pleaId == -1 || city.loc(i).population > city.loc(pleaId).population)) pleaId = i;
        }
        if (pleaId != -1 && day > 1) {
            static const char* callers[] = {"Ali", "Sana", "Bilal", "Hina", "Usman", "Fatima", "Zain", "Ayesha"};
            string who = string(callers[(day + pleaId) % 8]) + " (" + city.loc(pleaId).name + ")";
            string pop = to_string(city.loc(pleaId).population);
            string text;
            int t = day % 3;
            if (t == 0) text = "Commander " + player + ", they're at the doors of " + city.loc(pleaId).name + "! " + pop + " of us are still inside. Please do something!";
            else if (t == 1) text = "This is " + city.loc(pleaId).name + ". We can hear them in the next street. Are you still there, Commander " + player + "?";
            else text = city.loc(pleaId).name + " calling the Radio Tower... " + pop + " people, and we're running out of time. Tell us what to do.";
            radio.enqueue(who, text, MSG_SURVIVOR);
        }

        // 3) one advisor tip, only when something important is happening
        string tip;
        int h = city.havenId();
        bool towerThreat = false;
        if (h >= 0 && city.loc(h).state == SAFE)
            for (EdgeNode* e = city.roads(h); e != nullptr; e = e->next)
                if (!e->blocked && city.loc(e->to).state == INFECTED) towerThreat = true;

        int weakA = -1, weakB = -1;
        for (int i = 0; i < city.size() && weakA == -1; i++)
            for (EdgeNode* e = city.roads(i); e != nullptr; e = e->next)
                if (e->to > i && e->blocked && e->strength == 1 &&
                    (city.loc(i).state == INFECTED || city.loc(e->to).state == INFECTED)) {
                    weakA = i; weakB = e->to;
                    break;
                }

        int dist[MAXLOC];
        distanceFromInfection(city, dist);
        int hub = -1;
        for (int i = 0; i < city.size(); i++)
            if (city.loc(i).state == SAFE && dist[i] == 1 && city.openDegree(i) >= 4 &&
                (hub == -1 || city.openDegree(i) > city.openDegree(hub))) hub = i;

        int stranded = strandedPopulation(city);
        if (towerThreat)
            tip = "The infection is at the gates of the Radio Tower! If it falls, we lose everything. Protect it or cut the road.";
        else if (stranded > 0)
            tip = to_string(stranded) + " survivors are cut off from the Radio Tower, Commander. Only half of them will make it out.";
        else if (weakA != -1)
            tip = "The barricade between " + city.loc(weakA).name + " and " + city.loc(weakB).name +
                  " is weak and the infection is next to it. Reinforce it, or it may not last the night.";
        else if (hub != -1)
            tip = city.loc(hub).name + " connects " + to_string(city.openDegree(hub)) +
                  " roads and the infection is one step away. If it falls, the spread will explode.";
        else if (barricades == 0 && soldiers == 0)
            tip = "We are out of supplies. A protected Hospital or Market brings more every morning.";
        if (!tip.empty()) radio.enqueue("SGT. RAZA", tip, MSG_ADVISOR);
    }

    // ---- random events (morning) ----------------------------------------------
    void rollEvent(vector<string>& lines) {
        int r = rand() % 100;
        string text;
        if (r < 30) {
            // a hidden carrier: a random SAFE location falls
            int cand[MAXLOC], nc = 0;
            for (int i = 0; i < city.size(); i++)
                if (city.loc(i).state == SAFE && city.loc(i).type != HAVEN) cand[nc++] = i;
            if (nc > 0) {
                int id = cand[rand() % nc];
                city.loc(id).state = INFECTED;
                text = "A hidden carrier was found in " + city.loc(id).name + ". The infection has appeared there!";
                journal.add(day, "A hidden carrier infected " + city.loc(id).name + ".");
                radio.enqueue("ALERT", text, MSG_EVENT);
                lines.push_back(text);
                return;
            }
            r = 40;   // nothing to infect: fall through to a supply drop
        }
        if (r < 60) {
            if (rand() % 2 == 0) {
                int n = 1 + rand() % 2;
                barricades += n;
                text = "A supply drop landed near the tower: +" + to_string(n) + " barricade(s).";
            } else {
                soldiers += 1;
                text = "A squad of stray soldiers reached the tower: +1 soldier.";
            }
        } else if (r < 80) {
            stormTonight = true;
            text = "A storm is coming tonight. The roads will be treacherous: more spread, weaker barricades.";
        } else {
            // looters tear down a barricade
            int a[MAX_ROADS], b[MAX_ROADS], cnt = 0;
            for (int i = 0; i < city.size(); i++)
                for (EdgeNode* e = city.roads(i); e != nullptr; e = e->next)
                    if (e->to > i && e->blocked && cnt < MAX_ROADS) { a[cnt] = i; b[cnt] = e->to; cnt++; }
            if (cnt > 0) {
                int k = rand() % cnt;
                city.setBlocked(a[k], b[k], false);
                text = "Looters tore down the barricade between " + city.loc(a[k]).name + " and " + city.loc(b[k]).name + "!";
                journal.add(day, "Looters destroyed a barricade.");
            } else {
                text = "Looters passed through the city but found nothing to steal.";
            }
        }
        radio.enqueue("ALERT", text, MSG_EVENT);
        lines.push_back(text);
    }

    // ---- refugee convoys ----------------------------------------------------------
    void maybeConvoy() {
        if (info.convoyChance <= 0 || day < 2) return;
        if (!convoys.isEmpty() || inQuarantine) return;
        if (day - lastConvoyDay < 2) return;
        if (rand() % 100 >= info.convoyChance) return;

        Convoy c;
        c.id = ++convoySerial;
        c.size = 100 + (rand() % 5) * 100;
        c.type = rand() % 4;
        c.carrying = rand() % 100 < info.convoyInfect;
        c.cleared = false;
        int r = rand() % 100;
        if (c.carrying) c.clue = (r < 65) ? CLUE_COUGHING : (r < 85 ? CLUE_EVASIVE : CLUE_HEALTHY);
        else c.clue = (r < 70) ? CLUE_HEALTHY : (r < 85 ? CLUE_EVASIVE : CLUE_COUGHING);
        convoys.enqueue(c);
        lastConvoyDay = day;

        string typeLine;
        if (c.type == CV_ENGINEERS) typeLine = "Engineers are among them.";
        else if (c.type == CV_SOLDIERS) typeLine = "Some of them are soldiers.";
        else if (c.type == CV_MEDICS) typeLine = "They have medics with them.";
        else typeLine = "Skilled workers lead the group.";
        radio.enqueue("CONVOY", "Commander " + player + ", " + to_string(c.size) +
                      " refugees from outside the city are at the Radio Tower gates. " + typeLine + " " +
                      convoyClueText(c.clue) + " Will you let them in?", MSG_CONVOY);
    }

    void resolveQuarantine(vector<string>& lines) {
        soldiers++;   // the guarding soldier returns
        inQuarantine = false;
        string text;
        if (quarantined.carrying) {
            text = "The quarantined refugees turned out to be INFECTED. They were turned back at dawn. Good thing you waited.";
            journal.add(day, "A quarantined convoy was found infected and sent away.");
            radio.enqueue("ALERT", text, MSG_EVENT);
        } else {
            quarantined.cleared = true;
            quarantined.clue = CLUE_HEALTHY;
            convoys.enqueue(quarantined);
            text = "Quarantine lifted: the " + to_string(quarantined.size) + " refugees are healthy. They can settle safely.";
            journal.add(day, "A quarantined convoy was found healthy.");
            radio.enqueue("CONVOY", text, MSG_CONVOY);
        }
        lines.push_back(text);
    }

    // convoys that were never answered leave in the night
    void dismissWaitingConvoys(vector<string>& lines) {
        Convoy c;
        while (convoys.dequeue(c)) {
            turnedPeople += c.size;
            lines.push_back("The convoy of " + to_string(c.size) + " refugees waited at the gates, then moved on.");
            journal.add(day, "A convoy of " + to_string(c.size) + " refugees left unanswered.");
        }
    }

    void applyReward(int type) {
        if (type == CV_ENGINEERS) barricades += 2;
        else if (type == CV_SOLDIERS) soldiers += 2;
        else if (type == CV_MEDICS) { soldiers += 1; medicalTeam = true; }
        else { barricades += 1; soldiers += 1; }
    }

    bool hasActiveSurvivorRole(const string& role) const {
        for (int i = 0; i < survivorCount; i++)
            if (survivors[i].role == role && survivors[i].alive) return true;
        return false;
    }

    int survivorLocation(int index) const {
        if (index < 0 || index >= survivorCount) return -1;
        for (int i = 0; i < city.size(); i++)
            if (city.loc(i).name == survivors[index].location) return i;
        return -1;
    }

    void refreshSurvivors() {
        for (int i = 0; i < survivorCount; i++) {
            int id = survivorLocation(i);
            survivors[i].alive = id >= 0 && city.loc(id).state != INFECTED;
        }
    }

    void startMorning(vector<string>& lines) {
        day++;
        ordersLeft = info.ordersPerDay;
        stormTonight = false;
        int bonusBar, bonusSol;
        morningSupply(city, info, barricades, soldiers, bonusBar, bonusSol);
        if (info.chapterMission == CH_POWER) {
            barricades -= bonusBar; soldiers -= bonusSol;
            bonusBar = bonusSol = 0;
        }
        if (info.chapterMission == CH_POWER && powerDay == day - 1 && powerChoice <= 2 && city.valid(powerChoice) &&
            city.loc(powerChoice).state == PROTECTED) {
            if (powerChoice == 1) { ++soldiers; lines.push_back("Hospital power restored: +1 extra soldier."); }
            if (powerChoice == 2) { ++barricades; lines.push_back("Market power restored: +1 extra barricade."); }
        }
        refreshSurvivors();
        if (hasActiveSurvivorRole("Engineer")) {
            barricades++;
            lines.push_back("Faraz Malik reinforced the supply workshop: +1 extra barricade.");
        }
        if (info.hospitalOrderBonus && hasActiveSurvivorRole("Radio Operator")) {
            for (int i = 0; i < city.size(); ++i) {
                if (city.loc(i).type == HOSPITAL && city.loc(i).state == PROTECTED &&
                    operationReach(city.havenId(), i)) {
                    ++ordersLeft;
                    lines.push_back("Hospital and radio link secured: +1 extra order today.");
                    break;
                }
            }
        }
        ordersToday = ordersLeft;
        lines.push_back("DAY " + to_string(day) + " - Morning. Supplies arrive: +" +
                        to_string(info.dailyBarricades + bonusBar) + " barricade(s), +" +
                        to_string(info.dailySoldiers + bonusSol) + " soldier(s).");
        if (bonusSol > 0) lines.push_back("The medics you saved trained " + to_string(bonusSol) + " new soldier(s).");
        if (bonusBar > 0) lines.push_back("The market traders built " + to_string(bonusBar) + " extra barricade(s).");

        if (inQuarantine) resolveQuarantine(lines);
        if (rand() % 100 < info.eventChance) rollEvent(lines);
        if (day == 3 && (info.chapterMission == CH_QUARANTINE || info.chapterMission == CH_SACRIFICE)) {
            lines.push_back("A large infected group is approaching. Spread pressure rises tomorrow night.");
            radio.enqueue("RADIO CONTROL", "A horde is moving through the outer ward. Expect increased pressure on Day 4.", MSG_EVENT);
        }
        maybeConvoy();
        queueMorningMessages();
    }

public:
    // levelInfo comes from buildLevel(), buildRandomLevel() or buildFileLevel()
    Game(const City& startCity, const LevelInfo& levelInfo, const string& playerName) {
        city = startCity;
        info = levelInfo;
        player = playerName;
        day = 1;
        ordersLeft = info.ordersPerDay;
        ordersToday = ordersLeft;
        barricades = info.startBarricades;
        soldiers = info.startSoldiers;
        demolitionsLeft = info.demolitionLimit;
        escortPosition = info.operationStart;
        hintsUsed = 0;
        finished = false;
        towerFell = false;
        rescued = false;
        stormTonight = false;
        medicalTeam = false;
        inQuarantine = false;
        lastConvoyDay = -5;
        convoySerial = 0;
        acceptedPeople = 0;
        turnedPeople = 0;
        for (int i = 0; i < MAXLOC; i++) pendingInfect[i] = false;
        initialPop = city.totalPopulation();
        totalPop = initialPop;

        survivorCount = 0;
        for (int i = 0; i < 3; i++) survivorStorySeen[i] = false;
        int hospitalId = -1, marketId = -1, havenId = city.havenId();
        for (int i = 0; i < city.size(); i++) {
            if (city.loc(i).type == HOSPITAL && hospitalId < 0) hospitalId = i;
            if (city.loc(i).type == MARKET && marketId < 0) marketId = i;
        }
        if (hospitalId >= 0) {
            survivors[survivorCount++] = {"Dr. Amina Shah", "Doctor", city.loc(hospitalId).name,
                "Screens refugee convoys when the Hospital is safe.", city.loc(hospitalId).state != INFECTED};
        }
        if (marketId >= 0) {
            survivors[survivorCount++] = {"Faraz Malik", "Engineer", city.loc(marketId).name,
                "Provides one additional barricade each morning while the Market survives.", city.loc(marketId).state != INFECTED};
        }
        if (havenId >= 0) {
            survivors[survivorCount++] = {"Hassan Qureshi", "Radio Operator", city.loc(havenId).name,
                "On Hard and Extreme, grants one extra morning order when the Hospital is protected and connected.", city.loc(havenId).state != INFECTED};
        }

        // targets: the better of the solver and a simple bot (par), and what
        // "doing nothing" scores. All are averages over several random runs.
        if (info.endlessMode) {
            parScore = city.totalPopulation();
            doNothingScore = 0;
        } else {
            int solverAvg = averageScore(city, info, 1, 10);
            int botAvg = averageScore(city, info, 2, 20);
            parScore = solverAvg > botAvg ? solverAvg : botAvg;
            doNothingScore = averageScore(city, info, 0, 20);
            if (parScore < doNothingScore) parScore = doNothingScore;
        }

        journal.add(day, "Commander " + player + " took control of the Radio Tower.");
        queueMorningMessages();
    }

    // ---- read-only information for the frontend --------------------------
    const City& getCity() const { return city; }
    const LevelInfo& level() const { return info; }
    const string& playerName() const { return player; }
    const EventLog& log() const { return journal; }
    int getDay() const { return day; }
    int getRescueDay() const { return info.rescueDay; }
    bool isEndlessMode() const { return info.endlessMode; }
    int daysLeft() const { return info.rescueDay - day + 1; }     // including today
    int getOrdersLeft() const { return ordersLeft; }
    int getOrdersToday() const { return ordersToday; }
    int getBarricades() const { return barricades; }
    int getSoldiers() const { return soldiers; }
    int getDemolitionsLeft() const { return demolitionsLeft; }
    ChapterMission chapterMission() const { return info.chapterMission; }
    int convoyPosition() const { return escortPosition; }
    int poweredFacility() const { return info.chapterMission == CH_POWER && powerDay == day ? (powerChoice == 3 ? 6 : powerChoice) : -1; }
    bool siteRegistered(int site) const {
        for (int i = 0; i < static_cast<int>(info.evacuationSites.size()); ++i)
            if (info.evacuationSites[i] == site && (registeredSites & (1 << i))) return true;
        return false;
    }
    bool hasShelterRescue() const { return shelterRescued; }

    bool isControlledGate(int a, int b) const {
        return info.chapterMission == CH_FLOODGATE &&
            ((a == info.gateA && b == info.gateB) || (b == info.gateA && a == info.gateB));
    }

    bool operationReach(int source, int target) const {
        if (!city.valid(source) || !city.valid(target)) return false;
        bool seen[MAXLOC]{};
        demolitionReach(source, -1, -1, 1, seen);
        return seen[target];
    }

    int registeredCount() const {
        int count = 0;
        for (int i = 0; i < static_cast<int>(info.evacuationSites.size()); ++i)
            if ((registeredSites & (1 << i)) && operationReach(city.havenId(), info.evacuationSites[i])) ++count;
        return count;
    }

    bool chapterObjectiveMet() const {
        switch (info.chapterMission) {
            case CH_SIGNAL: return signalRestored;
            case CH_POWER: return powerChoice != 0;
            case CH_QUARANTINE: {
                int h = city.havenId();
                if (!city.valid(h)) return false;
                bool open[MAXLOC]{};
                IntQueue queue;
                open[h] = true; queue.enqueue(h);
                int u;
                while (queue.dequeue(u))
                    for (EdgeNode* e = city.roads(u); e; e = e->next)
                        if (!e->blocked && !open[e->to]) { open[e->to] = true; queue.enqueue(e->to); }
                for (int i = 0; i < city.size(); ++i)
                    if (city.loc(i).state == INFECTED && open[i]) return false;
                for (int i = 0; i < survivorCount; ++i) {
                    int id = survivorLocation(i);
                    if (city.valid(id) && city.loc(id).state != INFECTED && !operationReach(h, id)) return false;
                }
                return true;
            }
            case CH_ESCORT: return escortPosition == info.operationTarget;
            case CH_FLOODGATE: return city.hasRoad(info.gateA, info.gateB) && city.isBlocked(info.gateA, info.gateB);
            case CH_SACRIFICE:
                return sacrificeCut && operationReach(city.havenId(), 1);
            case CH_EXTRACTION: return registeredCount() >= 2;
            default: return false;
        }
    }

    bool chapterRequired() const {
        return info.chapterMission == CH_SIGNAL || info.chapterMission == CH_ESCORT ||
               info.chapterMission == CH_EXTRACTION;
    }

    string chapterObjectiveName() const {
        switch (info.chapterMission) {
            case CH_SIGNAL: return "Restore relay signal";
            case CH_POWER: return "Allocate facility power";
            case CH_QUARANTINE: return "Isolate infection and connect survivors";
            case CH_ESCORT: return "Escort convoy to Tower";
            case CH_FLOODGATE: return "Close the controlled crossing";
            case CH_SACRIFICE: return "Sacrifice a road and retain Hospital access";
            case CH_EXTRACTION: return "Register two evacuation sites";
            default: return "";
        }
    }

    string chapterStatus() const {
        switch (info.chapterMission) {
            case CH_SIGNAL: return signalRestored ? "Relay online." : "Relay offline. Restore it from a safe Tower route.";
            case CH_POWER: return powerDay != day ? "No power allocated today." :
                powerChoice == 1 ? "Hospital powered." : powerChoice == 2 ? "Market powered." : "West Gate shielded tonight.";
            case CH_QUARANTINE: return chapterObjectiveMet() ? "Infected region isolated; survivors connected." : "Isolate infection while keeping named survivors connected.";
            case CH_ESCORT: return escortPosition < 0 ? "Convoy lost." : "Convoy at " + city.loc(escortPosition).name + ".";
            case CH_FLOODGATE: return !city.hasRoad(info.gateA, info.gateB) ? "Crossing demolished." :
                city.isBlocked(info.gateA, info.gateB) ? "Crossing closed." : "Crossing open.";
            case CH_SACRIFICE: return chapterObjectiveMet() ? "Infection route cut; Hospital connected." : "Cut an infection route and keep the Hospital connected.";
            case CH_EXTRACTION: return to_string(registeredCount()) + "/2 registered sites currently connected.";
            default: return "";
        }
    }

    vector<OperationOption> operationOptions() const {
        vector<OperationOption> out;
        bool can = !finished && ordersLeft > 0;
        switch (info.chapterMission) {
            case CH_SIGNAL:
                out.push_back({1, "Restore relay signal", can && !signalRestored && operationReach(city.havenId(), info.operationStart)});
                break;
            case CH_POWER:
                for (int i = 1; i <= 2; ++i)
                    out.push_back({i, i == 1 ? "Power Hospital" : "Power Market",
                        can && powerDay != day && city.valid(i) && city.loc(i).state != INFECTED && operationReach(city.havenId(), i)});
                out.push_back({3, "Shield West Gate tonight", can && powerDay != day &&
                    city.valid(6) && operationReach(city.havenId(), 6)});
                break;
            case CH_ESCORT:
                if (city.valid(escortPosition) && escortPosition != info.operationTarget)
                    for (EdgeNode* e = city.roads(escortPosition); e; e = e->next)
                        out.push_back({100 + e->to, "Move to " + city.loc(e->to).name,
                            can && !e->blocked && city.loc(e->to).state != INFECTED && city.loc(escortPosition).state != INFECTED});
                break;
            case CH_FLOODGATE:
                if (city.hasRoad(info.gateA, info.gateB))
                    out.push_back({4, city.isBlocked(info.gateA, info.gateB) ? "Open crossing" : "Close crossing", can});
                break;
            case CH_EXTRACTION:
                for (int i = 0; i < static_cast<int>(info.evacuationSites.size()); ++i) {
                    int site = info.evacuationSites[i];
                    if (city.valid(site)) out.push_back({200 + i, "Register " + city.loc(site).name,
                        can && !(registeredSites & (1 << i)) && operationReach(city.havenId(), site)});
                }
                break;
            default: break;
        }
        if (city.valid(info.rescueSite)) {
            int site = info.rescueSite;
            int people = min(100, city.loc(site).population);
            out.push_back({300, "Evacuate " + to_string(people) + " from " + city.loc(site).name,
                can && !shelterRescued && people > 0 && operationReach(city.havenId(), site)});
        }
        return out;
    }

    Result performOperation(int id) {
        if (finished) return GAME_OVER;
        if (ordersLeft <= 0) return NO_ORDERS;
        bool allowed = false;
        for (const auto& option : operationOptions()) if (option.id == id && option.enabled) allowed = true;
        if (!allowed) return BAD_LOCATION;
        Action act;
        act.type = ACTION_CHAPTER; act.a = id; act.b = -1;
        act.oldPower = powerChoice; act.oldPowerDay = powerDay;
        act.oldEscort = escortPosition; act.oldSites = registeredSites; act.oldSignal = signalRestored;
        if (info.chapterMission == CH_SIGNAL) signalRestored = true;
        if (info.chapterMission == CH_POWER) { powerChoice = id; powerDay = day; }
        if (info.chapterMission == CH_ESCORT) escortPosition = id - 100;
        if (info.chapterMission == CH_FLOODGATE && id == 4) {
            act.roadBlocked = city.isBlocked(info.gateA, info.gateB);
            act.roadStrength = city.strength(info.gateA, info.gateB);
            city.setBlocked(info.gateA, info.gateB, !act.roadBlocked);
        }
        if (info.chapterMission == CH_EXTRACTION) registeredSites |= 1 << (id - 200);
        if (id == 300) {
            int site = info.rescueSite, haven = city.havenId();
            act.rescuedPopulation = min(100, city.loc(site).population);
            city.loc(site).population -= act.rescuedPopulation;
            city.loc(haven).population += act.rescuedPopulation;
            shelterRescued = true;
        }
        undoStack.push(act);
        --ordersLeft;
        journal.add(day, "Operation completed. " + chapterStatus());
        return OK;
    }
    int getHintsUsed() const { return hintsUsed; }
    int getInitialPopulation() const { return initialPop; }
    int getTotalPopulation() const { return totalPop; }
    int getParScore() const { return parScore; }
    int getDoNothingScore() const { return doNothingScore; }
    bool isOver() const { return finished; }
    bool wasRescued() const { return rescued; }
    bool towerHasFallen() const { return towerFell; }
    bool operationFailed() const { return finished && !rescued && !towerFell && !info.endlessMode; }
    bool hasMedicalTeam() const { return medicalTeam; }
    bool stormWarning() const { return stormTonight; }
    int getAcceptedPeople() const { return acceptedPeople; }
    int getTurnedPeople() const { return turnedPeople; }
    const string& note() const { return lastNote; }
    const vector<RoadHit>& lastRoadHits() const { return lastHits; }
    int getSurvivorCount() const { return survivorCount; }
    SurvivorProfile getSurvivor(int index) const {
        SurvivorProfile empty = {"Unknown", "Unknown", "Unknown", "", false};
        if (index < 0 || index >= survivorCount) return empty;
        SurvivorProfile result = survivors[index];
        int id = survivorLocation(index);
        result.alive = id >= 0 && city.loc(id).state != INFECTED;
        return result;
    }

    // 0..100, or -1 if no convoy has been decided yet
    int humanityPercent() const {
        int all = acceptedPeople + turnedPeople;
        if (all == 0) return -1;
        return acceptedPeople * 100 / all;
    }

    string intro() const { return insertName(info.intro, player); }

    // radio messages waiting to be shown (frontend dequeues them in order)
    bool nextMessage(Message& m) { return radio.dequeue(m); }

    int currentScore() const { return evaluateScore(city); }
    int scoreIfIdle() const { return simulateToEnd(city, daysLeft()); }   // worst case, no more orders
    int stranded() const { return strandedPopulation(city); }

    int riskReport(RiskEntry out[], int k) const { return topRisk(city, out, k); }
    int zones(int zoneOf[]) const { return safeZones(city, zoneOf); }
    int routeToTower(int from, int path[]) const { return evacuationRoute(city, from, path); }
    int chokes(int a[], int b[]) const { return findChokeRoads(city, a, b); }

    // Traverse the existing graph while treating one undirected edge as absent.
    // mode 0 counts physical components, 1 follows evacuation rules,
    // and 2 follows the infection forecast (open roads, no garrisons).
    void demolitionReach(int source, int a, int b, int mode, bool seen[]) const {
        if (!city.valid(source) || (mode == 1 && city.loc(source).state == INFECTED)) return;
        IntQueue queue;
        seen[source] = true;
        queue.enqueue(source);
        int u;
        while (queue.dequeue(u)) {
            for (EdgeNode* e = city.roads(u); e; e = e->next) {
                int v = e->to;
                if ((u == a && v == b) || (u == b && v == a) || seen[v]) continue;
                if (mode != 0 && e->blocked) continue;
                if (mode == 1 && city.loc(v).state == INFECTED) continue;
                if (mode == 2 && city.loc(v).state == PROTECTED) continue;
                seen[v] = true;
                queue.enqueue(v);
            }
        }
    }

    int demolitionComponents(int a, int b) const {
        bool seen[MAXLOC]{};
        int count = 0;
        for (int i = 0; i < city.size(); ++i) if (!seen[i]) {
            ++count;
            demolitionReach(i, a, b, 0, seen);
        }
        return count;
    }

    DemolitionPreview previewDemolition(int a, int b) const {
        DemolitionPreview p;
        if (a == b || !city.hasRoad(a, b)) return p;
        p.valid = true;
        p.blocked = city.isBlocked(a, b);
        p.strength = city.strength(a, b);
        p.spread = city.spread(a, b);
        p.componentsAdded = demolitionComponents(a, b) - demolitionComponents(-1, -1);
        bool before[MAXLOC]{}, after[MAXLOC]{};
        int haven = city.havenId();
        demolitionReach(haven, -1, -1, 1, before);
        demolitionReach(haven, a, b, 1, after);
        for (int i = 0; i < city.size(); ++i) {
            if (before[i] && !after[i]) {
                p.strandedLocations.push_back(i);
                p.strandedPopulation += city.loc(i).population;
            }
        }
        if (city.valid(haven)) {
            int beforeCount = 0, afterCount = 0;
            for (int i = 0; i < city.size(); ++i) {
                if (before[i]) ++beforeCount;
                if (after[i]) ++afterCount;
            }
            p.towerIsolated = beforeCount > 1 && afterCount == 1;
        }
        // The smaller physical component may already have been disconnected.
        if (p.componentsAdded > 0) {
            bool sideA[MAXLOC]{}, sideB[MAXLOC]{}, old[MAXLOC]{};
            demolitionReach(a, a, b, 0, sideA);
            demolitionReach(b, a, b, 0, sideB);
            demolitionReach(a, -1, -1, 0, old);
            bool havenOnA = city.valid(haven) && sideA[haven];
            bool havenOnB = city.valid(haven) && sideB[haven];
            // Report the side separated from the tower; for an already
            // disconnected district, report the B side of the split.
            for (int i = 0; i < city.size(); ++i)
                if (old[i] && ((havenOnB && sideA[i]) || (!havenOnB && sideB[i]))) {
                    p.isolatedLocations.push_back(i);
                    p.newlyIsolatedPopulation += city.loc(i).population;
                }
        }
        bool infectedBefore[MAXLOC]{}, infectedAfter[MAXLOC]{};
        for (int i = 0; i < city.size(); ++i) if (city.loc(i).state == INFECTED) {
            demolitionReach(i, -1, -1, 2, infectedBefore);
            demolitionReach(i, a, b, 2, infectedAfter);
        }
        for (int i = 0; i < city.size(); ++i)
            if (infectedBefore[i] && !infectedAfter[i] && city.loc(i).state != INFECTED)
                p.protectedLocations.push_back(i);
        if (!p.blocked && ((city.loc(a).state == INFECTED && city.loc(b).state == SAFE) ||
                           (city.loc(b).state == INFECTED && city.loc(a).state == SAFE)))
            p.infectionLinksRemoved = 1;
        for (int i = 0; i < survivorCount; ++i) {
            int id = survivorLocation(i);
            if (city.valid(id) && before[id] && !after[id])
                p.strandedSurvivors.push_back(survivors[i].name);
        }
        p.evacuationPossible = !p.strandedLocations.empty();
        return p;
    }

    Result demolishRoad(int a, int b) {
        if (finished) return GAME_OVER;
        if (!city.valid(a) || !city.valid(b)) return BAD_LOCATION;
        if (a == b || !city.hasRoad(a, b)) return NO_ROAD;
        if (ordersLeft <= 0) return NO_ORDERS;
        if (demolitionsLeft <= 0) return NO_DEMOLITIONS;
        DemolitionPreview preview = previewDemolition(a, b);
        Action act;
        act.type = ACTION_DEMOLISH; act.a = a; act.b = b;
        act.roadBlocked = preview.blocked; act.roadStrength = preview.strength;
        act.oldSacrifice = sacrificeCut;
        act.roadSpread = preview.spread;
        act.roadIndexA = city.roadIndex(a, b); act.roadIndexB = city.roadIndex(b, a);
        if (!city.removeRoad(a, b)) return NO_ROAD;
        if (preview.infectionLinksRemoved > 0 || !preview.protectedLocations.empty()) sacrificeCut = true;
        undoStack.push(act);
        --ordersLeft; --demolitionsLeft;
        string report = "Road " + city.loc(a).name + " - " + city.loc(b).name + " demolished. " +
            to_string(preview.strandedPopulation) + " people newly cut off from the Radio Tower.";
        journal.add(day, report);
        return OK;
    }

    // How many MORE survivors would be cut off if this road were blocked?
    int previewBlock(int a, int b) const {
        if (!city.hasRoad(a, b)) return 0;
        City t = city;
        t.setBlocked(a, b, true);
        return strandedPopulation(t) - strandedPopulation(city);
    }

    // ---- orders -----------------------------------------------------------
    Result blockRoad(int a, int b) {
        if (finished) return GAME_OVER;
        if (!city.valid(a) || !city.valid(b)) return BAD_LOCATION;
        if (isControlledGate(a, b)) return CONTROLLED_GATE;
        if (ordersLeft == 0) return NO_ORDERS;
        if (!city.hasRoad(a, b)) return NO_ROAD;
        if (city.isBlocked(a, b)) return ALREADY_BLOCKED;
        if (barricades == 0) return NO_BARRICADES;
        city.setBlocked(a, b, true);
        Action act;
        act.type = ACTION_BLOCK; act.a = a; act.b = b;
        if (info.engineerTraining && !engineerUpgradeUsed) {
            city.setStrength(a, b, 2);
            engineerUpgradeUsed = true;
            act.usedEngineerUpgrade = true;
        }
        undoStack.push(act);
        ordersLeft--;
        barricades--;
        journal.add(day, "Road " + city.loc(a).name + " - " + city.loc(b).name + " barricaded.");
        return OK;
    }

    // costs 1 order and 1 soldier (they guard the barricade): strength 1 -> 2
    Result reinforce(int a, int b) {
        if (finished) return GAME_OVER;
        if (!city.valid(a) || !city.valid(b)) return BAD_LOCATION;
        if (isControlledGate(a, b)) return CONTROLLED_GATE;
        if (ordersLeft == 0) return NO_ORDERS;
        if (!city.hasRoad(a, b)) return NO_ROAD;
        if (!city.isBlocked(a, b)) return NOT_BLOCKED;
        if (city.strength(a, b) >= 2) return ALREADY_STRONG;
        if (soldiers == 0) return NO_SOLDIERS;
        city.setStrength(a, b, 2);
        Action act;
        act.type = ACTION_REINFORCE; act.a = a; act.b = b;
        undoStack.push(act);
        ordersLeft--;
        soldiers--;
        journal.add(day, "Barricade " + city.loc(a).name + " - " + city.loc(b).name + " reinforced.");
        return OK;
    }

    Result protect(int id) {
        if (finished) return GAME_OVER;
        if (!city.valid(id)) return BAD_LOCATION;
        if (ordersLeft == 0) return NO_ORDERS;
        if (city.loc(id).state != SAFE) return NOT_SAFE;
        if (soldiers == 0) return NO_SOLDIERS;
        city.loc(id).state = PROTECTED;
        Action act;
        act.type = ACTION_PROTECT; act.a = id; act.b = -1;
        undoStack.push(act);
        ordersLeft--;
        soldiers--;
        journal.add(day, "Soldiers sent to hold " + city.loc(id).name + ".");
        return OK;
    }

    // Undo the last order of TODAY (stack: last in, first out)
    Result undo(Action& undone) {
        if (finished) return GAME_OVER;
        if (!undoStack.pop(undone)) return NOTHING_TO_UNDO;
        if (undone.type == ACTION_BLOCK) {
            city.setBlocked(undone.a, undone.b, false);
            barricades++;
            if (undone.usedEngineerUpgrade) engineerUpgradeUsed = false;
        } else if (undone.type == ACTION_REINFORCE) {
            city.setStrength(undone.a, undone.b, 1);
            soldiers++;
        } else if (undone.type == ACTION_CHAPTER) {
            powerChoice = undone.oldPower; powerDay = undone.oldPowerDay;
            escortPosition = undone.oldEscort; registeredSites = undone.oldSites; signalRestored = undone.oldSignal;
            if (info.chapterMission == CH_FLOODGATE && undone.a == 4) {
                city.setBlocked(info.gateA, info.gateB, undone.roadBlocked);
                city.setStrength(info.gateA, info.gateB, undone.roadStrength);
            }
            if (undone.a == 300) {
                city.loc(info.rescueSite).population += undone.rescuedPopulation;
                city.loc(city.havenId()).population -= undone.rescuedPopulation;
                shelterRescued = false;
            }
        } else if (undone.type == ACTION_DEMOLISH) {
            city.restoreRoad(undone.a, undone.b, undone.roadBlocked, undone.roadStrength,
                             undone.roadSpread, undone.roadIndexA, undone.roadIndexB);
            ++demolitionsLeft;
            sacrificeCut = undone.oldSacrifice;
        } else {
            city.loc(undone.a).state = SAFE;
            soldiers++;
        }
        ordersLeft++;
        journal.removeLast();
        return OK;
    }

    // Best orders for today (recursive what-if search). Each hint costs a star.
    Plan hint() {
        hintsUsed++;
        return bestPlan(city, ordersLeft, barricades, soldiers, daysLeft());
    }

    // ---- migration -----------------------------------------------------------
    bool hasConvoy() const { return !convoys.isEmpty(); }
    bool convoyInQuarantine() const { return inQuarantine; }

    Convoy currentConvoy() const {
        Convoy c;
        c.id = 0; c.size = 0; c.type = 0; c.carrying = false; c.clue = CLUE_HEALTHY; c.cleared = false;
        convoys.peek(c);
        return c;
    }

    // Refugees may settle in any location that is not infected, is not the
    // Radio Tower, and can be reached from the Tower over open roads (BFS).
    bool canSettle(int loc) const {
        if (!city.valid(loc) || city.loc(loc).state == INFECTED || loc == city.havenId()) return false;
        bool reach[MAXLOC];
        reachFromHaven(city, reach);
        return reach[loc];
    }

    // Settle the convoy in 'loc' (costs 1 order).
    //   benefit : their people are added to the location (score) + supplies
    //   drawback: if they carry the infection, the location falls tonight
    //             (a protected Hospital or a medical team may catch them first)
    Result settleConvoy(int loc) {
        if (finished) return GAME_OVER;
        if (convoys.isEmpty()) return NO_CONVOY;
        if (ordersLeft == 0) return NO_ORDERS;
        if (!city.valid(loc)) return BAD_LOCATION;
        if (!canSettle(loc)) return CANT_SETTLE;

        Convoy c;
        convoys.dequeue(c);
        ordersLeft--;

        if (c.carrying && (medicalTeam || protectedHospital() || (hasActiveSurvivorRole("Doctor"))) && rand() % 100 < 50) {
            lastNote = "The medics screened the refugees and found the infection. They were sent away before they could spread it.";
            journal.add(day, "Medics caught an infected convoy at the gates.");
            for (int i = 0; i < survivorCount; i++)
                if (survivors[i].role == "Doctor" && survivors[i].alive)
                    radio.enqueue(survivors[i].name, "We caught it in time. Those people were sick, Commander. I hate turning them away, but we may have saved the whole district.", MSG_SURVIVOR);
            return OK;
        }
        Location& L = city.loc(loc);
        L.population += c.size;
        L.refugees += c.size;
        totalPop += c.size;
        acceptedPeople += c.size;
        applyReward(c.type);
        if (c.carrying) pendingInfect[loc] = true;
        lastNote = to_string(c.size) + " refugees settled in " + L.name + ". Reward: " + convoyRewardText(c.type) + ".";
        journal.add(day, to_string(c.size) + " refugees settled in " + L.name + ".");
        for (int i = 0; i < survivorCount; i++)
            if (survivors[i].role == "Engineer" && survivors[i].alive)
                radio.enqueue(survivors[i].name, "I'll put the new arrivals to work repairing the market defenses. Give them a safe place and they'll help us hold the line.", MSG_SURVIVOR);
        return OK;
    }

    // Hold the convoy outside for one night (1 order, and 1 soldier until morning).
    // Tomorrow the truth is revealed.
    Result quarantineConvoy() {
        if (finished) return GAME_OVER;
        if (convoys.isEmpty()) return NO_CONVOY;
        if (ordersLeft == 0) return NO_ORDERS;
        if (soldiers == 0) return NO_SOLDIERS;
        convoys.dequeue(quarantined);
        inQuarantine = true;
        ordersLeft--;
        soldiers--;
        lastNote = "The convoy is held outside the gates for the night. You will know more at dawn.";
        journal.add(day, "A convoy was put in quarantine.");
        return OK;
    }

    Result turnAwayConvoy() {
        if (finished) return GAME_OVER;
        Convoy c;
        if (!convoys.dequeue(c)) return NO_CONVOY;
        turnedPeople += c.size;
        lastNote = "You turned the " + to_string(c.size) + " refugees away. They disappear into the dark.";
        journal.add(day, "A convoy of " + to_string(c.size) + " refugees was turned away.");
        for (int i = 0; i < survivorCount; i++)
            if (survivors[i].role == "Radio Operator" && survivors[i].alive)
                radio.enqueue(survivors[i].name, "I logged their last signal. We cannot save everyone, Commander. I'll keep listening in case they call again.", MSG_SURVIVOR);
        return OK;
    }

    // ---- night + next morning ---------------------------------------------
    // Returns the story lines of the night and the morning report.
    vector<string> endDay() {
        vector<string> lines;
        if (finished) return lines;
        lastHits.clear();

        dismissWaitingConvoys(lines);
        lines.insert(lines.begin(), "NIGHT " + to_string(day) + " ...");
        undoStack.clear();       // undo only works inside one day
        int storm = stormTonight ? STORM_BONUS : 0;
        if (day == 4 && (info.chapterMission == CH_QUARANTINE || info.chapterMission == CH_SACRIFICE)) {
            storm += 15;
            lines.push_back("HORDE SURGE: infection pressure is elevated tonight.");
        }
        if (stormTonight) lines.push_back("The storm rages over the city.");

        int lost = 0;
        // refugees that carried the infection
        for (int i = 0; i < city.size(); i++)
            if (pendingInfect[i]) {
                pendingInfect[i] = false;
                if (city.loc(i).state != INFECTED) {
                    city.loc(i).state = INFECTED;
                    lost += city.loc(i).population;
                    lines.push_back("The refugees in " + city.loc(i).name + " were carrying the infection. " +
                                    city.loc(i).name + " is lost.");
                    journal.add(day, city.loc(i).name + " fell: the refugees were infected.");
                }
            }

        // the infection spreads
        int newly[MAXLOC];
        bool wasHeld[MAXLOC];
        for (int i = 0; i < MAXLOC; i++) wasHeld[i] = (i < city.size() && city.loc(i).state == PROTECTED);
        int shield = info.chapterMission == CH_POWER && powerDay == day && powerChoice == 3 ? 6 : -1;
        int cnt = spreadOneTurn(city, storm, false, newly, shield);
        if (info.chapterMission == CH_ESCORT && city.valid(escortPosition) && city.loc(escortPosition).state == INFECTED) {
            escortPosition = -1;
            lines.push_back("The convoy was lost to the infection. The escort can no longer reach the Tower.");
            journal.add(day, "The escorted convoy was lost.");
        }
        for (int i = 0; i < cnt; i++) {
            const Location& L = city.loc(newly[i]);
            lost += L.population;
            if (wasHeld[newly[i]])
                lines.push_back("The soldiers at " + L.name + " were OVERRUN by attacks from several sides. " +
                                to_string(L.population) + " people were inside.");
            else
                lines.push_back(L.name + " went silent at " + nightTime(i) + ". " +
                                to_string(L.population) + " people were inside.");
            journal.add(day, L.name + " fell during the night (" + to_string(L.population) + " people).");
        }
        for (int si = 0; si < survivorCount; si++) {
            int sid = survivorLocation(si);
            if (sid >= 0 && city.loc(sid).state == INFECTED && survivors[si].alive) {
                survivors[si].alive = false;
                lines.push_back("SURVIVOR LOST: " + survivors[si].name + " was last heard from at " + survivors[si].location + ". Their ability is gone.");
                journal.add(day, survivors[si].name + " was lost at " + survivors[si].location + ".");
            }
        }
        if (lost == 0) lines.push_back("A quiet night. Nothing fell.");
        else lines.push_back("Lost tonight: " + to_string(lost) + " people.");

        // barricades are attacked
        RoadHit hits[MAX_ROADS];
        int nh = breakBarricades(city, storm, hits);
        for (int i = 0; i < nh; i++) {
            lastHits.push_back(hits[i]);
            string nm = city.loc(hits[i].a).name + " and " + city.loc(hits[i].b).name;
            if (hits[i].broken) {
                lines.push_back("The barricade between " + nm + " was torn down!");
                journal.add(day, "The barricade between " + nm + " broke.");
            } else {
                lines.push_back("The barricade between " + nm + " is cracking.");
            }
        }

        // lost mission?
        if (towerFallen(city)) {
            finished = true;
            towerFell = true;
            lines.push_back("THE RADIO TOWER HAS FALLEN. The last voice of the city goes silent.");
            journal.add(day, "The Radio Tower fell. Mission failed.");
            return lines;
        }
        // Endless mode has no scheduled rescue. Every new day the roads become
        // more dangerous, increasing their spread chance by two percentage points.
        if (info.endlessMode) {
            startMorning(lines);
            for (int a = 0; a < city.size(); ++a)
                for (EdgeNode* e = city.roads(a); e != nullptr; e = e->next)
                    if (e->to > a) {
                        int chance = city.spread(a, e->to);
                        city.setSpread(a, e->to, min(90, chance + 2));
                    }
            lines.push_back("ENDLESS PRESSURE: road infection risk has increased. Survive another night.");
            return lines;
        }
        // rescue
        if (day >= info.rescueDay) {
            finished = true;
            if (chapterRequired() && !chapterObjectiveMet()) {
                lines.push_back("Extraction failed. Required operation incomplete. " + chapterStatus());
                journal.add(day, "Extraction failed: " + chapterStatus());
                return lines;
            }
            rescued = true;
            lines.push_back("At dawn, the rescue helicopters appear over the horizon. You held the city.");
            journal.add(day, "The rescue arrived.");
            return lines;
        }

        startMorning(lines);
        return lines;
    }

    // ---- end of game --------------------------------------------------------
    int finalScore() const { return evaluateScore(city); }

    // Stars compare the share of people saved with the solver's share (par).
    // 3 stars: reach par. 2 stars: within 90% of par. 1 star: better than doing
    // nothing. Every hint used costs one star (a success never drops below 1).
    // A fallen Radio Tower is always 0 stars.
    int stars() const {
        if (towerFell || operationFailed()) return 0;
        long long s = finalScore();
        long long lhs = s * initialPop;                       // final share  = s / totalPop
        long long parN = (long long)parScore * totalPop;      // par share    = par / initialPop
        long long idleN = (long long)doNothingScore * totalPop;
        int st;
        if (lhs >= parN) st = 3;
        else if (lhs * 10 >= parN * 9) st = 2;
        else if (lhs > idleN) st = 1;
        else st = 0;
        if (st > 0) {
            st -= hintsUsed;
            if (st < 1) st = 1;
        }
        return st;
    }

    string verdict() const {
        if (operationFailed()) return "The Tower held, but the evacuation could not proceed. " + chapterStatus();
        if (rescued && info.chapterMission == CH_EXTRACTION && !info.endingText.empty()) return info.endingText;
        if (towerFell) return "THE RADIO TOWER HAS FALLEN. The city lost its voice, Commander " + player + ".";
        int st = stars();
        if (st == 3) return "LEGENDARY - the survivors will tell stories about you, Commander " + player + ".";
        if (st == 2) return "WELL DONE - most of the city lives because of your orders.";
        if (st == 1) return "THE CITY SURVIVES - but the cost was heavy.";
        return "RESCUED - but too many were lost. The city will not forget it.";
    }

    Record makeRecord() const {
        Record r;
        r.name = player;
        r.level = info.title;
        r.score = finalScore();
        r.stars = stars();
        return r;
    }
};

#endif
