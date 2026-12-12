#pragma once
#include "../../BoardGame_Framework.h"

// 7. 4 x 4 Tic-Tac-Toe — each player starts with four tokens and, instead of
// placing new ones, slides one token to an adjacent empty square. First to
// line up three wins.
class FourByFourGame : public bgf::Board<char>
{
    bool line_through(int r, int c, char s) const
    {
        static const int dr[4] = { 0, 1, 1, 1 };
        static const int dc[4] = { 1, 0, 1, -1 };
        for (int d = 0; d < 4; ++d) {
            int run = 1;
            for (int k = 1; k < 3; ++k) {
                int rr = r + dr[d] * k, cc = c + dc[d] * k;
                if (!in_bounds(rr, cc) || board[rr][cc] != s) break;
                ++run;
            }
            for (int k = 1; k < 3; ++k) {
                int rr = r - dr[d] * k, cc = c - dc[d] * k;
                if (!in_bounds(rr, cc) || board[rr][cc] != s) break;
                ++run;
            }
            if (run >= 3) return true;
        }
        return false;
    }

public:
    FourByFourGame() : bgf::Board<char>(4, 4, ' ')
    {
        board[0][0] = board[0][1] = board[1][0] = board[1][1] = 'X';
        board[2][2] = board[2][3] = board[3][2] = board[3][3] = 'O';
    }

    // A move carries where the token comes from and where it goes.
    bool update_board(const bgf::Move<char>& move) override
    {
        int r = move.get_x(), c = move.get_y();
        if (!in_bounds(r, c) || board[r][c] != ' ') return false;
        if (!move.has_origin()) return false;
        int fr = *move.get_from_x(), fc = *move.get_from_y();
        if (!in_bounds(fr, fc)) return false;

        char s = static_cast<char>(std::toupper(static_cast<unsigned char>(move.get_symbol())));
        if (board[fr][fc] != s) return false;

        int step = std::abs(r - fr) + std::abs(c - fc);
        if (step != 1) return false;                     // one square, no diagonals, no jumps

        board[fr][fc] = ' ';
        board[r][c] = s;
        ++n_moves;
        return true;
    }

    bool is_win(const bgf::Player<char>& player) const override
    {
        char s = static_cast<char>(std::toupper(static_cast<unsigned char>(player.get_symbol())));
        for (int r = 0; r < 4; ++r)
            for (int c = 0; c < 4; ++c)
                if (board[r][c] == s && line_through(r, c, s)) return true;
        return false;
    }

    bool is_lose(const bgf::Player<char>& player) const override
    {
        char op = player.get_symbol() == 'X' ? 'O' : 'X';
        for (int r = 0; r < 4; ++r)
            for (int c = 0; c < 4; ++c)
                if (board[r][c] == op && line_through(r, c, op)) return true;
        return false;
    }

    // A sliding game can run forever; treat a very long game as a draw.
    bool is_draw(const bgf::Player<char>& player) const override
    {
        return n_moves >= 300;
    }
};
