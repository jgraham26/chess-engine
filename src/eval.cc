#include "eval.hh"
#include "board.hh"
#include <array>
#include <algorithm>
#include <bit>

namespace {

constexpr std::array<int, PIECE_TYPE_NB> MG_VALUE = { 82, 337, 365, 477, 1025, 0 };
constexpr std::array<int, PIECE_TYPE_NB> EG_VALUE = { 94, 281, 297, 512,  936, 0 };

constexpr std::array<int, PIECE_TYPE_NB> PHASE_WEIGHT = { 0, 1, 1, 2, 4, 0 };

constexpr std::array<int, 64> MG_PAWN_PST = {
      0,   0,   0,   0,   0,   0,   0,   0,
     98, 134,  61,  95,  68, 126,  34, -11,
     -6,   7,  26,  31,  65,  56,  25, -20,
    -14,  13,   6,  21,  23,  12,  17, -23,
    -27,  -2,  -5,  12,  17,   6,  10, -25,
    -26,  -4,  -4, -10,   3,   3,  33, -12,
    -35,  -1, -20, -23, -15,  24,  38, -22,
      0,   0,   0,   0,   0,   0,   0,   0
};

constexpr std::array<int, 64> EG_PAWN_PST = {
      0,   0,   0,   0,   0,   0,   0,   0,
    178, 173, 158, 134, 147, 132, 165, 187,
     94, 100,  85,  67,  56,  53,  82,  84,
     32,  24,  13,   5,  -2,   4,  17,  17,
     13,   9,  -3,  -7,  -7,  -8,   3,  -1,
      4,   7,  -6,   1,   0,  -5,  -1,  -8,
     13,   8,   8,  10,  13,   0,   2,  -7,
      0,   0,   0,   0,   0,   0,   0,   0
};

constexpr std::array<int, 64> MG_KNIGHT_PST = {
   -167, -89, -34, -49,  61, -97, -15, -107,
    -73, -41,  72,  36,  23,  62,   7,  -17,
    -47,  60,  37,  65,  84, 129,  73,   44,
     -9,  17,  19,  53,  37,  69,  18,   22,
    -13,   4,  16,  13,  28,  19,  21,   -8,
    -23,  -9,  12,  10,  19,  17,  25,  -16,
    -29, -53, -12,  -3,  -1,  18, -14,  -19,
   -105, -21, -58, -33, -17, -28, -19,  -23
};

constexpr std::array<int, 64> EG_KNIGHT_PST = {
    -58, -38, -13, -28, -31, -27, -63, -99,
    -25,  -8, -25,  -2,  -9, -25, -24, -52,
    -24, -20,  10,   9,  -1,  -9, -19, -41,
    -17,   3,  22,  22,  22,  11,   8, -18,
    -18,  -6,  16,  25,  16,  17,   4, -18,
    -23,  -3,  -1,  15,  10,  -3, -20, -22,
    -42, -20, -10,  -5,  -2, -20, -23, -44,
    -29, -51, -23, -15, -22, -18, -50, -64
};

constexpr std::array<int, 64> MG_BISHOP_PST = {
    -29,   4, -82, -37, -25, -42,   7,  -8,
    -26,  16, -18, -13,  30,  59,  18, -47,
    -16,  37,  43,  40,  35,  50,  37,  -2,
     -4,   5,  19,  50,  37,  37,   7,  -2,
     -6,  13,  13,  26,  34,  12,  10,   4,
      0,  15,  15,  15,  14,  27,  18,  10,
      4,  15,  16,   0,   7,  21,  33,   1,
    -33,  -3, -14, -21, -13, -12, -39, -21
};

constexpr std::array<int, 64> EG_BISHOP_PST = {
    -14, -21, -11,  -8,  -7,  -9, -17, -24,
     -8,  -4,   7, -12,  -3, -13,  -4, -14,
      2,  -8,   0,  -1,  -2,   6,   0,   4,
     -3,   9,  12,   9,  14,  10,   3,   2,
     -6,   3,  13,  19,   7,  10,  -3,  -9,
    -12,  -3,   8,  10,  13,   3,  -7, -15,
    -14, -18,  -7,  -1,   4,  -9, -15, -27,
    -23,  -9, -23,  -5,  -9, -16,  -5, -17
};

constexpr std::array<int, 64> MG_ROOK_PST = {
     32,  42,  32,  51,  63,   9,  31,  43,
     27,  32,  58,  62,  80,  67,  26,  44,
     -5,  19,  26,  36,  17,  45,  61,  16,
    -24, -11,   7,  26,  24,  35,  -8, -20,
    -36, -26, -12,  -1,   9,  -7,   6, -23,
    -45, -25, -16, -17,   3,   0,  -5, -33,
    -44, -16, -20,  -9,  -1,  11,  -6, -71,
    -19, -13,   1,  17,  16,   7, -37, -26
};

constexpr std::array<int, 64> EG_ROOK_PST = {
     13,  10,  18,  15,  12,  12,   8,   5,
     11,  13,  13,  11,  -3,   3,   8,   3,
      7,   7,   7,   5,   4,  -3,  -5,  -3,
      4,   3,  13,   1,   2,   1,  -1,   2,
      3,   5,   8,   4,  -5,  -6,  -8, -11,
     -4,   0,  -5,  -1,  -7, -12,  -8, -16,
     -6,  -6,   0,   2,  -9,  -9, -11,  -3,
     -9,   2,   3,  -1,  -5, -13,   4, -20
};

constexpr std::array<int, 64> MG_QUEEN_PST = {
    -28,   0,  29,  12,  59,  44,  43,  45,
    -24, -39,  -5,   1, -16,  57,  28,  54,
    -13, -17,   7,   8,  29,  56,  47,  57,
    -27, -27, -16, -16,  -1,  17,  -2,   1,
     -9, -26,  -9, -10,  -2,  -4,   3,  -3,
    -14,   2, -11,  -2,  -5,   2,  14,   5,
    -35,  -8,  11,   2,   8,  15,  -3,   1,
     -1, -18,  -9,  10, -15, -25, -31, -50
};

constexpr std::array<int, 64> EG_QUEEN_PST = {
     -9,  22,  22,  27,  27,  19,  10,  20,
    -17,  20,  32,  41,  58,  25,  30,   0,
    -20,   6,   9,  49,  47,  35,  19,   9,
      3,  22,  24,  45,  57,  40,  57,  36,
    -18,  28,  19,  47,  31,  34,  39,  23,
    -16, -27,  15,   6,   9,  17,  10,   5,
    -22, -23, -30, -16, -16, -23, -36, -32,
    -33, -28, -22, -43,  -5, -32, -20, -41
};

// Middlegame King stays tucked safely in the corners; Endgame King centralizes
constexpr std::array<int, 64> MG_KING_PST = {
    -65,  23,  16, -15, -56, -34,   2,  13,
     29,  -1, -20,  -7,  -8,  -4, -38, -29,
     -9,  24,   2, -16, -20,   6,  22, -22,
    -17, -20, -12, -27, -30, -25, -14, -36,
    -49,  -1, -27, -39, -46, -44, -33, -51,
    -14, -14, -22, -46, -44, -30, -15, -27,
      1,   7,  -8, -64, -43, -16,   9,   8,
    -15,  36,  12, -54,   8, -28,  24,  14
};

constexpr std::array<int, 64> EG_KING_PST = {
    -74, -35, -18, -18, -11,  15,   4, -17,
    -12,  17,  14,  17,  17,  38,  23,  11,
     10,  17,  23,  15,  20,  45,  44,  13,
     -8,  22,  24,  27,  26,  33,  26,   3,
    -18,  -4,  21,  24,  27,  23,   9, -11,
    -19,  -3,  11,  21,  23,  16,   7,  -9,
    -27, -11,   4,  13,  14,   4,  -5, -17,
    -53, -34, -21, -11, -28, -14, -24, -43
};

constexpr std::array<const std::array<int, 64>*, PIECE_TYPE_NB> MG_PST = {
    &MG_PAWN_PST, &MG_KNIGHT_PST, &MG_BISHOP_PST, &MG_ROOK_PST, &MG_QUEEN_PST, &MG_KING_PST
};

constexpr std::array<const std::array<int, 64>*, PIECE_TYPE_NB> EG_PST = {
    &EG_PAWN_PST, &EG_KNIGHT_PST, &EG_BISHOP_PST, &EG_ROOK_PST, &EG_QUEEN_PST, &EG_KING_PST
};

// File bitmasks (FILE_A = 0, ..., FILE_H = 7)
constexpr std::array<Bitboard, 8> FILES = {
    0x0101010101010101ULL, 0x0202020202020202ULL,
    0x0404040404040404ULL, 0x0808080808080808ULL,
    0x1010101010101010ULL, 0x2020202020202020ULL,
    0x4040404040404040ULL, 0x8080808080808080ULL
};

// Adjacent file masks for isolated pawn checks
constexpr std::array<Bitboard, 8> ADJACENT_FILES = {
    FILES[1],
    FILES[0] | FILES[2],
    FILES[1] | FILES[3],
    FILES[2] | FILES[4],
    FILES[3] | FILES[5],
    FILES[4] | FILES[6],
    FILES[5] | FILES[7],
    FILES[6]
};

// Passed pawn forward span masks (squares in front on same + adjacent files)
constexpr std::array<std::array<Bitboard, 64>, 2> PASSED_PAWN_MASK = []() {
    std::array<std::array<Bitboard, 64>, 2> masks{};
    for (int sq = 0; sq < 64; ++sq) {
        int r = sq / 8;
        int f = sq % 8;
        Bitboard file_span = FILES[f] | ADJACENT_FILES[f];

        Bitboard white_front = 0;
        for (int rr = r + 1; rr < 8; ++rr) white_front |= (0xFFULL << (rr * 8));
        masks[WHITE][sq] = file_span & white_front;

        Bitboard black_front = 0;
        for (int rr = r - 1; rr >= 0; --rr) black_front |= (0xFFULL << (rr * 8));
        masks[BLACK][sq] = file_span & black_front;
    }
    return masks;
}();

// Passed pawn bonus by relative rank (0..7)
constexpr std::array<int, 8> PASSED_PAWN_BONUS = { 0, 10, 15, 30, 55, 95, 150, 0 };

} // namespace


int Evaluator::evaluate(const Board &board) {
    int mg_score[2] = {0, 0};
    int eg_score[2] = {0, 0};
    int game_phase = 0;

    for (int c = 0; c < 2; ++c) {
        for (int pt = 0; pt < PIECE_TYPE_NB; ++pt) {
            Bitboard bb = board.pieces[c][pt];
            while (bb) {
                int sq = pop_lsb(bb);
                int pst_idx = (c == WHITE) ? (sq ^ 56) : sq;

                mg_score[c] += MG_VALUE[pt] + (*MG_PST[pt])[pst_idx];
                eg_score[c] += EG_VALUE[pt] + (*EG_PST[pt])[pst_idx];
                game_phase += PHASE_WEIGHT[pt];
            }
        }
    }

    for (int c = 0; c < 2; ++c) {
        Color us = static_cast<Color>(c);
        Color them = (us == WHITE) ? BLACK : WHITE;

        Bitboard our_pawns = board.pieces[us][PAWN];
        Bitboard enemy_pawns = board.pieces[them][PAWN];

        if (std::popcount(board.pieces[us][BISHOP]) >= 2) {
            mg_score[us] += 35;
            eg_score[us] += 50;
        }

        // B. Pawn Structure (Doubled, Isolated, Passed)
        Bitboard pawns = our_pawns;
        while (pawns) {
            int sq   = pop_lsb(pawns);
            int file = sq % 8;
            int rank = sq / 8;
            int rel_rank = (us == WHITE) ? rank : (7 - rank);

            // Doubled pawn penalty (more than 1 friendly pawn on the same file)
            if (std::popcount(our_pawns & FILES[file]) > 1) {
                mg_score[us] -= 12;
                eg_score[us] -= 20;
            }

            // Isolated pawn penalty (no friendly pawns on adjacent files)
            if ((our_pawns & ADJACENT_FILES[file]) == 0) {
                mg_score[us] -= 15;
                eg_score[us] -= 18;
            }

            // Passed pawn bonus (no enemy pawns ahead on same or adjacent files)
            if ((enemy_pawns & PASSED_PAWN_MASK[us][sq]) == 0) {
                int bonus = PASSED_PAWN_BONUS[rel_rank];
                mg_score[us] += bonus / 2;
                eg_score[us] += bonus;
            }
        }


        Bitboard rooks = board.pieces[us][ROOK];
        while (rooks) {
            int sq   = pop_lsb(rooks);
            int file = sq % 8;

            if ((our_pawns & FILES[file]) == 0) {
                if ((enemy_pawns & FILES[file]) == 0) {
                    // Fully open file
                    mg_score[us] += 25;
                    eg_score[us] += 15;
                } else {
                    // Semi-open file (only enemy pawns on file)
                    mg_score[us] += 12;
                    eg_score[us] += 8;
                }
            }
        }
    }

    int mg_diff = mg_score[WHITE] - mg_score[BLACK];
    int eg_diff = eg_score[WHITE] - eg_score[BLACK];

    int mg_phase = std::min(game_phase, 24);
    int eg_phase = 24 - mg_phase;
    int score = (mg_diff * mg_phase + eg_diff * eg_phase) / 24;

    // Small tempo bonus (+10 cp) for the side to move
    score += (board.side_to_move == WHITE) ? 10 : -10;
    return (board.side_to_move == WHITE) ? score : -score;
}