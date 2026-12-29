// ============================================================================
//  ActionStack.h - Stack of player actions using a linked list (Stacks lab)
//  Used by: UNDO of the current day's orders (Last In, First Out)
// ============================================================================
#ifndef ACTIONSTACK_H
#define ACTIONSTACK_H

#include "common.h"

struct Action {
    int type;   // ACTION_BLOCK or ACTION_PROTECT
    int a;      // location id (or first end of the road)
    int b;      // second end of the road (-1 for protect)
};

class ActionStack {
private:
    class SNode {
    public:
        Action data;
        SNode* next;
        SNode(const Action& d) { data = d; next = nullptr; }
    };
    SNode* top;
    int count;

public:
    ActionStack() { top = nullptr; count = 0; }
    ~ActionStack() { clear(); }

    bool isEmpty() const { return top == nullptr; }
    int size() const { return count; }

    void push(const Action& act) {
        SNode* n = new SNode(act);
        n->next = top;     // new node sits on the old top
        top = n;
        count++;
    }

    bool pop(Action& out) {
        if (isEmpty()) return false;   // underflow
        SNode* temp = top;
        out = temp->data;
        top = top->next;
        delete temp;
        count--;
        return true;
    }

    void clear() {
        Action t;
        while (pop(t)) {}
    }
};

#endif
