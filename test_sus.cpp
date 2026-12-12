#include "SUS_Game.h"
#include <array>
#include <iostream>
#include <memory>

int main() {
    auto board = std::make_shared<SUS_Board>('S', 'U');
    auto ui = std::make_shared<SUS_UI>();

    auto players = ui->setup_players();

    bgf::GameEngine<char> engine(board, players, ui);
    engine.run();

    std::cout << "\nFinal Score -> "
              << players[0]->get_name() << ": " << board->get_p1_score()
              << " | "
              << players[1]->get_name() << ": " << board->get_p2_score() << "\n";

    return 0;
}