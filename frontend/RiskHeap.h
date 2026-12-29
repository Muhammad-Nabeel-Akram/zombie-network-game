// ============================================================================
//  RiskHeap.h - Max Heap stored in an array (Heaps lab)
//  Ranks safe locations by risk score: the most endangered comes out first.
//  parent(i) = (i-1)/2, children = 2i+1 and 2i+2
// ============================================================================
#ifndef RISKHEAP_H
#define RISKHEAP_H

#include "common.h"

struct RiskEntry {
    int id;
    int score;
    int openRoads;
    int infectedNeighbours;
    int hops;           // distance from the infection, -1 = unreachable
};

class RiskHeap {
private:
    RiskEntry a[MAXLOC];
    int n;

    // higher score first; on a tie the smaller id first
    bool higher(const RiskEntry& x, const RiskEntry& y) const {
        if (x.score != y.score) return x.score > y.score;
        return x.id < y.id;
    }

    void swapEntries(int i, int j) {
        RiskEntry t = a[i];
        a[i] = a[j];
        a[j] = t;
    }

public:
    RiskHeap() { n = 0; }
    bool isEmpty() const { return n == 0; }
    int size() const { return n; }

    // insert + percolate up
    void insert(const RiskEntry& e) {
        if (n >= MAXLOC) return;
        a[n] = e;
        int i = n;
        n++;
        while (i > 0) {
            int p = (i - 1) / 2;
            if (higher(a[i], a[p])) {
                swapEntries(i, p);
                i = p;
            } else {
                break;
            }
        }
    }

    // remove the root + percolate down
    bool extractMax(RiskEntry& out) {
        if (n == 0) return false;
        out = a[0];
        a[0] = a[n - 1];
        n--;
        int i = 0;
        while (2 * i + 1 < n) {
            int bigger = 2 * i + 1;
            if (bigger + 1 < n && higher(a[bigger + 1], a[bigger])) bigger++;
            if (higher(a[bigger], a[i])) {
                swapEntries(i, bigger);
                i = bigger;
            } else {
                break;
            }
        }
        return true;
    }
};

#endif
