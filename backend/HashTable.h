// ============================================================================
//  HashTable.h - Hash table with separate chaining (Hashing, week 12)
//  Maps a location name (lowercase) to its id, so the player can type
//  "hospital" instead of a number. Average lookup time O(1).
// ============================================================================
#ifndef HASHTABLE_H
#define HASHTABLE_H

#include <string>
using namespace std;

class HashTable {
private:
    class HNode {
    public:
        string key;
        int value;
        HNode* next;
        HNode(const string& k, int v) { key = k; value = v; next = nullptr; }
    };

    static const int BUCKETS = 31;   // prime number of buckets
    HNode* table[BUCKETS];

    // polynomial rolling hash
    int hashOf(const string& key) const {
        unsigned long h = 0;
        for (int i = 0; i < (int)key.size(); i++)
            h = h * 31 + (unsigned char)key[i];
        return (int)(h % BUCKETS);
    }

public:
    HashTable() {
        for (int i = 0; i < BUCKETS; i++) table[i] = nullptr;
    }
    ~HashTable() { clear(); }

    // insert, or update the value if the key already exists
    void insert(const string& key, int value) {
        int b = hashOf(key);
        for (HNode* p = table[b]; p != nullptr; p = p->next)
            if (p->key == key) { p->value = value; return; }
        HNode* n = new HNode(key, value);
        n->next = table[b];      // insert at the front of the chain
        table[b] = n;
    }

    // returns the value, or -1 if the key is not present
    int find(const string& key) const {
        int b = hashOf(key);
        for (HNode* p = table[b]; p != nullptr; p = p->next)
            if (p->key == key) return p->value;
        return -1;
    }

    void clear() {
        for (int i = 0; i < BUCKETS; i++) {
            HNode* p = table[i];
            while (p != nullptr) {
                HNode* t = p;
                p = p->next;
                delete t;
            }
            table[i] = nullptr;
        }
    }
};

#endif
