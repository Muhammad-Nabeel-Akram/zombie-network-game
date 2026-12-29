// Standalone tests. Pass a writable scratch file path as the first argument.
#include "Leaderboard.h"
#include <cassert>
#include <iostream>

int main(int argc, char** argv) {
    if (argc != 2) return 1;
    const std::string path = argv[1];
    Leaderboard board;
    // Ordered input and repeated scores stress tree balancing.
    for (int i = 0; i < 100000; ++i)
        board.add({"Player " + std::to_string(i), i % 2 ? "Mission A" : "Mission B", i / 2, i % 4});
    assert(board.size() == 100000);
    auto first = board.page(0, 10);
    auto last = board.page(99990, 10);
    assert(first.size() == 10 && last.size() == 10);
    assert(first.front().score == 49999 && last.back().score == 0);
    assert(board.page(100000, 10).empty());
    assert(board.page(99990, 10, "Mission A").empty());
    assert(board.rankOf(first.front().name) == 1);
    assert(board.rankOf("Missing") == 0);
    assert(board.save(path));
    assert(board.save(path)); // Replace an existing save.
    Leaderboard loaded;
    assert(loaded.load(path) && loaded.size() == board.size());
    assert(loaded.load(path) && loaded.size() == board.size());
    auto copy = loaded.page(99990, 10);
    for (size_t i = 0; i < last.size(); ++i) {
        assert(copy[i].name == last[i].name && copy[i].score == last[i].score);
    }
    std::cout << "Leaderboard checks passed.\n";
}
