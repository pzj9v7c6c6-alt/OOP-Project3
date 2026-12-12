#pragma once
#include "../../BoardGame_Framework.h"
#include <algorithm>
#include <array>
#include <limits>
#include <vector>

// His FourInARow_Board has no clone()/undo_move(), so this player searches on
// its own copy of the 6x7 grid instead of mutating the real board.
class FourInARowMinimaxPlayer : public bgf::Player<char> {
private:
    static constexpr int ROWS = 6;
    static constexpr int COLS = 7;
    static constexpr int MAX_DEPTH = 5;

    using Grid = std::array<std::array<char, COLS>, ROWS>;

    char foe() const {
        return this->symbol == 'X' ? 'O' : 'X';
    }

    static Grid read_grid(const bgf::Board<char>& board) {
        Grid grid{};
        auto matrix = board.get_board_matrix();
        for (int r = 0; r < ROWS; ++r)
            for (int c = 0; c < COLS; ++c) {
                char v = ' ';
                if (r < (int)matrix.size() && c < (int)matrix[r].size()) v = matrix[r][c];
                if (v != 'X' && v != 'O') v = ' ';
                grid[r][c] = v;
            }
        return grid;
    }

    static int drop(Grid& grid, int col, char who) {
        for (int r = ROWS - 1; r >= 0; --r)
            if (grid[r][col] == ' ') { grid[r][col] = who; return r; }
        return -1;
    }

    static bool column_open(const Grid& grid, int col) {
        return grid[0][col] == ' ';
    }

    static bool wins(const Grid& grid, char who) {
        static const int dr[4] = { 0, 1, 1, 1 };
        static const int dc[4] = { 1, 0, 1, -1 };
        for (int r = 0; r < ROWS; ++r)
            for (int c = 0; c < COLS; ++c) {
                if (grid[r][c] != who) continue;
                for (int d = 0; d < 4; ++d) {
                    int r3 = r + 3 * dr[d], c3 = c + 3 * dc[d];
                    if (r3 < 0 || r3 >= ROWS || c3 < 0 || c3 >= COLS) continue;
                    if (grid[r + dr[d]][c + dc[d]] == who &&
                        grid[r + 2 * dr[d]][c + 2 * dc[d]] == who &&
                        grid[r3][c3] == who) return true;
                }
            }
        return false;
    }

    int score_window(const Grid& grid, int r, int c, int dr, int dc) const {
        int mine = 0, theirs = 0, empty = 0;
        for (int k = 0; k < 4; ++k) {
            char v = grid[r + k * dr][c + k * dc];
            if (v == this->symbol) ++mine;
            else if (v == ' ') ++empty;
            else ++theirs;
        }
        if (mine && theirs) return 0;
        if (mine == 3 && empty == 1) return 60;
        if (mine == 2 && empty == 2) return 12;
        if (theirs == 3 && empty == 1) return -75;
        if (theirs == 2 && empty == 2) return -14;
        return 0;
    }

    int evaluate(const Grid& grid) const {
        int score = 0;
        for (int r = 0; r < ROWS; ++r)
            for (int c = 0; c < COLS; ++c) {
                if (c + 3 < COLS) score += score_window(grid, r, c, 0, 1);
                if (r + 3 < ROWS) score += score_window(grid, r, c, 1, 0);
                if (r + 3 < ROWS && c + 3 < COLS) score += score_window(grid, r, c, 1, 1);
                if (r + 3 < ROWS && c - 3 >= 0) score += score_window(grid, r, c, 1, -1);
            }
        for (int c = 0; c < COLS; ++c)
            if (grid[ROWS - 1][c] == this->symbol) score += 6;
        return score;
    }

    int search(Grid grid, int depth, int alpha, int beta, bool mine) const {
        if (wins(grid, this->symbol)) return 100000 - depth;
        if (wins(grid, foe())) return depth - 100000;

        bool any = false;
        for (int c = 0; c < COLS; ++c) if (column_open(grid, c)) { any = true; break; }
        if (!any || depth >= MAX_DEPTH) return evaluate(grid);

        if (mine) {
            int best = std::numeric_limits<int>::min();
            for (int c = 0; c < COLS; ++c) {
                if (!column_open(grid, c)) continue;
                Grid next = grid;
                drop(next, c, this->symbol);
                best = std::max(best, search(next, depth + 1, alpha, beta, false));
                alpha = std::max(alpha, best);
                if (beta <= alpha) break;
            }
            return best;
        }
        int best = std::numeric_limits<int>::max();
        for (int c = 0; c < COLS; ++c) {
            if (!column_open(grid, c)) continue;
            Grid next = grid;
            drop(next, c, foe());
            best = std::min(best, search(next, depth + 1, alpha, beta, true));
            beta = std::min(beta, best);
            if (beta <= alpha) break;
        }
        return best;
    }

public:
    FourInARowMinimaxPlayer(std::string name, char symbol)
        : bgf::Player<char>(name, symbol, bgf::PlayerType::AI) {
    }

    std::optional<bgf::Move<char>> choose_move() override {
        const bgf::Board<char>* board = this->get_board_ptr();
        if (!board) return std::nullopt;

        Grid grid = read_grid(*board);
        int best_col = -1;
        int best_score = std::numeric_limits<int>::min();

        // centre columns first, they build more threats
        static const int order[COLS] = { 3, 2, 4, 1, 5, 0, 6 };
        for (int i = 0; i < COLS; ++i) {
            int c = order[i];
            if (!column_open(grid, c)) continue;
            Grid next = grid;
            drop(next, c, this->symbol);
            int score = search(next, 1, std::numeric_limits<int>::min(),
                               std::numeric_limits<int>::max(), false);
            if (score > best_score) { best_score = score; best_col = c; }
        }

        if (best_col < 0) return std::nullopt;
        return bgf::Move<char>(0, best_col, this->symbol);
    }
};
