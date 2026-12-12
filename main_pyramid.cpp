#include "Pyramid_XO_Game.h"
#include <memory>

int main() {
    auto board = std::make_shared<PyramidXOBoard>();
    auto ui = std::make_shared<PyramidXOConsoleUI>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> engine(board, players, ui);
    engine.run();
    return 0;
}