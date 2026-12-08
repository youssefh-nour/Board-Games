#include <iostream>
#include <string>
#include <vector>
#include <functional>
#include <memory>

#include "BoardGame_Framework.h"
#include "Memory_TicTacToe.h"
#include "NumericalBoard.h"
#include "NumericalUI.h"

using namespace std;

template <typename BoardT, typename UIT, typename T>
void launch_game() {
    auto board = make_shared<BoardT>();
    auto ui = make_shared<UIT>();
    auto players = ui->setup_players();
    bgf::GameEngine<T> engine(board, players, ui);
    engine.run();
}

struct GameEntry {
    string name;
    function<void()> run;
};

int main() {
    vector<GameEntry> games = {
        {"Memory Tic-Tac-Toe",    launch_game<MemoryTicTacToeBoard, MemoryTicTacToeUI, char>},
        {"Numerical Tic-Tac-Toe", launch_game<NumericalBoard, NumericalUI, int>}
    };

    int exit_option = static_cast<int>(games.size()) + 1;

    while (true) {
        cout << "\n===============================" << endl;
        cout << "        Board Games Menu       " << endl;
        cout << "===============================" << endl;
        for (size_t i = 0; i < games.size(); ++i) {
            cout << (i + 1) << ". " << games[i].name << endl;
        }
        cout << exit_option << ". Exit" << endl;
        cout << "Enter your choice: ";

        string line;
        getline(cin >> ws, line);

        int choice;
        try {
            choice = stoi(line);
        } catch (...) {
            choice = -1;
        }

        if (choice >= 1 && choice <= static_cast<int>(games.size())) {
            games[choice - 1].run();
        }
        else if (choice == exit_option) {
            cout << "Exiting program. Goodbye!" << endl;
            break;
        }
        else {
            cout << "Invalid choice! Please select a valid option from 1 to " << exit_option << "." << endl;
        }
    }

    return 0;
}