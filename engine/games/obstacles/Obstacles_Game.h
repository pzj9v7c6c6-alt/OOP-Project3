#pragma once
#include "BoardGame_Framework.h"
#include <array>
#include <memory>
#include <optional>
#include <random>
#include <string>
#include <vector>

// Obstacles Tic-Tac-Toe (CS213 sheet, game 10).
// 6x6 grid. After every round (one turn each) two random cells become
// obstacles ('#') that nobody can use. First to line up four wins.
class ObstacleBoard : public bgf::Board<char> {
private:
    static constexpr char BLANK = ' ';
    static constexpr char BLOCK = '#';

    std::mt19937 rng{ std::random_device{}() };

    bool has_four(char symbol) const;
    void drop_obstacles(int count);

public:
    ObstacleBoard();

    bool update_board(const bgf::Move<char>& move) override;
    bool is_win(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;

    std::unique_ptr<bgf::Board<char>> clone() const override;
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
};

class ObstacleMinimaxPlayer : public bgf::Player<char> {
private:
    static constexpr int SIZE = 6;
    static constexpr int MAX_DEPTH = 3;

    using Grid = std::array<std::array<char, SIZE>, SIZE>;

    char foe() const { return this->symbol == 'X' ? 'O' : 'X'; }

    static Grid read_grid(const bgf::Board<char>& board);
    static bool wins(const Grid& grid, char who);
    int window(const Grid& grid, int r, int c, int dr, int dc) const;
    int evaluate(const Grid& grid) const;
    int search(Grid grid, int depth, int alpha, int beta, bool mine) const;

public:
    ObstacleMinimaxPlayer(std::string name, char symbol)
        : bgf::Player<char>(name, symbol, bgf::PlayerType::AI) {}

    std::optional<bgf::Move<char>> choose_move() override;
};
