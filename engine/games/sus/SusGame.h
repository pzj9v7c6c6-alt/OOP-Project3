#pragma once
#include "../../BoardGame_Framework.h"
#include <array>
#include <cctype>

// 1. SUS — 3x3 board. Each turn you place an 'S' or a 'U'.
// Every S-U-S line scores a point, and the point goes to whoever placed the
// middle 'U' of that line. Full board: the higher score wins.
class SusGame : public bgf::Board<char>
{
    std::array<char, 9> owner{};   // 0 = empty, 'X' or 'O' = who placed the cell

    static char up(char c)
    {
        return static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
    }

    char at(int r, int c) const { return board[r][c]; }

    int score(char who) const
    {
        int pts = 0;
        // rows
        for (int r = 0; r < 3; ++r)
            for (int c = 0; c + 2 < 3; ++c)
                if (at(r, c) == 'S' && at(r, c + 1) == 'U' && at(r, c + 2) == 'S' &&
                    owner[r * 3 + c + 1] == who) ++pts;
        // columns
        for (int c = 0; c < 3; ++c)
            for (int r = 0; r + 2 < 3; ++r)
                if (at(r, c) == 'S' && at(r + 1, c) == 'U' && at(r + 2, c) == 'S' &&
                    owner[(r + 1) * 3 + c] == who) ++pts;
        // main diagonal
        if (at(0, 0) == 'S' && at(1, 1) == 'U' && at(2, 2) == 'S' && owner[4] == who) ++pts;
        // anti diagonal
        if (at(0, 2) == 'S' && at(1, 1) == 'U' && at(2, 0) == 'S' && owner[4] == who) ++pts;
        return pts;
    }

public:
    SusGame() : bgf::Board<char>(3, 3, ' ') {}

    bool update_board(const bgf::Move<char>& move) override
    {
        int r = move.get_x(), c = move.get_y();
        if (!in_bounds(r, c) || board[r][c] != ' ') return false;
        char sym = up(move.get_symbol());
        if (sym != 'S' && sym != 'U') return false;

        board[r][c] = sym;
        owner[r * 3 + c] = (n_moves % 2 == 0) ? 'X' : 'O';   // turn order decides the owner
        ++n_moves;
        return true;
    }

    int score_of(char who) const { return score(who); }

    bool is_win(const bgf::Player<char>& player) const override
    {
        if (n_moves < 9) return false;
        char me = player.get_symbol();
        return score(me) > score(me == 'X' ? 'O' : 'X');
    }

    bool is_lose(const bgf::Player<char>& player) const override
    {
        if (n_moves < 9) return false;
        char me = player.get_symbol();
        return score(me) < score(me == 'X' ? 'O' : 'X');
    }

    bool is_draw(const bgf::Player<char>& player) const override
    {
        if (n_moves < 9) return false;
        char me = player.get_symbol();
        return score(me) == score(me == 'X' ? 'O' : 'X');
    }
};
