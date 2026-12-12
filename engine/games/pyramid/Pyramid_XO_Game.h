#pragma once

#include "BoardGame_Framework.h"
#include <array>
#include <memory>
#include <optional>
#include <string>
#include <vector>

// Pyramid Tic-Tac-Toe: stored as a 3x5 grid, but only 9 cells are playable.
// Cells outside the pyramid are marked '#'.
//
//     col: 0 1 2 3 4
//   row 0: # # . # #     (top: 1 cell)
//   row 1: # . . . #     (middle: 3 cells)
//   row 2: . . . . .     (base: 5 cells)
class PyramidXOBoard : public bgf::Board<char> {
private:
    static constexpr char BLANK = ' ';
    static constexpr char INVALID = '#';
    static constexpr int TOTAL_CELLS = 9;

public:
    PyramidXOBoard();

    bool update_board(const bgf::Move<char>& move) override;
    bool undo_move(const bgf::Move<char>& move) override;
    bool is_win(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;

    std::unique_ptr<bgf::Board<char>> clone() const override;
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
};

class PyramidXOMinimaxPlayer : public bgf::Player<char> {
private:
    char opponent_symbol() const;
    int minimax(bgf::Board<char>& sim_board, int depth, bool is_maximizing) const;

public:
    PyramidXOMinimaxPlayer(std::string name, char symbol);

    std::optional<bgf::Move<char>> choose_move() override;
};

class PyramidXOConsoleUI : public bgf::ConsoleUI<char> {
public:
    PyramidXOConsoleUI();

    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};
