#pragma once

#include "BoardGame_Framework.h"
#include <array>
#include <memory>
#include <optional>
#include <string>
#include <vector>

// 4x4 Tic-Tac-Toe: each player has 4 tokens, and moves one token per turn to an
// adjacent (horizontal/vertical) empty cell. First to align 3 tokens wins.
//
// Starting position (set in the constructor):
//     O X O X
//     . . . .
//     . . . .
//     X O X O
class FourXOBoard : public bgf::Board<char> {
private:
    static constexpr char BLANK = ' ';

public:
    FourXOBoard();

    bool update_board(const bgf::Move<char>& move) override;
    bool undo_move(const bgf::Move<char>& move) override;
    bool is_win(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;

    std::unique_ptr<bgf::Board<char>> clone() const override;
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
};

class FourXOMinimaxPlayer : public bgf::Player<char> {
private:
    // The game has no natural end (tokens can shuffle forever), so we limit depth
    static constexpr int MAX_DEPTH = 4;   // web build: keeps a move well under a second

    char opponent_symbol() const;
    int minimax(bgf::Board<char>& sim_board, int depth, bool is_maximizing) const;

public:
    FourXOMinimaxPlayer(std::string name, char symbol);

    std::optional<bgf::Move<char>> choose_move() override;
};

class FourXOConsoleUI : public bgf::ConsoleUI<char> {
public:
    FourXOConsoleUI();

    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};
