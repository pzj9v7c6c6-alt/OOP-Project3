#include <iostream>
#include"BoardGame_Framework.h"
#include <vector>
#include <algorithm>
using namespace std;

class DiamondGame : public bgf::Board<char> {
private:
    enum class Diamintions {
        HORIZONTAL,
        VERTICAL,
        DIAGONAL
    };

    static constexpr char BLANK = ' ';
    std::pair<int, int> win_length;

    int get_opponent_symbol(char symbol) const {
        return (symbol == 'X') ? 'O' : 'X';
    }
public:
    DiamondGame() : bgf::Board<char>(5, 5, BLANK) {
        win_length = { 3, 4 };
    }
    std::unique_ptr<bgf::Board<char>> clone() const override {
        return std::make_unique<DiamondGame>(*this);
    }
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override {

        std::vector<bgf::Move<char>> valid_moves;
        for (int i = 0; i < 5; ++i) {
            for (int j = 0; j < 5; ++j) {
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

    bool is_draw(const bgf::Player<char>& player) const {

        return n_moves == rows * columns && !is_lose(player);
    }

    bool is_win(const bgf::Player<char>& player) const {

        char s = player.get_symbol();

        vector<Diamintions> win_3;
        vector<Diamintions> win_4;

        // All 4 directions
        const int dx[] = { 0, 1, 1, 1 };
        const int dy[] = { 1, 0, 1, -1 };

        const Diamintions directions[] = {
            Diamintions::HORIZONTAL,
            Diamintions::VERTICAL,
            Diamintions::DIAGONAL,
            Diamintions::DIAGONAL
        };

        for (int i = 0; i < 5; i++) {
            for (int j = 0; j < 5; j++) {

                for (int d = 0; d < 4; d++) {

                    int count = 0;

                    for (int k = 0; k < 4; k++) {

                        int x = i + dx[d] * k;
                        int y = j + dy[d] * k;

                        if (x < 0 || x >= 5 || y < 0 || y >= 5)
                            break;

                        if (board[x][y] == s)
                            count++;
                        else
                            break;
                    }

                    if (count == 4)
                        win_4.push_back(directions[d]);

                    count = 0;

                    for (int k = 0; k < 3; k++) {

                        int x = i + dx[d] * k;
                        int y = j + dy[d] * k;

                        if (x < 0 || x >= 5 || y < 0 || y >= 5)
                            break;

                        if (board[x][y] == s)
                            count++;
                        else
                            break;
                    }

                    if (count == 3)
                        win_3.push_back(directions[d]);
                }
            }
        }

        for (const auto& four : win_4) {
            for (const auto& three : win_3) {

                if (four != three)
                    return true;
            }
        }

        return false;
    }

};
class DiamondMinimaxPlayer : public bgf::Player<char> {
private:
    static constexpr int MAX_DEPTH = 3;   // web build: keeps a move well under a second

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


        if (board.get_rows() == 5 && board.get_columns() == 5)
        {
            lines.push_back({ { 0, 0 },{ 1, 1 },{ 2, 2 },{ 3, 3 },{ 4, 4 } });


            lines.push_back({ { 0, 4 },{ 1, 3 },{ 2, 2 },{ 3, 1 },{ 4, 0 } });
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
    DiamondMinimaxPlayer(const std::string& name, char symbol)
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

class DiamondConsoleUI : public bgf::ConsoleUI<char> {
public:
    DiamondConsoleUI() : bgf::ConsoleUI<char>() {}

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
                players[i] = std::make_shared<DiamondMinimaxPlayer>(name, symbol);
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
