#pragma once
#include "../../BoardGame_Framework.h"
#include <vector>

// 6. Diamond Tic-Tac-Toe — a 5x5 board used as a diamond (13 playable cells).
// You win by completing a line of three AND a line of four in two different
// directions at the same time; the two lines may share one cell at most.
class DiamondGame : public bgf::Board<char>
{
    struct Cell { int r, c; };

    static bool inside(int r, int c)
    {
        return r >= 0 && r < 5 && c >= 0 && c < 5 &&
               (std::abs(r - 2) + std::abs(c - 2) <= 2);
    }

    static const int dr(int d) { return d == 0 ? 0 : 1; }
    static const int dc(int d) { return d == 0 ? 1 : (d == 1 ? 0 : (d == 2 ? 1 : -1)); }

    std::vector<std::vector<Cell>> segments(int len, char s) const
    {
        std::vector<std::vector<Cell>> out;
        for (int r = 0; r < 5; ++r)
            for (int c = 0; c < 5; ++c)
                for (int d = 0; d < 4; ++d) {
                    std::vector<Cell> seg;
                    bool ok = true;
                    for (int k = 0; k < len; ++k) {
                        int rr = r + dr(d) * k, cc = c + dc(d) * k;
                        if (!inside(rr, cc) || board[rr][cc] != s) { ok = false; break; }
                        seg.push_back({ rr, cc });
                    }
                    if (ok) out.push_back(seg);
                }
        return out;
    }

    static int shared(const std::vector<Cell>& a, const std::vector<Cell>& b)
    {
        int n = 0;
        for (auto& x : a)
            for (auto& y : b)
                if (x.r == y.r && x.c == y.c) ++n;
        return n;
    }

    bool wins(char s) const
    {
        auto threes = segments(3, s);
        auto fours  = segments(4, s);
        for (auto& t : threes)
            for (auto& f : fours) {
                int tdr = t[1].r - t[0].r, tdc = t[1].c - t[0].c;
                int fdr = f[1].r - f[0].r, fdc = f[1].c - f[0].c;
                if (tdr == fdr && tdc == fdc) continue;      // same direction
                if (shared(t, f) <= 1) return true;
            }
        return false;
    }

public:
    DiamondGame() : bgf::Board<char>(5, 5, ' ')
    {
        for (int r = 0; r < 5; ++r)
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
        return wins(player.get_symbol());
    }

    bool is_lose(const bgf::Player<char>& player) const override
    {
        return wins(player.get_symbol() == 'X' ? 'O' : 'X');
    }

    bool is_draw(const bgf::Player<char>& player) const override
    {
        return n_moves >= 13 && !wins('X') && !wins('O');
    }
};
