#include <iostream>
#include"BoardGame_Framework.h"
#include"XO_Game.h"
#include <algorithm>
using namespace std;

class MisereGame : public bgf::Board<char> {


private:
    static constexpr char BLANK = ' ';
    int win_length;

    int get_opponent_symbol(char symbol) const {
        return (symbol == 'X') ? 'O' : 'X';
    }
public:
    MisereGame() : bgf::Board<char>(3, 3, BLANK) {
        win_length = 3;
    }
    std::unique_ptr<bgf::Board<char>> clone() const override {
        return std::make_unique<MisereGame>(*this);
    }
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override {

        std::vector<bgf::Move<char>> valid_moves;
        for (int i = 0; i < 3; ++i) {
            for (int j = 0; j < 3; ++j) {
                if (this->get_cell(i, j) == ' ') {
                    valid_moves.emplace_back(i, j, symbol);
                }
            }
        }
        return valid_moves;
    }

    bool update_board(const bgf::Move<char>& move) override {
        int x = move.get_x();
        int y = move.get_y();
        char sym = move.get_symbol();

        if (!in_bounds(x, y) || board[x][y] != BLANK) {
            return false;
        }

        board[x][y] = sym;
        ++n_moves;
        return true;
    }

    bool is_lose(const bgf::Player<char>& player) const override {
        char sym = player.get_symbol();

        for (int i = 0; i < rows; ++i) {
            if (std::all_of(board[i].begin(), board[i].end(), [sym](char c) { return c == sym; })) {
                return true;
            }
        }
        // Check columns
        for (int j = 0; j < columns; ++j) {
            if (std::all_of(board.begin(), board.end(), [j, sym](const std::vector<char>& row) { return row[j] == sym; })) {
                return true;
            }
        }

        if (std::all_of(board.begin(), board.end(), [sym, this](const std::vector<char>& row) { return row[&row - &board[0]] == sym; })) {
            return true;
        }
        if (std::all_of(board.begin(), board.end(), [sym, this](const std::vector<char>& row) { return row[columns - 1 - (&row - &board[0])] == sym; })) {
            return true;
        }
        return false;
    }

    bool is_draw(const bgf::Player<char>& player) const override {

        return n_moves == rows * columns && !is_lose(player);
    }

    bool is_win(const bgf::Player<char>& player) const override {
        return false; // In Misère Tic-Tac-Toe, there are no winning conditions
    }

    bool undo_move(const bgf::Move<char>& move) override {
        int x = move.get_x();
        int y = move.get_y();

        if (!in_bounds(x, y) || board[x][y] == BLANK) {
            return false;
        }

        board[x][y] = BLANK;
        --n_moves;
        return true;
    }

};
class MisereMinimaxPlayer : public bgf::Player<char> {
private:
    char get_opponent_symbol() const {
        return (symbol == 'X') ? 'O' : 'X';
    }

    int minimax(bgf::Board<char>& sim_board, int depth, bool is_maximizing) const {
        if (sim_board.is_lose(*this)) {
            return depth - 10;
        }
        else if (sim_board.is_lose(bgf::Player<char>("Opponent", get_opponent_symbol(), bgf::PlayerType::HUMAN))) {
            return 10 - depth;
        }
        else if (sim_board.is_draw(*this)) {
            return 0;
        }


        if (is_maximizing) {
            int best_score = std::numeric_limits<int>::min();
            for (const auto& move : sim_board.get_valid_moves(symbol)) {
                sim_board.update_board(move);
                best_score = std::max(best_score, minimax(sim_board, depth + 1, false));
                sim_board.undo_move(move);
            }
            return best_score;
        }
        else {
            int best_score = std::numeric_limits<int>::max();
            for (const auto& move : sim_board.get_valid_moves(get_opponent_symbol())) {
                sim_board.update_board(move);
                best_score = std::min(best_score, minimax(sim_board, depth + 1, true));
                sim_board.undo_move(move);
            }
            return best_score;
        }
    }

public:
    MisereMinimaxPlayer(std::string name, char symbol)
        : bgf::Player<char>(name, symbol, bgf::PlayerType::AI) {
    }
    std::optional<bgf::Move<char>> choose_move() override {
        if (!boardPtr)
            return std::nullopt;

        auto valid_moves = boardPtr->get_valid_moves(symbol);

        if (valid_moves.empty())
            return std::nullopt;

        int best_score = std::numeric_limits<int>::min();
        std::optional<bgf::Move<char>> best_move;

        for (const auto& move : valid_moves) {
            auto sim_board = boardPtr->clone();
            sim_board->update_board(move);
            int score = minimax(*sim_board, 1, false);

            if (score > best_score) {
                best_score = score;
                best_move = move;
            }
        }

        return best_move;
    }
};

class MisereConsoleUI : public bgf::ConsoleUI<char> {
public:
    MisereConsoleUI() : bgf::ConsoleUI<char>() {}

    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override {
        std::array<std::shared_ptr<bgf::Player<char>>, 2> players;

        for (int i = 0; i < 2; ++i) {
            std::string label = (i == 0) ? "Player 1" : "Player 2";
            std::string name = prompt_player_name(label);
            bgf::PlayerType type = prompt_player_type(label);

            char symbol = (i == 0) ? 'X' : 'O';

            if (type == bgf::PlayerType::HUMAN) {
                players[i] = std::make_shared<bgf::Player<char>>(name, symbol, type);
            }
            else if (type == bgf::PlayerType::RANDOM) {
                players[i] = std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
            }
            else if (type == bgf::PlayerType::AI) {
                players[i] = std::make_shared<MisereMinimaxPlayer>(name, symbol);
            }
        }

        return players;
    }


    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override {
        int x, y;
        const  bgf::Board<char>* boardPtr = player.get_board_ptr();
        while (true) {
            std::cout << player.get_name() << " (" << player.get_symbol() << "), enter your move (row and column): ";
            if (std::cin >> x >> y) {
                if (boardPtr->in_bounds(x, y) && boardPtr->get_cell(x, y) == ' ') {
                    return bgf::Move<char>(x, y, player.get_symbol());
                }
                else {
                    std::cout << "Invalid move. Cell is either out of bounds or already occupied.\n";
                }
            }
            else {
                std::cout << "Invalid input. Please enter two integers for row and column.\n";
                std::cin.clear();
                std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            }
        }
    }
};