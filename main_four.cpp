#include "Four_XO_Game.h"
#include <memory>

int main() {
    auto board = std::make_shared<FourXOBoard>();
    auto ui = std::make_shared<FourXOConsoleUI>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> engine(board, players, ui);
    engine.run();
    return 0;
}