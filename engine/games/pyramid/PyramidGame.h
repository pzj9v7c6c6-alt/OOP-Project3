#pragma once
#include "../../BoardGame_Framework.h"

// 8. Pyramid Tic-Tac-Toe — rows of 1, 3 and 5 squares. Three in a line wins.
class PyramidGame : public bgf::Board<char>
{
    static bool inside(int r, int c)
    {
        if (r == 0) return c == 2;
        if (r == 1) return c >= 1 && c <= 3;
        if (r == 2) return c >= 0 && c <= 4;
        return false;
    }

    bool has_line(char s) const
    {
        static const int L[7][3][2] = {
            {{2,0},{2,1},{2,2}}, {{2,1},{2,2},{2,3}}, {{2,2},{2,3},{2,4}},
            {{1,1},{1,2},{1,3}},
            {{0,2},{1,2},{2,2}},
            {{0,2},{1,1},{2,0}}, {{0,2},{1,3},{2,4}}
        };
        for (int i = 0; i < 7; ++i)
            if (board[L[i][0][0]][L[i][0][1]] == s &&
                board[L[i][1][0]][L[i][1][1]] == s &&
                board[L[i][2][0]][L[i][2][1]] == s) return true;
        return false;
    }

public:
    PyramidGame() : bgf::Board<char>(3, 5, ' ')
    {
        for (int r = 0; r < 3; ++r)
            for (int c = 0; c < 5; ++c)
                if (!inside(r, c)) board[r][c] = '#';
    }

    static bool playable(int r, int c) { return inside(r, c); }

    bool update_board(const bgf::Move<char>& move) override
    {
        int r = move.get_x(), c = move.get_y();
        if (!inside(r, c) || board[r][c] != ' ') return false;
        board[r][c] = static_cast<char>(std::toupper(static_cast<unsigned char>(move.get_symbol())));
        ++n_moves;
        return true;
    }

    bool is_win(const bgf::Player<char>& player) const override
    {
        return has_line(player.get_symbol());
    }

    bool is_lose(const bgf::Player<char>& player) const override
    {
        return has_line(player.get_symbol() == 'X' ? 'O' : 'X');
    }

    bool is_draw(const bgf::Player<char>& player) const override
    {
        return n_moves >= 9 && !has_line('X') && !has_line('O');
    }
};
