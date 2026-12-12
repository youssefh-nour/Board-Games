//to test, paste in terminal:
//g++ -std=c++17 Misere_TicTacToe_test_main.cpp Misere_TicTacToe.cpp -o MisereGame
//./MisereGame

#include "BoardGame_Framework.h"
#include "Misere_TicTacToe.h"
#include <memory>

using namespace std;

int main()
{
    auto ui = make_shared<MisereTicTacToeUI>();
    auto board = make_shared<MisereTicTacToeBoard>();

    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();

    return 0;
}
