#include "Memory_XO_Board.h"
#include"BoardGame_Framework.h"
#include <memory>
#include<optional>

int main() {
    auto board = std::make_shared<MemoryXOBoard>();
    auto ui = std::make_shared<MemoryXOConsoleUI>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> engine(board, players, ui);
    engine.run();
    return 0;
}
