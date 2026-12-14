// Board Game Suite - the console menu.
// Build: g++ -std=c++17 -O2 -I. main.cpp games/four/FourInARow_Game.cpp games/fourbyfour/Four_XO_Game.cpp games/memory/Memory_XO_Board.cpp games/numerical/Numerical_Game.cpp games/obstacles/Obstacles_Game.cpp games/pyramid/Pyramid_XO_Game.cpp -o xo
// (Word Tic-Tac-Toe reads dic.txt from the working directory.)

#include <cctype>
#include <iostream>
#include <memory>
#include <optional>
#include <string>

#include "games/memory/Memory_XO_Board.h"
#include "games/infinity/InfinityGame.h"
#include "games/five/FiveByFive.h"
#include "games/word/Word_Tic_Tac_Toe.h"
#include "games/sus/SusGame.h"
#include "games/smart/SmartBots.h"
#include "games/four/FourInARow_Game.h"
#include "games/misere/XO_Misere.h"
#include "games/diamond/XO_Diamond.h"
#include "games/fourbyfour/Four_XO_Game.h"
#include "games/pyramid/Pyramid_XO_Game.h"
#include "games/numerical/Numerical_Game.h"
#include "games/obstacles/Obstacles_Game.h"

using namespace std;

// FiveByFive, Word, SUS and Obstacles have no console UI of their own, so they
// share this one: name, opponent, then a move per turn.
template <class Bot>
class PlainUI : public bgf::ConsoleUI<char> {
    string letters;

public:
    explicit PlainUI(string symbols = "") : bgf::ConsoleUI<char>(3), letters(move(symbols)) {}

    array<shared_ptr<bgf::Player<char>>, 2> setup_players() override {
        string name, other = "Player 2";
        cout << "Your name: ";
        getline(cin >> ws, name);
        if (name.empty()) name = "Player";
        cout << "Opponent 1) human 2) random 3) smart AI: ";
        int pick = 1;
        cin >> pick;
        cin.ignore(10000, '\n');

        shared_ptr<bgf::Player<char>> foe;
        if (pick == 3) foe = make_shared<Bot>("Computer", 'O');
        else if (pick == 2) foe = make_shared<bgf::RandomPlayer<char>>("Computer", 'O');
        else {
            cout << "Player 2 name: ";
            getline(cin, other);
            if (other.empty()) other = "Player 2";
            foe = make_shared<bgf::Player<char>>(other, 'O', bgf::PlayerType::HUMAN);
        }
        return { make_shared<bgf::Player<char>>(name, 'X', bgf::PlayerType::HUMAN), foe };
    }

    optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override {
        int x = 0, y = 0;
        char ch = player.get_symbol();
        cout << player.get_name() << " (" << ch << ") row col";
        if (!letters.empty()) cout << " letter";
        cout << ": ";
        if (!(cin >> x >> y)) { cin.clear(); cin.ignore(10000, '\n'); return nullopt; }
        if (!letters.empty() && !(cin >> ch)) { cin.clear(); cin.ignore(10000, '\n'); return nullopt; }
        return bgf::Move<char>(x, y, static_cast<char>(toupper(ch)));
    }
};

void RunMemoryXO() {
    auto board = make_shared<MemoryXOBoard>();
    auto ui = make_shared<MemoryXOConsoleUI>();
    auto players = ui->setup_players();
    bgf::GameEngine<char> engine(board, players, ui);
    engine.run();
}

// InfinityGame.h already defines RunInfinityGame() the same way, so it is used as is.

void RunFiveByFive() {
    auto board = make_shared<FivebyFiveBoard>();
    auto ui = make_shared<PlainUI<FiveByFiveSmartPlayer>>();
    auto players = ui->setup_players();
    bgf::GameEngine<char> engine(board, players, ui);
    engine.run();
}

void RunWordTicTacToe() {
    auto board = make_shared<Word_Tic_Tac_Toe>();
    auto ui = make_shared<PlainUI<WordSmartPlayer>>("ABCDEFGHIJKLMNOPQRSTUVWXYZ");
    auto players = ui->setup_players();
    bgf::GameEngine<char> engine(board, players, ui);
    engine.run();
}

void RunSUS() {
    auto board = make_shared<SusGame>();
    auto ui = make_shared<PlainUI<SusSmartPlayer>>("SU");
    auto players = ui->setup_players();
    bgf::GameEngine<char> engine(board, players, ui);
    engine.run();
}

void RunFourInARow() {
    auto board = make_shared<FourInARow_Board>();
    auto ui = make_shared<FourInARow_UI>();
    auto players = ui->setup_players();
    bgf::GameEngine<char> engine(board, players, ui);
    engine.run();
}

void RunMisereXO() {
    auto board = make_shared<MisereGame>();
    auto ui = make_shared<MisereConsoleUI>();
    auto players = ui->setup_players();
    bgf::GameEngine<char> engine(board, players, ui);
    engine.run();
}

void RunDiamondXO() {
    auto board = make_shared<DiamondGame>();
    auto ui = make_shared<DiamondConsoleUI>();
    auto players = ui->setup_players();
    bgf::GameEngine<char> engine(board, players, ui);
    engine.run();
}

void RunFourByFourSlide() {
    auto board = make_shared<FourXOBoard>();
    auto ui = make_shared<FourXOConsoleUI>();
    auto players = ui->setup_players();
    bgf::GameEngine<char> engine(board, players, ui);
    engine.run();
}

void RunPyramidXO() {
    auto board = make_shared<PyramidXOBoard>();
    auto ui = make_shared<PyramidXOConsoleUI>();
    auto players = ui->setup_players();
    bgf::GameEngine<char> engine(board, players, ui);
    engine.run();
}

// the numbers game plays on its own int board, not on char
void RunNumericalXO() {
    auto board = make_shared<Numerical_Board>();
    auto ui = make_shared<Numerical_UI>(board);
    auto players = ui->setup_players();
    bgf::GameEngine<int> engine(board, players, ui);
    engine.run();
}

void RunObstaclesXO() {
    auto board = make_shared<ObstacleBoard>();
    auto ui = make_shared<PlainUI<ObstacleMinimaxPlayer>>();
    auto players = ui->setup_players();
    bgf::GameEngine<char> engine(board, players, ui);
    engine.run();
}

int main() {
    int choice;
    do {
        cout << "========== MAIN MENU ==========\n";
        cout << "1. Memory XO\n";
        cout << "2. Infinity XO\n";
        cout << "3. 5x5 Tic-Tac-Toe\n";
        cout << "4. Word Tic-Tac-Toe\n";
        cout << "5. SUS\n";
        cout << "6. Four in a Row\n";
        cout << "7. Misere XO\n";
        cout << "8. Diamond XO\n";
        cout << "9. 4x4 Slide\n";
        cout << "10. Pyramid XO\n";
        cout << "11. Numerical XO\n";
        cout << "12. Obstacles XO\n";
        cout << "0. Exit\n";
        cout << "\nEnter your choice: ";
        cin >> choice;
        if (!cin) break;                 // input ended
        switch (choice) {
        case 1: RunMemoryXO(); break;
        case 2: RunInfinityGame(); break;
        case 3: RunFiveByFive(); break;
        case 4: RunWordTicTacToe(); break;
        case 5: RunSUS(); break;
        case 6: RunFourInARow(); break;
        case 7: RunMisereXO(); break;
        case 8: RunDiamondXO(); break;
        case 9: RunFourByFourSlide(); break;
        case 10: RunPyramidXO(); break;
        case 11: RunNumericalXO(); break;
        case 12: RunObstaclesXO(); break;
        case 0: cout << "Thank you for playing!\n"; break;
        default: cout << "Invalid choice! Try again.\n";
        }
    } while (choice != 0);
    return 0;
}
