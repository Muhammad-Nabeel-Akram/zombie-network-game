// ============================================================================
//  Leaderboard.h - Binary Search Tree keyed by score (BST labs)
//  Smaller scores go left, larger (or equal) go right. A REVERSE inorder
//  traversal (Right, Node, Left) gives the scores from highest to lowest.
//  Saved to a text file in PREORDER, so reloading rebuilds the same tree.
// ============================================================================
#ifndef LEADERBOARD_H
#define LEADERBOARD_H

#include <fstream>
#include <string>
#include <vector>
#include "common.h"
using namespace std;

struct Record {
    string name;     // player name
    string level;    // level title
    int score;       // population saved
    int stars;       // 0 - 3
};

class Leaderboard {
private:
    class BNode {
    public:
        Record data;
        BNode* left;
        BNode* right;
        BNode(const Record& r) { data = r; left = nullptr; right = nullptr; }
    };
    BNode* root;
    int count;

    BNode* insert(BNode* node, const Record& r) {
        if (node == nullptr) return new BNode(r);
        if (r.score < node->data.score) node->left = insert(node->left, r);
        else node->right = insert(node->right, r);   // equal scores go right
        return node;
    }

    // Right, Node, Left  ->  highest score first
    void reverseInorder(BNode* node, vector<Record>& out, int limit, const string& level) const {
        if (node == nullptr || (int)out.size() >= limit) return;
        reverseInorder(node->right, out, limit, level);
        if ((int)out.size() < limit && (level.empty() || node->data.level == level))
            out.push_back(node->data);
        reverseInorder(node->left, out, limit, level);
    }

    void preorderSave(BNode* node, ofstream& out) const {
        if (node == nullptr) return;
        out << node->data.name << "|" << node->data.level << "|" << node->data.score << "|" << node->data.stars << "\n";
        preorderSave(node->left, out);
        preorderSave(node->right, out);
    }

    void destroy(BNode* node) {      // postorder: children before parent
        if (node == nullptr) return;
        destroy(node->left);
        destroy(node->right);
        delete node;
    }

public:
    Leaderboard() { root = nullptr; count = 0; }
    ~Leaderboard() { destroy(root); }

    int size() const { return count; }

    void add(const Record& r) {
        root = insert(root, r);
        count++;
    }

    // top k records; level = "" means all levels
    vector<Record> top(int k, const string& level = "") const {
        vector<Record> out;
        reverseInorder(root, out, k, level);
        return out;
    }

    bool save(const string& file) const {
        ofstream out(file.c_str());
        if (!out) return false;
        preorderSave(root, out);
        return true;
    }

    bool load(const string& file) {
        ifstream in(file.c_str());
        if (!in) return false;
        string line;
        while (getline(in, line)) {
            line = trimStr(line);
            if (line.empty()) continue;
            // name|level|score|stars
            size_t p1 = line.find('|');
            size_t p2 = (p1 == string::npos) ? string::npos : line.find('|', p1 + 1);
            size_t p3 = (p2 == string::npos) ? string::npos : line.find('|', p2 + 1);
            if (p3 == string::npos) continue;
            string sc = line.substr(p2 + 1, p3 - p2 - 1);
            string st = line.substr(p3 + 1);
            if (!isNumberStr(sc) || !isNumberStr(st) || sc.size() > 9) continue;
            Record r;
            r.name = line.substr(0, p1);
            r.level = line.substr(p1 + 1, p2 - p1 - 1);
            r.score = stoi(sc);
            r.stars = stoi(st);
            add(r);
        }
        return true;
    }
};

#endif
