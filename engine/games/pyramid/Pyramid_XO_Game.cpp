#include "Pyramid_XO_Game.h"
#include <algorithm>
#include <iostream>
#include <limits>
#include <memory>
#include <optional>
#include <utility>

// ==================== PyramidXOBoard ====================

PyramidXOBoard::PyramidXOBoard()
    : bgf::Board<char>(3, 5, INVALID) {
    // Start with everything invalid, then open up the pyramid cells
    board[0][2] = BLANK;                                   // top
    for (int j = 1; j <= 3; ++j) board[1][j] = BLANK;      // middle
    for (int j = 0; j <= 4; ++j) board[2][j] = BLANK;      // base
}

bool PyramidXOBoard::update_board(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();

    // Invalid ('#') cells are rejected automatically since they are not BLANK
    if (!in_bounds(x, y) || board[x][y] != BLANK) {
        return false;
    }

    board[x][y] = move.get_symbol();
    ++n_moves;
    return true;
}

bool PyramidXOBoard::undo_move(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();

    if (!in_bounds(x, y) || board[x][y] == BLANK || board[x][y] == INVALID) {
        return false;
    }

    board[x][y] = BLANK;
    --n_moves;
    return true;
}

bool PyramidXOBoard::is_win(const bgf::Player<char>& player) const {
    char s = player.get_symbol();

    // All possible lines of 3 in the pyramid (row, col) x 3
    static const int LINES[7][3][2] = {
        { {1, 1}, {1, 2}, {1, 3} },   // middle row
        { {2, 0}, {2, 1}, {2, 2} },   // base, left
        { {2, 1}, {2, 2}, {2, 3} },   // base, middle
        { {2, 2}, {2, 3}, {2, 4} },   // base, right
        { {0, 2}, {1, 2}, {2, 2} },   // vertical
        { {0, 2}, {1, 1}, {2, 0} },   // diagonal left
        { {0, 2}, {1, 3}, {2, 4} }    // diagonal right
    };

    for (const auto& line : LINES) {
        if (board[line[0][0]][line[0][1]] == s &&
            board[line[1][0]][line[1][1]] == s &&
            board[line[2][0]][line[2][1]] == s) {
            return true;
        }
    }
    return false;
}

bool PyramidXOBoard::is_draw(const bgf::Player<char>& player) const {
    return n_moves == TOTAL_CELLS && !is_win(player);
}

std::unique_ptr<bgf::Board<char>> PyramidXOBoard::clone() const {
    return std::make_unique<PyramidXOBoard>(*this);
}

std::vector<bgf::Move<char>> PyramidXOBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;
    moves.reserve(TOTAL_CELLS - n_moves);

    for (int i = 0; i < rows; ++i) {
        for (int j = 0; j < columns; ++j) {
            if (board[i][j] == BLANK) {
                moves.emplace_back(i, j, symbol);
            }
        }
    }
    return moves;
}

// ==================== PyramidXOMinimaxPlayer ====================

PyramidXOMinimaxPlayer::PyramidXOMinimaxPlayer(std::string name, char symbol)
    : bgf::Player<char>(std::move(name), symbol, bgf::PlayerType::AI) {
}

char PyramidXOMinimaxPlayer::opponent_symbol() const {
    return (this->symbol == 'X') ? 'O' : 'X';
}

int PyramidXOMinimaxPlayer::minimax(bgf::Board<char>& sim_board, int depth, bool is_maximizing) const {
    bgf::Player<char> self_probe(this->name, this->symbol, bgf::PlayerType::AI);
    bgf::Player<char> opp_probe("Opponent", opponent_symbol(), bgf::PlayerType::HUMAN);

    if (sim_board.is_win(self_probe)) return 10 - depth;
    if (sim_board.is_win(opp_probe)) return depth - 10;
    if (sim_board.is_draw(self_probe)) return 0;

    if (is_maximizing) {
        int best_score = std::numeric_limits<int>::min();
        for (const auto& move : sim_board.get_valid_moves(this->symbol)) {
            sim_board.update_board(move);
            best_score = std::max(best_score, minimax(sim_board, depth + 1, false));
            sim_board.undo_move(move);
        }
        return best_score;
    }
    else {
        int best_score = std::numeric_limits<int>::max();
        for (const auto& move : sim_board.get_valid_moves(opponent_symbol())) {
            sim_board.update_board(move);
            best_score = std::min(best_score, minimax(sim_board, depth + 1, true));
            sim_board.undo_move(move);
        }
        return best_score;
    }
}

std::optional<bgf::Move<char>> PyramidXOMinimaxPlayer::choose_move() {
    const bgf::Board<char>* board = this->get_board_ptr();
    if (!board) return std::nullopt;

    std::unique_ptr<bgf::Board<char>> sim_board = board->clone();
    if (!sim_board) return std::nullopt;

    std::vector<bgf::Move<char>> candidates = sim_board->get_valid_moves(this->symbol);
    if (candidates.empty()) return std::nullopt;

    int best_score = std::numeric_limits<int>::min();
    std::optional<bgf::Move<char>> best_move = std::nullopt;

    for (const auto& move : candidates) {
        sim_board->update_board(move);
        int score = minimax(*sim_board, 0, false);
        sim_board->undo_move(move);

        if (score > best_score) {
            best_score = score;
            best_move = move;
        }
    }

    return best_move;
}

// ==================== PyramidXOConsoleUI ====================

PyramidXOConsoleUI::PyramidXOConsoleUI()
    : bgf::ConsoleUI<char>(3) {
}

std::array<std::shared_ptr<bgf::Player<char>>, 2> PyramidXOConsoleUI::setup_players() {
    auto create_player = [this](const std::string& label, char symbol) -> std::shared_ptr<bgf::Player<char>> {
        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);

        switch (type) {
        case bgf::PlayerType::RANDOM:
            return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
        case bgf::PlayerType::AI:
            return std::make_shared<PyramidXOMinimaxPlayer>(name, symbol);
        case bgf::PlayerType::HUMAN:
        default:
            return std::make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN);
        }
        };

    return {
        create_player("Player X", 'X'),
        create_player("Player O", 'O')
    };
}

std::optional<bgf::Move<char>> PyramidXOConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int x, y;
    std::cout << "\n" << player.get_name() << " (" << player.get_symbol()
        << "), enter row (0 to 2) and column (0 to 4): ";

    while (!(std::cin >> x >> y) || x < 0 || x > 2 || y < 0 || y > 4) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid input. Row must be 0-2 and column 0-4: ";
    }

    return bgf::Move<char>(x, y, player.get_symbol());
}
