#pragma once
#include "../../BoardGame_Framework.h"
#include <array>
#include <cctype>

// 9. Numerical Tic-Tac-Toe — 3x3. The first player uses the odd numbers
// 1,3,5,7,9 and the second uses the even ones 2,4,6,8. Each number is used
// once. A line of three that adds up to exactly 15 wins.
class NumericalGame : public bgf::Board<char>
{
    std::array<bool, 10> used{};
    char winner = 0;

    bool line_sum_15(int r, int c) const
    {
        static const int L[8][3][2] = {
            {{0,0},{0,1},{0,2}}, {{1,0},{1,1},{1,2}}, {{2,0},{2,1},{2,2}},
            {{0,0},{1,0},{2,0}}, {{0,1},{1,1},{2,1}}, {{0,2},{1,2},{2,2}},
            {{0,0},{1,1},{2,2}}, {{0,2},{1,1},{2,0}}
        };
        for (int i = 0; i < 8; ++i) {
            bool touches = false;
            int sum = 0;
            for (int k = 0; k < 3; ++k) {
                int rr = L[i][k][0], cc = L[i][k][1];
                if (rr == r && cc == c) touches = true;
                char d = board[rr][cc];
                if (d == ' ') { sum = -1; break; }
                sum += d - '0';
            }
            if (touches && sum == 15) return true;
        }
        return false;
    }

public:
    NumericalGame() : bgf::Board<char>(3, 3, ' ') {}

    bool update_board(const bgf::Move<char>& move) override
    {
        int r = move.get_x(), c = move.get_y();
        if (!in_bounds(r, c) || board[r][c] != ' ') return false;

        char d = move.get_symbol();
        if (d < '1' || d > '9') return false;
        int n = d - '0';
        if (used[n]) return false;

        // odd numbers belong to the first player, even ones to the second
        bool odd = (n % 2) == 1;
        if (odd != (n_moves % 2 == 0)) return false;

        board[r][c] = d;
        used[n] = true;
        ++n_moves;

        if (line_sum_15(r, c))
            winner = odd ? 'X' : 'O';
        return true;
    }

    bool is_win(const bgf::Player<char>& player) const override
    {
        return winner != 0 && winner == player.get_symbol();
    }

    bool is_lose(const bgf::Player<char>& player) const override
    {
        return winner != 0 && winner != player.get_symbol();
    }

    bool is_draw(const bgf::Player<char>& player) const override
    {
        return winner == 0 && n_moves >= 9;
    }
};
