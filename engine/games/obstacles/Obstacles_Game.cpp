#include "Obstacles_Game.h"
#include <algorithm>
#include <limits>

// ==================== board ====================

ObstacleBoard::ObstacleBoard() : bgf::Board<char>(6, 6, BLANK) {}

bool ObstacleBoard::has_four(char symbol) const {
    static const int dr[4] = { 0, 1, 1, 1 };
    static const int dc[4] = { 1, 0, 1, -1 };
    for (int r = 0; r < rows; ++r)
        for (int c = 0; c < columns; ++c) {
            if (board[r][c] != symbol) continue;
            for (int d = 0; d < 4; ++d) {
                int r3 = r + 3 * dr[d], c3 = c + 3 * dc[d];
                if (r3 < 0 || r3 >= rows || c3 < 0 || c3 >= columns) continue;
                if (board[r + dr[d]][c + dc[d]] == symbol &&
                    board[r + 2 * dr[d]][c + 2 * dc[d]] == symbol &&
                    board[r3][c3] == symbol) return true;
            }
        }
    return false;
}

void ObstacleBoard::drop_obstacles(int count) {
    std::vector<std::pair<int, int>> free_cells;
    for (int r = 0; r < rows; ++r)
        for (int c = 0; c < columns; ++c)
            if (board[r][c] == BLANK) free_cells.push_back({ r, c });

    for (int i = 0; i < count && !free_cells.empty(); ++i) {
        std::uniform_int_distribution<size_t> pick(0, free_cells.size() - 1);
        size_t index = pick(rng);
        auto cell = free_cells[index];
        board[cell.first][cell.second] = BLOCK;
        free_cells.erase(free_cells.begin() + (long)index);
    }
}

bool ObstacleBoard::update_board(const bgf::Move<char>& move) {
    int r = move.get_x(), c = move.get_y();
    char sym = move.get_symbol();
    if (r < 0 || r >= rows || c < 0 || c >= columns) return false;
    if (board[r][c] != BLANK) return false;
    if (sym != 'X' && sym != 'O') return false;

    board[r][c] = sym;
    ++n_moves;

    // a full round has been played, so the board grows two obstacles
    if (n_moves % 2 == 0) drop_obstacles(2);
    return true;
}

bool ObstacleBoard::is_win(const bgf::Player<char>& player) const {
    char s = static_cast<char>(std::toupper(static_cast<unsigned char>(player.get_symbol())));
    return has_four(s);
}

bool ObstacleBoard::is_draw(const bgf::Player<char>& player) const {
    (void)player;
    for (int r = 0; r < rows; ++r)
        for (int c = 0; c < columns; ++c)
            if (board[r][c] == BLANK) return false;
    return !has_four('X') && !has_four('O');
}

std::unique_ptr<bgf::Board<char>> ObstacleBoard::clone() const {
    return std::make_unique<ObstacleBoard>(*this);
}

std::vector<bgf::Move<char>> ObstacleBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;
    for (int r = 0; r < rows; ++r)
        for (int c = 0; c < columns; ++c)
            if (board[r][c] == BLANK) moves.emplace_back(r, c, symbol);
    return moves;
}

// ==================== player ====================

ObstacleMinimaxPlayer::Grid ObstacleMinimaxPlayer::read_grid(const bgf::Board<char>& board) {
    Grid grid{};
    const auto& matrix = board.get_board_matrix();
    for (int r = 0; r < SIZE; ++r)
        for (int c = 0; c < SIZE; ++c) {
            char v = ' ';
            if (r < (int)matrix.size() && c < (int)matrix[r].size()) v = matrix[r][c];
            grid[r][c] = v;
        }
    return grid;
}

bool ObstacleMinimaxPlayer::wins(const Grid& grid, char who) {
    static const int dr[4] = { 0, 1, 1, 1 };
    static const int dc[4] = { 1, 0, 1, -1 };
    for (int r = 0; r < SIZE; ++r)
        for (int c = 0; c < SIZE; ++c) {
            if (grid[r][c] != who) continue;
            for (int d = 0; d < 4; ++d) {
                int r3 = r + 3 * dr[d], c3 = c + 3 * dc[d];
                if (r3 < 0 || r3 >= SIZE || c3 < 0 || c3 >= SIZE) continue;
                if (grid[r + dr[d]][c + dc[d]] == who &&
                    grid[r + 2 * dr[d]][c + 2 * dc[d]] == who &&
                    grid[r3][c3] == who) return true;
            }
        }
    return false;
}

int ObstacleMinimaxPlayer::window(const Grid& grid, int r, int c, int dr, int dc) const {
    int mine = 0, theirs = 0, empty = 0;
    for (int k = 0; k < 4; ++k) {
        char v = grid[r + k * dr][c + k * dc];
        if (v == this->symbol) ++mine;
        else if (v == ' ') ++empty;
        else if (v == '#') return 0;
        else ++theirs;
    }
    if (mine && theirs) return 0;
    if (mine == 3 && empty == 1) return 70;
    if (mine == 2 && empty == 2) return 14;
    if (theirs == 3 && empty == 1) return -85;
    if (theirs == 2 && empty == 2) return -16;
    return 0;
}

int ObstacleMinimaxPlayer::evaluate(const Grid& grid) const {
    int score = 0;
    for (int r = 0; r < SIZE; ++r)
        for (int c = 0; c < SIZE; ++c) {
            if (c + 3 < SIZE) score += window(grid, r, c, 0, 1);
            if (r + 3 < SIZE) score += window(grid, r, c, 1, 0);
            if (r + 3 < SIZE && c + 3 < SIZE) score += window(grid, r, c, 1, 1);
            if (r + 3 < SIZE && c - 3 >= 0) score += window(grid, r, c, 1, -1);
        }
    return score;
}

int ObstacleMinimaxPlayer::search(Grid grid, int depth, int alpha, int beta, bool mine) const {
    if (wins(grid, this->symbol)) return 100000 - depth;
    if (wins(grid, foe())) return depth - 100000;
    if (depth >= MAX_DEPTH) return evaluate(grid);

    bool any = false;
    for (int r = 0; r < SIZE && !any; ++r)
        for (int c = 0; c < SIZE && !any; ++c)
            if (grid[r][c] == ' ') any = true;
    if (!any) return 0;

    char mover = mine ? this->symbol : foe();
    if (mine) {
        int best = std::numeric_limits<int>::min();
        for (int r = 0; r < SIZE; ++r)
            for (int c = 0; c < SIZE; ++c) {
                if (grid[r][c] != ' ') continue;
                Grid next = grid;
                next[r][c] = mover;
                best = std::max(best, search(next, depth + 1, alpha, beta, false));
                alpha = std::max(alpha, best);
                if (beta <= alpha) return best;
            }
        return best;
    }

    int best = std::numeric_limits<int>::max();
    for (int r = 0; r < SIZE; ++r)
        for (int c = 0; c < SIZE; ++c) {
            if (grid[r][c] != ' ') continue;
            Grid next = grid;
            next[r][c] = mover;
            best = std::min(best, search(next, depth + 1, alpha, beta, true));
            beta = std::min(beta, best);
            if (beta <= alpha) return best;
        }
    return best;
}

std::optional<bgf::Move<char>> ObstacleMinimaxPlayer::choose_move() {
    const bgf::Board<char>* board = this->get_board_ptr();
    if (!board) return std::nullopt;

    Grid grid = read_grid(*board);
    int best_r = -1, best_c = -1;
    int best = std::numeric_limits<int>::min();

    for (int r = 0; r < SIZE; ++r)
        for (int c = 0; c < SIZE; ++c) {
            if (grid[r][c] != ' ') continue;
            Grid next = grid;
            next[r][c] = this->symbol;
            int score = search(next, 1, std::numeric_limits<int>::min(),
                               std::numeric_limits<int>::max(), false);
            if (score > best) { best = score; best_r = r; best_c = c; }
        }

    if (best_r < 0) return std::nullopt;
    return bgf::Move<char>(best_r, best_c, this->symbol);
}
