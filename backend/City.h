// ============================================================================
//  City.h - The city as a GRAPH stored with ADJACENCY LISTS (Graphs lab)
//  Each location keeps a singly linked list of the roads that leave it.
//  A road between a and b appears in both lists (undirected graph).
//  Every road also stores:
//     spread   - % chance the infection crosses it in one night
//     blocked  - is it barricaded?
//     strength - barricade strength (1 = weak, 2 = reinforced, 0 = none)
//  Name lookup uses our own HashTable.
// ============================================================================
#ifndef CITY_H
#define CITY_H

#include "common.h"
#include "HashTable.h"

// one road in a location's adjacency list
class EdgeNode {
public:
    int to;          // the location at the other end
    bool blocked;    // barricaded by the player?
    int strength;    // barricade strength
    int spread;      // % chance to spread the infection per night
    EdgeNode* next;
    EdgeNode(int t) { to = t; blocked = false; strength = 0; spread = 70; next = nullptr; }
};

struct Location {
    string name;
    int population;
    int refugees;        // how many of the people are settled refugees
    State state;
    LocType type;
    int row, col;        // position on the frontend map grid
    EdgeNode* head;      // adjacency list
};

class City {
private:
    Location locs[MAXLOC];
    int n;
    int haven;              // id of the Radio Tower, -1 if none
    HashTable nameIndex;    // lowercase name -> id

    // insert at the END of a's list so roads keep the order they were added
    void appendEdge(int a, int b, bool blocked, int strength, int spread) {
        EdgeNode* e = new EdgeNode(b);
        e->blocked = blocked;
        e->strength = strength;
        e->spread = spread;
        if (locs[a].head == nullptr) {
            locs[a].head = e;
            return;
        }
        EdgeNode* p = locs[a].head;
        while (p->next != nullptr) p = p->next;
        p->next = e;
    }

    void clear() {
        for (int i = 0; i < n; i++) {
            EdgeNode* e = locs[i].head;
            while (e != nullptr) {
                EdgeNode* t = e;
                e = e->next;
                delete t;
            }
            locs[i].head = nullptr;
        }
        n = 0;
        haven = -1;
        nameIndex.clear();
    }

    // deep copy: new nodes for every road (needed by the "what-if" solver)
    void copyFrom(const City& o) {
        for (int i = 0; i < o.n; i++) {
            const Location& L = o.locs[i];
            addLocation(L.name, L.population, L.type, L.row, L.col);
            locs[i].state = L.state;
            locs[i].refugees = L.refugees;
        }
        for (int i = 0; i < o.n; i++)
            for (EdgeNode* e = o.locs[i].head; e != nullptr; e = e->next)
                appendEdge(i, e->to, e->blocked, e->strength, e->spread);
    }

public:
    City() {
        n = 0;
        haven = -1;
        for (int i = 0; i < MAXLOC; i++) locs[i].head = nullptr;
    }
    City(const City& o) {           // copy constructor
        n = 0;
        haven = -1;
        for (int i = 0; i < MAXLOC; i++) locs[i].head = nullptr;
        copyFrom(o);
    }
    City& operator=(const City& o) {  // assignment operator
        if (this != &o) {
            clear();
            copyFrom(o);
        }
        return *this;
    }
    ~City() { clear(); }

    int size() const { return n; }
    int havenId() const { return haven; }
    bool valid(int id) const { return id >= 0 && id < n; }

    Location& loc(int id) { return locs[id]; }
    const Location& loc(int id) const { return locs[id]; }
    EdgeNode* roads(int id) const { return locs[id].head; }

    // the road a -> b, or nullptr
    EdgeNode* findEdge(int a, int b) const {
        if (!valid(a) || !valid(b)) return nullptr;
        for (EdgeNode* e = locs[a].head; e != nullptr; e = e->next)
            if (e->to == b) return e;
        return nullptr;
    }

    // returns the new id (0-based), or -1 if the city is full / name is taken
    int addLocation(const string& name, int population, LocType type = NORMAL, int row = 0, int col = 0) {
        if (n >= MAXLOC || name.empty()) return -1;
        if (nameIndex.find(toLowerStr(name)) != -1) return -1;
        int id = n;
        locs[id].name = name;
        locs[id].population = population;
        locs[id].refugees = 0;
        locs[id].type = type;
        locs[id].row = row;
        locs[id].col = col;
        locs[id].head = nullptr;
        locs[id].state = SAFE;
        if (type == HAVEN) haven = id;     // the Radio Tower can fall too!
        nameIndex.insert(toLowerStr(name), id);
        n++;
        return id;
    }

    bool setLocationType(int id, LocType type) {
        if (!valid(id)) return false;
        if (type == HAVEN && haven != -1 && haven != id) return false;
        if (locs[id].type == HAVEN && type != HAVEN) haven = -1;
        locs[id].type = type;
        if (type == HAVEN) haven = id;
        return true;
    }

    bool hasRoad(int a, int b) const { return findEdge(a, b) != nullptr; }

    bool addRoad(int a, int b, int spread = 70) {
        if (a == b || !valid(a) || !valid(b) || hasRoad(a, b)) return false;
        appendEdge(a, b, false, 0, spread);
        appendEdge(b, a, false, 0, spread);
        return true;
    }

    bool removeRoad(int a, int b) {
        if (!valid(a) || !valid(b) || a == b || !hasRoad(a, b)) return false;
        auto eraseOne = [&](int from, int to) {
            EdgeNode* prev = nullptr; EdgeNode* cur = locs[from].head;
            while (cur && cur->to != to) { prev = cur; cur = cur->next; }
            if (!cur) return;
            if (prev) prev->next = cur->next; else locs[from].head = cur->next;
            delete cur;
        };
        eraseOne(a, b); eraseOne(b, a); return true;
    }

    int roadIndex(int a, int b) const {
        if (!valid(a)) return -1;
        int index = 0;
        for (EdgeNode* e = roads(a); e; e = e->next, ++index)
            if (e->to == b) return index;
        return -1;
    }

    // Restore the saved properties and adjacency order for same-day undo.
    bool restoreRoad(int a, int b, bool blocked, int strength, int spread, int indexA, int indexB) {
        if (!addRoad(a, b, spread)) return false;
        auto reposition = [&](int from, int to, int index) {
            EdgeNode** link = &locs[from].head;
            while (*link && (*link)->to != to) link = &(*link)->next;
            EdgeNode* node = *link;
            if (!node) return;
            *link = node->next;
            EdgeNode** dest = &locs[from].head;
            for (int i = 0; *dest && i < index; ++i) dest = &(*dest)->next;
            node->next = *dest;
            *dest = node;
        };
        reposition(a, b, indexA);
        reposition(b, a, indexB);
        setBlocked(a, b, blocked);
        setStrength(a, b, strength);
        return true;
    }

    bool removeLocation(int id) {
        if (!valid(id)) return false;
        City rebuilt; int remap[MAXLOC];
        for (int i = 0; i < MAXLOC; ++i) remap[i] = -1;
        for (int i = 0; i < n; ++i) {
            if (i == id) continue;
            const Location& old = locs[i];
            int nextId = rebuilt.addLocation(old.name, old.population, old.type, old.row, old.col);
            if (nextId < 0) return false;
            remap[i] = nextId;
            rebuilt.loc(nextId).state = old.state;
            rebuilt.loc(nextId).refugees = old.refugees;
        }
        for (int i = 0; i < n; ++i) {
            if (i == id) continue;
            for (EdgeNode* e = locs[i].head; e; e = e->next) {
                if (e->to > i && e->to != id && remap[i] >= 0 && remap[e->to] >= 0) {
                    rebuilt.addRoad(remap[i], remap[e->to], e->spread);
                    rebuilt.setBlocked(remap[i], remap[e->to], e->blocked);
                    rebuilt.setStrength(remap[i], remap[e->to], e->strength);
                }
            }
        }
        *this = rebuilt; return true;
    }

    bool isBlocked(int a, int b) const {
        EdgeNode* e = findEdge(a, b);
        return e != nullptr && e->blocked;
    }

    // a new barricade has strength 1; removing it sets strength 0
    void setBlocked(int a, int b, bool value) {
        EdgeNode* x = findEdge(a, b);
        EdgeNode* y = findEdge(b, a);
        if (x == nullptr || y == nullptr) return;
        x->blocked = y->blocked = value;
        x->strength = y->strength = value ? 1 : 0;
    }

    int strength(int a, int b) const {
        EdgeNode* e = findEdge(a, b);
        return e == nullptr ? 0 : e->strength;
    }

    void setStrength(int a, int b, int s) {
        EdgeNode* x = findEdge(a, b);
        EdgeNode* y = findEdge(b, a);
        if (x == nullptr || y == nullptr) return;
        x->strength = y->strength = s;
    }

    int spread(int a, int b) const {
        EdgeNode* e = findEdge(a, b);
        return e == nullptr ? 0 : e->spread;
    }

    void setSpread(int a, int b, int pct) {
        EdgeNode* x = findEdge(a, b);
        EdgeNode* y = findEdge(b, a);
        if (x == nullptr || y == nullptr) return;
        x->spread = y->spread = pct;
    }

    int degree(int id) const {
        int d = 0;
        for (EdgeNode* e = locs[id].head; e != nullptr; e = e->next) d++;
        return d;
    }

    int openDegree(int id) const {
        int d = 0;
        for (EdgeNode* e = locs[id].head; e != nullptr; e = e->next)
            if (!e->blocked) d++;
        return d;
    }

    int roadCount() const {
        int s = 0;
        for (int i = 0; i < n; i++) s += degree(i);
        return s / 2;
    }

    int blockedCount() const {
        int s = 0;
        for (int i = 0; i < n; i++)
            for (EdgeNode* e = locs[i].head; e != nullptr; e = e->next)
                if (e->blocked) s++;
        return s / 2;
    }

    int count(State s) const {
        int c = 0;
        for (int i = 0; i < n; i++)
            if (locs[i].state == s) c++;
        return c;
    }

    int totalPopulation() const {
        int s = 0;
        for (int i = 0; i < n; i++) s += locs[i].population;
        return s;
    }

    int findByName(const string& name) const {
        return nameIndex.find(toLowerStr(trimStr(name)));
    }

    // the player types either a number (1-based, as shown on the map) or a name
    int parseLocation(const string& input) const {
        string s = trimStr(input);
        if (s.empty()) return -1;
        if (isNumberStr(s)) {
            if (s.size() > 3) return -1;
            int id = stoi(s) - 1;
            return valid(id) ? id : -1;
        }
        return findByName(s);
    }
};

#endif
