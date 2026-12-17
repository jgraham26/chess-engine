#include "board.hh"
#include <array>
#include <memory>
#include <vector>
#include <sstream>
#include <cctype>

void Board::update_occupancy() {
    color_occupancy[WHITE] = 0;
    color_occupancy[BLACK] = 0;
    for (int pt = 0; pt < PIECE_TYPE_NB; ++pt) {
        color_occupancy[WHITE] |= pieces[WHITE][pt];
        color_occupancy[BLACK] |= pieces[BLACK][pt];
    }
    all_occupancy = color_occupancy[WHITE] | color_occupancy[BLACK];
}

PieceType Board::piece_at(int sq, Color c) const {
    Bitboard mask = square_bb(sq);
    for (int pt = 0; pt < PIECE_TYPE_NB; ++pt) {
        if (pieces[c][pt] & mask) return static_cast<PieceType>(pt);
    }
    return PIECE_TYPE_NB;
}

void Piece::serialize_moves(int from_sq, Bitboard targets, const Board &board, Color us, std::vector<Move> &moves) const {
    Color them = (us == WHITE) ? BLACK : WHITE;
    while (targets) {
        int to_sq = pop_lsb(targets);
        bool is_capture = (board.color_occupancy[them] & square_bb(to_sq)) != 0;
        PieceType captured = is_capture ? board.piece_at(to_sq, them) : PIECE_TYPE_NB;
        MoveFlag flag = is_capture ? CAPTURE : QUIET;
        moves.push_back({from_sq, to_sq, type(), captured, PIECE_TYPE_NB, flag});
    }
}

void Knight::init_table() {
    if (initialized) return;
    constexpr Bitboard not_a_file = 0xfefefefefefefefeULL;
    constexpr Bitboard not_ab_file = 0xfcfcfcfcfcfcfcfcULL;
    constexpr Bitboard not_h_file  = 0x7f7f7f7f7f7f7f7fULL;
    constexpr Bitboard not_gh_file = 0x3f3f3f3f3f3f3f3fULL;

    for (int sq = 0; sq < 64; ++sq) {
        Bitboard b = square_bb(sq);
        Bitboard attacks = 0;
        attacks |= (b << 17) & not_a_file;
        attacks |= (b << 15) & not_h_file;
        attacks |= (b << 10) & not_ab_file;
        attacks |= (b << 6)  & not_gh_file;
        attacks |= (b >> 17) & not_h_file;
        attacks |= (b >> 15) & not_a_file;
        attacks |= (b >> 10) & not_gh_file;
        attacks |= (b >> 6)  & not_ab_file;
        attack_table[sq] = attacks;
    }
    initialized = true;
}

Knight::Knight() {
    init_table();
}

PieceType Knight::type() const {
    return KNIGHT;
}

Bitboard Knight::get_attacks(int sq) {
    init_table();
    return attack_table[sq];
}

void Knight::generate_moves(const Board &board, Color us, std::vector<Move> &moves) const {
    Bitboard knights = board.pieces[us][KNIGHT];
    Bitboard friendly = board.color_occupancy[us];

    while (knights) {
        int from = pop_lsb(knights);
        Bitboard valid_targets = get_attacks(from) & ~friendly;
        serialize_moves(from, valid_targets, board, us,moves);
    }
}

Bitboard Rook::get_attacks(int sq, Bitboard occupancy) {
    Bitboard attacks = 0;
    int rank = sq / 8, file = sq % 8;

    for (int r = rank + 1; r <= 7; ++r) {
        Bitboard b = square_bb(r * 8 + file);
        attacks |= b;
        if (occupancy & b) break;
    }
    for (int r = rank - 1; r >= 0; --r) {
        Bitboard b = square_bb(r * 8 + file);
        attacks |= b;
        if (occupancy & b) break;
    }
    for (int f = file + 1; f <= 7; ++f) {
        Bitboard b = square_bb(rank * 8 + f);
        attacks |= b;
        if (occupancy & b) break;
    }
    for (int f = file - 1; f >= 0; --f) {
        Bitboard b = square_bb(rank * 8 + f);
        attacks |= b;
        if (occupancy & b) break;
    }
    return attacks;
}

PieceType Rook::type() const {
    return ROOK;
}

void Rook::generate_moves(const Board &board, Color us, std::vector<Move> &moves) const {
    Bitboard rooks = board.pieces[us][ROOK];
    Bitboard friendly = board.color_occupancy[us];

    while (rooks) {
        int from = pop_lsb(rooks);
        Bitboard valid_targets = get_attacks(from, board.all_occupancy) & ~friendly;
        serialize_moves(from, valid_targets, board, us, moves);
    }
}

MoveGenerator::MoveGenerator() {
    piece_handlers[PAWN]   = std::make_unique<Pawn>();
    piece_handlers[KNIGHT] = std::make_unique<Knight>();
    piece_handlers[BISHOP] = std::make_unique<Bishop>();
    piece_handlers[ROOK]   = std::make_unique<Rook>();
    piece_handlers[QUEEN]  = std::make_unique<Queen>();
    piece_handlers[KING]   = std::make_unique<King>();
}

std::vector<Move> MoveGenerator::generate_pseudo_legal(const Board &board) const {
    std::vector<Move> moves;
    moves.reserve(64);

    for (const auto& piece : piece_handlers) {
        if (piece) {
            piece->generate_moves(board, board.side_to_move, moves);
        }
    }
    return moves;
}

void Pawn::add_promotions(int from, int to, PieceType captured, std::vector<Move>& moves) {
    constexpr std::array<PieceType, 4> promo_types = {QUEEN, ROOK, BISHOP, KNIGHT};
    for (PieceType promo : promo_types) {
        moves.push_back({from, to, PAWN, captured, promo, PROMOTION});
    }
}

PieceType Pawn::type() const {
    return PAWN;
}

void Pawn::generate_moves(const Board& board, Color us, std::vector<Move>& moves) const {
    Color them = (us == WHITE) ? BLACK : WHITE;
    Bitboard pawns = board.pieces[us][PAWN];
    Bitboard empty = ~board.all_occupancy;
    Bitboard enemies = board.color_occupancy[them];

    if (us == WHITE) {
        // 1. Single pushes
        Bitboard single_pushes = (pawns << 8) & empty;
        Bitboard promo_pushes  = single_pushes & RANK_8;
        Bitboard quiet_pushes  = single_pushes & ~RANK_8;

        while (quiet_pushes) {
            int to = pop_lsb(quiet_pushes);
            moves.push_back({to - 8, to, PAWN, PIECE_TYPE_NB, PIECE_TYPE_NB, QUIET});
        }
        while (promo_pushes) {
            int to = pop_lsb(promo_pushes);
            add_promotions(to - 8, to, PIECE_TYPE_NB, moves);
        }

        // 2. Double pushes (pawns that pushed onto Rank 3 and have empty Rank 4)
        Bitboard double_pushes = ((single_pushes & RANK_3) << 8) & empty;
        while (double_pushes) {
            int to = pop_lsb(double_pushes);
            moves.push_back({to - 16, to, PAWN, PIECE_TYPE_NB, PIECE_TYPE_NB, DOUBLE_PAWN_PUSH});
        }

        // 3. Diagonal captures (North-West: +7, North-East: +9)
        Bitboard left_caps  = ((pawns & ~FILE_A) << 7) & enemies;
        Bitboard right_caps = ((pawns & ~FILE_H) << 9) & enemies;

        while (left_caps) {
            int to = pop_lsb(left_caps);
            PieceType cap = board.piece_at(to, them);
            if (square_bb(to) & RANK_8) add_promotions(to - 7, to, cap, moves);
            else moves.push_back({to - 7, to, PAWN, cap, PIECE_TYPE_NB, CAPTURE});
        }
        while (right_caps) {
            int to = pop_lsb(right_caps);
            PieceType cap = board.piece_at(to, them);
            if (square_bb(to) & RANK_8) add_promotions(to - 9, to, cap, moves);
            else moves.push_back({to - 9, to, PAWN, cap, PIECE_TYPE_NB, CAPTURE});
        }
        // 4. En Passant captures
        if (board.en_passant_sq != -1) {
            Bitboard ep_bb = square_bb(board.en_passant_sq);
            Bitboard ep_attackers = (((ep_bb & ~FILE_H) >> 7) | ((ep_bb & ~FILE_A) >> 9)) & pawns;
            while (ep_attackers) {
                int from = pop_lsb(ep_attackers);
                moves.push_back({from, board.en_passant_sq, PAWN, PAWN, PIECE_TYPE_NB, EN_PASSANT});
            }
        }
    } else { // BLACK
        // 1. Single pushes
        Bitboard single_pushes = (pawns >> 8) & empty;
        Bitboard promo_pushes  = single_pushes & RANK_1;
        Bitboard quiet_pushes  = single_pushes & ~RANK_1;

        while (quiet_pushes) {
            int to = pop_lsb(quiet_pushes);
            moves.push_back({to + 8, to, PAWN, PIECE_TYPE_NB, PIECE_TYPE_NB, QUIET});
        }
        while (promo_pushes) {
            int to = pop_lsb(promo_pushes);
            add_promotions(to + 8, to, PIECE_TYPE_NB, moves);
        }

        // 2. Double pushes (pawns that pushed onto Rank 6 and have empty Rank 5)
        Bitboard double_pushes = ((single_pushes & RANK_6) >> 8) & empty;
        while (double_pushes) {
            int to = pop_lsb(double_pushes);
            moves.push_back({to + 16, to, PAWN, PIECE_TYPE_NB, PIECE_TYPE_NB, DOUBLE_PAWN_PUSH});
        }

        // 3. Diagonal captures (South-East: -7, South-West: -9)
        Bitboard left_caps  = ((pawns & ~FILE_H) >> 7) & enemies;
        Bitboard right_caps = ((pawns & ~FILE_A) >> 9) & enemies;

        while (left_caps) {
            int to = pop_lsb(left_caps);
            PieceType cap = board.piece_at(to, them);
            if (square_bb(to) & RANK_1) add_promotions(to + 7, to, cap, moves);
            else moves.push_back({to + 7, to, PAWN, cap, PIECE_TYPE_NB, CAPTURE});
        }
        while (right_caps) {
            int to = pop_lsb(right_caps);
            PieceType cap = board.piece_at(to, them);
            if (square_bb(to) & RANK_1) add_promotions(to + 9, to, cap, moves);
            else moves.push_back({to + 9, to, PAWN, cap, PIECE_TYPE_NB, CAPTURE});
        }

        // 4. En Passant captures
        if (board.en_passant_sq != -1) {
            Bitboard ep_bb = square_bb(board.en_passant_sq);
            Bitboard ep_attackers = (((ep_bb & ~FILE_A) << 7) | ((ep_bb & ~FILE_H) << 9)) & pawns;
            while (ep_attackers) {
                int from = pop_lsb(ep_attackers);
                moves.push_back({from, board.en_passant_sq, PAWN, PAWN, PIECE_TYPE_NB, EN_PASSANT});
            }
        }
    }
}

Bitboard Bishop::get_attacks(int sq, Bitboard occupency) {
    Bitboard attacks = 0;
    int rank = sq / 8, file = sq % 8;
    for (int r = rank + 1, f = file + 1; r <= 7 && f <= 7; ++r, ++f) {
        Bitboard b = square_bb(r * 8 + f);
        attacks |= b;
        if (occupency & b) break;
    }
    for (int r = rank + 1, f = file - 1; r <= 7 && f >= 0; ++r, --f) {
        Bitboard b = square_bb(r *  8 + f);
        attacks |= b;
        if (occupency & b) break;
    }
    for (int r = rank - 1, f = file + 1; r >= 0 && f <= 7; --r, ++f) {
        Bitboard b = square_bb(r * 8 + f);
        attacks |= b;
        if (occupency & b) break;
    }
    for (int r = rank - 1, f = file - 1; r >= 0 && f >= 0; --r, --f) {
        Bitboard b = square_bb(r * 8 + f);
        attacks |= b;
        if (occupency & b) break;
    }
    return attacks;
}

PieceType Bishop::type() const {
    return BISHOP;
}

void Bishop::generate_moves(const Board &board, Color us, std::vector<Move> &moves) const {
    Bitboard bishops = board.pieces[us][BISHOP];
    Bitboard friendly = board.color_occupancy[us];

    while (bishops) {
        int from = pop_lsb(bishops);
        Bitboard valid_targets = get_attacks(from, board.all_occupancy) & ~friendly;
        serialize_moves(from, valid_targets, board, us, moves);
    }
}

Bitboard Queen::get_attacks(int sq, Bitboard occupency) {
    return Rook::get_attacks(sq, occupency) | Bishop::get_attacks(sq, occupency);
}

PieceType Queen::type() const {
    return QUEEN;
}

void Queen::generate_moves(const Board &board, Color us, std::vector<Move> &moves) const {
    Bitboard queens = board.pieces[us][QUEEN];
    Bitboard friendly = board.color_occupancy[us];

    while (queens) {
        int from = pop_lsb(queens);
        Bitboard valid_targets = get_attacks(from, board.all_occupancy) & ~friendly;
        serialize_moves(from, valid_targets, board, us, moves);
    }
}

void King::init_table() {
    if (initialized) return;
    for (int sq = 0; sq < 64; ++sq) {
        Bitboard b = square_bb(sq);
        Bitboard attacks = 0;
        attacks |= (b << 8) | (b >> 8);
        attacks |= ((b & ~FILE_H) << 1) | ((b & ~FILE_H) << 9) | ((b & ~FILE_H) >> 7);
        attacks |= ((b & ~FILE_A) >> 1) | ((b & ~FILE_A) << 7) | ((b & ~FILE_A) >> 9);
        attack_table[sq] = attacks;
    }
    initialized = true;
}

King::King() {
    init_table();
}

Bitboard King::get_attacks(int sq) {
    init_table();
    return attack_table[sq];
}

PieceType King::type() const {
    return KING;
}

void King::generate_moves(const Board &board, Color us, std::vector<Move> &moves) const {
    Bitboard king_bb = board.pieces[us][KING];
    if (!king_bb) return;

    int from = std::countr_zero(king_bb);
    Bitboard valid_targets = attack_table[from] & ~board.color_occupancy[us];
    serialize_moves(from, valid_targets, board, us, moves);

    // psuedo legal castling
    if (us == WHITE) {
        // Kingside: f1 (5) and g1 (6) must be empty
        if ((board.castling_rights & WHITE_OO) && !(board.all_occupancy & 0x60ULL)) {
            moves.push_back({4, 6, KING, PIECE_TYPE_NB, PIECE_TYPE_NB, KING_CASTLE});
        }
        // Queenside: b1 (1), c1 (2), and d1 (3) must be empty
        if ((board.castling_rights & WHITE_OOO) && !(board.all_occupancy & 0x0EULL)) {
            moves.push_back({4, 2, KING, PIECE_TYPE_NB, PIECE_TYPE_NB, QUEEN_CASTLE});
        }
    } else {
        // Kingside: f8 (61) and g8 (62) must be empty
        if ((board.castling_rights & BLACK_OO) && !(board.all_occupancy & 0x6000000000000000ULL)) {
            moves.push_back({60, 62, KING, PIECE_TYPE_NB, PIECE_TYPE_NB, KING_CASTLE});
        }
        // Queenside: b8 (57), c8 (58), and d8 (59) must be empty
        if ((board.castling_rights & BLACK_OOO) && !(board.all_occupancy & 0x0E00000000000000ULL)) {
            moves.push_back({60, 58, KING, PIECE_TYPE_NB, PIECE_TYPE_NB, QUEEN_CASTLE});
        }
    }
}

bool is_square_attacked(const Board& board, int sq, Color attacker) {
    Bitboard target = square_bb(sq);

    // pawn attacks
    if (attacker == WHITE) {
        Bitboard pawn_attackers = (((target & ~FILE_H) >> 7) | ((target & ~FILE_A) >> 9)) & board.pieces[WHITE][PAWN];
        if (pawn_attackers) return true;
    } else {
        Bitboard pawn_attackers = (((target & ~FILE_A) << 7) | ((target & ~FILE_H) << 9)) & board.pieces[BLACK][PAWN];
        if (pawn_attackers) return true;
    }

    if (Knight::get_attacks(sq) & board.pieces[attacker][KNIGHT]) return true;
    if (King::get_attacks(sq)   & board.pieces[attacker][KING])   return true;

    Bitboard bishops_queens = board.pieces[attacker][BISHOP] | board.pieces[attacker][QUEEN];
    if (Bishop::get_attacks(sq, board.all_occupancy) & bishops_queens) return true;

    Bitboard rooks_queens = board.pieces[attacker][ROOK] | board.pieces[attacker][QUEEN];
    if (Rook::get_attacks(sq, board.all_occupancy) & rooks_queens) return true;

    return false;
}

void Board::make_move(const Move& m) {
    Color us   = side_to_move;
    Color them = (us == WHITE) ? BLACK : WHITE;

    // 1. Save irreversible state
    history.push_back({castling_rights, en_passant_sq, m.captured});

    // 2. Remove moving piece from origin
    pieces[us][m.piece] &= ~square_bb(m.from);

    // 3. Handle captures (standard vs. en passant)
    if (m.flag == EN_PASSANT) {
        int cap_sq = (us == WHITE) ? (m.to - 8) : (m.to + 8);
        pieces[them][PAWN] &= ~square_bb(cap_sq);
    } else if (m.captured != PIECE_TYPE_NB) {
        pieces[them][m.captured] &= ~square_bb(m.to);
    }

    // 4. Place piece on destination (or promoted piece)
    PieceType placed_piece = (m.flag == PROMOTION) ? m.promotion : m.piece;
    pieces[us][placed_piece] |= square_bb(m.to);

    // 5. Move Rook during castling
    if (m.flag == KING_CASTLE) {
        int rook_from = (us == WHITE) ? 7 : 63;
        int rook_to   = (us == WHITE) ? 5 : 61;
        pieces[us][ROOK] &= ~square_bb(rook_from);
        pieces[us][ROOK] |=  square_bb(rook_to);
    } else if (m.flag == QUEEN_CASTLE) {
        int rook_from = (us == WHITE) ? 0 : 56;
        int rook_to   = (us == WHITE) ? 3 : 59;
        pieces[us][ROOK] &= ~square_bb(rook_from);
        pieces[us][ROOK] |=  square_bb(rook_to);
    }

    // 6. Update castling rights, en passant target, occupancy, and turn
    castling_rights &= CASTLING_MASK[m.from] & CASTLING_MASK[m.to];
    en_passant_sq = (m.flag == DOUBLE_PAWN_PUSH)
                    ? ((us == WHITE) ? (m.from + 8) : (m.from - 8))
                    : -1;

    update_occupancy();
    side_to_move = them;
}

void Board::unmake_move(const Move& m) {
    Color them = side_to_move;
    Color us   = (them == WHITE) ? BLACK : WHITE;
    side_to_move = us;

    // 1. Restore irreversible state
    StateInfo prev = history.back();
    history.pop_back();
    castling_rights = prev.castling_rights;
    en_passant_sq   = prev.en_passent_sq;

    // 2. Remove piece from destination (accounts for promotion) and restore to origin
    PieceType placed_piece = (m.flag == PROMOTION) ? m.promotion : m.piece;
    pieces[us][placed_piece] &= ~square_bb(m.to);
    pieces[us][m.piece]      |=  square_bb(m.from);

    // 3. Restore captured piece
    if (m.flag == EN_PASSANT) {
        int cap_sq = (us == WHITE) ? (m.to - 8) : (m.to + 8);
        pieces[them][PAWN] |= square_bb(cap_sq);
    } else if (prev.captured_piece != PIECE_TYPE_NB) {
        pieces[them][prev.captured_piece] |= square_bb(m.to);
    }

    // 4. Restore Rook during castling
    if (m.flag == KING_CASTLE) {
        int rook_from = (us == WHITE) ? 7 : 63;
        int rook_to   = (us == WHITE) ? 5 : 61;
        pieces[us][ROOK] &= ~square_bb(rook_to);
        pieces[us][ROOK] |=  square_bb(rook_from);
    } else if (m.flag == QUEEN_CASTLE) {
        int rook_from = (us == WHITE) ? 0 : 56;
        int rook_to   = (us == WHITE) ? 3 : 59;
        pieces[us][ROOK] &= ~square_bb(rook_to);
        pieces[us][ROOK] |=  square_bb(rook_from);
    }

    update_occupancy();
}

std::vector<Move> MoveGenerator::generate_legal(Board& board) const {
    Color us   = board.side_to_move;
    Color them = (us == WHITE) ? BLACK : WHITE;

    std::vector<Move> pseudo = generate_pseudo_legal(board);
    std::vector<Move> legal;
    legal.reserve(pseudo.size());

    for (const Move& m : pseudo) {
        // Castling cannot start in check or pass through an attacked square
        if (m.flag == KING_CASTLE) {
            int start = (us == WHITE) ? 4 : 60;
            int mid   = (us == WHITE) ? 5 : 61;
            if (is_square_attacked(board, start, them) ||
                is_square_attacked(board, mid, them)) {
                continue;
            }
        } else if (m.flag == QUEEN_CASTLE) {
            int start = (us == WHITE) ? 4 : 60;
            int mid   = (us == WHITE) ? 3 : 59;
            if (is_square_attacked(board, start, them) ||
                is_square_attacked(board, mid, them)) {
                continue;
            }
        }

        board.make_move(m);
        int king_sq = std::countr_zero(board.pieces[us][KING]);
        bool in_check = is_square_attacked(board, king_sq, them);
        board.unmake_move(m);

        if (!in_check) {
            legal.push_back(m);
        }
    }

    return legal;
}

void Board::load_fen(const std::string &fen) {
    // reset board state
    for (int c = 0; c < 2; ++c) {
        pieces[c].fill(0ULL);
    }

    color_occupancy.fill(0ULL);
    all_occupancy = 0ULL;
    history.clear();
    side_to_move = WHITE;
    castling_rights = NO_CASTLING;
    en_passant_sq = -1;
    halfmove_clock = 0;
    fullmove_clock = 1;

    std::istringstream ss(fen);
    std::string board_part, turn_part, castle_part, ep_part;
    ss >> board_part >> turn_part >> castle_part >> ep_part;
    ss >> halfmove_clock >> fullmove_clock; // optional in truncated fen files

    int rank = 7;
    int file = 0;
    for (char ch : board_part) {
        if (ch == '/') {
            --rank;
            file = 0;
        } else if (std::isdigit(static_cast<unsigned char>(ch))) {
            file += ch - '0';
        } else {
            Color c = std::isupper(static_cast<unsigned char>(ch)) ? WHITE : BLACK;
            PieceType pt = PIECE_TYPE_NB;
            switch (std::tolower(static_cast<unsigned char>(ch))) {
            case 'p': pt = PAWN; break;
            case 'n': pt = KNIGHT; break;
            case 'b': pt = BISHOP; break;
            case 'r': pt = ROOK; break;
            case 'q': pt = QUEEN; break;
            case 'k': pt = KING; break;
            default: break;
            }
            if (pt != PIECE_TYPE_NB && rank >= 0 && rank < 8 && file >= 0 && file < 8) {
                set_bit(pieces[c][pt], rank * 8 + file);
            }
            ++file;
        }
    }

    side_to_move = (turn_part == "b") ? BLACK : WHITE;

    if (castle_part != "-") {
        for (char ch : castle_part) {
            switch (ch) {
            case 'K': castling_rights |= WHITE_OO; break;
            case 'Q': castling_rights |= WHITE_OOO; break;
            case 'k': castling_rights |= BLACK_OO; break;
            case 'q': castling_rights |= BLACK_OOO; break;
            default: break;
            }
        }
    }

    if (ep_part != "-" && ep_part.size() == 2) {
        int ep_file = ep_part[0] - 'a';
        int ep_rank = ep_part[1] - '1';
        if (ep_file >= 0 && ep_file < 8 && ep_rank >= 0 && ep_rank < 8) {
            en_passant_sq = ep_rank * 8 + ep_file;
        }
    }

    update_occupancy();
}