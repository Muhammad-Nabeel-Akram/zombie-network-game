// ============================================================================
//  EventLog.h - Mission journal using a DOUBLY linked list (Lab 7)
//  Every order and every fallen location is recorded. Because each node has
//  prev and next, the journal can be read oldest-first or newest-first.
// ============================================================================
#ifndef EVENTLOG_H
#define EVENTLOG_H

#include <string>
using namespace std;

class LogNode {
public:
    int day;
    string text;
    LogNode* prev;
    LogNode* next;
    LogNode(int d, const string& t) { day = d; text = t; prev = nullptr; next = nullptr; }
};

class EventLog {
private:
    LogNode* head;
    LogNode* tail;
    int count;

public:
    EventLog() { head = nullptr; tail = nullptr; count = 0; }
    ~EventLog() { clear(); }

    // insert at end (O(1) because we keep a tail pointer)
    void add(int day, const string& text) {
        LogNode* n = new LogNode(day, text);
        if (tail == nullptr) {
            head = tail = n;
        } else {
            tail->next = n;
            n->prev = tail;
            tail = n;
        }
        count++;
    }

    // remove the newest entry (used when an order is undone)
    void removeLast() {
        if (tail == nullptr) return;
        LogNode* t = tail;
        tail = tail->prev;
        if (tail == nullptr) head = nullptr;
        else tail->next = nullptr;
        delete t;
        count--;
    }

    const LogNode* first() const { return head; }   // walk with ->next
    const LogNode* last() const { return tail; }    // walk with ->prev
    int size() const { return count; }

    void clear() {
        LogNode* cur = head;
        while (cur != nullptr) {
            LogNode* t = cur;
            cur = cur->next;
            delete t;
        }
        head = tail = nullptr;
        count = 0;
    }
};

#endif
