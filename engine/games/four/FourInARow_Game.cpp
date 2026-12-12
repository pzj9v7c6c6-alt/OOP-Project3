#include "FourInARow_Game.h"
#include <cctype>
#include <iostream>

FourInARow_Board::FourInARow_Board() : bgf::Board<char>(6, 7), empty_cell(' ') {
    for (int i = 0; i < rows; i++) {
        for (int j = 0; j < columns; j++) {
            board[i][j] = empty_cell;
        }
    }
    n_moves = 0;
}

bool FourInARow_Board::has_four_in_a_row(char symbol) const {
    const int dr[4] = {0, 1, 1, 1};
    const int dc[4] = {1, 0, 1, -1};

    for (int r = 0; r < rows; r++) {
        for (int c = 0; c < columns; c++) {
            if (board[r][c] != symbol) continue;

            for (int d = 0; d < 4; d++) {
                int r3 = r + 3 * dr[d];
                int c3 = c + 3 * dc[d];
                if (r3 < 0 || r3 >= rows || c3 < 0 || c3 >= columns) continue;

                if (board[r + dr[d]][c + dc[d]] == symbol &&
                    board[r + 2 * dr[d]][c + 2 * dc[d]] == symbol &&
                    board[r3][c3] == symbol) {
                    return true;
                }
            }
        }
    }
    return false;
}

bool FourInARow_Board::update_board(const bgf::Move<char>& move) {
    int col = move.get_y();
    char sym = static_cast<char>(std::toupper(static_cast<unsigned char>(move.get_symbol())));

    if (col < 0 || col >= columns) return false;
    if (sym != 'X' && sym != 'O') return false;

    for (int r = rows - 1; r >= 0; r--) {
        if (board[r][col] == empty_cell) {
            board[r][col] = sym;
            n_moves++;
            return true;
        }
    }

    return false; // column is full
}

bool FourInARow_Board::is_win(const bgf::Player<char>& player) const {
    char sym = static_cast<char>(std::toupper(static_cast<unsigned char>(player.get_symbol())));
    return has_four_in_a_row(sym);
}

bool FourInARow_Board::is_lose(const bgf::Player<char>& player) const {
    char sym = static_cast<char>(std::toupper(static_cast<unsigned char>(player.get_symbol())));
    char opp = (sym == 'X') ? 'O' : 'X';
    return has_four_in_a_row(opp);
}

bool FourInARow_Board::is_draw(const bgf::Player<char>& player) const {
    (void)player;
    return (n_moves >= rows * columns) && !has_four_in_a_row('X') && !has_four_in_a_row('O');
}

bool FourInARow_Board::game_is_over(const bgf::Player<char>& player) const {
    return is_win(player) || is_lose(player) || is_draw(player);
}

std::vector<bgf::Move<char>> FourInARow_Board::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> valid;
    char sym = static_cast<char>(std::toupper(static_cast<unsigned char>(symbol)));

    for (int c = 0; c < columns; c++) {
        for (int r = rows - 1; r >= 0; r--) {
            if (board[r][c] == empty_cell) {
                valid.emplace_back(r, c, sym);
                break;
            }
        }
    }
    return valid;
}

FourInARow_UI::FourInARow_UI() : bgf::ConsoleUI<char>(7) {}

void FourInARow_UI::display_message(const std::string& message) {
    std::cout << message << "\n";
}

void FourInARow_UI::display_board_matrix(const std::vector<std::vector<char>>& matrix) const {
    std::cout << "\n  0   1   2   3   4   5   6\n";
    for (size_t i = 0; i < matrix.size(); i++) {
        std::cout << "|";
        for (size_t j = 0; j < matrix[i].size(); j++) {
            std::cout << " " << matrix[i][j] << " |";
        }
        std::cout << "\n+---+---+---+---+---+---+---+\n";
    }
    std::cout << "\n";
}

std::array<std::shared_ptr<bgf::Player<char>>, 2> FourInARow_UI::setup_players() {
    int mode = 1;
    std::cout << "Select Four-in-a-row mode:\n";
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
        std::string name1 = prompt_player_name("Player 1 (X)");
        std::string name2 = prompt_player_name("Player 2 (O)");
        auto p1 = std::make_shared<bgf::Player<char>>(name1, 'X', bgf::PlayerType::HUMAN);
        auto p2 = std::make_shared<bgf::Player<char>>(name2, 'O', bgf::PlayerType::HUMAN);
        return {p1, p2};
    }

    if (mode == 3) {
        auto p1 = std::make_shared<bgf::RandomPlayer<char>>("Bot 1 (X)", 'X');
        auto p2 = std::make_shared<bgf::RandomPlayer<char>>("Bot 2 (O)", 'O');
        return {p1, p2};
    }

    std::string name1 = prompt_player_name("Player 1 (X)");
    auto p1 = std::make_shared<bgf::Player<char>>(name1, 'X', bgf::PlayerType::HUMAN);
    auto p2 = std::make_shared<bgf::RandomPlayer<char>>("Bot (O)", 'O');
    return {p1, p2};
}

std::optional<bgf::Move<char>> FourInARow_UI::get_human_move(const bgf::Player<char>& player) {
    int col = -1;
    std::cout << player.get_name() << " [" << player.get_symbol()
              << "], choose column (0..6): ";

    if (!(std::cin >> col)) {
        std::cin.clear();
        std::cin.ignore(10000, '\n');
        return std::nullopt;
    }

    return bgf::Move<char>(0, col, player.get_symbol());
}
