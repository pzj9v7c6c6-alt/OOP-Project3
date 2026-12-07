#include <iostream>
#include"BoardGame_Framework.h"
//#include"XO_Game.h"
#include <algorithm>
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
    static constexpr int MAX_DEPTH = 10;

    char get_opponent_symbol() const {
        return (symbol == 'X') ? 'O' : 'X';
    }

    vector<vector<pair<int, int>>> get_all_winning_lines(bgf::Board<char>& board)
    {
        vector<vector<pair<int, int>>> lines;

        for (int row = 0; row < board.get_rows(); row++)
        {
            vector<pair<int, int>> line;

            for (int col = 0; col < board.get_columns(); col++)
                line.push_back({ row, col });

            lines.push_back(line);
        }


        for (int col = 0; col < board.get_columns(); col++)
        {
            vector<pair<int, int>> line;

            for (int row = 0; row < board.get_rows(); row++)
                line.push_back({ row, col });

            lines.push_back(line);
        }


        if (board.get_rows() == 3 && board.get_columns() == 3)
        {
            lines.push_back({ { 0, 0 },{ 1, 1 },{ 2, 2 } });


            lines.push_back({ { 0, 2 },{ 1, 1 },{ 2, 0 } });
        }

        return lines;
    }
    int evaluate_board(bgf::Board<char>& board) {
        int score = 0;

        auto lines = get_all_winning_lines(board);

        for (const auto& line : lines)
        {
            int ai_count = 0;
            int opponent_count = 0;
            int empty_count = 0;

            for (const auto& position : line)
            {
                int row = position.first;
                int col = position.second;

                char cell = board.get_cell(row, col);

                if (cell == this->symbol)
                    ai_count++;

                else if (cell == get_opponent_symbol())
                    opponent_count++;

                else
                    empty_count++;
            }

            if (ai_count == 2 && empty_count == 1)
                score += 5;

            if (opponent_count == 2 && empty_count == 1)
                score -= 5;
        }

        return score;
    }
public:
    InfinityMinimaxPlayer(const std::string& name, char symbol)
        : bgf::Player<char>(name, symbol, bgf::PlayerType::AI)
    {
    }
    int minimax(bgf::Board<char>& sim_board, int depth, bool is_maximizing) {
        bgf::Player<char> self_probe(this->name, this->symbol, bgf::PlayerType::AI);
        bgf::Player<char> opp_probe("Opponent", get_opponent_symbol(), bgf::PlayerType::HUMAN);

        int max_depth = MAX_DEPTH;

        if (sim_board.is_win(self_probe)) return 10 - depth;
        if (sim_board.is_win(opp_probe)) return depth - 10;
        if (depth >= max_depth) {

            return evaluate_board(sim_board);
        }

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
            for (const auto& move : sim_board.get_valid_moves(get_opponent_symbol())) {
                sim_board.update_board(move);
                best_score = std::min(best_score, minimax(sim_board, depth + 1, true));
                sim_board.undo_move(move);
            }
            return best_score;
        }
    }
    optional<bgf::Move<char>> choose_move() override {
        if (!boardPtr)
            return std::nullopt;

        auto valid_moves = boardPtr->get_valid_moves(symbol);

        if (valid_moves.empty())
            return std::nullopt;

        int best_score = std::numeric_limits<int>::min();

        std::optional<bgf::Move<char>> best_move;

        for (const auto& move : valid_moves)
        {
            auto sim_board = boardPtr->clone();

            sim_board->update_board(move);

            int score = minimax(*sim_board, 1, false);

            if (score > best_score)
            {
                best_score = score;
                best_move = move;
            }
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