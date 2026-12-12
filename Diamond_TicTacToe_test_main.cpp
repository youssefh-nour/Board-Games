/*
To test, paste in terminal:
g++ -std=c++17 Diamond_TicTacToe_test_main.cpp Diamond_TicTacToe.cpp -o DiamondGame
.\DiamondGame.exe
*/
#include "BoardGame_Framework.h"
#include "Diamond_TicTacToe.h"
#include <memory>

using namespace std;

int main()
{
    auto ui = make_shared<DiamondTicTacToeUI>();
    auto board = make_shared<DiamondTicTacToeBoard>();

    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();

    return 0;
}
