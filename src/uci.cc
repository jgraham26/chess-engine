#include "uci.hh"
#include <iostream>
#include <sstream>
#include <vector>

UCI::UCI() : search_(gen_) {
    board_.load_fen(START_FEN);
}

std::string UCI::move_to_uci(const Move& m) {
    auto sq_to_str = [](int sq) {
        return std::string{char('a' + (sq % 8)), char('1' + (sq / 8))};
    };

    std::string uci = sq_to_str(m.from) + sq_to_str(m.to);
    if (m.flag == PROMOTION) {
        switch (m.promotion) {
            case QUEEN:  uci += 'q'; break;
            case ROOK:   uci += 'r'; break;
            case BISHOP: uci += 'b'; break;
            case KNIGHT: uci += 'n'; break;
            default: break;
        }
    }
    return uci;
}

bool UCI::parse_and_make_move(const std::string& uci_str) {
    std::vector<Move> legal = gen_.generate_legal(board_);
    for (const Move& m : legal) {
        if (move_to_uci(m) == uci_str) {
            board_.make_move(m);
            return true;
        }
    }
    return false;
}

void UCI::cmd_uci() const {
    std::cout << "id name JackChess" << std::endl;
    std::cout << "id author Jacob Graham" << std::endl;
    std::cout << "uciok" << std::endl;
}

void UCI::cmd_position(const std::string& args) {
    std::istringstream ss(args);
    std::string token;
    ss >> token;

    if (token == "startpos") {
        board_.load_fen(START_FEN);
        ss >> token; // consume optional "moves" token
    } else if (token == "fen") {
        std::string fen;
        while (ss >> token && token != "moves") {
            if (!fen.empty()) fen += ' ';
            fen += token;
        }
        board_.load_fen(fen);
    }

    // Apply any moves listed after "moves"
    if (token == "moves") {
        while (ss >> token) {
            if (!parse_and_make_move(token)) {
                break; // invalid move received
            }
        }
    }
}

void UCI::cmd_go(const std::string& args) {
    std::istringstream ss(args);
    std::string token;
    int depth = 5; // default fixed depth

    while (ss >> token) {
        if (token == "depth" && (ss >> token)) {
            depth = std::stoi(token);
        }
    }

    SearchResult res = search_.find_best_move(board_, depth);
    if (res.has_move) {
        std::cout << "info depth " << depth
                  << " score cp " << res.score
                  << " nodes " << res.nodes << std::endl;
        std::cout << "bestmove " << move_to_uci(res.best_move) << std::endl;
    } else {
        std::cout << "bestmove 0000" << std::endl;
    }
}

void UCI::loop() {
    std::string line;
    while (std::getline(std::cin, line)) {
        if (line.empty()) continue;

        std::istringstream ss(line);
        std::string cmd;
        ss >> cmd;

        std::string rest;
        std::getline(ss, rest);

        if (cmd == "uci") {
            cmd_uci();
        } else if (cmd == "isready") {
            std::cout << "readyok" << std::endl;
        } else if (cmd == "ucinewgame") {
            board_.load_fen(START_FEN);
        } else if (cmd == "position") {
            cmd_position(rest);
        } else if (cmd == "go") {
            cmd_go(rest);
        } else if (cmd == "quit") {
            break;
        }
    }
}