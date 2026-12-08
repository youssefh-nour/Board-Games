

#ifndef NUMERICALTICTAKTOE_NUMERICALUI_H
#define NUMERICALTICTAKTOE_NUMERICALUI_H

#endif
#pragma once
#include "framework.h"

class NumericalUI : public bgf::ConsoleUI<int> {
public:
    NumericalUI();
    std::array<std::shared_ptr<bgf::Player<int>>, 2> setup_players() override;
    std::optional<bgf::Move<int>> get_human_move(const bgf::Player<int>& player) override;
};