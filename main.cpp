#include <iostream>
#include "NumericalBoard.h"
#include "NumericalUI.h"

int main() {
    auto board = std::make_shared<NumericalBoard>();
    auto ui = std::make_shared<NumericalUI>();
    auto players = ui->setup_players();

    bgf::GameEngine<int> engine(board, players, ui);
    engine.run();

    return 0;
}
using namespace std;
// TIP To <b>Run</b> code, press <shortcut actionId="Run"/> or click the <icon src="AllIcons.Actions.Execute"/> icon in the gutter.
