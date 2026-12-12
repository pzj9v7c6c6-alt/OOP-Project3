#include "Four_XO_Game.h"
#include <algorithm>
#include <cstdlib>
#include <iostream>
#include <limits>
#include <memory>
#include <optional>
#include <utility>

// ==================== FourXOBoard ====================

FourXOBoard::FourXOBoard()
    : bgf::Board<char>(4, 4, BLANK) {
    // Starting positions: 4 tokens each
    board[0][0] = 'O'; board[0][1] = 'X'; board[0][2] = 'O'; board[0][3] = 'X';
    board[3][0] = 'X'; board[3][1] = 'O'; board[3][2] = 'X'; board[3][3] = 'O';
}

bool FourXOBoard::update_board(const bgf::Move<char>& move) {
    // A move here always has an origin (we move an existing token)
    if (!move.has_origin()) return false;

    int fx = *move.get_from_x();
    int fy = *move.get_from_y();
    int x = move.get_x();
    int y = move.get_y();
    char sym = move.get_symbol();

    if (sym == BLANK) return false;
    if (!in_bounds(fx, fy) || !in_bounds(x, y)) return false;
    if (board[fx][fy] != sym) return false;       // must move your own token
    if (board[x][y] != BLANK) return false;       // destination must be empty
    if (std::abs(x - fx) + std::abs(y - fy) != 1) return false; // one step, no diagonal

    board[fx][fy] = BLANK;
    board[x][y] = sym;
    ++n_moves;
    return true;
}

bool FourXOBoard::undo_move(const bgf::Move<char>& move) {
    if (!move.has_origin()) return false;

    int fx = *move.get_from_x();
    int fy = *move.get_from_y();
    int x = move.get_x();
    int y = move.get_y();
    char sym = move.get_symbol();

    if (!in_bounds(fx, fy) || !in_bounds(x, y)) return false;
    if (board[x][y] != sym || board[fx][fy] != BLANK) return false;

    board[x][y] = BLANK;
    board[fx][fy] = sym;
    --n_moves;
    return true;
}

bool FourXOBoard::is_win(const bgf::Player<char>& player) const {
    char s = player.get_symbol();

    for (int i = 0; i < 4; ++i) {
        for (int j = 0; j < 4; ++j) {
            // horizontal
            if (j <= 1 && board[i][j] == s && board[i][j + 1] == s && board[i][j + 2] == s)
                return true;
            // vertical
            if (i <= 1 && board[i][j] == s && board[i + 1][j] == s && board[i + 2][j] == s)
                return true;
            // diagonal (down-right)
            if (i <= 1 && j <= 1 && board[i][j] == s && board[i + 1][j + 1] == s && board[i + 2][j + 2] == s)
                return true;
            // anti-diagonal (down-left)
            if (i <= 1 && j >= 2 && board[i][j] == s && board[i + 1][j - 1] == s && board[i + 2][j - 2] == s)
                return true;
        }
    }
    return false;
}

// The rules define no draw. We only declare one when the next player is
// completely blocked, otherwise the engine would wait forever for a move.
bool FourXOBoard::is_draw(const bgf::Player<char>& player) const {
    char opp = (player.get_symbol() == 'X') ? 'O' : 'X';
    return !is_win(player) && get_valid_moves(opp).empty();
}

std::unique_ptr<bgf::Board<char>> FourXOBoard::clone() const {
    return std::make_unique<FourXOBoard>(*this);
}

std::vector<bgf::Move<char>> FourXOBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;
    const int dx[4] = { -1, 1, 0, 0 };
    const int dy[4] = { 0, 0, -1, 1 };

    for (int i = 0; i < rows; ++i) {
        for (int j = 0; j < columns; ++j) {
            if (board[i][j] != symbol) continue;
            for (int d = 0; d < 4; ++d) {
                int nx = i + dx[d];
                int ny = j + dy[d];
                if (in_bounds(nx, ny) && board[nx][ny] == BLANK) {
                    moves.emplace_back(nx, ny, symbol, i, j);
                }
            }
        }
    }
    return moves;
}

// ==================== FourXOMinimaxPlayer ====================

FourXOMinimaxPlayer::FourXOMinimaxPlayer(std::string name, char symbol)
    : bgf::Player<char>(std::move(name), symbol, bgf::PlayerType::AI) {
}

char FourXOMinimaxPlayer::opponent_symbol() const {
    return (this->symbol == 'X') ? 'O' : 'X';
}

int FourXOMinimaxPlayer::minimax(bgf::Board<char>& sim_board, int depth, bool is_maximizing) const {
    bgf::Player<char> self_probe(this->name, this->symbol, bgf::PlayerType::AI);
    bgf::Player<char> opp_probe("Opponent", opponent_symbol(), bgf::PlayerType::HUMAN);

    if (sim_board.is_win(self_probe)) return 10 - depth;
    if (sim_board.is_win(opp_probe)) return depth - 10;
    if (depth >= MAX_DEPTH) return 0;

    char mover = is_maximizing ? this->symbol : opponent_symbol();
    std::vector<bgf::Move<char>> moves = sim_board.get_valid_moves(mover);
    if (moves.empty()) return 0;

    int best_score = is_maximizing ? std::numeric_limits<int>::min()
                                   : std::numeric_limits<int>::max();
    for (const auto& move : moves) {
        sim_board.update_board(move);
        int score = minimax(sim_board, depth + 1, !is_maximizing);
        sim_board.undo_move(move);

        best_score = is_maximizing ? std::max(best_score, score)
                                   : std::min(best_score, score);
    }
    return best_score;
}

std::optional<bgf::Move<char>> FourXOMinimaxPlayer::choose_move() {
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
        int score = minimax(*sim_board, 1, false);
        sim_board->undo_move(move);

        if (score > best_score) {
            best_score = score;
            best_move = move;
        }
    }

    return best_move;
}

// ==================== FourXOConsoleUI ====================

FourXOConsoleUI::FourXOConsoleUI()
    : bgf::ConsoleUI<char>(3) {
}

std::array<std::shared_ptr<bgf::Player<char>>, 2> FourXOConsoleUI::setup_players() {
    auto create_player = [this](const std::string& label, char symbol) -> std::shared_ptr<bgf::Player<char>> {
        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);

        switch (type) {
        case bgf::PlayerType::RANDOM:
            return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
        case bgf::PlayerType::AI:
            return std::make_shared<FourXOMinimaxPlayer>(name, symbol);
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

std::optional<bgf::Move<char>> FourXOConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int fx, fy, tx, ty;
    std::cout << "\n" << player.get_name() << " (" << player.get_symbol()
        << "), enter from_x from_y to_x to_y (0 to 3): ";

    auto bad = [](int v) { return v < 0 || v > 3; };

    while (!(std::cin >> fx >> fy >> tx >> ty) || bad(fx) || bad(fy) || bad(tx) || bad(ty)) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid input. Please enter four numbers between 0 and 3: ";
    }

    return bgf::Move<char>(tx, ty, player.get_symbol(), fx, fy);
}
