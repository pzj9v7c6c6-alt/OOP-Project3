# OOP-Project3: Board Games on a Shared Framework

A C++ console project for the Object-Oriented Programming course. Two complete board games
run on top of one small, reusable framework, and a single text menu is the only entry point.

| Game | Board | Special rule |
|---|---|---|
| **Memory XO** | 3 x 3 | Placed symbols are hidden as `?`. You have to remember who played where. |
| **Infinity Game** | 3 x 3 | Each player may keep only 3 pieces. The 4th move erases that player's oldest one, so the game never ends in a draw. |

---

## 1. Files

| File | What it holds |
|---|---|
| `BoardGame_Framework.h` | The whole framework, header-only, inside `namespace bgf`. Nothing in it knows about any specific game. |
| `Memory_XO_Board.h` / `.cpp` | The Memory XO board, its minimax player, its console UI, and `RunMemoryXO()`. |
| `InfinityGame.h` | The Infinity board, its random player, its minimax player, its console UI, and `RunInfinityGame()`. |
| `OOP_Project3.cpp` | `main()`, the main menu. |
| `OOP_Project3.sln` / `.vcxproj` | Visual Studio solution and project. |

---

## 2. The framework (`bgf`)

Everything is built on five pieces. Each game supplies only the parts that are different.

### `Move<T>`
One move: `(x, y, symbol)`. It also carries an optional `origin`, the square a piece came
from, which is there for piece-moving games such as 4x4 Tic-Tac-Toe. Both games here use the
plain form, so `origin` stays empty.

### `Board<T>` (abstract)
Holds `rows`, `columns`, the cell matrix and `n_moves`. Three methods are pure virtual, so a
game cannot exist without answering them:

```cpp
virtual bool update_board(const Move<T>& move) = 0;   // apply a move
virtual bool is_win(const Player<T>& player) const = 0;
virtual bool is_draw(const Player<T>& player) const = 0;
```

Everything else is optional and has a safe default, which is why a simple game only writes the
three above:

| Method | Default | Why it is virtual |
|---|---|---|
| `is_lose(player)` | `false` | Games where losing is not the mirror of winning. |
| `undo_move(move)` | `false` | Needed by minimax search and by the Infinity take-back rule. |
| `clone()` | `nullptr` | Lets the AI play on a copy of the board instead of the real one. |
| `get_valid_moves(symbol)` | `{}` | Lets random and AI players enumerate their options. |
| `get_display_matrix()` | the real board | Memory XO overrides it to hide the cells. |

### `Player<T>`
Name, symbol, and a `PlayerType` of `HUMAN`, `RANDOM` or `AI`. It keeps a **non-owning**
pointer to the board so a computer player can read it without owning it. `choose_move()` returns
`std::nullopt` by default, that default is exactly what a human player needs, because the UI
collects the move instead.

`RandomPlayer<T>` is the ready-made version: it takes `get_valid_moves()` and picks one at random.

### `UI<T>` and `ConsoleUI<T>`
The rules never print and never read input. `UI<T>` is the contract
(`display_message`, `display_board_matrix`, `setup_players`, `get_human_move`), and
`ConsoleUI<T>` implements it with `std::cout` / `std::cin`. `ConsoleUI` already contains the
"enter your name" and "choose 1-Human / 2-Random / 3-Smart AI" prompts, so a new console game
inherits them for free. Swapping in a graphical UI later means writing one more `UI<T>` subclass
and changing nothing else.

### `GameEngine<T>`
The referee. It owns the board, the two players and the UI, and it decides whose turn it is.

* `submit_move(move)`, applies the move, then checks win / lose / draw, then passes the turn.
* `step_ai()`, lets a computer player move on its own (handy for a GUI where a click starts a turn).
* `run()`, the blocking console loop: show the board, ask the current player for a move, reject it
  and ask again while it is invalid, redraw, and stop when the game is over.

---

## 3. The main menu, and how it launches the games

`main()` in `OOP_Project3.cpp` is deliberately tiny. It knows the *names* of the games and nothing
else about them.

```cpp
#include "Memory_XO_Board.h"
#include "InfinityGame.h"

int main()
{
    int choice;

    do
    {
        cout << "========== MAIN MENU ==========\n";
        cout << "1. Memory XO\n";
        cout << "2. Infinity Game\n";
        cout << "0. Exit\n";

        cout << "\nEnter your choice: ";
        cin >> choice;

        switch (choice)
        {
        case 1: RunMemoryXO();     break;
        case 2: RunInfinityGame(); break;
        case 0: cout << "Thank you for playing!\n"; break;
        default: cout << "Invalid choice! Try again.\n";
        }

    } while (choice != 0);
}
```

How it works:

1. **A `do ... while` loop**, so the menu is printed at least once and comes back after every game.
2. **`cin >> choice`** reads the number. If the user types something that is not a number, `cin`
   fails and `choice` keeps its previous value; the `default` branch prints the error message and
   the loop shows the menu again.
3. **`switch`** turns the number into one call. Each case is one line.
4. **`case 0`** prints the goodbye line, and the `while (choice != 0)` condition then ends the loop.
5. **The default branch** keeps the program alive on a wrong entry instead of closing the window.

### The link between the menu and a game

The menu does not build boards or players. Each game file exposes one free function:

```cpp
void RunMemoryXO();          // declared at the end of Memory_XO_Board.h
void RunInfinityGame();      // defined at the end of InfinityGame.h
```

and each one does the same four steps:

```cpp
void RunMemoryXO()
{
    auto board   = std::make_shared<MemoryXOBoard>();        // 1. the game's own board
    auto ui      = std::make_shared<MemoryXOConsoleUI>();    // 2. the game's own UI
    auto players = ui->setup_players();                      // 3. ask for names and player types
    bgf::GameEngine<char> engine(board, players, ui);        // 4. hand everything to the engine
    engine.run();                                            //    and play
}
```

That is the whole coupling. `main()` never includes a board or a player class, it only calls
`RunX()`. Adding a third game means writing its board / player / UI, adding `RunThirdGame()`, and
adding two lines to the menu. Nothing else in the project changes.

### Flow of one game

```
main()                         RunX()                      GameEngine::run()
  |                              |                              |
  |-- user picks 1 ------------->|                              |
  |                              |-- make board                 |
  |                              |-- make UI                    |
  |                              |-- ui->setup_players()        |
  |                              |     (name + Human/Random/AI) |
  |                              |-- GameEngine(board,players,ui)
  |                              |-- engine.run() ------------->|
  |                              |                              |-- display board
  |                              |                              |-- loop:
  |                              |                              |     human  -> ui->get_human_move()
  |                              |                              |     random -> RandomPlayer
  |                              |                              |     AI     -> MinimaxPlayer
  |                              |                              |     submit_move() checks win/draw
  |                              |<-- returns when over --------|
  |<-- menu shown again ---------|                              |
```

---

## 4. Memory XO

* 3 x 3 board, normal XO winning lines.
* The board underneath is a normal XO board, but `get_display_matrix()` shows every played cell as
  `?` and only reveals the real symbols once the game is finished (a line exists, or 9 moves are
  played). The engine and the AI always read the true matrix, so the AI plays perfectly while the
  human has to remember.
* `MemoryXOMinimaxPlayer` searches the real board with minimax, so a Smart AI opponent never loses.
* `MemoryXOConsoleUI` supplies the two players and reads `row column` from the keyboard.

## 5. Infinity Game

* 3 x 3 board, but each player is allowed only **three** pieces on the board at a time.
  Every player has a `deque` of their own moves; when a fourth move is made, the oldest square of
  that player is cleared and pushed onto a `stack` so `undo_move()` can put it back.
* `is_draw()` always returns `false`, the board can never fill up, so the game continues until
  somebody makes a line. That is where the name comes from.
* `InfinityRandomPlayer` picks any free square.
* `InfinityMinimaxPlayer` searches to `MAX_DEPTH = 10` and scores positions with `evaluate_board()`
  (two of your symbols plus one empty in a line is worth +5, the same for the opponent is -5),
  because a full search of an endless game is impossible.

---

## 6. Build and run

1. Open `OOP_Project3.sln` in Visual Studio.
2. Pick `Debug` and `x64` (or `Win32`) in the toolbar.
3. Press **Ctrl + F5** (Start Without Debugging) so the console window stays open at the end.
4. Choose `1` or `2` in the menu, answer the name and player-type prompts, and play.

---

## 7. OOP concepts used

| Concept | Where |
|---|---|
| Abstraction | `bgf::Board`, `bgf::Player`, `bgf::UI` are abstract classes with pure virtual methods. |
| Inheritance | `MemoryXOBoard` and `InfinityGame` derive from `bgf::Board<char>`; the players derive from `bgf::Player<char>`; the UIs derive from `bgf::ConsoleUI<char>`. |
| Polymorphism | `GameEngine` calls `update_board`, `is_win`, `choose_move` and `get_display_matrix` through base-class pointers, so the same engine runs both games. |
| Encapsulation | Board state is `protected` and reached through getters; `n_moves` is only changed by the board itself. |
| Templates | The whole framework is templated on the cell type `T`; both games use `char`, but the framework is not limited to it. |
| Smart pointers | `std::shared_ptr` for the board, players and UI, `std::unique_ptr` returned by `clone()`, and `std::optional` for "there may be no move". |
| Separation of concerns | Rules live in the board, turn order in the engine, and input/output in the UI. |
