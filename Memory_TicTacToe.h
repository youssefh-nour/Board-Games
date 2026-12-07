#ifndef MEMORY_TICTACTOE_H
#define MEMORY_TICTACTOE_H

#include "BoardGame_Framework.h"
#include <array>
#include <memory>
#include <optional>
#include <string>
#include <vector>

using namespace std;
using namespace bgf;

// The board class contains the rules of Memory Tic-Tac-Toe.
class MemoryTicTacToeBoard : public Board<char>
{
public:
    MemoryTicTacToeBoard();

    bool update_board(const Move<char>& move) override;
    bool is_win(const Player<char>& player) const override;
    bool is_draw(const Player<char>& player) const override;

    vector<vector<char>> get_display_matrix() const override;
    vector<Move<char>> get_valid_moves(char symbol) const override;
};

// The UI class handles player setup and human input.
class MemoryTicTacToeUI : public ConsoleUI<char>
{
public:
    MemoryTicTacToeUI();

    array<shared_ptr<Player<char>>, 2> setup_players() override;
    optional<Move<char>> get_human_move(const Player<char>& player) override;
};

#endif