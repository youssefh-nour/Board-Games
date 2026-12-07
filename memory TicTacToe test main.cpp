//to run test:
//g++ -std=c++17 "memory TicTacToe test main.cpp" Memory_TicTacToe.cpp -o MemoryGame
//./MemoryGame

#include "BoardGame_Framework.h"
#include "Memory_TicTacToe.h"
#include <memory>

using namespace std;

int main()
{
    auto ui = make_shared<MemoryTicTacToeUI>();
    auto board = make_shared<MemoryTicTacToeBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();

    return 0;
}