#pragma once
#include <iostream>
#include "../../BoardGame_Framework.h"
//#include"XO_Game.h"
#include <algorithm>
#include <chrono>
#include<stack>
#include<deque>
#include<queue>
using namespace std;

class InfinityGame : public bgf::Board<char> {
private:
    deque<pair<int, int>> MovesPlayerOne;
    deque<pair<int, int>> MovesPlayerTwo;
    stack<pair<int, int>> HistoryOne;
    stack<pair<int, int>> HistoryTwo;
    static constexpr char BLANK = ' ';
    int win_length;
    int get_opponent_symbol(char symbol) const {
        return (symbol == 'X') ? 'O' : 'X';
    }


public:
    InfinityGame() : bgf::Board<char>(3, 3, BLANK) {
        win_length = 3;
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

        auto current_player = (sym == 'X') ? 1 : 2;
        if (current_player == 1) {
            MovesPlayerOne.push_back({ x, y });
        }
        else {
            MovesPlayerTwo.push_back({ x, y });
        }

        if (MovesPlayerOne.size() > 3) {
            board[MovesPlayerOne.front().first][MovesPlayerOne.front().second] = BLANK;
            HistoryOne.push({ MovesPlayerOne.front().first, MovesPlayerOne.front().second });
            MovesPlayerOne.pop_front();
        }
        if (MovesPlayerTwo.size() > 3) {
            board[MovesPlayerTwo.front().first][MovesPlayerTwo.front().second] = BLANK;
            HistoryTwo.push({ MovesPlayerTwo.front().first, MovesPlayerTwo.front().second });
            MovesPlayerTwo.pop_front();
        }
        return true;
    }

    bool undo_move(const bgf::Move<char>& move) override {
        int x = move.get_x();
        int y = move.get_y();

        if (!in_bounds(x, y) || board[x][y] == BLANK) {
            return false;
        }

        board[x][y] = BLANK;
        --n_moves;

        auto current_player = (move.get_symbol() == 'X') ? 1 : 2;
        if (current_player == 1 && !MovesPlayerOne.empty()) {
            MovesPlayerOne.pop_back();
            if (HistoryOne.empty()) return true;
            board[HistoryOne.top().first][HistoryOne.top().second] = 'X';
            MovesPlayerOne.push_front(HistoryOne.top());
            HistoryOne.pop();
        }
        if (current_player == 2 && !MovesPlayerTwo.empty()) {
            MovesPlayerTwo.pop_back();
            if (HistoryTwo.empty()) return true;
            board[HistoryTwo.top().first][HistoryTwo.top().second] = 'O';
            MovesPlayerTwo.push_front(HistoryTwo.top());
            HistoryTwo.pop();
        }

        return true;
    }

    bool is_win(const bgf::Player<char>& player) const override {
        char s = player.get_symbol();

        for (int i = 0; i < rows; ++i) {
            int count = 0;
            for (int j = 0; j < columns; ++j) {
                if (board[i][j] == s) {
                    count++;
                    if (count == win_length) return true;
                }
                else {
                    count = 0;
                }
            }
        }

        for (int j = 0; j < columns; ++j) {
            int count = 0;
            for (int i = 0; i < rows; ++i) {
                if (board[i][j] == s) {
                    count++;
                    if (count == win_length) return true;
                }
                else {
                    count = 0;
                }
            }
        }

        for (int i = 0; i <= rows - win_length; ++i) {
            for (int j = 0; j <= columns - win_length; ++j) {
                int count1 = 0, count2 = 0;
                for (int k = 0; k < win_length; ++k) {
                    if (board[i + k][j + k] == s) count1++;
                    if (board[i + k][j + win_length - 1 - k] == s) count2++;
                }
                if (count1 == win_length || count2 == win_length) return true;
            }
        }

        return false;
    }

    bool is_draw(const bgf::Player<char>& player) const override {
        return false;
    }

    std::unique_ptr<bgf::Board<char>> clone() const override {
        return std::make_unique<InfinityGame>(*this);
    }

    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override {
        std::vector<bgf::Move<char>> valid_moves;
        for (int i = 0; i < rows; ++i) {
            for (int j = 0; j < columns; ++j) {
                if (board[i][j] == BLANK) {
                    valid_moves.emplace_back(i, j, symbol);
                }
            }
        }
        return valid_moves;
    }
};


class InfinityRandomPlayer : public bgf::Player<char> {
public:
    InfinityRandomPlayer(std::string name, char symbol)
        : bgf::Player<char>(std::move(name), symbol, bgf::PlayerType::RANDOM) {
    }

    std::optional<bgf::Move<char>> choose_move() override {
        if (!boardPtr) return std::nullopt;

        auto valid_moves = boardPtr->get_valid_moves(symbol);
        if (valid_moves.empty()) return std::nullopt;

        int random_index = rand() % valid_moves.size();
        return valid_moves[random_index];
    }
};

class InfinityMinimaxPlayer : public bgf::Player<char> {
private:
    // The board never fills up (marks vanish), so the search tree is deep and
    // wide. A fixed depth plus a hard time budget keeps every move instant,
    // which is what stops the window from freezing while it thinks.
    static constexpr int kMaxDepth = 6;
    static constexpr int kTimeBudgetMs = 40;

    char get_opponent_symbol() const {
        return (symbol == 'X') ? 'O' : 'X';
    }

    std::chrono::steady_clock::time_point deadline_;

    bool time_is_up() const {
        return std::chrono::steady_clock::now() >= deadline_;
    }

    // Scores the 8 lines of a 3x3 board without allocating anything.
    int evaluate_board(bgf::Board<char>& board) const {
        static const int lines[8][3][2] = {
            {{0,0},{0,1},{0,2}}, {{1,0},{1,1},{1,2}}, {{2,0},{2,1},{2,2}},
            {{0,0},{1,0},{2,0}}, {{0,1},{1,1},{2,1}}, {{0,2},{1,2},{2,2}},
            {{0,0},{1,1},{2,2}}, {{0,2},{1,1},{2,0}}
        };

        const char me = this->symbol;
        const char foe = get_opponent_symbol();
        int score = 0;

        for (const auto& line : lines) {
            int mine = 0, theirs = 0, empty = 0;
            for (int k = 0; k < 3; ++k) {
                char cell = board.get_cell(line[k][0], line[k][1]);
                if (cell == me)          ++mine;
                else if (cell == foe)    ++theirs;
                else                     ++empty;
            }
            if (mine == 2 && empty == 1)   score += 5;
            if (theirs == 2 && empty == 1) score -= 5;
            if (mine == 3)                 score += 100;
            if (theirs == 3)               score -= 100;
        }

        if (board.get_cell(1, 1) == me)   score += 2;
        if (board.get_cell(1, 1) == foe)  score -= 2;
        return score;
    }

    int minimax(bgf::Board<char>& sim_board, int depth, int alpha, int beta, bool is_maximizing) {
        bgf::Player<char> self_probe(this->name, this->symbol, bgf::PlayerType::AI);
        bgf::Player<char> opp_probe("Opponent", get_opponent_symbol(), bgf::PlayerType::HUMAN);

        if (sim_board.is_win(self_probe))  return 1000 - depth;
        if (sim_board.is_win(opp_probe))   return depth - 1000;
        if (depth >= kMaxDepth || time_is_up()) return evaluate_board(sim_board);

        if (is_maximizing) {
            int best = std::numeric_limits<int>::min();
            for (const auto& move : sim_board.get_valid_moves(this->symbol)) {
                sim_board.update_board(move);
                best = std::max(best, minimax(sim_board, depth + 1, alpha, beta, false));
                sim_board.undo_move(move);
                alpha = std::max(alpha, best);
                if (beta <= alpha) break;
            }
            return best;
        }

        int best = std::numeric_limits<int>::max();
        for (const auto& move : sim_board.get_valid_moves(get_opponent_symbol())) {
            sim_board.update_board(move);
            best = std::min(best, minimax(sim_board, depth + 1, alpha, beta, true));
            sim_board.undo_move(move);
            beta = std::min(beta, best);
            if (beta <= alpha) break;
        }
        return best;
    }

    // Centre first, then corners, then edges: better moves first makes the
    // pruning cut far more of the tree.
    static int move_rank(int row, int col) {
        if (row == 1 && col == 1) return 0;
        if ((row == 0 || row == 2) && (col == 0 || col == 2)) return 1;
        return 2;
    }

public:
    InfinityMinimaxPlayer(const std::string& name, char symbol)
        : bgf::Player<char>(name, symbol, bgf::PlayerType::AI) {
    }

    std::optional<bgf::Move<char>> choose_move() override {
        if (!boardPtr) return std::nullopt;

        auto valid_moves = boardPtr->get_valid_moves(symbol);
        if (valid_moves.empty()) return std::nullopt;

        std::stable_sort(valid_moves.begin(), valid_moves.end(),
            [](const bgf::Move<char>& a, const bgf::Move<char>& b) {
                return move_rank(a.get_x(), a.get_y()) < move_rank(b.get_x(), b.get_y());
            });

        deadline_ = std::chrono::steady_clock::now() + std::chrono::milliseconds(kTimeBudgetMs);

        int best_score = std::numeric_limits<int>::min();
        std::optional<bgf::Move<char>> best_move = valid_moves.front();

        for (const auto& move : valid_moves) {
            auto sim_board = boardPtr->clone();
            if (!sim_board) continue;

            sim_board->update_board(move);
            int score = minimax(*sim_board, 1, std::numeric_limits<int>::min(),
                                std::numeric_limits<int>::max(), false);

            if (score > best_score) {
                best_score = score;
                best_move = move;
            }
            if (time_is_up()) break;
        }

        return best_move;
    }
};

class InfinityConsoleUI : public bgf::ConsoleUI<char> {
public:
    InfinityConsoleUI()
        : bgf::ConsoleUI<char>(3) {
    }

    std::array<std::shared_ptr<bgf::Player<char>>, 2>
        setup_players() override {

        auto create_player = [this](
            const std::string& label,
            char symbol
            ) -> std::shared_ptr<bgf::Player<char>> {

                std::string name = prompt_player_name(label);
                bgf::PlayerType type = prompt_player_type(label);

                switch (type) {

                case bgf::PlayerType::RANDOM:
                    return std::make_shared<InfinityRandomPlayer>(
                        name, symbol
                    );

                case bgf::PlayerType::AI:
                    return std::make_shared<InfinityMinimaxPlayer>(
                        name, symbol
                    );

                case bgf::PlayerType::HUMAN:
                default:
                    return std::make_shared<bgf::Player<char>>(
                        name, symbol, bgf::PlayerType::HUMAN
                    );
                }
            };

        return {
            create_player("Player X", 'X'),
            create_player("Player O", 'O')
        };
    }
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override {
        int x, y;
        std::cout << player.get_name() << " (" << player.get_symbol() << "), enter your move (row and column): ";
        if (!(std::cin >> x >> y)) {
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            return std::nullopt;
        }
        return bgf::Move<char>(x, y, player.get_symbol());
    }
};

inline void RunInfinityGame()
{
    auto board = std::make_shared<InfinityGame>();
    auto ui = std::make_shared<InfinityConsoleUI>();

    auto players = ui->setup_players();

    bgf::GameEngine<char> engine(board, players, ui);

    engine.run();
}