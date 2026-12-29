// ============================================================================
//  ConvoyQueue.h - Queue of refugee convoys using a linked list (Queues lab)
//  Convoys reach the Radio Tower gates one after another (First In, First Out)
//  and wait there until the player decides what to do with them.
// ============================================================================
#ifndef CONVOYQUEUE_H
#define CONVOYQUEUE_H

#include <string>
#include "common.h"
using namespace std;

struct Convoy {
    int id;           // serial number (lets the frontend notice a new convoy)
    int size;         // number of refugees
    int type;         // ConvoyType: what skills they bring
    bool carrying;    // HIDDEN truth: do they carry the infection?
    int clue;         // what the player can see: Clue
    bool cleared;     // true after a quarantine proved they are healthy
};

inline string convoyTypeName(int t) {
    if (t == CV_ENGINEERS) return "Engineers";
    if (t == CV_SOLDIERS) return "Soldiers";
    if (t == CV_MEDICS) return "Medics";
    return "Skilled workers";
}

inline string convoyRewardText(int t) {
    if (t == CV_ENGINEERS) return "+2 barricades";
    if (t == CV_SOLDIERS) return "+2 soldiers";
    if (t == CV_MEDICS) return "+1 soldier, medical team";
    return "+1 barricade, +1 soldier";
}

inline string convoyClueText(int c) {
    if (c == CLUE_HEALTHY) return "They all look healthy.";
    if (c == CLUE_COUGHING) return "Some of them are coughing.";
    return "They refuse to answer questions about their health.";
}

class ConvoyQueue {
private:
    class CNode {
    public:
        Convoy data;
        CNode* next;
        CNode(const Convoy& c) { data = c; next = nullptr; }
    };
    CNode* front;
    CNode* rear;
    int count;

public:
    ConvoyQueue() { front = nullptr; rear = nullptr; count = 0; }
    ~ConvoyQueue() { clear(); }

    bool isEmpty() const { return front == nullptr; }
    int size() const { return count; }

    void enqueue(const Convoy& c) {
        CNode* n = new CNode(c);
        if (isEmpty()) front = rear = n;
        else { rear->next = n; rear = n; }
        count++;
    }

    bool dequeue(Convoy& out) {
        if (isEmpty()) return false;
        CNode* t = front;
        out = t->data;
        front = front->next;
        if (front == nullptr) rear = nullptr;
        delete t;
        count--;
        return true;
    }

    bool peek(Convoy& out) const {
        if (isEmpty()) return false;
        out = front->data;
        return true;
    }

    void clear() {
        Convoy t;
        while (dequeue(t)) {}
    }
};

#endif
