#include <iostream>

#include "Memory_XO_Board.h"
#include "InfinityGame.h"

using namespace std;

int  main()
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
        case 1:
            RunMemoryXO();
            break;

        case 2:
            RunInfinityGame();
            break;

        case 0:
            cout << "Thank you for playing!\n";
            break;

        default:
            cout << "Invalid choice! Try again.\n";
        }

    } while (choice != 0);
}
