// Ranked records stored in an AVL-balanced binary search tree.
// The text format remains name|level|score|stars for compatibility with old saves.
#ifndef LEADERBOARD_H
#define LEADERBOARD_H

#include <algorithm>
#include <fstream>
#include <filesystem>
#include <string>
#include <unordered_map>
#include <vector>
#include "common.h"

struct Record {
    std::string name;
    std::string level;
    int score;
    int stars;
};

class Leaderboard {
    struct Node {
        Record data;
        Node* left = nullptr;
        Node* right = nullptr;
        int height = 1;
        explicit Node(const Record& r) : data(r) {}
    };
    Node* root = nullptr;
    int count = 0;
    mutable bool ranksValid = false;
    mutable std::unordered_map<std::string, int> firstRanks;

    static int height(Node* n) { return n ? n->height : 0; }
    static void updateHeight(Node* n) {
        n->height = 1 + std::max(height(n->left), height(n->right));
    }
    static Node* rotateRight(Node* n) {
        Node* next = n->left;
        n->left = next->right;
        next->right = n;
        updateHeight(n); updateHeight(next);
        return next;
    }
    static Node* rotateLeft(Node* n) {
        Node* next = n->right;
        n->right = next->left;
        next->left = n;
        updateHeight(n); updateHeight(next);
        return next;
    }
    static bool less(const Record& a, const Record& b) {
        if (a.score != b.score) return a.score < b.score;
        if (a.name != b.name) return a.name < b.name;
        if (a.level != b.level) return a.level < b.level;
        return a.stars < b.stars;
    }
    static Node* insert(Node* n, const Record& r) {
        if (!n) return new Node(r);
        if (less(r, n->data)) n->left = insert(n->left, r);
        else n->right = insert(n->right, r);
        updateHeight(n);
        int balance = height(n->left) - height(n->right);
        if (balance > 1) {
            if (height(n->left->right) > height(n->left->left)) n->left = rotateLeft(n->left);
            return rotateRight(n);
        }
        if (balance < -1) {
            if (height(n->right->left) > height(n->right->right)) n->right = rotateRight(n->right);
            return rotateLeft(n);
        }
        return n;
    }
    static void destroy(Node* n) {
        if (!n) return;
        destroy(n->left); destroy(n->right); delete n;
    }
    static void writePreorder(Node* n, std::ostream& out) {
        if (!n) return;
        out << n->data.name << "|" << n->data.level << "|" << n->data.score << "|" << n->data.stars << "\n";
        writePreorder(n->left, out); writePreorder(n->right, out);
    }
public:
    Leaderboard() = default;
    ~Leaderboard() { destroy(root); }
    Leaderboard(const Leaderboard&) = delete;
    Leaderboard& operator=(const Leaderboard&) = delete;
    int size() const { return count; }
    void add(const Record& r) { root = insert(root, r); ++count; ranksValid = false; }

    // Best rank for a commander across all runs, cached until the next insertion.
    int rankOf(const std::string& name) const {
        if (!ranksValid) {
            firstRanks.clear();
            std::vector<Node*> stack;
            Node* n = root;
            int rank = 0;
            while (n || !stack.empty()) {
                while (n) { stack.push_back(n); n = n->right; }
                n = stack.back(); stack.pop_back();
                firstRanks.emplace(toLowerStr(n->data.name), ++rank);
                n = n->left;
            }
            ranksValid = true;
        }
        auto it = firstRanks.find(toLowerStr(name));
        return it == firstRanks.end() ? 0 : it->second;
    }

    // Return a ranked slice without materializing the entire leaderboard.
    std::vector<Record> page(int offset, int limit, const std::string& level = "") const {
        std::vector<Record> out;
        if (limit <= 0) return out;
        offset = std::max(0, offset);
        std::vector<Node*> stack;
        Node* n = root;
        while ((n || !stack.empty()) && static_cast<int>(out.size()) < limit) {
            while (n) { stack.push_back(n); n = n->right; }
            n = stack.back(); stack.pop_back();
            if (level.empty() || n->data.level == level) {
                if (offset > 0) --offset;
                else out.push_back(n->data);
            }
            n = n->left;
        }
        return out;
    }
    std::vector<Record> top(int k, const std::string& level = "") const { return page(0, k, level); }

    bool save(const std::filesystem::path& file) const {
        auto temporary = file;
        temporary += ".tmp";
        std::ofstream out(temporary);
        if (!out) return false;
        writePreorder(root, out);
        out.close();
        std::error_code error;
        if (!out) {
            std::filesystem::remove(temporary, error);
            return false;
        }
        // Replace the old file only after the complete new file is written.
        std::filesystem::rename(temporary, file, error);
        if (error) {
            std::error_code ignored;
            std::filesystem::remove(temporary, ignored);
            return false;
        }
        return true;
    }
    bool load(const std::filesystem::path& file) {
        std::ifstream in(file);
        if (!in) return false;
        destroy(root); root = nullptr; count = 0;
        ranksValid = false;
        std::string line;
        while (std::getline(in, line)) {
            line = trimStr(line);
            size_t p1 = line.find('|');
            size_t p2 = p1 == std::string::npos ? p1 : line.find('|', p1 + 1);
            size_t p3 = p2 == std::string::npos ? p2 : line.find('|', p2 + 1);
            if (p3 == std::string::npos) continue;
            std::string score = line.substr(p2 + 1, p3 - p2 - 1), stars = line.substr(p3 + 1);
            if (!isNumberStr(score) || !isNumberStr(stars) || score.size() > 9 ||
                stars.size() > 1 || std::stoi(stars) > 3) continue;
            add({line.substr(0, p1), line.substr(p1 + 1, p2 - p1 - 1), std::stoi(score), std::stoi(stars)});
        }
        return !in.bad();
    }
};
#endif
