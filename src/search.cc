#include "search.hh"
#include <algorithm>
#include <array>
#include <iostream>

namespace {

// Piece values used strictly for MVV-LVA capture ordering
constexpr std::array<int, PIECE_TYPE_NB> MVV_VALUE = {
    100, // PAWN
    320, // KNIGHT
    330, // BISHOP
    500, // ROOK
    900, // QUEEN
    20000 // KING
};
} // namespace

Search::Search(const MoveGenerator& gen) : gen_(gen) {}

int Search::score_move(const Move& m) {
    // 1. Promotions (especially Queen promotions)
    if (m.flag == PROMOTION) {
        return 100000 + MVV_VALUE[m.promotion];
    }

    // 2. Captures using MVV-LVA: prioritize high-value victim, low-value attacker
    if (m.flag == CAPTURE || m.flag == EN_PASSANT) {
        int victim   = MVV_VALUE[m.captured];
        int attacker = MVV_VALUE[m.piece];
        return 10000 + (victim * 10 - attacker);
    }

    // 3. Quiet moves (castling slightly ahead of generic pushes)
    if (m.flag == KING_CASTLE || m.flag == QUEEN_CASTLE) {
        return 50;
    }
    return 0;
}

void Search::order_moves(std::vector<Move>& moves, const Move* pv_move) {
    std::sort(moves.begin(), moves.end(), [pv_move](const Move& a, const Move& b) {
        if (pv_move) {
            bool a_is_pv = (a.from == pv_move->from && a.to == pv_move->to && a.promotion == pv_move->promotion);
            bool b_is_pv = (b.from == pv_move->from && b.to == pv_move->to && b.promotion == pv_move->promotion);
            if (a_is_pv != b_is_pv) return a_is_pv;
        }
        return score_move(a) > score_move(b);
    });
}

SearchResult Search::find_best_move(Board& board, int max_depth) {
    SearchResult result{};
    nodes_ = 0;

    std::vector<Move> root_moves = gen_.generate_legal(board);
    if (root_moves.empty()) {
        return result;
    }

    Move prev_best = root_moves[0];

    // Iterative deepening: search depth 1, then 2, ..., up to max_depth
    for (int depth = 1; depth <= max_depth; ++depth) {
        order_moves(root_moves, result.has_move ? &prev_best : nullptr);

        int alpha = -INF;
        int beta  =  INF;
        int best_score = -INF;
        Move best_move = root_moves[0];

        for (const Move& m : root_moves) {
            board.make_move(m);
            int score = -negamax(board, depth - 1, -beta, -alpha, 1);
            board.unmake_move(m);

            if (score > best_score) {
                best_score = score;
                best_move  = m;
            }
            if (score > alpha) {
                alpha = score;
            }
        }

        prev_best       = best_move;
        result.best_move = best_move;
        result.score     = best_score;
        result.nodes     = nodes_;
        result.has_move  = true;
    }

    return result;
}

int Search::negamax(Board& board, int depth, int alpha, int beta, int ply) {
    ++nodes_;

    if (depth == 0) {
        return quiesce(board, alpha, beta, ply);
    }

    std::vector<Move> moves = gen_.generate_legal(board);
    if (moves.empty()) {
        Color us   = board.side_to_move;
        Color them = (us == WHITE) ? BLACK : WHITE;
        int king_sq = std::countr_zero(board.pieces[us][KING]);
        bool in_check = is_square_attacked(board, king_sq, them);

        // Prefer faster checkmates by adding ply to -MATE_SCORE
        return in_check ? (-MATE_SCORE + ply) : 0;
    }

    order_moves(moves);

    for (const Move& m : moves) {
        board.make_move(m);
        int score = -negamax(board, depth - 1, -beta, -alpha, ply + 1);
        board.unmake_move(m);

        if (score >= beta) {
            return beta; // Beta cutoff (opponent will avoid this line)
        }
        if (score > alpha) {
            alpha = score; // New best guaranteed score
        }
    }

    return alpha;
}

int Search::quiesce(Board& board, int alpha, int beta, int ply) {
    ++nodes_;

    // Stand-pat: evaluate the current quiet position as a baseline
    int stand_pat = Evaluator::evaluate(board);
    if (stand_pat >= beta) {
        return beta;
    }
    if (stand_pat > alpha) {
        alpha = stand_pat;
    }

    std::vector<Move> moves = gen_.generate_legal(board);

    // Filter to captures, en passant, and promotions only
    std::vector<Move> tactical_moves;
    tactical_moves.reserve(moves.size());
    for (const Move& m : moves) {
        if (m.flag == CAPTURE || m.flag == EN_PASSANT || m.flag == PROMOTION) {
            tactical_moves.push_back(m);
        }
    }

    order_moves(tactical_moves);

    for (const Move& m : tactical_moves) {
        board.make_move(m);
        int score = -quiesce(board, -beta, -alpha, ply + 1);
        board.unmake_move(m);

        if (score >= beta) {
            return beta;
        }
        if (score > alpha) {
            alpha = score;
        }
    }

    return alpha;
}