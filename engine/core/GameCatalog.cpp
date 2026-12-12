#include "GameCatalog.h"
#include "Bots.h"
#include "../games/memory/Memory_XO_Board.h"
#include "../games/infinity/InfinityGame.h"
#include "../games/five/FiveByFive.h"
#include "../games/word/Word_Tic_Tac_Toe.h"
#include "../games/sus/SusGame.h"
#include "../games/four/FourInARow_Game.h"
#include "../games/four/FourInARow_Bot.h"
#include "../games/misere/XO_Misere.h"
#include "../games/diamond/XO_Diamond.h"
#include "../games/fourbyfour/Four_XO_Game.h"
#include "../games/pyramid/Pyramid_XO_Game.h"
#include "../games/numerical/Numerical_Char_Board.h"
#include "../games/obstacles/Obstacles_Game.h"
#include "../games/smart/SmartBots.h"

namespace catalog {

static std::shared_ptr<bgf::Player<char>>
plainHuman(const std::string& name, char symbol)
{
    return std::make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN);
}

std::vector<GameInfo> const& all()
{
    static std::vector<GameInfo> games = {
        { L"Memory XO", L"Marks hide the moment they are placed", L"3x3", 3, 3, InputMode::Cell, ' ',
          L"", false, nullptr,
          [] { return std::static_pointer_cast<bgf::Board<char>>(std::make_shared<MemoryXOBoard>()); },
          [](const std::string& n, char s, bgf::PlayerType t) -> std::shared_ptr<bgf::Player<char>> {
              if (t == bgf::PlayerType::AI)     return std::make_shared<MemoryXOMinimaxPlayer>(n, s);
              if (t == bgf::PlayerType::RANDOM) return std::make_shared<bgf::RandomPlayer<char>>(n, s);
              return plainHuman(n, s);
          }, true },
        { L"Infinity XO", L"Your oldest mark vanishes after three", L"3x3", 3, 3, InputMode::Cell, ' ',
          L"", false, nullptr,
          [] { return std::static_pointer_cast<bgf::Board<char>>(std::make_shared<InfinityGame>()); },
          [](const std::string& n, char s, bgf::PlayerType t) -> std::shared_ptr<bgf::Player<char>> {
              if (t == bgf::PlayerType::AI)     return std::make_shared<InfinityMinimaxPlayer>(n, s);
              if (t == bgf::PlayerType::RANDOM) return std::make_shared<InfinityRandomPlayer>(n, s);
              return plainHuman(n, s);
          }, true },
        { L"5x5 Tic-Tac-Toe", L"24 moves, one empty cell, most lines wins", L"5x5", 5, 5, InputMode::Cell, '0',
          L"", false, nullptr,
          [] { return std::static_pointer_cast<bgf::Board<char>>(std::make_shared<FivebyFiveBoard>()); },
          [](const std::string& n, char s, bgf::PlayerType t) -> std::shared_ptr<bgf::Player<char>> {
              if (t == bgf::PlayerType::AI) return std::make_shared<FiveByFiveSmartPlayer>(n, s);
              if (t == bgf::PlayerType::RANDOM) return std::make_shared<GuiBot>(n, s, nullptr, false, L"");
              return plainHuman(n, s);
          }, true },
        { L"Word Tic-Tac-Toe", L"Place letters and build a real word", L"3x3", 3, 3, InputMode::Letter, '0',
          L"", false, nullptr,
          [] { return std::static_pointer_cast<bgf::Board<char>>(std::make_shared<Word_Tic_Tac_Toe>()); },
          [](const std::string& n, char s, bgf::PlayerType t) -> std::shared_ptr<bgf::Player<char>> {
              if (t == bgf::PlayerType::AI) return std::make_shared<WordSmartPlayer>(n, s);
              if (t == bgf::PlayerType::RANDOM)
                  return std::make_shared<GuiBot>(n, s, nullptr, false, L"ABCDEFGHIJKLMNOPQRSTUVWXYZ");
              return plainHuman(n, s);
          }, true },
        { L"SUS", L"Spell S-U-S and take the point", L"3x3", 3, 3, InputMode::Letter, ' ',
          L"SU", false, nullptr,
          [] { return std::static_pointer_cast<bgf::Board<char>>(std::make_shared<SusGame>()); },
          [](const std::string& n, char s, bgf::PlayerType t) -> std::shared_ptr<bgf::Player<char>> {
              if (t == bgf::PlayerType::AI) return std::make_shared<SusSmartPlayer>(n, s);
              if (t == bgf::PlayerType::RANDOM) return std::make_shared<GuiBot>(n, s, nullptr, false, L"SU");
              return plainHuman(n, s);
          }, true },
        { L"Four in a Row", L"Six rows, seven columns, four in a line", L"6x7", 6, 7, InputMode::Cell, ' ',
          L"", false, nullptr,
          [] { return std::static_pointer_cast<bgf::Board<char>>(std::make_shared<FourInARow_Board>()); },
          [](const std::string& n, char s, bgf::PlayerType t) -> std::shared_ptr<bgf::Player<char>> {
              if (t != bgf::PlayerType::HUMAN) return std::make_shared<FourInARowMinimaxPlayer>(n, s);
              return plainHuman(n, s);
          }, true },
        { L"Misere XO", L"Three in a row and you lose", L"3x3", 3, 3, InputMode::Cell, ' ',
          L"", false, nullptr,
          [] { return std::static_pointer_cast<bgf::Board<char>>(std::make_shared<MisereGame>()); },
          [](const std::string& n, char s, bgf::PlayerType t) -> std::shared_ptr<bgf::Player<char>> {
              if (t != bgf::PlayerType::HUMAN) return std::make_shared<MisereMinimaxPlayer>(n, s);
              return plainHuman(n, s);
          }, true },
        { L"Diamond XO", L"A line of three plus a line of four", L"5x5", 5, 5, InputMode::Cell, ' ',
          L"", false, nullptr,
          [] { return std::static_pointer_cast<bgf::Board<char>>(std::make_shared<DiamondGame>()); },
          [](const std::string& n, char s, bgf::PlayerType t) -> std::shared_ptr<bgf::Player<char>> {
              if (t != bgf::PlayerType::HUMAN) return std::make_shared<DiamondMinimaxPlayer>(n, s);
              return plainHuman(n, s);
          }, true },
        { L"4x4 Slide", L"Four tokens each, slide one to line up three", L"4x4", 4, 4, InputMode::Cell, ' ',
          L"", true, nullptr,
          [] { return std::static_pointer_cast<bgf::Board<char>>(std::make_shared<FourXOBoard>()); },
          [](const std::string& n, char s, bgf::PlayerType t) -> std::shared_ptr<bgf::Player<char>> {
              if (t != bgf::PlayerType::HUMAN) return std::make_shared<FourXOMinimaxPlayer>(n, s);
              return plainHuman(n, s);
          }, true },
        { L"Pyramid XO", L"One, three, five squares stacked up", L"1-3-5", 3, 5, InputMode::Cell, ' ',
          L"", false, [](int r, int c) {
              if (r == 0) return c == 2;
              if (r == 1) return c >= 1 && c <= 3;
              return c >= 0 && c <= 4;
          },
          [] { return std::static_pointer_cast<bgf::Board<char>>(std::make_shared<PyramidXOBoard>()); },
          [](const std::string& n, char s, bgf::PlayerType t) -> std::shared_ptr<bgf::Player<char>> {
              if (t != bgf::PlayerType::HUMAN) return std::make_shared<PyramidXOMinimaxPlayer>(n, s);
              return plainHuman(n, s);
          }, true },
        { L"Numerical XO", L"Odd against even, make a line of 15", L"3x3", 3, 3, InputMode::Letter, ' ',
          L"123456789", false, nullptr,
          [] { return std::static_pointer_cast<bgf::Board<char>>(std::make_shared<NumericalCharBoard>()); },
          [](const std::string& n, char s, bgf::PlayerType t) -> std::shared_ptr<bgf::Player<char>> {
              if (t != bgf::PlayerType::HUMAN) return std::make_shared<GuiBot>(n, s, nullptr, false, L"123456789");
              return plainHuman(n, s);
          }, true },
        { L"Obstacles XO", L"Two new blocks every round, four in a row wins", L"6x6", 6, 6, InputMode::Cell, ' ',
          L"", false, nullptr,
          [] { return std::static_pointer_cast<bgf::Board<char>>(std::make_shared<ObstacleBoard>()); },
          [](const std::string& n, char s, bgf::PlayerType t) -> std::shared_ptr<bgf::Player<char>> {
              if (t != bgf::PlayerType::HUMAN) return std::make_shared<ObstacleMinimaxPlayer>(n, s);
              return plainHuman(n, s);
          }, true }
    };
    return games;
}

Match startMatch(GameInfo const& info,
                 std::string const& p1Name,
                 std::string const& p2Name,
                 bgf::PlayerType opponent,
                 char humanSymbol)
{
    Match m;
    m.board = info.makeBoard();
    if (humanSymbol == 'O') {
        m.players[0] = info.makePlayer(p2Name, 'X', opponent);
        m.players[1] = info.makePlayer(p1Name, 'O', bgf::PlayerType::HUMAN);
    } else {
        m.players[0] = info.makePlayer(p1Name, 'X', bgf::PlayerType::HUMAN);
        m.players[1] = info.makePlayer(p2Name, 'O', opponent);
    }
    return m;
}

} // namespace catalog
