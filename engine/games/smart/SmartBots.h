#pragma once
#include "BoardGame_Framework.h"
#include <algorithm>
#include <array>
#include <cctype>
#include <fstream>
#include <sstream>
#include <limits>
#include <optional>
#include <string>
#include <unordered_set>
#include <vector>

// =================================================================== 5x5
class FiveByFiveSmartPlayer : public bgf::Player<char> {
private:
    static constexpr int SIZE = 5;
    static constexpr int MAX_DEPTH = 3;
    using Grid = std::array<std::array<char, SIZE>, SIZE>;

    char foe() const { return this->symbol == 'X' ? 'O' : 'X'; }

    static Grid read_grid(const bgf::Board<char>& board) {
        Grid g{};
        const auto& m = board.get_board_matrix();
        for (int r = 0; r < SIZE; ++r)
            for (int c = 0; c < SIZE; ++c) {
                char v = '0';
                if (r < (int)m.size() && c < (int)m[r].size()) v = m[r][c];
                g[r][c] = (v == '0' || v == ' ') ? '0' : (char)std::toupper((unsigned char)v);
            }
        return g;
    }

    static int lines(const Grid& g, char who) {
        int n = 0;
        for (int r = 0; r < SIZE; ++r)
            for (int c = 0; c < SIZE; ++c) {
                if (c + 2 < SIZE && g[r][c] == who && g[r][c + 1] == who && g[r][c + 2] == who) ++n;
                if (r + 2 < SIZE && g[r][c] == who && g[r + 1][c] == who && g[r + 2][c] == who) ++n;
                if (r + 2 < SIZE && c + 2 < SIZE && g[r][c] == who && g[r + 1][c + 1] == who && g[r + 2][c + 2] == who) ++n;
                if (r + 2 < SIZE && c - 2 >= 0 && g[r][c] == who && g[r + 1][c - 1] == who && g[r + 2][c - 2] == who) ++n;
            }
        return n;
    }

    int evaluate(const Grid& g) const { return lines(g, this->symbol) - lines(g, foe()); }

    int search(Grid g, int depth, int alpha, int beta, bool mine, int filled) const {
        if (filled >= SIZE * SIZE - 1 || depth >= MAX_DEPTH) return evaluate(g);
        char mover = mine ? this->symbol : foe();
        if (mine) {
            int best = std::numeric_limits<int>::min();
            for (int r = 0; r < SIZE; ++r)
                for (int c = 0; c < SIZE; ++c) {
                    if (g[r][c] != '0') continue;
                    Grid next = g;
                    next[r][c] = mover;
                    best = std::max(best, search(next, depth + 1, alpha, beta, false, filled + 1));
                    alpha = std::max(alpha, best);
                    if (beta <= alpha) return best;
                }
            return best;
        }
        int best = std::numeric_limits<int>::max();
        for (int r = 0; r < SIZE; ++r)
            for (int c = 0; c < SIZE; ++c) {
                if (g[r][c] != '0') continue;
                Grid next = g;
                next[r][c] = mover;
                best = std::min(best, search(next, depth + 1, alpha, beta, true, filled + 1));
                beta = std::min(beta, best);
                if (beta <= alpha) return best;
            }
        return best;
    }

public:
    FiveByFiveSmartPlayer(std::string name, char symbol)
        : bgf::Player<char>(name, symbol, bgf::PlayerType::AI) {}

    std::optional<bgf::Move<char>> choose_move() override {
        const bgf::Board<char>* board = this->get_board_ptr();
        if (!board) return std::nullopt;

        Grid g = read_grid(*board);
        int filled = 0;
        for (int r = 0; r < SIZE; ++r)
            for (int c = 0; c < SIZE; ++c)
                if (g[r][c] != '0') ++filled;

        int best_r = -1, best_c = -1, best = std::numeric_limits<int>::min();
        static const int order[25] = { 12, 6, 8, 16, 18, 7, 11, 13, 17, 0, 4, 20, 24, 1, 3, 5, 9, 15, 19, 21, 2, 10, 14, 22, 23 };
        for (int i = 0; i < 25; ++i) {
            int idx = order[i], r = idx / SIZE, c = idx % SIZE;
            if (g[r][c] != '0') continue;
            Grid next = g;
            next[r][c] = this->symbol;
            int score = search(next, 1, std::numeric_limits<int>::min(),
                               std::numeric_limits<int>::max(), false, filled + 1);
            if (score > best) { best = score; best_r = r; best_c = c; }
        }
        if (best_r < 0) return std::nullopt;
        return bgf::Move<char>(best_r, best_c, this->symbol);
    }
};

// =================================================================== SUS
class SusSmartPlayer : public bgf::Player<char> {
private:
    static constexpr int MAX_DEPTH = 6;

    struct State {
        std::array<char, 9> letters{};
        std::array<char, 9> owner{};
        int moves = 0;
    };

    static const int LINES[8][3];

    char foe() const { return this->symbol == 'X' ? 'O' : 'X'; }

    static int score_of(const State& s, char who) {
        int pts = 0;
        for (const auto& l : LINES)
            if (s.letters[l[0]] == 'S' && s.letters[l[1]] == 'U' && s.letters[l[2]] == 'S' &&
                s.owner[l[1]] == who) ++pts;
        return pts;
    }

    int evaluate(const State& s) const {
        int mine = score_of(s, this->symbol), theirs = score_of(s, foe());
        int swing = 0;
        for (const auto& l : LINES) {
            char a = s.letters[l[0]], b = s.letters[l[1]], c = s.letters[l[2]];
            if (a == 'S' && b == 'U' && c == ' ') ++swing;
            if (a == ' ' && b == 'U' && c == 'S') ++swing;
            if (a == 'S' && b == ' ' && c == 'S') swing += 2;
        }
        return (mine - theirs) * 10 + swing;
    }

    int search(State s, int depth, int alpha, int beta, bool mine) const {
        if (s.moves == 9 || depth >= MAX_DEPTH) return evaluate(s);
        char mover = mine ? this->symbol : foe();
        if (mine) {
            int best = std::numeric_limits<int>::min();
            for (int i = 0; i < 9; ++i) {
                if (s.letters[i] != ' ') continue;
                for (int k = 0; k < 2; ++k) {
                    State next = s;
                    next.letters[i] = (k == 0 ? 'S' : 'U');
                    next.owner[i] = mover;
                    next.moves++;
                    best = std::max(best, search(next, depth + 1, alpha, beta, false));
                    alpha = std::max(alpha, best);
                    if (beta <= alpha) return best;
                }
            }
            return best;
        }
        int best = std::numeric_limits<int>::max();
        for (int i = 0; i < 9; ++i) {
            if (s.letters[i] != ' ') continue;
            for (int k = 0; k < 2; ++k) {
                State next = s;
                next.letters[i] = (k == 0 ? 'S' : 'U');
                next.owner[i] = mover;
                next.moves++;
                best = std::min(best, search(next, depth + 1, alpha, beta, true));
                beta = std::min(beta, best);
                if (beta <= alpha) return best;
            }
        }
        return best;
    }

public:
    SusSmartPlayer(std::string name, char symbol)
        : bgf::Player<char>(name, symbol, bgf::PlayerType::AI) {}

    std::optional<bgf::Move<char>> choose_move() override {
        const bgf::Board<char>* board = this->get_board_ptr();
        if (!board) return std::nullopt;

        State start;
        const auto& m = board->get_board_matrix();
        for (int r = 0; r < 3; ++r)
            for (int c = 0; c < 3; ++c) {
                char v = ' ';
                if (r < (int)m.size() && c < (int)m[r].size()) v = (char)std::toupper((unsigned char)m[r][c]);
                if (v != 'S' && v != 'U') v = ' ';
                start.letters[r * 3 + c] = v;
                if (v != ' ') { start.owner[r * 3 + c] = 'X'; start.moves++; }
            }

        int best_i = -1, best_score = std::numeric_limits<int>::min();
        char best_letter = 'S';
        for (int i = 0; i < 9; ++i) {
            if (start.letters[i] != ' ') continue;
            for (int k = 0; k < 2; ++k) {
                char letter = (k == 0 ? 'S' : 'U');
                State next = start;
                next.letters[i] = letter;
                next.owner[i] = this->symbol;
                next.moves++;
                int score = search(next, 1, std::numeric_limits<int>::min(),
                                   std::numeric_limits<int>::max(), false);
                if (score > best_score) { best_score = score; best_i = i; best_letter = letter; }
            }
        }
        if (best_i < 0) return std::nullopt;
        return bgf::Move<char>(best_i / 3, best_i % 3, best_letter);
    }
};

// =================================================================== Word
class WordSmartPlayer : public bgf::Player<char> {
private:
    static const int LINES[8][3];
    std::unordered_set<std::string> dict;
    bool loaded = false;

    void load() {
        if (loaded) return;
        loaded = true;
        std::ifstream file("dic.txt");
        if (!file.is_open()) return;
        std::string word;
        while (file >> word) {
            for (auto& ch : word) ch = (char)std::toupper((unsigned char)ch);
            if (word.size() == 3) dict.insert(word);
        }
        if (dict.size() < 20) {
            static const char* const SAFE =
                "ACE ACT ADD AFT AGE AGO AID AIM AIR ALE ALL AND ANT ANY APE APT ARC ARE ARM ART ASH ASK ATE AWE "
                "BAD BAG BAN BAR BAT BAY BED BEE BEG BET BID BIG BIN BIT BOW BOX BOY BUD BUG BUN BUS BUT BUY "
                "CAB CAP CAR CAT COW CRY CUB CUP CUT DAD DAM DAY DEN DEW DID DIE DIG DIM DIP DOG DOT DRY DUE "
                "DUG EAR EAT EGG EGO ELF ELM END ERA EVE EYE FAN FAR FAT FED FEE FEW FIG FIN FIT FIX FLY FOG "
                "FOR FOX FRY FUN FUR GAP GAS GEM GET GOT GUM GUN GUT GUY HAM HAT HEN HER HID HIM HIP HIT HOG "
                "HOP HOT HOW HUB HUE HUG HUT ICE ICY ILL INK INN ION IRON JAM JAR JAW JET JOB JOG JOY JUG "
                "KEY KID KIN KIT LAB LAD LAG LAP LAW LAY LEG LID LIE LIP LIT LOG LOT LOW MAD MAN MAP MAT MAY "
                "MEN MET MIX MOB MOP MUD MUG NET NEW NIL NOD NOR NOT NOW NUN NUT OAK OAR ODD OFF OIL OLD ONE "
                "OPT ORB ORE OUR OUT OWE OWL OWN PAD PAN PAR PAT PAW PAY PEA PEG PEN PET PIE PIG PIN PIT POD "
                "POP POT PRO PUB PUP PUT RAG RAM RAN RAT RAW RAY RED RIB RID RIM RIP ROB ROD ROT ROW RUB RUG "
                "RUN RYE SAD SAG SAT SAW SAY SEA SEE SET SEW SHE SHY SIN SIP SIR SIT SIX SKI SKY SLY SOB SOD "
                "SON SOW SOY SPA SPY SUM SUN TAB TAG TAN TAP TAR TAX TEA TEN THE TIE TIN TIP TOE TON TOP TOW "
                "TOY TRY TUB TUG TWO URN USE VAN VAT VET VIA VIE VOW WAG WAR WAS WAX WAY WEB WED WET WHO WHY "
                "WIG WIN WIT WOE WOK WON WOO YAK YAM YAP YES YET YEW ZIP ZOO";
            std::istringstream fallback(SAFE);
            std::string w;
            while (fallback >> w) dict.insert(w);
        }
    }

    bool has_word(const std::array<char, 9>& b) const {
        for (const auto& l : LINES) {
            std::string w = { b[l[0]], b[l[1]], b[l[2]] };
            if (dict.count(w)) return true;
        }
        return false;
    }

    int progress(const std::array<char, 9>& b, const int* line) const {
        std::string probe = "   ";
        for (int k = 0; k < 3; ++k) probe[k] = b[line[k]];
        int best = 0;
        for (const auto& word : dict) {
            int match = 0;
            bool ok = true;
            for (int k = 0; k < 3; ++k) {
                if (probe[k] == ' ') { ++match; continue; }
                if (probe[k] != word[k]) { ok = false; break; }
            }
            if (ok) best = std::max(best, match);
        }
        return best;
    }

public:
    WordSmartPlayer(std::string name, char symbol)
        : bgf::Player<char>(name, symbol, bgf::PlayerType::AI) {}

    std::optional<bgf::Move<char>> choose_move() override {
        const bgf::Board<char>* board = this->get_board_ptr();
        if (!board) return std::nullopt;
        load();

        std::array<char, 9> cells{};
        const auto& m = board->get_board_matrix();
        for (int r = 0; r < 3; ++r)
            for (int c = 0; c < 3; ++c) {
                char v = '0';
                if (r < (int)m.size() && c < (int)m[r].size()) v = (char)std::toupper((unsigned char)m[r][c]);
                cells[r * 3 + c] = (v >= 'A' && v <= 'Z') ? v : ' ';
            }

        int best_cell = -1, best_score = -1;
        char best_letter = 'A';

        for (int i = 0; i < 9; ++i) {
            if (cells[i] != ' ') continue;
            for (char letter = 'A'; letter <= 'Z'; ++letter) {
                std::array<char, 9> probe = cells;
                probe[i] = letter;
                if (has_word(probe)) return bgf::Move<char>(i / 3, i % 3, letter);
                int score = 0;
                for (const auto& line : LINES) {
                    bool touches = false;
                    for (int k = 0; k < 3; ++k) if (line[k] == i) touches = true;
                    if (touches) score += progress(probe, line);
                }
                if (score > best_score) { best_score = score; best_cell = i; best_letter = letter; }
            }
        }
        if (best_cell < 0) return std::nullopt;
        return bgf::Move<char>(best_cell / 3, best_cell % 3, best_letter);
    }
};

const int SusSmartPlayer::LINES[8][3] = {
    {0,1,2},{3,4,5},{6,7,8},
    {0,3,6},{1,4,7},{2,5,8},
    {0,4,8},{2,4,6}
};

const int WordSmartPlayer::LINES[8][3] = {
    {0,1,2},{3,4,5},{6,7,8},
    {0,3,6},{1,4,7},{2,5,8},
    {0,4,8},{2,4,6}
};
