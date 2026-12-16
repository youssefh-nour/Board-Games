#ifndef GAME_3_G3_5X5_TIC_TAC_TOE_H
#define GAME_3_G3_5X5_TIC_TAC_TOE_H
#pragma once

#include <array>
#include <memory>
#include <optional>
#include <vector>
#include "BoardGame_Framework.h"
class G3_5x5_tic_tac_toe : public bgf::Board<char> {
private:
    char blank = '.';

    int count_sequences(char sym) const;
    char opponent_symbol(char sym) const;

public:
    G3_5x5_tic_tac_toe();

    bool update_board(const bgf::Move<char>& move) override;
    bool is_win(const bgf::Player<char>& player) const override;
    bool is_lose(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
};

class G3_5x5_tic_tac_toe_UI : public bgf::ConsoleUI<char> {
public:
    G3_5x5_tic_tac_toe_UI();

    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};
#endif
