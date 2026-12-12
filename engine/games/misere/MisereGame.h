#pragma once
#include "../../BoardGame_Framework.h"

// 5. Misere Tic-Tac-Toe — 3x3. Making three in a row LOSES.
class MisereGame : public bgf::Board<char>
{
    bool has_line(char s) const
    {
        for (int i = 0; i < 3; ++i) {
            if (board[i][0] == s && board[i][1] == s && board[i][2] == s) return true;
            if (board[0][i] == s && board[1][i] == s && board[2][i] == s) return true;
        }
        if (board[0][0] == s && board[1][1] == s && board[2][2] == s) return true;
        if (board[0][2] == s && board[1][1] == s && board[2][0] == s) return true;
        return false;
    }

public:
    MisereGame() : bgf::Board<char>(3, 3, ' ') {}

    bool update_board(const bgf::Move<char>& move) override
    {
        int r = move.get_x(), c = move.get_y();
        if (!in_bounds(r, c) || board[r][c] != ' ') return false;
        board[r][c] = static_cast<char>(std::toupper(static_cast<unsigned char>(move.get_symbol())));
        ++n_moves;
        return true;
    }

    // Whoever completes a line loses, so "winning" means the opponent lined up.
    bool is_win(const bgf::Player<char>& player) const override
    {
        char me = player.get_symbol();
        return has_line(me == 'X' ? 'O' : 'X');
    }

    bool is_lose(const bgf::Player<char>& player) const override
    {
        return has_line(player.get_symbol());
    }

    bool is_draw(const bgf::Player<char>& player) const override
    {
        return n_moves >= 9 && !has_line('X') && !has_line('O');
    }
};
