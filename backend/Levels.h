// ============================================================================
//  Levels.h - campaign levels, random district cities, file cities
//
//  Each campaign level is a hand-designed puzzle (10-20 locations) with a story,
//  a briefing that teaches one idea, a tip, limited supplies and scripted radio
//  calls. The goal of every level: HOLD THE CITY until the rescue arrives.
//  row/col give every location a place on the frontend map grid.
//  In level data, roads use the 1-based numbers shown to the player.
//
//  Random cities are built from DISTRICTS joined by one or two choke-point
//  roads, with the Radio Tower connected to 2-3 different districts.
// ============================================================================
#ifndef LEVELS_H
#define LEVELS_H

#include <cstdlib>
#include <fstream>
#include <sstream>
#include <vector>
#include "City.h"
#include "Simulation.h"
using namespace std;

struct ScriptMsg {
    int day;
    string sender;
    string text;      // may contain {NAME}
};

struct LevelInfo {
    string title;
    string intro;              // story shown before the level ({NAME} allowed)
    string briefing;           // what this level teaches
    string tip;                // one small hint shown at the start
    int startBarricades, startSoldiers;
    int dailyBarricades, dailySoldiers;   // supply every morning
    int ordersPerDay;                     // radio time: orders per day
    bool hospitalOrderBonus = false;
    int rescueDay;                        // the rescue arrives at the end of this day
    int baseSpread, spreadVar;            // road spread chance = base +/- var
    int eventChance;                      // % chance of a random event each morning
    int convoyChance;                     // % chance of a refugee convoy (from day 2)
    int convoyInfect;                     // % of convoys that carry the infection
    bool endlessMode;                     // no rescue; survive as long as possible
    int demolitionLimit = 2;              // mission-wide actions, refunded on undo
    ChapterMission chapterMission = CH_NONE;
    int operationStart = -1, operationTarget = -1;
    int gateA = -1, gateB = -1;
    int rescueSite = -1;
    vector<int> evacuationSites;
    bool engineerTraining = false;
    string endingText;
    vector<ScriptMsg> script;
};

const int LEVEL_COUNT = CAMPAIGN_COUNT;
const int DIFF_COUNT = 4;

inline void road(City& c, int a, int b) { c.addRoad(a - 1, b - 1); }

inline void say(LevelInfo& L, int day, const string& sender, const string& text) {
    ScriptMsg m;
    m.day = day;
    m.sender = sender;
    m.text = text;
    L.script.push_back(m);
}

inline void setSupplies(LevelInfo& L, int bar, int sol, int dBar, int dSol, int orders) {
    L.startBarricades = bar;
    L.startSoldiers = sol;
    L.dailyBarricades = dBar;
    L.dailySoldiers = dSol;
    L.ordersPerDay = orders;
}

inline void setDanger(LevelInfo& L, int rescue, int base, int var, int event, int convoy, int infect) {
    L.rescueDay = rescue;
    L.baseSpread = base;
    L.spreadVar = var;
    L.eventChance = event;
    L.convoyChance = convoy;
    L.convoyInfect = infect;
    L.endlessMode = false;
}

// every road gets its own spread chance: base +/- var
inline void assignSpread(City& c, int base, int var) {
    for (int i = 0; i < c.size(); i++)
        for (EdgeNode* e = c.roads(i); e != nullptr; e = e->next) {
            if (e->to < i) continue;
            int p = base + rand() % (2 * var + 1) - var;
            if (p < 15) p = 15;
            if (p > 90) p = 90;
            c.setSpread(i, e->to, p);
        }
}

// ---------------------------------------------------------------------------
//  Helpers for random cities
// ---------------------------------------------------------------------------

inline void shuffleInts(int a[], int n) {
    for (int i = n - 1; i > 0; i--) {
        int j = rand() % (i + 1);
        int t = a[i];
        a[i] = a[j];
        a[j] = t;
    }
}

// Connect the Radio Tower to 'count' locations that are far apart from each
// other (so it touches different districts).
inline void attachRadioTower(City& c, int count) {
    if (c.havenId() != -1 || c.size() >= MAXLOC || c.size() < 2) return;
    int chosen[4];
    int nc = 0;
    int best = 0;
    for (int i = 1; i < c.size(); i++)
        if (c.degree(i) > c.degree(best)) best = i;
    chosen[nc++] = best;
    while (nc < count && nc < c.size()) {
        int dist[MAXLOC];
        hopDistances(c, chosen, nc, dist);
        int far = -1;
        for (int i = 0; i < c.size(); i++)
            if (dist[i] > 0 && (far == -1 || dist[i] > dist[far])) far = i;
        if (far == -1) break;
        chosen[nc++] = far;
    }
    int t = c.addLocation("Radio Tower", 150, HAVEN, 0, 0);
    if (t == -1) return;
    for (int i = 0; i < nc; i++) c.addRoad(t, chosen[i]);
}

// Start k outbreaks at random locations that are at least 3 roads from the Tower.
inline void placeOutbreaks(City& c, int k) {
    int h = c.havenId();
    if (h < 0) return;
    int dist[MAXLOC];
    int src[1];
    src[0] = h;
    hopDistances(c, src, 1, dist);
    for (int minDist = 3; minDist >= 1; minDist--) {
        int cand[MAXLOC], nc = 0;
        for (int i = 0; i < c.size(); i++)
            if (i != h && c.loc(i).state == SAFE && dist[i] >= minDist) cand[nc++] = i;
        if (nc >= k || minDist == 1) {
            shuffleInts(cand, nc);
            for (int i = 0; i < k && i < nc; i++) c.loc(cand[i]).state = INFECTED;
            return;
        }
    }
}

// A city made of 'districts' clusters. Inside a district the roads form a web;
// between districts there are only one or two roads (the choke points).
inline void buildDistrictCity(City& c, int n, int districts) {
    static const char* normal[] = {
        "Airport", "Motel", "Gas Station", "Farm", "Suburb", "School", "Park", "Depot", "Mall",
        "Stadium", "Library", "Factory", "Harbor", "University", "Station", "Cinema", "Bank",
        "Bridge Gate", "Fire Station", "Power Plant", "Water Plant", "Church", "Courthouse",
        "Police Station", "Warehouses", "Flats", "Old Town", "Hotel Row", "Business Park", "Docks"};
    static const char* hospitals[] = {"City Hospital", "General Hospital", "Medical Center", "Clinic"};
    static const char* markets[] = {"Central Market", "Bazaar", "Trade Center", "Supermarket"};
    const int NN = 30;

    c = City();
    if (n > MAXLOC - 1) n = MAXLOC - 1;
    if (n > NN - 4) n = NN - 4;
    if (districts < 2) districts = 2;
    if (districts > n / 3) districts = n / 3;

    int order[30];
    for (int i = 0; i < NN; i++) order[i] = i;
    shuffleInts(order, NN);

    int start[8], size[8];
    int base = n / districts, extra = n % districts, pos = 0;
    for (int d = 0; d < districts; d++) {
        size[d] = base + (d < extra ? 1 : 0);
        start[d] = pos;
        pos += size[d];
    }

    // locations: one hospital or market per district, the rest are normal
    int nameIdx = 0;
    for (int d = 0; d < districts; d++) {
        int special = start[d] + rand() % size[d];
        for (int i = start[d]; i < start[d] + size[d]; i++) {
            int pop = 200 + (rand() % 27) * 100;
            if (i == special) {
                if (d % 2 == 0) c.addLocation(hospitals[(d / 2) % 4], pop, HOSPITAL, 0, 0);
                else c.addLocation(markets[(d / 2) % 4], pop, MARKET, 0, 0);
            } else {
                c.addLocation(normal[order[nameIdx++]], pop, NORMAL, 0, 0);
            }
        }
    }

    // roads inside each district: a random spanning tree plus extra roads (cycles)
    for (int d = 0; d < districts; d++) {
        for (int i = start[d] + 1; i < start[d] + size[d]; i++)
            c.addRoad(i, start[d] + rand() % (i - start[d]));
        for (int e = 0; e < size[d] * 3 / 4; e++)
            c.addRoad(start[d] + rand() % size[d], start[d] + rand() % size[d]);
    }
    // choke points between districts
    for (int d = 1; d < districts; d++) {
        int p = rand() % d;
        int links = (rand() % 100 < 35) ? 2 : 1;
        for (int l = 0; l < links; l++)
            c.addRoad(start[d] + rand() % size[d], start[p] + rand() % size[p]);
    }
    if (districts >= 3 && rand() % 2 == 0) {
        int d1 = rand() % districts, d2 = rand() % districts;
        if (d1 != d2) c.addRoad(start[d1] + rand() % size[d1], start[d2] + rand() % size[d2]);
    }
    attachRadioTower(c, districts >= 3 ? 3 : 2);
}

// ---------------------------------------------------------------------------
//  Difficulty settings for random cities
// ---------------------------------------------------------------------------

inline string difficultyName(int d) {
    if (d == 0) return "Easy";
    if (d == 1) return "Normal";
    if (d == 2) return "Hard";
    return "Nightmare";
}

inline string difficultyText(int d) {
    if (d == 0) return "12 locations, 2 districts, more supplies, slower infection";
    if (d == 1) return "16 locations, 3 districts, balanced supplies";
    if (d == 2) return "20 locations, 3 outbreaks, scarce soldiers";
    return "24 locations, 4 districts, 3 outbreaks, almost no supplies";
}

inline void setDifficultyInfo(LevelInfo& L, int d) {
    L = LevelInfo();
    L.demolitionLimit = d == 0 ? 4 : d == 1 ? 2 : d == 2 ? 2 : 1;
    L.title = "Random City (" + difficultyName(d) + ")";
    L.intro =
        "Another city. Another outbreak.\n"
        "Commander {NAME}, the Radio Tower is online. Hold the city until the rescue arrives.";
    L.briefing = "Everything you have learned: barricades, soldiers, hospitals, markets, stranded survivors and refugee convoys.";
    L.tip = "Look for the roads that join the districts. Cutting the right one saves the other side.";
    if (d == 0) { setSupplies(L, 3, 2, 1, 1, 3); setDanger(L, 8, 55, 15, 20, 25, 30); }
    else if (d == 1) { setSupplies(L, 2, 2, 1, 1, 2); setDanger(L, 10, 65, 15, 30, 30, 35); }
    else if (d == 2) { setSupplies(L, 2, 1, 1, 1, 2); setDanger(L, 11, 74, 15, 35, 35, 40); }
    else { setSupplies(L, 1, 1, 1, 1, 2); setDanger(L, 12, 80, 15, 45, 40, 50); }
    L.ordersPerDay = d == 3 ? 3 : 2;
    L.hospitalOrderBonus = d >= 2;
}

inline void buildRandomLevel(int diff, City& c, LevelInfo& L) {
    setDifficultyInfo(L, diff);
    int nodes[4] = {12, 16, 20, 24};
    int districts[4] = {2, 3, 3, 4};
    int outbreaks[4] = {2, 2, 3, 3};
    buildDistrictCity(c, nodes[diff], districts[diff]);
    assignSpread(c, L.baseSpread, L.spreadVar);
    placeOutbreaks(c, outbreaks[diff]);
}

// ---------------------------------------------------------------------------
//  The campaign
// ---------------------------------------------------------------------------

// Chapter 2 continues after the city holds its first extraction corridor.
inline bool buildChapterTwo(int num, City& c, LevelInfo& L) {
    if (num < 6 || num > CAMPAIGN_COUNT) return false;
    struct Mission {
        const char* title;
        const char* intro;
        const char* briefing;
        const char* tip;
        ChapterMission kind;
        const char* sites[12];
        int infectedA, infectedB;
    };
    static const Mission missions[] = {
        {"Dead Signal", "After the Last Stand, rescue flights cleared the city. The next corridor is holding, but its relay has gone silent.",
         "Restore the relay from OPERATIONS. The Radio Tower must remain safe until extraction.",
         "The relay is at the Relay Station. Restore it before the final night.", CH_SIGNAL,
         {"Radio Tower","City Hospital","Market","Relay Station","Clinic","Depot","Service Yard","Hill Road","Rail Stop","East Gate","Docks","Outskirts"}, 10, 11},
        {"Power Failure", "The corridor has one working power feed. Two districts are asking for it.",
         "Allocate power in OPERATIONS each day. A powered, protected Hospital or Market supplies extra resources at dawn. West Gate power blocks road spread there tonight.",
         "Choose between Hospital supplies, Market supplies, and the West Gate shield.", CH_POWER,
         {"Radio Tower","City Hospital","Market","Grid Station","Clinic","Traders Row","West Gate","Substation","Canal Road","Foundry","Docks","Outer Ward"}, 9, 11},
        {"The Quarantine Line", "An outbreak has reached the outer ward. Residents are still crossing the district line.",
         "Use road demolition to isolate the infected region. The optional challenge rewards keeping safe residents connected to the Tower.",
         "Check the demolition preview for stranded residents and infection routes.", CH_QUARANTINE,
         {"Radio Tower","City Hospital","Market","Checkpoint","Clinic","East Gate","West Gate","Canal Bridge","Service Road","Warehouse","Outer Ward","Freight Yard"}, 10, 11},
        {"Convoy at Dawn", "A convoy is waiting beyond the city line. Its passengers need a safe route home.",
         "Move the convoy one open road per order using OPERATIONS. It cannot enter infected locations. Reach the Tower before extraction.",
         "Choose each next stop carefully. A convoy caught by infection is lost.", CH_ESCORT,
         {"Radio Tower","City Hospital","Market","Bus Depot","Clinic","East Gate","West Gate","Canal Bridge","Service Road","Warehouse","Industrial Park","Convoy Stop"}, 10, 9},
        {"The Floodgate", "Floodwater has left one crossing under local control. The gates can open or close the route.",
         "Toggle the crossing in OPERATIONS. A closed gate stops travel and infection along that road, but may cut off residents.",
         "The gate controls the Canal Bridge to Service Road crossing.", CH_FLOODGATE,
         {"Radio Tower","City Hospital","Market","Gatehouse","Clinic","East Gate","West Gate","Canal Bridge","Service Road","Warehouse","Floodplain","Outer Ward"}, 10, 11},
        {"No Way Back", "The corridor is shrinking. The remaining districts must decide which links to abandon.",
         "Use demolition to make a permanent network change. The optional challenge is to cut an infection route while keeping the Hospital connected.",
         "A demolished road costs an order and a limited mission action.", CH_SACRIFICE,
         {"Radio Tower","City Hospital","Market","Junction","Clinic","East Gate","West Gate","Canal Bridge","Service Road","Warehouse","Outer Ward","Freight Yard"}, 10, 11},
        {"The Final Extraction", "The last evacuation window is open. Every district is asking for a place on the list.",
         "Register at least two evacuation sites through OPERATIONS before the final night. Each site needs a safe route to the Tower.",
         "Registering a site costs one order. Protect the Tower and keep routes open.", CH_EXTRACTION,
         {"Radio Tower","City Hospital","Market","Transit Hub","North Shelter","East Gate","West Gate","Canal Bridge","South Shelter","Warehouse","Outer Ward","Harbor Shelter"}, 10, 9}
    };
    const Mission& m = missions[num - 6];
    c = City(); L = LevelInfo();
    L.title = "Level " + to_string(num) + ": " + m.title;
    L.intro = "Commander {NAME}, " + string(m.intro);
    L.briefing = m.briefing; L.tip = m.tip; L.chapterMission = m.kind;
    L.demolitionLimit = num == 8 || num == 11 ? 3 : 2;
    setSupplies(L, 2, 2, 1, 1, 3);
    setDanger(L, 9 + (num % 3), 60 + num, 15, 20, 25, 30);
    for (int i = 0; i < 12; ++i) {
        LocType type = i == 0 ? HAVEN : i == 1 ? HOSPITAL : i == 2 ? MARKET : NORMAL;
        int row = i / 4, col = i % 4;
        c.addLocation(m.sites[i], i == 0 ? 150 : 350 + (i * 173 + num * 41) % 1000, type, row, col);
    }
    const int roads[][2] = {{0,1},{0,2},{0,3},{1,4},{2,5},{3,6},{4,7},{5,8},{6,9},{7,10},{8,11},{9,11}};
    for (const auto& r : roads) c.addRoad(r[0], r[1]);
    c.addRoad(7, 8);
    if (num == 6) { c.addRoad(1, 2); c.addRoad(3, 5); c.addRoad(4, 5); }
    if (num == 7) { c.addRoad(1, 2); c.addRoad(4, 5); c.addRoad(5, 6); }
    if (num == 8) { c.addRoad(3, 5); } // fewer crossings for quarantine
    if (num == 9) { c.addRoad(1, 2); c.addRoad(3, 5); c.addRoad(5, 6); }
    if (num == 10) { c.addRoad(1, 2); } // gate controls the middle crossing
    if (num == 11) { c.addRoad(3, 5); c.addRoad(4, 5); }
    if (num == 12) { c.addRoad(1, 2); c.addRoad(4, 5); c.addRoad(5, 6); c.addRoad(7, 9); }
    assignSpread(c, L.baseSpread, L.spreadVar);
    c.loc(m.infectedA).state = INFECTED; c.loc(m.infectedB).state = INFECTED;
    L.operationStart = num == 6 ? 3 : 11; L.operationTarget = 0;
    L.gateA = 7; L.gateB = 8;
    L.evacuationSites = {4, 8, 11};
    if (num == 8 || num == 10 || num == 11) {
        L.rescueSite = 8;
        L.briefing += " An optional shelter rescue is available in OPERATIONS while its route remains open.";
    }
    say(L, 1, "SGT. RAZA", string(m.tip));
    say(L, 3, "RADIO CONTROL", "The corridor is under pressure. Check the network before issuing your next order.");
    return true;
}

// Builds level 'num' (1..LEVEL_COUNT). Returns false for an unknown number.
inline bool buildLevelRaw(int num, City& c, LevelInfo& L) {
    if (num >= 6) return buildChapterTwo(num, c, L);
    c = City();
    L = LevelInfo();

    if (num == 1) {
        L.demolitionLimit = 0;
        L.title = "Level 1: First Night";
        L.intro =
            "The first cases appeared at the Airport and the Depot last night.\n"
            "By morning, the police lines had fallen.\n\n"
            "You are COMMANDER {NAME}, the last officer at the Radio Tower.\n"
            "You can't fight them yourself. But you can see the whole city,\n"
            "and every survivor out there is listening to your voice.\n\n"
            "Hold on until the rescue arrives. Your orders decide who lives.";
        L.briefing = "BARRICADES stop the infection from crossing a road, but one next to the infection can be torn down. "
                     "Hover over a road to see how likely the infection is to cross it.";
        L.tip = "You cannot stop everything. Keep the Radio Tower safe first, then save the biggest crowds. Use RISK to see what is in danger.";
        setSupplies(L, 3, 1, 1, 0, 2);
        setDanger(L, 6, 58, 12, 10, 0, 0);

        c.addLocation("Airport", 300, NORMAL, 0, 0);        // 1
        c.addLocation("Motel", 400, NORMAL, 0, 1);          // 2
        c.addLocation("Gas Station", 200, NORMAL, 0, 2);    // 3
        c.addLocation("Farm", 500, NORMAL, 0, 3);           // 4
        c.addLocation("Suburb", 900, NORMAL, 1, 0);         // 5
        c.addLocation("School", 1100, NORMAL, 1, 1);        // 6
        c.addLocation("Radio Tower", 150, HAVEN, 1, 2);     // 7
        c.addLocation("Park", 700, NORMAL, 1, 3);           // 8
        c.addLocation("Depot", 600, NORMAL, 2, 0);          // 9
        c.addLocation("Mall", 1500, NORMAL, 2, 2);          // 10
        road(c, 1, 2); road(c, 2, 3); road(c, 3, 4); road(c, 1, 5); road(c, 2, 6); road(c, 3, 7);
        road(c, 4, 8); road(c, 5, 6); road(c, 7, 8); road(c, 5, 9); road(c, 9, 10); road(c, 10, 7);
        road(c, 6, 10);
        assignSpread(c, L.baseSpread, L.spreadVar);
        c.loc(0).state = INFECTED;
        c.loc(8).state = INFECTED;

        say(L, 1, "SGT. RAZA", "Commander {NAME}, two outbreaks: the Airport and the Depot. We have two barricades and one squad of soldiers.");
        say(L, 1, "Hina (School)", "Radio Tower, this is the School. 1100 of us, mostly kids. Please keep them away from the Suburb road!");
        say(L, 2, "SGT. RAZA", "The infection only moves along open roads. A barricade near it may not last, Commander.");
        say(L, 4, "Mr. Farooq (Mall)", "1500 people in the Mall, Commander. Any news about the rescue?");
        return true;
    }

    if (num == 2) {
        L.demolitionLimit = 1;
        L.title = "Level 2: Hospital Hill";
        L.intro =
            "Day 3 of the outbreak. Fires at the Train Yard and the Bus Depot, both on the west bank.\n"
            "The army dropped a few soldiers at your tower before flying out.\n\n"
            "Commander {NAME}, soldiers can hold a location against two attackers. Three at once overrun them. You only\n"
            "have a handful... and the City Hospital has medics who could train more,\n"
            "if someone keeps them alive. Two roads cross between west and east.";
        L.briefing = "SOLDIERS: a protected location holds against two infected neighbours, but is overrun when three attack it the same night. "
                     "A protected HOSPITAL trains +1 soldier every morning. "
                     "REINFORCE a barricade (1 order + 1 soldier) so it survives one more attack.";
        L.tip = "Two roads join the west bank to the east. Cutting them protects the east - but traps the west.";
        setSupplies(L, 2, 1, 0, 1, 2);
        setDanger(L, 8, 74, 15, 25, 0, 0);

        c.addLocation("Train Yard", 400, NORMAL, 0, 0);       // 1
        c.addLocation("Warehouse", 300, NORMAL, 0, 1);        // 2
        c.addLocation("City Hospital", 800, HOSPITAL, 0, 2);  // 3
        c.addLocation("Library", 600, NORMAL, 0, 3);          // 4
        c.addLocation("Bazaar", 1200, NORMAL, 1, 0);          // 5
        c.addLocation("Town Square", 1000, NORMAL, 1, 1);     // 6
        c.addLocation("College", 1500, NORMAL, 1, 2);         // 7
        c.addLocation("Radio Tower", 150, HAVEN, 1, 3);       // 8
        c.addLocation("Bus Depot", 600, NORMAL, 2, 0);        // 9
        c.addLocation("Flats", 1700, NORMAL, 2, 1);           // 10
        c.addLocation("Stadium", 2200, NORMAL, 2, 2);         // 11
        c.addLocation("Fire Station", 400, NORMAL, 2, 3);     // 12
        c.addLocation("Harbor", 700, NORMAL, 3, 1);           // 13
        c.addLocation("Market Hall", 1200, MARKET, 3, 2);     // 14
        // west bank
        road(c, 1, 2); road(c, 1, 5); road(c, 2, 6); road(c, 5, 6); road(c, 5, 9); road(c, 6, 10);
        road(c, 9, 10); road(c, 10, 13);
        // east bank
        road(c, 3, 4); road(c, 3, 7); road(c, 4, 8); road(c, 7, 8); road(c, 7, 11); road(c, 8, 12);
        road(c, 11, 12); road(c, 11, 14);
        // the two crossings
        road(c, 2, 3); road(c, 6, 7);
        assignSpread(c, L.baseSpread, L.spreadVar);
        c.loc(0).state = INFECTED;
        c.loc(8).state = INFECTED;

        say(L, 1, "Dr. Ayesha (City Hospital)", "Commander {NAME}, we have 40 patients and 6 medics. Hold us, and we can train soldiers for you.");
        say(L, 1, "Usman (Flats)", "1700 of us in the Flats, and the Bus Depot is right next door. We can hear them!");
        say(L, 2, "SGT. RAZA", "Two outbreaks, Commander. You can't save everyone. Decide which side to hold.");
        say(L, 4, "Zain (Stadium)", "The Stadium is full of families. The east bank must hold!");
        return true;
    }

    if (num == 3) {
        L.title = "Level 3: The Bridge";
        L.intro =
            "The river splits the city in two. A bridge and a service road connect the banks.\n"
            "The Old Town and the Docks on the west bank have gone dark.\n\n"
            "Commander {NAME}, word has spread that the Radio Tower still answers.\n"
            "Refugees from outside the city are walking toward your gates.\n"
            "They could save you... or destroy you.";
        L.briefing = "MIGRATION: refugee convoys will ask to enter. They add people to your score and bring supplies, "
                     "but some carry the infection and will turn the place where they settle. "
                     "QUARANTINE a convoy for a day to learn the truth. People cut off from the Tower count only half.";
        L.tip = "Listen to the clues. And never settle refugees somewhere you cannot afford to lose.";
        setSupplies(L, 2, 1, 0, 1, 2);
        setDanger(L, 10, 76, 15, 25, 40, 35);

        c.addLocation("Old Town", 500, NORMAL, 0, 0);           // 1
        c.addLocation("Stadium", 3000, NORMAL, 0, 1);           // 2
        c.addLocation("Clinic", 400, HOSPITAL, 1, 0);           // 3
        c.addLocation("Riverside", 600, NORMAL, 1, 1);          // 4
        c.addLocation("Docks", 400, NORMAL, 2, 0);              // 5
        c.addLocation("Mill", 700, NORMAL, 2, 1);               // 6
        c.addLocation("Rail Yard", 800, NORMAL, 3, 0);          // 7
        c.addLocation("Warehouse", 500, NORMAL, 3, 1);          // 8
        c.addLocation("Ferry Dock", 700, NORMAL, 1, 2);         // 9
        c.addLocation("Central Market", 1200, MARKET, 0, 3);    // 10
        c.addLocation("Hotel", 900, NORMAL, 0, 4);              // 11
        c.addLocation("Radio Tower", 150, HAVEN, 1, 3);         // 12
        c.addLocation("University", 2200, NORMAL, 1, 4);        // 13
        c.addLocation("Suburbs", 2500, NORMAL, 2, 3);           // 14
        c.addLocation("Park", 800, NORMAL, 2, 4);               // 15
        c.addLocation("Mall", 1600, NORMAL, 3, 3);              // 16
        // west bank
        road(c, 1, 2); road(c, 1, 3); road(c, 2, 4); road(c, 3, 4); road(c, 3, 5); road(c, 4, 6);
        road(c, 5, 6); road(c, 5, 7); road(c, 6, 8); road(c, 7, 8);
        // the two crossings: the bridge and the service road
        road(c, 4, 9); road(c, 8, 16);
        // east bank
        road(c, 9, 10); road(c, 9, 12); road(c, 10, 11); road(c, 10, 12); road(c, 11, 13);
        road(c, 12, 14); road(c, 13, 15); road(c, 14, 15); road(c, 14, 16); road(c, 15, 16);
        assignSpread(c, L.baseSpread, L.spreadVar);
        c.loc(0).state = INFECTED;
        c.loc(4).state = INFECTED;

        say(L, 1, "Coach Bilal (Stadium)", "Commander {NAME}! 3000 people are sheltering in the Stadium. Send soldiers, please!");
        say(L, 1, "SGT. RAZA", "Sir, the Riverside bridge and the Warehouse service road are the only ways across the river.");
        say(L, 3, "Nadia (Ferry Dock)", "If the bridge stays open, people from the west can still reach us.");
        return true;
    }

    if (num == 4) {
        L.title = "Level 4: Rain and Fog";
        L.intro =
            "Heavy rain tonight. Outbreaks at the Airport AND the Harbor.\n"
            "The drones are grounded and the reports are patchy.\n\n"
            "Commander {NAME}, this time nothing is certain. A road may hold for a night...\n"
            "or it may not. Storms, hidden carriers and desperate convoys are coming.\n"
            "The storm cut off the city's reserve teams. City Hospital can train recruits,\n"
            "but its staff are busy with casualties until soldiers secure the ward.";
        L.briefing = "UNCERTAINTY: the infection spreads at random and random events can strike any morning. "
                     "No reserve soldiers arrive each morning. Garrison City Hospital to train one extra soldier at dawn. "
                     "Use CHOKES to highlight important road connections.";
        L.tip = "The Station is the hub of this city. Everything you do should start from that fact.";
        setSupplies(L, 1, 1, 1, 0, 2);
        setDanger(L, 10, 66, 25, 45, 30, 35);

        c.addLocation("Airport", 1300, NORMAL, 0, 0);           // 1
        c.addLocation("Hotel Row", 600, NORMAL, 0, 1);          // 2
        c.addLocation("City Hospital", 900, HOSPITAL, 0, 2);    // 3
        c.addLocation("Cinema", 500, NORMAL, 0, 3);             // 4
        c.addLocation("University", 2400, NORMAL, 0, 4);        // 5
        c.addLocation("Reservoir", 300, NORMAL, 0, 5);          // 6
        c.addLocation("Factory", 500, NORMAL, 1, 0);            // 7
        c.addLocation("Central Market", 1400, MARKET, 1, 1);    // 8
        c.addLocation("Station", 1200, NORMAL, 1, 2);           // 9
        c.addLocation("Radio Tower", 150, HAVEN, 1, 3);         // 10
        c.addLocation("Stadium", 2000, NORMAL, 1, 4);           // 11
        c.addLocation("Library", 400, NORMAL, 1, 5);            // 12
        c.addLocation("Harbor", 700, NORMAL, 2, 0);             // 13
        c.addLocation("Flats", 1800, NORMAL, 2, 1);             // 14
        c.addLocation("Mall", 1600, NORMAL, 2, 2);              // 15
        c.addLocation("Power Plant", 300, NORMAL, 2, 3);        // 16
        c.addLocation("Suburbs", 1500, NORMAL, 2, 4);           // 17
        c.addLocation("Fire Station", 350, NORMAL, 2, 5);       // 18
        road(c, 1, 2); road(c, 2, 3); road(c, 3, 4); road(c, 4, 5); road(c, 5, 6);
        road(c, 7, 8); road(c, 8, 9); road(c, 9, 10); road(c, 11, 12);
        road(c, 13, 14); road(c, 14, 15); road(c, 15, 16); road(c, 16, 17); road(c, 17, 18);
        road(c, 1, 7); road(c, 2, 8); road(c, 3, 9); road(c, 4, 10); road(c, 5, 11); road(c, 6, 12);
        road(c, 7, 13); road(c, 8, 14); road(c, 9, 15); road(c, 10, 16); road(c, 11, 17); road(c, 12, 18);
        road(c, 2, 9);
        assignSpread(c, L.baseSpread, L.spreadVar);
        c.loc(0).state = INFECTED;
        c.loc(12).state = INFECTED;

        say(L, 1, "SGT. RAZA", "Commander {NAME}, visibility is zero. Five roads meet at the Station.");
        say(L, 1, "DR. AMINA SHAH (City Hospital)",
            "The storm has cut off the reserve teams. We have recruits here, but our medics are treating casualties. "
            "Garrison the Hospital and we can train one soldier each morning.");
        say(L, 1, "Imran (Central Market)", "Market traders here. Hold our street and we'll send you building supplies every morning.");
        say(L, 2, "Sara (Flats)", "Is anyone listening? There are 1800 families in the Flats...");
        say(L, 5, "SGT. RAZA", "The rain is easing, Commander. Stay sharp.");
        return true;
    }

    if (num == 5) {
        // a fixed seed: Last Stand is always the same city
        int saved = rand();
        srand(2026);
        buildDistrictCity(c, 22, 4);
        placeOutbreaks(c, 3);
        srand(saved);

        L.title = "Level 5: Last Stand";
        L.intro =
            "Four districts. Three outbreaks. Supplies for a week, if you are careful.\n"
            "The rescue is twelve days away.\n\n"
            "Commander {NAME}, this is everything you have learned.\n"
            "Barricades break. Soldiers run out. Refugees lie. Storms come.\n"
            "The survivors are counting on you.";
        L.briefing = "EVERYTHING: choke points between districts, scarce supplies, convoys, storms and carriers.";
        L.tip = "Find the roads that join the districts. Every decision after that is about who you can afford to lose.";
        setSupplies(L, 1, 1, 1, 1, 2);
        setDanger(L, 12, 76, 18, 40, 35, 45);
        assignSpread(c, L.baseSpread, L.spreadVar);

        say(L, 1, "SGT. RAZA", "Commander {NAME}, I have never seen the city like this. Three outbreaks at once.");
        say(L, 6, "SGT. RAZA", "Halfway to the rescue, Commander. Hold the line.");
        return true;
    }
    return false;
}

inline bool buildLevel(int num, City& c, LevelInfo& L) {
    if (!buildLevelRaw(num, c, L)) return false;
    // Match the threat labels shown on the campaign mission cards.
    const int difficulty[CAMPAIGN_COUNT] = {0, 1, 1, 2, 3, 1, 2, 2, 2, 2, 3, 3};
    int d = difficulty[num - 1];
    L.ordersPerDay = d == 3 ? 3 : 2;
    L.hospitalOrderBonus = d >= 2;
    return true;
}

// ---------------------------------------------------------------------------
//  Cities from a file
// ---------------------------------------------------------------------------

// reads the next line that is not empty and not a # comment
inline bool nextDataLine(ifstream& in, string& line) {
    while (getline(in, line)) {
        line = trimStr(line);
        if (!line.empty() && line[0] != '#') return true;
    }
    return false;
}

// File format (same as sample_city.txt):
//   # comments allowed
//   N
//   name|population        (N lines, numbered 1..N)
//   M
//   a b                    (M lines, one road each)
inline bool loadCityFile(const string& file, City& out, string& err) {
    ifstream in(file.c_str());
    if (!in) { err = "Cannot open file \"" + file + "\""; return false; }

    string s;
    bool ok = nextDataLine(in, s);
    if (!ok || !isNumberStr(s) || s.size() > 3) { err = "Expected the number of locations on the first line"; return false; }
    int n = stoi(s);
    if (n < 2 || n > MAXLOC - 1) { err = "Number of locations must be between 2 and " + to_string(MAXLOC - 1); return false; }

    City c;
    for (int i = 0; i < n; i++) {
        ok = nextDataLine(in, s);
        if (!ok) { err = "Missing location line " + to_string(i + 1); return false; }
        size_t bar = s.find('|');
        string name = trimStr(s.substr(0, bar));
        int pop = 500;
        if (bar != string::npos) {
            string p = trimStr(s.substr(bar + 1));
            if (isNumberStr(p) && p.size() <= 7) pop = stoi(p);
        }
        LocType type = NORMAL;
        string low = toLowerStr(name);
        if (low.find("hospital") != string::npos || low.find("clinic") != string::npos) type = HOSPITAL;
        if (low.find("market") != string::npos) type = MARKET;
        if (c.addLocation(name, pop, type, 0, 0) == -1) { err = "Empty or duplicate location name: " + s; return false; }
    }

    ok = nextDataLine(in, s);
    if (!ok || !isNumberStr(s) || s.size() > 4) { err = "Expected the number of roads after the locations"; return false; }
    int m = stoi(s);
    for (int j = 0; j < m; j++) {
        ok = nextDataLine(in, s);
        if (!ok) { err = "Missing road line " + to_string(j + 1); return false; }
        istringstream ss(s);
        int a, b;
        if (!(ss >> a >> b) || !c.valid(a - 1) || !c.valid(b - 1)) { err = "Bad road line: " + s; return false; }
        c.addRoad(a - 1, b - 1);
    }
    out = c;
    return true;
}

// a city from a file, played at Normal difficulty
inline bool buildFileLevel(const string& file, City& c, LevelInfo& L, string& err) {
    if (!loadCityFile(file, c, err)) return false;
    setDifficultyInfo(L, 1);
    L.title = "File City (Normal)";
    attachRadioTower(c, 3);
    assignSpread(c, L.baseSpread, L.spreadVar);
    placeOutbreaks(c, 2);
    return true;
}

#endif
