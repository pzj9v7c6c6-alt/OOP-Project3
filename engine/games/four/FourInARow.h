#pragma once
#include "../../BoardGame_Framework.h"

// 2. Four-in-a-row — 6 x 7. You pick a column and your mark falls to the
// lowest free square. First player with four in a line wins.
class FourInARow : public bgf::Board<char>
{
    bool line_through(int r, int c, char s) const
    {
        static const int dr[4] = { 0, 1, 1, 1 };
        static const int dc[4] = { 1, 0, 1, -1 };
        for (int d = 0; d < 4; ++d) {
            int run = 1;
            for (int step = 1; step < 4; ++step) {
                int rr = r + dr[d] * step, cc = c + dc[d] * step;
                if (!in_bounds(rr, cc) || board[rr][cc] != s) break;
                ++run;
            }
            for (int step = 1; step < 4; ++step) {
                int rr = r - dr[d] * step, cc = c - dc[d] * step;
                if (!in_bounds(rr, cc) || board[rr][cc] != s) break;
                ++run;
            }
            if (run >= 4) return true;
        }
        return false;
    }

public:
    FourInARow() : bgf::Board<char>(6, 7, ' ') {}

    // The column decides where the mark lands, so the clicked row is ignored.
    bool update_board(const bgf::Move<char>& move) override
    {
        int c = move.get_y();
        if (c < 0 || c >= columns) return false;
        for (int r = rows - 1; r >= 0; --r) {
            if (board[r][c] == ' ') {
                board[r][c] = static_cast<char>(std::toupper(static_cast<unsigned char>(move.get_symbol())));
                ++n_moves;
                return true;
            }
        }
        return false;
    }

    bool is_win(const bgf::Player<char>& player) const override
    {
        char s = static_cast<char>(std::toupper(static_cast<unsigned char>(player.get_symbol())));
        for (int r = 0; r < rows; ++r)
            for (int c = 0; c < columns; ++c)
                if (board[r][c] == s && line_through(r, c, s)) return true;
        return false;
    }

    bool is_draw(const bgf::Player<char>& player) const override
    {
        return n_moves >= rows * columns;
    }
};
