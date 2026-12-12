#include "Numerical_Game.h"
#include <cctype>
#include <chrono>
#include <iostream>
#include <random>

Numerical_Board::Numerical_Board() : bgf::Board<int>(3, 3) {
    for (int i = 0; i < rows; i++) {
        for (int j = 0; j < columns; j++) {
            board[i][j] = EMPTY_VALUE;
        }
    }
    n_moves = 0;
}

bool Numerical_Board::is_odd_player(char symbol) const {
    char s = static_cast<char>(std::toupper(static_cast<unsigned char>(symbol)));
    return (s == '1' || s == 'O' || s == 'A');
}

bool Numerical_Board::is_even_player(char symbol) const {
    char s = static_cast<char>(std::toupper(static_cast<unsigned char>(symbol)));
    return (s == '2' || s == 'E' || s == 'B');
}

bool Numerical_Board::has_winning_line() const {
    for (int r = 0; r < 3; r++) {
        if (board[r][0] != EMPTY_VALUE &&
            board[r][1] != EMPTY_VALUE &&
            board[r][2] != EMPTY_VALUE &&
            (board[r][0] + board[r][1] + board[r][2] == 15)) {
            return true;
        }
    }

    for (int c = 0; c < 3; c++) {
        if (board[0][c] != EMPTY_VALUE &&
            board[1][c] != EMPTY_VALUE &&
            board[2][c] != EMPTY_VALUE &&
            (board[0][c] + board[1][c] + board[2][c] == 15)) {
            return true;
        }
    }

    if (board[0][0] != EMPTY_VALUE &&
        board[1][1] != EMPTY_VALUE &&
        board[2][2] != EMPTY_VALUE &&
        (board[0][0] + board[1][1] + board[2][2] == 15)) {
        return true;
    }

    if (board[0][2] != EMPTY_VALUE &&
        board[1][1] != EMPTY_VALUE &&
        board[2][0] != EMPTY_VALUE &&
        (board[0][2] + board[1][1] + board[2][0] == 15)) {
        return true;
    }

    return false;
}

bool Numerical_Board::update_board(const bgf::Move<int>& move) {
    int r = move.get_x();
    int c = move.get_y();
    int val = move.get_symbol();

    if (r < 0 || r >= rows || c < 0 || c >= columns) return false;
    if (board[r][c] != EMPTY_VALUE) return false;
    if (val < 1 || val > 9) return false;
    if (used_numbers.count(val) > 0) return false;

    board[r][c] = val;
    used_numbers.insert(val);
    n_moves++;
    return true;
}

bool Numerical_Board::is_win(const bgf::Player<int>& player) const {
    (void)player;
    return has_winning_line();
}

bool Numerical_Board::is_lose(const bgf::Player<int>& player) const {
    (void)player;
    return false;
}

bool Numerical_Board::is_draw(const bgf::Player<int>& player) const {
    (void)player;
    return !has_winning_line() && (n_moves >= rows * columns);
}

bool Numerical_Board::game_is_over(const bgf::Player<int>& player) const {
    return is_win(player) || is_lose(player) || is_draw(player);
}

std::vector<bgf::Move<int>> Numerical_Board::get_valid_moves(int symbol) const {
    std::vector<bgf::Move<int>> moves;
    for (int r = 0; r < rows; r++) {
        for (int c = 0; c < columns; c++) {
            if (board[r][c] == EMPTY_VALUE) {
                moves.emplace_back(r, c, symbol);
            }
        }
    }
    return moves;
}

std::vector<bgf::Move<int>> Numerical_Board::get_valid_moves_for_role(char role_symbol) const {
    std::vector<bgf::Move<int>> moves;
    auto rem = get_remaining_numbers(role_symbol);

    for (int r = 0; r < rows; r++) {
        for (int c = 0; c < columns; c++) {
            if (board[r][c] == EMPTY_VALUE) {
                for (int num : rem) {
                    moves.emplace_back(r, c, num);
                }
            }
        }
    }
    return moves;
}

std::vector<int> Numerical_Board::get_remaining_numbers(char role_symbol) const {
    std::vector<int> rem;
    bool odd = is_odd_player(role_symbol);
    bool even = is_even_player(role_symbol);

    for (int num = 1; num <= 9; num++) {
        if (used_numbers.count(num) > 0) continue;
        if (odd && (num % 2 == 1)) rem.push_back(num);
        if (even && (num % 2 == 0)) rem.push_back(num);
    }
    return rem;
}

Numerical_UI::Numerical_UI(std::shared_ptr<Numerical_Board> b)
    : bgf::ConsoleUI<int>(3), board_ref(std::move(b)) {}

void Numerical_UI::display_message(const std::string& message) {
    std::cout << message << "\n";
}

void Numerical_UI::display_board_matrix(const std::vector<std::vector<int>>& matrix) const {
    std::cout << "\n";
    for (size_t i = 0; i < matrix.size(); i++) {
        for (size_t j = 0; j < matrix[i].size(); j++) {
            if (matrix[i][j] == 0) {
                std::cout << " . ";
            } else {
                std::cout << " " << matrix[i][j] << " ";
            }
            if (j + 1 < matrix[i].size()) std::cout << "|";
        }
        std::cout << "\n";
        if (i + 1 < matrix.size()) {
            for (size_t j = 0; j < matrix[i].size(); j++) {
                std::cout << "---";
                if (j + 1 < matrix[i].size()) std::cout << "+";
            }
            std::cout << "\n";
        }
    }
    std::cout << "\n";
}

std::array<std::shared_ptr<bgf::Player<int>>, 2> Numerical_UI::setup_players() {
    int mode = 1;
    std::cout << "Select Numerical Tic-Tac-Toe mode:\n";
    std::cout << "1. Human vs Bot\n";
    std::cout << "2. Human vs Human\n";
    std::cout << "3. Bot vs Bot\n";
    std::cout << "Choice (1-3): ";

    if (!(std::cin >> mode) || mode < 1 || mode > 3) {
        std::cin.clear();
        std::cin.ignore(10000, '\n');
        mode = 1;
    }

    if (mode == 2) {
        std::string name1 = prompt_player_name("Player 1 (Odd: 1,3,5,7,9)");
        std::string name2 = prompt_player_name("Player 2 (Even: 2,4,6,8)");
        auto p1 = std::make_shared<bgf::Player<int>>(name1, '1', bgf::PlayerType::HUMAN);
        auto p2 = std::make_shared<bgf::Player<int>>(name2, '2', bgf::PlayerType::HUMAN);
        return {p1, p2};
    }

    if (mode == 3) {
        auto p1 = std::make_shared<bgf::Player<int>>("Bot 1 (Odd)", '1', bgf::PlayerType::HUMAN);
        auto p2 = std::make_shared<bgf::Player<int>>("Bot 2 (Even)", '2', bgf::PlayerType::HUMAN);
        return {p1, p2};
    }

    std::string name1 = prompt_player_name("Player 1 (Odd: 1,3,5,7,9)");
    auto p1 = std::make_shared<bgf::Player<int>>(name1, '1', bgf::PlayerType::HUMAN);
    auto p2 = std::make_shared<bgf::Player<int>>("Bot (Even: 2,4,6,8)", '2', bgf::PlayerType::HUMAN);
    return {p1, p2};
}

std::optional<bgf::Move<int>> Numerical_UI::get_human_move(const bgf::Player<int>& player) {
    char role = static_cast<char>(player.get_symbol());
    bool is_odd = (role == '1' || role == 'O' || role == 'A');
    bool is_bot = (player.get_name().rfind("Bot", 0) == 0);

    if (is_bot && board_ref) {
        static std::mt19937 rng(static_cast<unsigned int>(
            std::chrono::steady_clock::now().time_since_epoch().count()));
        auto valid = board_ref->get_valid_moves_for_role(role);
        if (!valid.empty()) {
            std::uniform_int_distribution<size_t> dist(0, valid.size() - 1);
            auto chosen = valid[dist(rng)];
            std::cout << player.get_name() << " plays (" << chosen.get_x()
                      << ", " << chosen.get_y() << ") = " << chosen.get_symbol() << "\n";
            return chosen;
        }
        return std::nullopt;
    }

    int r = -1, c = -1, num = -1;
    std::cout << player.get_name() << " (" << (is_odd ? "Odd: 1,3,5,7,9" : "Even: 2,4,6,8")
              << "), enter row (0..2), col (0..2), and number: ";

    if (!(std::cin >> r >> c >> num)) {
        std::cin.clear();
        std::cin.ignore(10000, '\n');
        return std::nullopt;
    }

    if (is_odd && (num % 2 == 0)) {
        std::cout << "Invalid: Odd player must choose an odd number!\n";
        return std::nullopt;
    }
    if (!is_odd && (num % 2 != 0)) {
        std::cout << "Invalid: Even player must choose an even number!\n";
        return std::nullopt;
    }

    return bgf::Move<int>(r, c, num);
}
