#include "FourInARow_Game.h"
#include <iostream>
#include <memory>

int main() {
    auto board = std::make_shared<FourInARow_Board>();
    auto ui = std::make_shared<FourInARow_UI>();

    auto players = ui->setup_players();

    bgf::GameEngine<char> engine(board, players, ui);
    engine.run();

    return 0;
}