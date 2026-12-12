#include "Numerical_Game.h"
#include <array>
#include <iostream>
#include <memory>

int main() {
    auto board = std::make_shared<Numerical_Board>();
    auto ui = std::make_shared<Numerical_UI>(board);

    auto players = ui->setup_players();

    bgf::GameEngine<int> engine(board, players, ui);
    engine.run();

    return 0;
}