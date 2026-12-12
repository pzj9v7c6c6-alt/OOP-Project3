#pragma once

#include "BoardGame_Framework.h"
#include <array>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <vector>

class Numerical_Board : public bgf::Board<int> {
private:
    static constexpr int EMPTY_VALUE = 0;
    std::set<int> used_numbers;

    bool is_odd_player(char symbol) const;
    bool is_even_player(char symbol) const;
    bool has_winning_line() const;

public:
    Numerical_Board();

    bool update_board(const bgf::Move<int>& move) override;
    bool is_win(const bgf::Player<int>& player) const override;
    bool is_lose(const bgf::Player<int>& player) const override;
    bool is_draw(const bgf::Player<int>& player) const override;
    bool game_is_over(const bgf::Player<int>& player) const override;
    std::vector<bgf::Move<int>> get_valid_moves(int symbol) const override;
    std::vector<bgf::Move<int>> get_valid_moves_for_role(char role_symbol) const;
    std::vector<int> get_remaining_numbers(char role_symbol) const;
};

class Numerical_UI : public bgf::ConsoleUI<int> {
private:
    std::shared_ptr<Numerical_Board> board_ref;

public:
    explicit Numerical_UI(std::shared_ptr<Numerical_Board> b = nullptr);

    void display_message(const std::string& message) override;
    void display_board_matrix(const std::vector<std::vector<int>>& matrix) const override;
    std::array<std::shared_ptr<bgf::Player<int>>, 2> setup_players() override;
    std::optional<bgf::Move<int>> get_human_move(const bgf::Player<int>& player) override;
};
