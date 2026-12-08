

#ifndef NUMERICALTICTAKTOE_NUMERICALBOARD_H
#define NUMERICALTICTAKTOE_NUMERICALBOARD_H
#endif
#pragma once#pragma once
#include "framework.h"

class NumericalBoard : public bgf::Board<int> {
public:
    NumericalBoard();
    bool update_board(const bgf::Move<int>& move) override;
    bool is_win(const bgf::Player<int>& player) const override;
    bool is_draw(const bgf::Player<int>& player) const override;
    std::vector<bgf::Move<int>> get_valid_moves(int symbol) const override;

private:
    bool has_number(int number) const;
    bool has_line_sum_15() const;
};

