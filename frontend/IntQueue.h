// ============================================================================
//  IntQueue.h - Queue of integers using a linked list (Queues lab, Step 1)
//  Used by: BFS infection spread, BFS distances, BFS evacuation routes
// ============================================================================
#ifndef INTQUEUE_H
#define INTQUEUE_H

class IntQueue {
private:
    class QNode {
    public:
        int data;
        QNode* next;
        QNode(int d) { data = d; next = nullptr; }
    };
    QNode* front;
    QNode* rear;
    int count;

public:
    IntQueue() { front = nullptr; rear = nullptr; count = 0; }
    ~IntQueue() { clear(); }

    bool isEmpty() const { return front == nullptr; }
    int size() const { return count; }

    void enqueue(int value) {
        QNode* n = new QNode(value);
        if (isEmpty()) {
            front = rear = n;          // first node is both front and rear
        } else {
            rear->next = n;            // link after the current rear
            rear = n;
        }
        count++;
    }

    bool dequeue(int& out) {
        if (isEmpty()) return false;   // underflow
        QNode* temp = front;
        out = temp->data;
        front = front->next;
        if (front == nullptr) rear = nullptr;   // queue became empty
        delete temp;
        count--;
        return true;
    }

    void clear() {
        int t;
        while (dequeue(t)) {}
    }
};

#endif
