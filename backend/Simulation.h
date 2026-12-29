// ============================================================================
//  Simulation.h - all the algorithms that run on the city graph
//
//    spreadOneTurn ........ BFS, one level per night, random per road (IntQueue);
//                           a PROTECTED location falls only to 3 attackers at once
//    breakBarricades ...... barricades next to the infection can fail
//    distanceFromInfection  multi-source BFS (hops from the outbreak)
//    reachFromHaven ....... BFS from the Radio Tower (who can still evacuate)
//    evacuationRoute ...... BFS shortest path with a parent array
//    safeZones ............ recursive DFS (connected groups of survivors)
//    findChokeRoads ....... roads whose loss splits the safe city (DFS, brute force)
//    topRisk .............. Max Heap ranking of endangered locations
//    bestPlan ............. recursion over combinations of orders (the
//                           "what-if" solver used for hints and the par score)
//
//  SCORING: every surviving person counts 1 point if their location can still
//  reach the Radio Tower by open roads, and only 1/2 if they are cut off.
//  If the Radio Tower itself is infected the mission is lost (score 0).
// ============================================================================
#ifndef SIMULATION_H
#define SIMULATION_H

#include <cstdlib>
#include "City.h"
#include "IntQueue.h"
#include "RiskHeap.h"

// ---------------------------------------------------------------------------
//  Infection spread
// ---------------------------------------------------------------------------

// Can the infection still reach any SAFE location over an open road?
inline bool canSpread(const City& c) {
    for (int u = 0; u < c.size(); u++) {
        if (c.loc(u).state != INFECTED) continue;
        for (EdgeNode* e = c.roads(u); e != nullptr; e = e->next)
            if (!e->blocked && c.loc(e->to).state == SAFE) return true;
    }
    // a PROTECTED location can still be overrun by two infected neighbours
    for (int v = 0; v < c.size(); v++) {
        if (c.loc(v).state != PROTECTED) continue;
        int attackers = 0;
        for (EdgeNode* e = c.roads(v); e != nullptr; e = e->next)
            if (!e->blocked && c.loc(e->to).state == INFECTED) attackers++;
        if (attackers >= OVERRUN_ATTACKERS) return true;
    }
    return false;
}

// One night = one BFS level. Every infected location tries each open road to a
// SAFE neighbour; the attempt succeeds with the road's own spread chance.
// worstCase = true ignores the chances (used by the planner).
// newly[] receives the ids that fell; the count is returned.
inline int spreadOneTurn(City& c, int stormBonus, bool worstCase, int newly[], int shielded = -1) {
    IntQueue frontier;
    for (int id = 0; id < c.size(); id++)
        if (c.loc(id).state == INFECTED) frontier.enqueue(id);

    bool marked[MAXLOC];
    int assault[MAXLOC];   // successful attacks on each PROTECTED location tonight
    for (int i = 0; i < MAXLOC; i++) { marked[i] = false; assault[i] = 0; }
    int cnt = 0;

    int u;
    while (frontier.dequeue(u)) {
        for (EdgeNode* e = c.roads(u); e != nullptr; e = e->next) {
            int v = e->to;
            if (v == shielded) continue;
            State st = c.loc(v).state;
            if (e->blocked || marked[v] || st == INFECTED) continue;
            int chance = e->spread + stormBonus;
            if (chance > 95) chance = 95;
            if (!(worstCase || rand() % 100 < chance)) continue;
            // SAFE falls to one successful attack. PROTECTED (held by soldiers)
            // holds against fewer than OVERRUN_ATTACKERS attackers but is OVERRUN by that many in one night.
            if (st == SAFE || (st == PROTECTED && ++assault[v] >= OVERRUN_ATTACKERS)) {
                marked[v] = true;
                newly[cnt++] = v;
            }
        }
    }
    // apply after the scan so the infection moves only ONE level per night
    for (int i = 0; i < cnt; i++) c.loc(newly[i]).state = INFECTED;
    return cnt;
}

struct RoadHit {
    int a, b;
    bool broken;     // true = torn down, false = only damaged (strength 2 -> 1)
};

// Barricades next to an infected location are attacked every night.
// A strong barricade (2) is damaged first, a weak one (1) is torn down.
inline int breakBarricades(City& c, int stormBonus, RoadHit hits[], int gateA = -1, int gateB = -1) {
    int cnt = 0;
    for (int i = 0; i < c.size(); i++)
        for (EdgeNode* e = c.roads(i); e != nullptr; e = e->next) {
            int j = e->to;
            if (j < i || !e->blocked) continue;
            if ((i == gateA && j == gateB) || (i == gateB && j == gateA)) continue;
            if (c.loc(i).state != INFECTED && c.loc(j).state != INFECTED) continue;
            if (rand() % 100 >= BREAK_CHANCE + stormBonus) continue;
            if (cnt >= MAX_ROADS) return cnt;
            hits[cnt].a = i;
            hits[cnt].b = j;
            if (c.strength(i, j) >= 2) {
                c.setStrength(i, j, 1);
                hits[cnt].broken = false;
            } else {
                c.setBlocked(i, j, false);
                hits[cnt].broken = true;
            }
            cnt++;
        }
    return cnt;
}

// ---------------------------------------------------------------------------
//  Reachability, scoring
// ---------------------------------------------------------------------------

// reach[i] = true if location i can reach the Radio Tower over open roads
// without passing through an infected location.
inline void reachFromHaven(const City& c, bool reach[]) {
    for (int i = 0; i < MAXLOC; i++) reach[i] = false;
    int h = c.havenId();
    if (h < 0 || c.loc(h).state == INFECTED) return;
    IntQueue q;
    reach[h] = true;
    q.enqueue(h);
    int u;
    while (q.dequeue(u)) {
        for (EdgeNode* e = c.roads(u); e != nullptr; e = e->next) {
            int v = e->to;
            if (reach[v] || e->blocked || c.loc(v).state == INFECTED) continue;
            reach[v] = true;
            q.enqueue(v);
        }
    }
}

inline bool towerFallen(const City& c) {
    int h = c.havenId();
    return h >= 0 && c.loc(h).state == INFECTED;
}

inline int evaluateScore(const City& c) {
    if (towerFallen(c)) return 0;              // the mission is lost
    bool reach[MAXLOC];
    reachFromHaven(c, reach);
    int s = 0;
    for (int i = 0; i < c.size(); i++) {
        if (c.loc(i).state == INFECTED) continue;
        s += reach[i] ? c.loc(i).population : c.loc(i).population / 2;
    }
    return s;
}

// people alive but cut off from the Radio Tower
inline int strandedPopulation(const City& c) {
    bool reach[MAXLOC];
    reachFromHaven(c, reach);
    int s = 0;
    for (int i = 0; i < c.size(); i++)
        if (c.loc(i).state != INFECTED && !reach[i]) s += c.loc(i).population;
    return s;
}

// Planner's simulation: worst case (every open road spreads), barricades hold,
// for 'nights' nights. The city is passed BY VALUE, so the real game is unchanged.
inline int simulateToEnd(City c, int nights) {
    int newly[MAXLOC];
    int n = 0;
    while (n < nights && canSpread(c)) {
        spreadOneTurn(c, 0, true, newly);
        n++;
    }
    return evaluateScore(c);
}

// ---------------------------------------------------------------------------
//  Distances and routes (BFS)
// ---------------------------------------------------------------------------

// Multi-source BFS: dist[i] = hops from the nearest infected location,
// -1 if the infection can never reach it. Protected places stop the walk.
inline void distanceFromInfection(const City& c, int dist[]) {
    IntQueue q;
    for (int i = 0; i < MAXLOC; i++) dist[i] = -1;
    for (int id = 0; id < c.size(); id++)
        if (c.loc(id).state == INFECTED) {
            dist[id] = 0;
            q.enqueue(id);
        }
    int u;
    while (q.dequeue(u)) {
        for (EdgeNode* e = c.roads(u); e != nullptr; e = e->next) {
            int v = e->to;
            if (dist[v] != -1 || e->blocked || c.loc(v).state == PROTECTED) continue;
            dist[v] = dist[u] + 1;
            q.enqueue(v);
        }
    }
}

// plain hop distance from a set of sources, ignoring states and barricades
inline void hopDistances(const City& c, const int src[], int ns, int dist[]) {
    IntQueue q;
    for (int i = 0; i < MAXLOC; i++) dist[i] = -1;
    for (int i = 0; i < ns; i++) {
        dist[src[i]] = 0;
        q.enqueue(src[i]);
    }
    int u;
    while (q.dequeue(u))
        for (EdgeNode* e = c.roads(u); e != nullptr; e = e->next)
            if (dist[e->to] == -1) {
                dist[e->to] = dist[u] + 1;
                q.enqueue(e->to);
            }
}

// Shortest safe evacuation route from 'from' to the Radio Tower.
// path[] gets the ids in order; returns the number of locations (0 = none).
inline int evacuationRoute(const City& c, int from, int path[]) {
    int to = c.havenId();
    if (to < 0 || !c.valid(from) || c.loc(from).state == INFECTED) return 0;
    if (from == to) { path[0] = from; return 1; }

    int parent[MAXLOC];
    bool seen[MAXLOC];
    for (int i = 0; i < MAXLOC; i++) { parent[i] = -1; seen[i] = false; }
    IntQueue q;
    seen[from] = true;
    q.enqueue(from);
    int u;
    while (q.dequeue(u)) {
        for (EdgeNode* e = c.roads(u); e != nullptr; e = e->next) {
            int v = e->to;
            if (seen[v] || e->blocked || c.loc(v).state == INFECTED) continue;
            seen[v] = true;
            parent[v] = u;
            if (v == to) {
                int rev[MAXLOC], len = 0;
                for (int x = to; x != -1; x = parent[x]) rev[len++] = x;
                for (int i = 0; i < len; i++) path[i] = rev[len - 1 - i];  // reverse
                return len;
            }
            q.enqueue(v);
        }
    }
    return 0;
}

// ---------------------------------------------------------------------------
//  Safe zones (recursive DFS) and choke points
// ---------------------------------------------------------------------------

inline void dfsZone(const City& c, int u, int zone, int zoneOf[]) {
    zoneOf[u] = zone;
    for (EdgeNode* e = c.roads(u); e != nullptr; e = e->next) {
        int v = e->to;
        if (zoneOf[v] != -1 || e->blocked || c.loc(v).state == INFECTED) continue;
        dfsZone(c, v, zone, zoneOf);
    }
}

// zoneOf[i] = zone number of location i (-1 for infected); returns #zones
inline int safeZones(const City& c, int zoneOf[]) {
    for (int i = 0; i < MAXLOC; i++) zoneOf[i] = -1;
    int zones = 0;
    for (int i = 0; i < c.size(); i++) {
        if (zoneOf[i] != -1 || c.loc(i).state == INFECTED) continue;
        dfsZone(c, i, zones, zoneOf);
        zones++;
    }
    return zones;
}

// CHOKE POINTS: open roads that, if they were cut, would split the safe part of
// the city into more zones. Brute force: block each road, count zones with DFS,
// unblock it. Fills a[] and b[]; returns how many.
inline int findChokeRoads(const City& c, int a[], int b[]) {
    City t = c;
    int zoneOf[MAXLOC];
    int base = safeZones(t, zoneOf);
    int cnt = 0;
    for (int i = 0; i < c.size(); i++)
        for (EdgeNode* e = c.roads(i); e != nullptr; e = e->next) {
            int j = e->to;
            if (j < i || e->blocked) continue;
            if (c.loc(i).state == INFECTED || c.loc(j).state == INFECTED) continue;
            t.setBlocked(i, j, true);
            int z = safeZones(t, zoneOf);
            t.setBlocked(i, j, false);
            if (z > base && cnt < MAX_ROADS) {
                a[cnt] = i;
                b[cnt] = j;
                cnt++;
            }
        }
    return cnt;
}

// ---------------------------------------------------------------------------
//  Risk ranking (Max Heap)
//    risk = 10 * infected neighbours  + 4 * open roads
//         +  4 * max(0, 6 - hops)     + population / 500
//         +  5 if it is a Hospital or Market (valuable)
//         + 30 if it is the Radio Tower (losing it loses the mission)
// ---------------------------------------------------------------------------

inline RiskEntry riskOf(const City& c, int id, const int dist[]) {
    RiskEntry r;
    r.id = id;
    r.openRoads = c.openDegree(id);
    r.infectedNeighbours = 0;
    for (EdgeNode* e = c.roads(id); e != nullptr; e = e->next)
        if (!e->blocked && c.loc(e->to).state == INFECTED) r.infectedNeighbours++;
    r.hops = dist[id];
    int closeness = (r.hops < 0) ? 0 : (6 - r.hops > 0 ? 6 - r.hops : 0);
    r.score = r.infectedNeighbours * 10 + r.openRoads * 4 + closeness * 4 + c.loc(id).population / 500;
    if (c.loc(id).type == HOSPITAL || c.loc(id).type == MARKET) r.score += 5;
    if (c.loc(id).type == HAVEN) r.score += 30;
    return r;
}

// top k SAFE locations; returns how many were written
inline int topRisk(const City& c, RiskEntry out[], int k) {
    int dist[MAXLOC];
    distanceFromInfection(c, dist);
    RiskHeap heap;
    for (int id = 0; id < c.size(); id++)
        if (c.loc(id).state == SAFE && dist[id] != -1) heap.insert(riskOf(c, id, dist));
    int cnt = 0;
    RiskEntry r;
    while (cnt < k && heap.extractMax(r)) out[cnt++] = r;
    return cnt;
}

// ---------------------------------------------------------------------------
//  What-if solver (recursion over combinations)
//  Tries every combination of today's candidate orders, lets the infection
//  run (worst case) until the rescue, and keeps the plan with the best score.
// ---------------------------------------------------------------------------

struct Move {
    int type;   // ACTION_BLOCK / ACTION_PROTECT
    int a, b;
};

const int MAX_PLAN = 5;
const int MAX_CAND = 14;

struct Plan {
    Move moves[MAX_PLAN];
    int count;
    int score;
};

inline void applyMove(City& c, const Move& m) {
    if (m.type == ACTION_PROTECT) {
        if (c.loc(m.a).state == SAFE) c.loc(m.a).state = PROTECTED;
    } else {
        c.setBlocked(m.a, m.b, true);
    }
}

// Candidate orders: roads on the front line (and one step behind it),
// plus the most endangered locations from the heap.
inline int findCandidates(const City& c, bool canBlock, bool canProtect, Move cand[]) {
    int nc = 0;
    int dist[MAXLOC];
    distanceFromInfection(c, dist);
    if (canBlock) {
        for (int step = 0; step <= 1; step++)
            for (int u = 0; u < c.size(); u++) {
                if (dist[u] != step || c.loc(u).state == PROTECTED) continue;
                for (EdgeNode* e = c.roads(u); e != nullptr; e = e->next) {
                    int v = e->to;
                    if (e->blocked || c.loc(v).state != SAFE || dist[v] != step + 1) continue;
                    if (nc < 8) {
                        Move m;
                        m.type = ACTION_BLOCK; m.a = u; m.b = v;
                        cand[nc++] = m;
                    }
                }
            }
    }
    if (canProtect) {
        RiskEntry top[MAXLOC];
        int k = topRisk(c, top, 6);
        for (int i = 0; i < k && nc < MAX_CAND; i++) {
            Move m;
            m.type = ACTION_PROTECT; m.a = top[i].id; m.b = -1;
            cand[nc++] = m;
        }
    }
    return nc;
}

inline void searchPlans(const City& base, const Move cand[], int nc, int start, int orders,
                        int barricades, int soldiers, int nights,
                        Move cur[], int curLen, Plan& best) {
    // evaluate the current combination
    City t = base;
    for (int i = 0; i < curLen; i++) applyMove(t, cur[i]);
    int s = simulateToEnd(t, nights);
    if (s > best.score || (s == best.score && curLen < best.count)) {
        best.score = s;
        best.count = curLen;
        for (int i = 0; i < curLen; i++) best.moves[i] = cur[i];
    }
    if (orders == 0 || curLen == MAX_PLAN) return;   // base case

    // try adding each remaining candidate (combinations, not permutations)
    for (int i = start; i < nc; i++) {
        bool isBlock = (cand[i].type == ACTION_BLOCK);
        if (isBlock && barricades == 0) continue;
        if (!isBlock && soldiers == 0) continue;
        cur[curLen] = cand[i];
        searchPlans(base, cand, nc, i + 1, orders - 1,
                    barricades - (isBlock ? 1 : 0), soldiers - (isBlock ? 0 : 1), nights,
                    cur, curLen + 1, best);
    }
}

inline Plan bestPlan(const City& c, int orders, int barricades, int soldiers, int nights) {
    Move cand[MAX_CAND];
    int nc = findCandidates(c, barricades > 0, soldiers > 0, cand);
    Plan best;
    best.count = 0;
    best.score = -1;
    Move cur[MAX_PLAN];
    if (orders > MAX_PLAN) orders = MAX_PLAN;
    searchPlans(c, cand, nc, 0, orders, barricades, soldiers, nights, cur, 0, best);
    return best;
}

#endif
