#pragma once

#include "board.hh"
#include "eval.hh"
#include <cstdint>
#include <vector>

struct SearchResult {
    Move best_move{};
    int score = 0;
    uint64_t nodes = 0;
    bool has_move = false;
};

class Search {
public:
    Search(const MoveGenerator& gen);
    SearchResult find_best_move(Board& board, int max_depth);

private:
    const MoveGenerator& gen_;
    uint64_t nodes_ = 0;

    static constexpr int INF = 32000;
    static constexpr int MATE_SCORE = 30000;

    int negamax(Board& board, int depth, int alpha, int beta, int ply);
    int quiesce(Board& board, int alpha, int beta, int ply);

    static int score_move(const Move& m);
    static void order_moves(std::vector<Move>& moves, const Move* pv_move = nullptr);
};