#pragma once
#include <string>
#include <vector>
#include <memory>
#include <functional>
#include "../BoardGame_Framework.h"

namespace catalog {

enum class InputMode { Cell, Letter };

struct GameInfo {
    std::wstring name;
    std::wstring tagline;
    std::wstring badge;
    int          rows = 3;
    int          cols = 3;
    InputMode    input = InputMode::Cell;
    char         blank = ' ';
    std::wstring symbols;
    bool         tokenMove = false;
    std::function<bool(int, int)> playable;
    std::function<std::shared_ptr<bgf::Board<char>>()> makeBoard;
    std::function<std::shared_ptr<bgf::Player<char>>(const std::string&, char, bgf::PlayerType)> makePlayer;
    bool         hasAI = false;
};

std::vector<GameInfo> const& all();

struct Match {
    std::shared_ptr<bgf::Board<char>> board;
    std::array<std::shared_ptr<bgf::Player<char>>, 2> players;
};

Match startMatch(GameInfo const& info,
                 std::string const& p1Name,
                 std::string const& p2Name,
                 bgf::PlayerType opponent,
                 char humanSymbol = 'X');

} // namespace catalog
