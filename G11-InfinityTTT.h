#pragma once
#include "BoardGame_Framework.h"
#include <queue>
#include <utility>

class InfinityTTT_Board : public bgf::Board<char> {
private:
    std::queue<std::pair<int, int>> history;
    bool check_win(char sym) const;

public:
    InfinityTTT_Board();

    bool update_board(const bgf::Move<char>& move) override;
    bool is_win(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;
    std::unique_ptr<bgf::Board<char>> clone() const override;
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
};

class InfinityTTT_SmartPlayer : public bgf::Player<char> {
private:
    char opponent_symbol() const;
    int evaluate_board(const bgf::Board<char>& sim_board) const;
    int minimax(const bgf::Board<char>& sim_board, int depth, int max_depth, bool is_maximizing, int alpha, int beta) const;

public:
    InfinityTTT_SmartPlayer(std::string name, char symbol);

    std::optional<bgf::Move<char>> choose_move() override;
};

class InfinityTTT_UI : public bgf::ConsoleUI<char> {
public:
    InfinityTTT_UI();

    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};