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

    bool undo_move(const Move<char>& move) override;
    unique_ptr<Board<char>> clone() const override;
    vector<Move<char>> get_valid_moves(char symbol) const override;
};

//Smart AI player
class MisereSmartPlayer : public Player<char>
{
private:
    char opponent_symbol() const;
    int minimax(Board<char>& sim_board, int depth, bool is_maximizing, int alpha, int beta) const;

public:
    MisereSmartPlayer(string name, char symbol);

    optional<Move<char>> choose_move() override;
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
