#ifndef DIAMOND_TICTACTOE_H
#define DIAMOND_TICTACTOE_H

#include "BoardGame_Framework.h"
#include <array>
#include <memory>
#include <optional>
#include <string>
#include <vector>

using namespace std;
using namespace bgf;

//Rules & board representation
class DiamondTicTacToeBoard : public Board<char>
{
public:
    DiamondTicTacToeBoard();

    bool update_board(const Move<char>& move) override;

    bool is_win(const Player<char>& player) const override;
    bool is_draw(const Player<char>& player) const override;

    bool undo_move(const Move<char>& move) override;
    unique_ptr<Board<char>> clone() const override;
    vector<Move<char>> get_valid_moves(char symbol) const override;

private:
    bool is_valid_cell(int row, int column) const;
};

//Smart AI player
class DiamondSmartPlayer : public Player<char>
{
private:
    char opponent_symbol() const;
    int evaluate_board(const Board<char>& sim_board) const;
    int minimax(Board<char>& sim_board, int depth, int max_depth, bool is_maximizing, int alpha, int beta) const;

public:
    DiamondSmartPlayer(string name, char symbol);

    optional<Move<char>> choose_move() override;
};

//Player setup & input handling
class DiamondTicTacToeUI : public ConsoleUI<char>
{
public:
    DiamondTicTacToeUI();

    array<shared_ptr<Player<char>>, 2> setup_players() override;

    optional<Move<char>> get_human_move(
        const Player<char>& player) override;
};

#endif
