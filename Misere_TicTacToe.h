#ifndef MISERE_TICTACTOE_H
#define MISERE_TICTACTOE_H

#include "BoardGame_Framework.h"
#include <array>
#include <memory>
#include <optional>
#include <string>
#include <vector>

using namespace std;
using namespace bgf;

//Game rules
class MisereTicTacToeBoard : public Board<char>
{
public:
    MisereTicTacToeBoard();

    bool update_board(const Move<char>& move) override;

    bool is_win(const Player<char>& player) const override;
    bool is_lose(const Player<char>& player) const override;
    bool is_draw(const Player<char>& player) const override;

    vector<Move<char>> get_valid_moves(char symbol) const override;
};

//player setup & human input
class MisereTicTacToeUI : public ConsoleUI<char>
{
public:
    MisereTicTacToeUI();

    array<shared_ptr<Player<char>>, 2> setup_players() override;

    optional<Move<char>> get_human_move(
        const Player<char>& player) override;
};

#endif
