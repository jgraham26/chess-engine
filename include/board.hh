#pragma once

#include <cstdint>
#include <memory>
#include <vector>
#include <array>
#include <bit>

using Bitboard = std::uint64_t;
enum Color : int { WHITE = 0, BLACK = 1 };

enum PieceType : int {
    PAWN = 0, KNIGHT, BISHOP, ROOK, QUEEN, KING, PIECE_TYPE_NB
};

enum MoveFlag : uint8_t {
    QUIET = 0,
    DOUBLE_PAWN_PUSH,
    KING_CASTLE,
    QUEEN_CASTLE,
    CAPTURE,
    EN_PASSANT,
    PROMOTION
};

enum CastlingRights : uint8_t {
    NO_CASTLING = 0,
    WHITE_OO    = 1 << 0, // White Kingside (K)
    WHITE_OOO   = 1 << 1, // White Queenside (Q)
    BLACK_OO    = 1 << 2, // Black Kingside (k)
    BLACK_OOO   = 1 << 3  // Black Queenside (q)
};

struct Move {
    int from;
    int to;
    PieceType piece;
    PieceType captured = PIECE_TYPE_NB;
    PieceType promotion = PIECE_TYPE_NB;
    MoveFlag flag = QUIET;
};

struct StateInfo {
    uint8_t castling_rights;
    int en_passent_sq;
    PieceType captured_piece;
};

static constexpr Bitboard FILE_A = 0x0101010101010101ULL;
static constexpr Bitboard FILE_H = 0x8080808080808080ULL;
static constexpr Bitboard RANK_2 = 0x000000000000FF00ULL;
static constexpr Bitboard RANK_3 = 0x0000000000FF0000ULL;
static constexpr Bitboard RANK_6 = 0x0000FF0000000000ULL;
static constexpr Bitboard RANK_7 = 0x00FF000000000000ULL;
static constexpr Bitboard RANK_8 = 0xFF00000000000000ULL;
static constexpr Bitboard RANK_1 = 0x00000000000000FFULL;

static constexpr Bitboard square_bb(int sq) { return 1ULL << sq; }
static constexpr bool get_bit(Bitboard bb, int sq) { return (bb & square_bb(sq)) != 0; }
static constexpr void set_bit(Bitboard& bb, int sq) { bb |= square_bb(sq); }
static constexpr void pop_bit(Bitboard& bb, int sq) { bb &= ~square_bb(sq); }

static inline int pop_lsb(Bitboard& bb) {
    int sq = std::countr_zero(bb);
    bb &= bb - 1;
    return sq;
}

class Board {
public:
    std::array<std::array<Bitboard, PIECE_TYPE_NB>, 2> pieces{};
    std::array<Bitboard, 2> color_occupancy{};
    Bitboard all_occupancy = 0;
    std::vector<StateInfo> history;

    Color side_to_move = WHITE;
    int en_passant_sq = -1; // -1 if none, else 0..63
    uint8_t castling_rights = NO_CASTLING;
    int halfmove_clock = 0;
    int fullmove_clock = 1;

    void update_occupancy();
    PieceType piece_at(int sq, Color c) const;
    void load_fen(const std::string& fen);

    void make_move(const Move& m);
    void unmake_move(const Move& m);
};

class Piece {
public:
    virtual ~Piece() = default;
    virtual PieceType type() const = 0;

    virtual void generate_moves(const Board& board, Color us, std::vector<Move>& moves) const = 0;

protected:
    void serialize_moves(int from_sq, Bitboard targets, const Board& board, Color us, std::vector<Move>& moves) const;
};

class Knight : public Piece {
private:
    static inline std::array<Bitboard, 64> attack_table{};
    static inline bool initialized = false;

    static void init_table();
public:
    Knight();
    PieceType type() const override;
    static Bitboard get_attacks(int sq);

    void generate_moves(const Board& board, Color us, std::vector<Move>& moves) const override;
};

class Rook : public Piece {
public:
    static Bitboard get_attacks(int sq, Bitboard occupancy);
    PieceType type() const override;
    void generate_moves(const Board& board, Color us, std::vector<Move>& moves) const override;
};

class MoveGenerator {
private:
    std::array<std::unique_ptr<Piece>, PIECE_TYPE_NB> piece_handlers;
public:
    MoveGenerator();
    std::vector<Move> generate_pseudo_legal(const Board& board) const;
    std::vector<Move> generate_legal(Board& board) const;
};

class Pawn : public Piece {
private:
    static void add_promotions(int from, int to, PieceType captured, std::vector<Move>& moves);

public:
    PieceType type() const override;
    void generate_moves(const Board& board, Color us, std::vector<Move>& moves) const override;

};

class Bishop : public Piece {
public:
    static Bitboard get_attacks(int sq, Bitboard occupency);
    PieceType type() const override;
    void generate_moves(const Board &board, Color us, std::vector<Move> &moves) const override;
};

class Queen : public Piece {
public:
    static Bitboard get_attacks(int sq, Bitboard occupency);
    PieceType type() const override;
    void generate_moves(const Board &board, Color us, std::vector<Move> &moves) const override;
};

class King : public Piece {
private:
    static inline std::array<Bitboard, 64> attack_table{};
    static inline bool initialized = false;

    static void init_table();
public:
    King();
    PieceType type() const override;
    static Bitboard get_attacks(int sq);

    void generate_moves(const Board &board, Color us, std::vector<Move> &moves) const override;
};

bool is_square_attacked(const Board& board, int sq, Color attacker);

static constexpr std::array<uint8_t, 64> make_castling_mask() {
    std::array<uint8_t, 64> mask{};
    mask.fill(0x0F);
    mask[0]  &= ~WHITE_OOO;
    mask[4]  &= ~(WHITE_OO | WHITE_OOO);
    mask[7]  &= ~WHITE_OO;
    mask[56] &= ~BLACK_OOO;
    mask[60] &= ~(BLACK_OO | BLACK_OOO);
    mask[63] &= ~BLACK_OO;
    return mask;
}

static constexpr auto CASTLING_MASK = make_castling_mask();