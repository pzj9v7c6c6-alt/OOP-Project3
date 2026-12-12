#pragma once

#include "BoardGame_Framework.h"
#include <array>
#include <memory>
#include <optional>
#include <string>
#include <vector>

class SUS_Board : public bgf::Board<char> {
private:
    int p1_score;
    int p2_score;
    char p1_symbol;
    char p2_symbol;
    char empty_cell;

    int total_sus_sequences() const;

public:
    SUS_Board(char first_symbol = 'S', char second_symbol = 'U');

    bool update_board(const bgf::Move<char>& move) override;
    bool is_win(const bgf::Player<char>& player) const override;
    bool is_lose(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;
    bool game_is_over(const bgf::Player<char>& player) const override;
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;

    int get_p1_score() const { return p1_score; }
    int get_p2_score() const { return p2_score; }
    char get_p1_symbol() const { return p1_symbol; }
    char get_p2_symbol() const { return p2_symbol; }
};

class SUS_UI : public bgf::ConsoleUI<char> {
public:
    SUS_UI();

    void display_message(const std::string& message) override;
    void display_board_matrix(const std::vector<std::vector<char>>& matrix) const override;
    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};