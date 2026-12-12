#include "SUS_Game.h"
#include <cctype>
#include <iostream>

SUS_Board::SUS_Board(char first_symbol, char second_symbol)
    : bgf::Board<char>(3, 3),
      p1_score(0),
      p2_score(0),
      p1_symbol(static_cast<char>(std::toupper(static_cast<unsigned char>(first_symbol)))),
      p2_symbol(static_cast<char>(std::toupper(static_cast<unsigned char>(second_symbol)))),
      empty_cell(' ') {
    for (int i = 0; i < rows; i++) {
        for (int j = 0; j < columns; j++) {
            board[i][j] = empty_cell;
        }
    }
    n_moves = 0;
}

int SUS_Board::total_sus_sequences() const {
    const int dr[4] = {0, 1, 1, 1};
    const int dc[4] = {1, 0, 1, -1};
    int total = 0;

    for (int r = 0; r < rows; r++) {
        for (int c = 0; c < columns; c++) {
            for (int d = 0; d < 4; d++) {
                int r1 = r + dr[d];
                int c1 = c + dc[d];
                int r2 = r + 2 * dr[d];
                int c2 = c + 2 * dc[d];

                if (r2 >= 0 && r2 < rows && c2 >= 0 && c2 < columns) {
                    if (board[r][c] == 'S' && board[r1][c1] == 'U' && board[r2][c2] == 'S') {
                        total++;
                    }
                }
            }
        }
    }
    return total;
}

bool SUS_Board::update_board(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    char sym = static_cast<char>(std::toupper(static_cast<unsigned char>(move.get_symbol())));

    if (x < 0 || x >= rows || y < 0 || y >= columns) return false;
    if (board[x][y] != empty_cell) return false;
    if (sym != p1_symbol && sym != p2_symbol) return false;

    int before_count = total_sus_sequences();
    board[x][y] = sym;
    n_moves++;
    int after_count = total_sus_sequences();

    int gained = after_count - before_count;
    if (gained > 0) {
        if (sym == p1_symbol) {
            p1_score += gained;
        } else {
            p2_score += gained;
        }
    }

    return true;
}

bool SUS_Board::is_win(const bgf::Player<char>& player) const {
    if (n_moves < rows * columns) return false;

    char sym = static_cast<char>(std::toupper(static_cast<unsigned char>(player.get_symbol())));
    if (sym == p1_symbol) return p1_score > p2_score;
    if (sym == p2_symbol) return p2_score > p1_score;
    return false;
}

bool SUS_Board::is_lose(const bgf::Player<char>& player) const {
    if (n_moves < rows * columns) return false;

    char sym = static_cast<char>(std::toupper(static_cast<unsigned char>(player.get_symbol())));
    if (sym == p1_symbol) return p1_score < p2_score;
    if (sym == p2_symbol) return p2_score < p1_score;
    return false;
}

bool SUS_Board::is_draw(const bgf::Player<char>& player) const {
    (void)player;
    return (n_moves >= rows * columns) && (p1_score == p2_score);
}

bool SUS_Board::game_is_over(const bgf::Player<char>& player) const {
    return is_win(player) || is_lose(player) || is_draw(player);
}

std::vector<bgf::Move<char>> SUS_Board::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> valid;
    char sym = static_cast<char>(std::toupper(static_cast<unsigned char>(symbol)));

    for (int i = 0; i < rows; i++) {
        for (int j = 0; j < columns; j++) {
            if (board[i][j] == empty_cell) {
                valid.emplace_back(i, j, sym);
            }
        }
    }
    return valid;
}

SUS_UI::SUS_UI() : bgf::ConsoleUI<char>(3) {}

void SUS_UI::display_message(const std::string& message) {
    std::cout << message << "\n";
}

void SUS_UI::display_board_matrix(const std::vector<std::vector<char>>& matrix) const {
    std::cout << "\n";
    for (size_t i = 0; i < matrix.size(); i++) {
        for (size_t j = 0; j < matrix[i].size(); j++) {
            std::cout << " " << matrix[i][j] << " ";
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

std::array<std::shared_ptr<bgf::Player<char>>, 2> SUS_UI::setup_players() {
    int mode = 1;
    std::cout << "Select game mode:\n";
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
        std::string name1 = prompt_player_name("Player 1 (S)");
        std::string name2 = prompt_player_name("Player 2 (U)");
        auto p1 = std::make_shared<bgf::Player<char>>(name1, 'S', bgf::PlayerType::HUMAN);
        auto p2 = std::make_shared<bgf::Player<char>>(name2, 'U', bgf::PlayerType::HUMAN);
        return {p1, p2};
    }

    if (mode == 3) {
        auto p1 = std::make_shared<bgf::RandomPlayer<char>>("Bot 1 (S)", 'S');
        auto p2 = std::make_shared<bgf::RandomPlayer<char>>("Bot 2 (U)", 'U');
        return {p1, p2};
    }

    std::string name1 = prompt_player_name("Player 1 (S)");
    auto p1 = std::make_shared<bgf::Player<char>>(name1, 'S', bgf::PlayerType::HUMAN);
    auto p2 = std::make_shared<bgf::RandomPlayer<char>>("Bot (U)", 'U');
    return {p1, p2};
}

std::optional<bgf::Move<char>> SUS_UI::get_human_move(const bgf::Player<char>& player) {
    int r = -1, c = -1;

    std::cout << player.get_name() << " [" << player.get_symbol()
              << "], enter row and col (0..2): ";
    if (!(std::cin >> r >> c)) {
        std::cin.clear();
        std::cin.ignore(10000, '\n');
        return std::nullopt;
    }

    return bgf::Move<char>(r, c, player.get_symbol());
}