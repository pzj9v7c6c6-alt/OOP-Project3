#pragma once
#include "Numerical_Game.h"
#include "../../BoardGame_Framework.h"

// The web engine talks in char symbols, his board is bgf::Board<int>.
// This adapter keeps his rules untouched and only translates the symbols.
class NumericalCharBoard : public bgf::Board<char> {
private:
    Numerical_Board inner;

    static int to_number(char c) {
        return (c >= '1' && c <= '9') ? c - '0' : 0;
    }

    static int to_role(char symbol) {
        char s = static_cast<char>(std::toupper(static_cast<unsigned char>(symbol)));
        // X and O are the two seats; odd numbers belong to X, even to O
        return (s == 'X' || s == '1') ? 1 : 2;
    }

    void sync_from_inner() {
        const auto& m = inner.get_board_matrix();
        for (int r = 0; r < rows; ++r)
            for (int c = 0; c < columns; ++c)
                board[r][c] = m[r][c] == 0 ? ' ' : static_cast<char>('0' + m[r][c]);
        n_moves = inner.get_n_moves();
    }

public:
    NumericalCharBoard() : bgf::Board<char>(3, 3, ' ') {
        sync_from_inner();
    }

    bool update_board(const bgf::Move<char>& move) override {
        int value = to_number(move.get_symbol());
        if (value == 0) return false;
        bgf::Move<int> translated(move.get_x(), move.get_y(), value);
        if (!inner.update_board(translated)) return false;
        sync_from_inner();
        return true;
    }

    bool is_win(const bgf::Player<char>& player) const override {
        bgf::Player<int> probe("probe", to_role(player.get_symbol()), bgf::PlayerType::HUMAN);
        return inner.is_win(probe);
    }

    bool is_lose(const bgf::Player<char>& player) const override {
        bgf::Player<int> probe("probe", to_role(player.get_symbol()), bgf::PlayerType::HUMAN);
        return inner.is_lose(probe);
    }

    bool is_draw(const bgf::Player<char>& player) const override {
        bgf::Player<int> probe("probe", to_role(player.get_symbol()), bgf::PlayerType::HUMAN);
        return inner.is_draw(probe);
    }

    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override {
        std::vector<bgf::Move<char>> moves;
        for (int r = 0; r < rows; ++r)
            for (int c = 0; c < columns; ++c)
                if (board[r][c] == ' ') moves.emplace_back(r, c, symbol);
        return moves;
    }
};
