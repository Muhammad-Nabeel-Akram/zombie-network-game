// ============================================================================
//  MessageQueue.h - Queue of radio messages using a linked list
//  Used by: survivors' radio calls and advisor tips. They arrive in order
//  and the frontend reads them in the same order (First In, First Out).
// ============================================================================
#ifndef MESSAGEQUEUE_H
#define MESSAGEQUEUE_H

#include <string>
#include "common.h"
using namespace std;

struct Message {
    string sender;   // e.g. "SGT. RAZA" or "Dr. Ayesha (City Hospital)"
    string text;
    int kind;        // MSG_SURVIVOR, MSG_ADVISOR, MSG_EVENT or MSG_CONVOY
};

class MessageQueue {
private:
    class MNode {
    public:
        Message data;
        MNode* next;
        MNode(const Message& m) { data = m; next = nullptr; }
    };
    MNode* front;
    MNode* rear;
    int count;

public:
    MessageQueue() { front = nullptr; rear = nullptr; count = 0; }
    ~MessageQueue() { clear(); }

    bool isEmpty() const { return front == nullptr; }
    int size() const { return count; }

    void enqueue(const string& sender, const string& text, int kind) {
        Message m;
        m.sender = sender;
        m.text = text;
        m.kind = kind;
        MNode* n = new MNode(m);
        if (isEmpty()) front = rear = n;
        else { rear->next = n; rear = n; }
        count++;
    }

    bool dequeue(Message& out) {
        if (isEmpty()) return false;
        MNode* temp = front;
        out = temp->data;
        front = front->next;
        if (front == nullptr) rear = nullptr;
        delete temp;
        count--;
        return true;
    }

    void clear() {
        Message t;
        while (dequeue(t)) {}
    }
};

#endif
