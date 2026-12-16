

#ifndef NUMERICALTICTAKTOE_NUMERICALBOARD_H
#define NUMERICALTICTAKTOE_NUMERICALBOARD_H

#include "BoardGame_Framework.h"

class NumericalBoard : public bgf::Board<int> {
public:
    NumericalBoard();
    bool update_board(const bgf::Move<int>& move) override;
    bool undo_move(const bgf::Move<int>& move) override;
    bool is_win(const bgf::Player<int>& player) const override;
    bool is_draw(const bgf::Player<int>& player) const override;
    std::unique_ptr<bgf::Board<int>> clone() const override;
    std::vector<bgf::Move<int>> get_valid_moves(int symbol) const override;

private:
    bool has_number(int number) const;
    bool has_line_sum_15() const;
};

class NumericalSmartPlayer : public bgf::Player<int> {
private:
    int opponent_symbol() const;
    int evaluate_board(const bgf::Board<int>& sim_board) const;
    int minimax(bgf::Board<int>& sim_board, int depth, int max_depth, bool is_maximizing, int alpha, int beta) const;

public:
    NumericalSmartPlayer(std::string name, int symbol);

    std::optional<bgf::Move<int>> choose_move() override;
};

#endif

