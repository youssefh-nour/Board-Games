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
    bool undo_move(const bgf::Move<char>& move) override;
    bool is_win(const bgf::Player<char>& player) const override;
    bool is_lose(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;
    std::unique_ptr<bgf::Board<char>> clone() const override;
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
};

class G3_5x5_SmartPlayer : public bgf::Player<char> {
private:
    char opponent_symbol() const;
    int evaluate_board(const bgf::Board<char>& sim_board) const;
    int minimax(bgf::Board<char>& sim_board, int depth, int max_depth, bool is_maximizing, int alpha, int beta) const;

public:
    G3_5x5_SmartPlayer(std::string name, char symbol);

    std::optional<bgf::Move<char>> choose_move() override;
};

class G3_5x5_tic_tac_toe_UI : public bgf::ConsoleUI<char> {
public:
    G3_5x5_tic_tac_toe_UI();

    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};
#endif
