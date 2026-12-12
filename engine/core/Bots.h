#pragma once
#include "../BoardGame_Framework.h"
#include <functional>
#include <random>
#include <string>
#include <vector>

// A computer opponent that works for every game in the catalog.
// It reads the board through the framework and produces a legal move,
// so it never needs the game classes to expose anything extra.
class GuiBot : public bgf::Player<char>
{
public:
    GuiBot(std::string name, char symbol,
           std::function<bool(int, int)> playable,
           bool tokenMove,
           std::wstring symbols)
        : bgf::Player<char>(name, symbol, bgf::PlayerType::AI),
          mask(std::move(playable)), moves_tokens(tokenMove), strip(std::move(symbols)) {}

    std::optional<bgf::Move<char>> choose_move() override
    {
        const bgf::Board<char>* b = this->get_board_ptr();
        if (!b) return std::nullopt;

        auto m = b->get_board_matrix();
        int rows = b->get_rows(), cols = b->get_columns();
        char me = static_cast<char>(std::toupper(static_cast<unsigned char>(this->symbol)));

        auto free_cell = [&](int r, int c) {
            if (r < 0 || r >= rows || c < 0 || c >= cols) return false;
            if (mask && !mask(r, c)) return false;
            char v = m[r][c];
            return v == ' ' || v == '0';
        };

        // --- games where you slide one of your own tokens -------------------
        if (moves_tokens) {
            static const int dr[4] = { -1, 1, 0, 0 };
            static const int dc[4] = { 0, 0, -1, 1 };
            std::vector<bgf::Move<char>> options;
            for (int r = 0; r < rows; ++r)
                for (int c = 0; c < cols; ++c) {
                    if (m[r][c] != me) continue;
                    for (int d = 0; d < 4; ++d) {
                        int nr = r + dr[d], nc = c + dc[d];
                        if (free_cell(nr, nc))
                            options.emplace_back(nr, nc, me, r, c);
                    }
                }
            if (options.empty()) return std::nullopt;
            return options[pick(options.size())];
        }

        // --- everything else: drop a mark on a free cell ---------------------
        std::vector<std::pair<int, int>> cells;
        for (int r = 0; r < rows; ++r)
            for (int c = 0; c < cols; ++c)
                if (free_cell(r, c)) cells.push_back({ r, c });
        if (cells.empty()) return std::nullopt;

        char put = me;
        if (!strip.empty()) {
            std::vector<char> choices;
            for (wchar_t w : strip) {
                char ch = static_cast<char>(w);
                if (ch >= '1' && ch <= '9') {
                    bool used = false;
                    for (int r = 0; r < rows && !used; ++r)
                        for (int c = 0; c < cols && !used; ++c)
                            if (m[r][c] == ch) used = true;
                    if (used) continue;
                    // odd numbers belong to the first player, even to the second
                    bool odd = ((ch - '0') % 2) == 1;
                    if (odd != (b->get_n_moves() % 2 == 0)) continue;
                }
                choices.push_back(ch);
            }
            if (choices.empty()) return std::nullopt;
            put = choices[pick(choices.size())];
        }

        auto cell = cells[pick(cells.size())];
        return bgf::Move<char>(cell.first, cell.second, put);
    }

private:
    std::function<bool(int, int)> mask;
    bool moves_tokens;
    std::wstring strip;
    std::mt19937 rng{ std::random_device{}() };

    size_t pick(size_t n) { return std::uniform_int_distribution<size_t>(0, n - 1)(rng); }
};
