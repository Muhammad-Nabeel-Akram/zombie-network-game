// Standalone backend checks. Compile with a C++17 compiler from this directory.
#include "Game.h"
#include <cassert>
#include <iostream>

int main() {
    City c;
    int tower = c.addLocation("Radio Tower", 100, HAVEN);
    int hospital = c.addLocation("Hospital", 80, HOSPITAL);
    int market = c.addLocation("Market", 60, MARKET);
    int infected = c.addLocation("Infected district", 40);
    c.loc(infected).state = INFECTED;
    c.addRoad(tower, hospital, 31);
    c.addRoad(hospital, market, 47);
    c.addRoad(market, tower, 52);
    c.addRoad(market, infected, 73);

    LevelInfo level;
    setDifficultyInfo(level, 0);
    // Skip the score-estimation simulations in these focused checks.
    level.endlessMode = true;
    level.eventChance = level.convoyChance = 0;
    Game game(c, level, "Test");
    auto loop = game.previewDemolition(tower, hospital);
    assert(loop.valid && loop.componentsAdded == 0 && loop.strandedPopulation == 0);
    auto bridge = game.previewDemolition(market, infected);
    assert(bridge.componentsAdded == 1 && bridge.infectionLinksRemoved == 1);
    assert(bridge.protectedLocations.size() == 3);
    assert(game.getCity().hasRoad(market, infected)); // preview is read-only

    assert(game.blockRoad(tower, hospital) == OK);
    assert(game.reinforce(tower, hospital) == OK);
    int indexA = game.getCity().roadIndex(tower, hospital);
    int indexB = game.getCity().roadIndex(hospital, tower);
    assert(game.demolishRoad(tower, hospital) == OK);
    assert(!game.getCity().hasRoad(tower, hospital));
    assert(game.demolishRoad(tower, hospital) == NO_ROAD);
    Action action;
    assert(game.undo(action) == OK && action.type == ACTION_DEMOLISH);
    assert(game.getCity().isBlocked(tower, hospital));
    assert(game.getCity().strength(tower, hospital) == 2);
    assert(game.getCity().spread(tower, hospital) == 31);
    assert(game.getCity().roadIndex(tower, hospital) == indexA);
    assert(game.getCity().roadIndex(hospital, tower) == indexB);
    assert(game.undo(action) == OK && action.type == ACTION_REINFORCE);
    assert(game.undo(action) == OK && action.type == ACTION_BLOCK);

    // Remove both routes to the Hospital and Market from the tower.
    assert(game.demolishRoad(tower, hospital) == OK);
    auto cut = game.previewDemolition(tower, market);
    assert(cut.strandedPopulation == 140);
    assert(cut.strandedSurvivors.size() == 2);
    assert(cut.evacuationPossible);
    assert(game.demolishRoad(tower, market) == OK);
    assert(game.demolishRoad(-1, market) == BAD_LOCATION);
    game.endDay();
    assert(game.undo(action) == NOTHING_TO_UNDO);
    assert(!game.getCity().hasRoad(tower, market));

    City isolated;
    int safe = isolated.addLocation("Safe", 10, HAVEN);
    int sick = isolated.addLocation("Sick", 10);
    isolated.loc(sick).state = INFECTED;
    isolated.addRoad(safe, sick, 100);
    assert(isolated.removeRoad(safe, sick));
    int newly[MAXLOC];
    assert(spreadOneTurn(isolated, 0, true, newly) == 0);
    assert(isolated.loc(safe).state == SAFE);
    isolated.addRoad(safe, sick);
    assert(spreadOneTurn(isolated, 0, true, newly, safe) == 0);
    assert(isolated.loc(safe).state == SAFE);

    City chain;
    int base = chain.addLocation("Tower", 20, HAVEN);
    int clinic = chain.addLocation("Hospital", 30, HOSPITAL);
    int shop = chain.addLocation("Market", 40, MARKET);
    chain.addRoad(base, clinic);
    chain.addRoad(clinic, shop);
    Game chainGame(chain, level, "Test");
    auto hospitalCut = chainGame.previewDemolition(base, clinic);
    assert(hospitalCut.towerIsolated && hospitalCut.strandedPopulation == 70);
    assert(hospitalCut.strandedLocations.size() == 2);
    assert(chainGame.demolishRoad(base, clinic) == OK);
    assert(chainGame.undo(action) == OK);
    assert(chainGame.getDemolitionsLeft() == level.demolitionLimit);

    for (int i = 1; i <= LEVEL_COUNT; ++i) {
        City mission;
        LevelInfo info;
        assert(buildLevel(i, mission, info));
        assert(mission.havenId() >= 0 && mission.roadCount() > 0);
        assert(info.demolitionLimit == (i == 1 ? 0 : i == 2 ? 1 : (i == 8 || i == 11) ? 3 : 2));
        // Exercise mission initialization and a night without expensive par estimation.
        info.endlessMode = true;
        info.eventChance = info.convoyChance = 0;
        Game missionGame(mission, info, "Test");
        missionGame.endDay();
        assert(missionGame.getDay() >= 1);
    }
    for (int i = 6; i <= CAMPAIGN_COUNT; ++i) {
        City mission; LevelInfo info;
        assert(buildLevel(i, mission, info));
        assert(info.chapterMission != CH_NONE);
        info.endlessMode = true;
        Game chapter(mission, info, "Test");
        if (i == 6 || i == 7 || i == 9 || i == 10 || i == 12) {
            auto options = chapter.operationOptions();
            auto it = std::find_if(options.begin(), options.end(), [](const OperationOption& o) { return o.enabled; });
            assert(it != options.end());
            assert(chapter.performOperation(it->id) == OK);
            if (i == 6) assert(chapter.chapterObjectiveMet());
            if (i == 10) assert(chapter.getCity().isBlocked(info.gateA, info.gateB));
            if (i == 12) assert(chapter.registeredCount() == 1);
            assert(chapter.undo(action) == OK && action.type == ACTION_CHAPTER);
            if (i == 6) assert(!chapter.chapterObjectiveMet());
            if (i == 10) assert(!chapter.getCity().isBlocked(info.gateA, info.gateB));
            if (i == 12) assert(chapter.registeredCount() == 0);
        }
        if (i == 8) assert(!chapter.chapterObjectiveMet());
        if (i == 7) {
            assert(chapter.performOperation(3) == OK && chapter.poweredFacility() == 6);
            assert(chapter.undo(action) == OK && chapter.poweredFacility() == -1);
        }
        if (i == 8 || i == 10 || i == 11) {
            int total = chapter.getCity().totalPopulation();
            int sitePop = chapter.getCity().loc(info.rescueSite).population;
            assert(chapter.performOperation(300) == OK);
            assert(chapter.hasShelterRescue() && chapter.getCity().totalPopulation() == total);
            assert(chapter.getCity().loc(info.rescueSite).population < sitePop);
            assert(chapter.undo(action) == OK && !chapter.hasShelterRescue());
            assert(chapter.getCity().loc(info.rescueSite).population == sitePop);
        }
    }
    LevelInfo signal;
    setDifficultyInfo(signal, 0);
    signal.chapterMission = CH_SIGNAL;
    signal.operationStart = base;
    signal.rescueDay = 1;
    signal.eventChance = signal.convoyChance = 0;
    Game missed(chain, signal, "Test");
    missed.endDay();
    assert(missed.operationFailed() && missed.stars() == 0);
    Game restored(chain, signal, "Test");
    assert(restored.performOperation(1) == OK);
    restored.endDay();
    assert(restored.wasRescued());
    std::cout << "Demolition backend checks passed.\n";
}
