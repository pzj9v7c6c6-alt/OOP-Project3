// NativeExports.cpp - the C doorway into the C++ game engine.
// The web server talks to the games only through the functions at the bottom
// of this file: plain C, no std::string, no exceptions crossing the boundary.

#include "BoardGame_Framework.h"
#include "core/GameCatalog.h"

#include <cstring>
#include <memory>
#include <mutex>
#include <string>
#include <unordered_map>
#include <vector>

#ifdef _WIN32
#define XO_API extern "C" __declspec(dllexport)
#else
#define XO_API extern "C" __attribute__((visibility("default")))
#endif

namespace {

// ---------------------------------------------------------------- helpers

void append_utf8(std::string& out, unsigned int cp)
{
    if (cp < 0x80) {
        out.push_back((char)cp);
    } else if (cp < 0x800) {
        out.push_back((char)(0xC0 | (cp >> 6)));
        out.push_back((char)(0x80 | (cp & 0x3F)));
    } else if (cp < 0x10000) {
        out.push_back((char)(0xE0 | (cp >> 12)));
        out.push_back((char)(0x80 | ((cp >> 6) & 0x3F)));
        out.push_back((char)(0x80 | (cp & 0x3F)));
    } else {
        out.push_back((char)(0xF0 | (cp >> 18)));
        out.push_back((char)(0x80 | ((cp >> 12) & 0x3F)));
        out.push_back((char)(0x80 | ((cp >> 6) & 0x3F)));
        out.push_back((char)(0x80 | (cp & 0x3F)));
    }
}

std::string to_utf8(const std::wstring& w)
{
    std::string out;
    out.reserve(w.size());
    for (std::size_t i = 0; i < w.size(); ++i) {
        unsigned int cp = (unsigned int)w[i];
        if (sizeof(wchar_t) == 2 && cp >= 0xD800 && cp <= 0xDBFF && i + 1 < w.size()) {
            unsigned int low = (unsigned int)w[i + 1];
            if (low >= 0xDC00 && low <= 0xDFFF) {
                cp = 0x10000 + ((cp - 0xD800) << 10) + (low - 0xDC00);
                ++i;
            }
        }
        append_utf8(out, cp);
    }
    return out;
}

void json_escape(std::string& out, const std::string& s)
{
    for (char ch : s) {
        switch (ch) {
        case '"':  out += "\\\""; break;
        case '\\': out += "\\\\"; break;
        case '\n': out += "\\n";  break;
        case '\r': out += "\\r";  break;
        case '\t': out += "\\t";  break;
        default:
            if ((unsigned char)ch < 0x20) out += ' ';
            else out.push_back(ch);
        }
    }
}

void json_string(std::string& out, const std::string& s)
{
    out.push_back('"');
    json_escape(out, s);
    out.push_back('"');
}

void json_string(std::string& out, const std::wstring& w)
{
    json_string(out, to_utf8(w));
}

char json_char(char c)
{
    return (c == '\0') ? ' ' : c;
}

// ---------------------------------------------------------------- sessions

struct Session {
    int game = 0;
    bool vsComputer = false;
    catalog::Match match;
    std::unique_ptr<bgf::GameEngine<char>> engine;
};

std::mutex g_mutex;
std::unordered_map<int, std::unique_ptr<Session>> g_sessions;
int g_next_handle = 1;

Session* find_session(int handle)
{
    auto it = g_sessions.find(handle);
    return it == g_sessions.end() ? nullptr : it->second.get();
}

std::string build_state(Session& s)
{
    const catalog::GameInfo& info = catalog::all()[(std::size_t)s.game];
    const bgf::Board<char>& board = s.engine->get_board();
    std::vector<std::vector<char>> matrix = board.get_display_matrix();

    std::string out;
    out.reserve(1024);
    out += "{\"rows\":";
    out += std::to_string(info.rows);
    out += ",\"cols\":";
    out += std::to_string(info.cols);
    out += ",\"blank\":";
    json_string(out, std::string(1, json_char(info.blank)));

    bgf::GameStatus status = s.engine->get_status();
    const char* status_text = "playing";
    if (status == bgf::GameStatus::WIN) status_text = "win";
    else if (status == bgf::GameStatus::LOSE) status_text = "lose";
    else if (status == bgf::GameStatus::DRAW) status_text = "draw";

    out += ",\"status\":\"";
    out += status_text;
    out += "\"";

    const bgf::Player<char>& current = s.engine->get_current_player();
    out += ",\"turn\":";
    json_string(out, std::string(1, current.get_symbol()));

    out += ",\"message\":";
    json_string(out, s.engine->get_status_message());

    out += ",\"matrix\":[";
    for (std::size_t r = 0; r < matrix.size(); ++r) {
        if (r) out.push_back(',');
        out.push_back('[');
        for (std::size_t c = 0; c < matrix[r].size(); ++c) {
            if (c) out.push_back(',');
            json_string(out, std::string(1, json_char(matrix[r][c])));
        }
        out.push_back(']');
    }
    out.push_back(']');

    if (info.playable) {
        out += ",\"mask\":[";
        bool first = true;
        for (int r = 0; r < info.rows; ++r) {
            for (int c = 0; c < info.cols; ++c) {
                if (!info.playable(r, c)) continue;
                if (!first) out.push_back(',');
                first = false;
                out += "[" + std::to_string(r) + "," + std::to_string(c) + "]";
            }
        }
        out.push_back(']');
    }

    out.push_back('}');
    return out;
}

int copy_out(const std::string& text, char* buf, int bufLen)
{
    const int needed = (int)text.size();
    if (!buf || bufLen <= 0) return needed;
    const int n = (needed < bufLen - 1) ? needed : bufLen - 1;
    if (n > 0) std::memcpy(buf, text.data(), (std::size_t)n);
    buf[n] = '\0';
    return needed;
}

} // namespace

// ---------------------------------------------------------------- C API

XO_API int xo_game_count()
{
    std::lock_guard<std::mutex> lock(g_mutex);
    return (int)catalog::all().size();
}

XO_API int xo_game_info(int index, char* buf, int bufLen)
{
    std::lock_guard<std::mutex> lock(g_mutex);
    const auto& games = catalog::all();
    if (index < 0 || index >= (int)games.size()) return copy_out("{}", buf, bufLen);

    const catalog::GameInfo& g = games[(std::size_t)index];
    std::string out;
    out += "{\"id\":" + std::to_string(index);
    out += ",\"name\":";
    json_string(out, g.name);
    out += ",\"tagline\":";
    json_string(out, g.tagline);
    out += ",\"badge\":";
    json_string(out, g.badge);
    out += ",\"rows\":" + std::to_string(g.rows);
    out += ",\"cols\":" + std::to_string(g.cols);
    out += ",\"input\":";
    json_string(out, std::string(g.input == catalog::InputMode::Letter ? "letter" : "cell"));
    out += ",\"tokenMove\":";
    out += g.tokenMove ? "true" : "false";
    out += ",\"hasMask\":";
    out += g.playable ? "true" : "false";

    if (g.playable) {
        out += ",\"mask\":[";
        bool first = true;
        for (int r = 0; r < g.rows; ++r) {
            for (int c = 0; c < g.cols; ++c) {
                if (!g.playable(r, c)) continue;
                if (!first) out.push_back(',');
                first = false;
                out += "[" + std::to_string(r) + "," + std::to_string(c) + "]";
            }
        }
        out.push_back(']');
    }
    out += ",\"symbols\":";
    json_string(out, g.symbols);
    out.push_back('}');
    return copy_out(out, buf, bufLen);
}

XO_API int xo_create(int gameIndex, int vsComputer)
{
    std::lock_guard<std::mutex> lock(g_mutex);
    const auto& games = catalog::all();
    if (gameIndex < 0 || gameIndex >= (int)games.size()) return 0;

    const catalog::GameInfo& info = games[(std::size_t)gameIndex];
    auto session = std::make_unique<Session>();
    session->game = gameIndex;
    session->vsComputer = vsComputer != 0;

    session->match.board = info.makeBoard();
    session->match.players[0] = info.makePlayer("Player 1", 'X', bgf::PlayerType::HUMAN);
    // 0 = two humans, 1 = computer that picks at random, 2 = computer that searches
    bgf::PlayerType foe = bgf::PlayerType::HUMAN;
    if (vsComputer == 2) foe = bgf::PlayerType::AI;
    else if (vsComputer == 1) foe = bgf::PlayerType::RANDOM;

    session->match.players[1] = info.makePlayer(
        session->vsComputer ? (vsComputer == 2 ? "Smart AI" : "Computer") : "Player 2", 'O', foe);

    session->engine = std::make_unique<bgf::GameEngine<char>>(
        session->match.board, session->match.players, nullptr);

    const int handle = g_next_handle++;
    g_sessions[handle] = std::move(session);
    return handle;
}

XO_API void xo_destroy(int handle)
{
    std::lock_guard<std::mutex> lock(g_mutex);
    g_sessions.erase(handle);
}

XO_API int xo_state(int handle, char* buf, int bufLen)
{
    std::lock_guard<std::mutex> lock(g_mutex);
    Session* s = find_session(handle);
    if (!s) return copy_out("{}", buf, bufLen);
    return copy_out(build_state(*s), buf, bufLen);
}

XO_API int xo_move(int handle, int row, int col, char symbol, int selRow, int selCol)
{
    std::lock_guard<std::mutex> lock(g_mutex);
    Session* s = find_session(handle);
    if (!s) return 0;
    if (s->engine->get_status() != bgf::GameStatus::IN_PROGRESS) return 0;

    bgf::Move<char> move(row, col, symbol, selRow, selCol);
    return s->engine->submit_move(move) ? 1 : 0;
}

XO_API int xo_ai_move(int handle)
{
    std::lock_guard<std::mutex> lock(g_mutex);
    Session* s = find_session(handle);
    if (!s) return 0;
    if (s->engine->get_status() != bgf::GameStatus::IN_PROGRESS) return 0;
    if (s->engine->get_current_player().get_type() == bgf::PlayerType::HUMAN) return 0;
    return s->engine->step_ai() ? 1 : 0;
}

XO_API int xo_ai_turn(int handle)
{
    std::lock_guard<std::mutex> lock(g_mutex);
    Session* s = find_session(handle);
    if (!s) return 0;
    if (s->engine->get_status() != bgf::GameStatus::IN_PROGRESS) return 0;
    return s->engine->get_current_player().get_type() == bgf::PlayerType::HUMAN ? 0 : 1;
}

XO_API char xo_turn(int handle)
{
    std::lock_guard<std::mutex> lock(g_mutex);
    Session* s = find_session(handle);
    if (!s) return '\0';
    return s->engine->get_current_player().get_symbol();
}

XO_API int xo_over(int handle)
{
    std::lock_guard<std::mutex> lock(g_mutex);
    Session* s = find_session(handle);
    if (!s) return 1;
    return s->engine->get_status() == bgf::GameStatus::IN_PROGRESS ? 0 : 1;
}
