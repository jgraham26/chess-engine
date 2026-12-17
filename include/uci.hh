#pragma once

#include "board.hh"
#include "search.h"
#include "search.hh"
#include <string>

class UCI {
public:
    UCI();
    void loop();

private:
    Board board_;
    MoveGenerator gen_;
    Search search_;

    static constexpr const char* START_FEN =
        "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1";

    void cmd_uci() const;
    void cmd_position(const std::string& args);
    void cmd_go(const std::string& args);

    bool parse_and_make_move(const std::string& uci_str);
    static std::string move_to_uci(const Move& m);
};