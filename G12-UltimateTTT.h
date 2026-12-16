#pragma once
#include "BoardGame_Framework.h"

class UltimateTTT_Board : public bgf::Board<char> {
private:
    char main_board[3][3];
    int next_bx = -1;
    int next_by = -1;

    bool check_small_win(int bx, int by, char sym) const;
    bool is_small_full(int bx, int by) const;
    bool is_small_playable(int bx, int by) const;
    bool check_main_win(char sym) const;

public:
    UltimateTTT_Board();

    int get_next_bx() const;
    int get_next_by() const;
    char get_main_cell(int r, int c) const;

    bool update_board(const bgf::Move<char>& move) override;
    bool is_win(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;
    std::unique_ptr<bgf::Board<char>> clone() const override;
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
};

class UltimateTTT_SmartPlayer : public bgf::Player<char> {
private:
    char opponent_symbol() const;
    int evaluate_board(const UltimateTTT_Board& sim_board) const;
    int minimax(const UltimateTTT_Board& sim_board, int depth, int max_depth, bool is_maximizing, int alpha, int beta) const;

public:
    UltimateTTT_SmartPlayer(std::string name, char symbol);

    std::optional<bgf::Move<char>> choose_move() override;
};

class UltimateTTT_UI : public bgf::ConsoleUI<char> {
public:
    UltimateTTT_UI();

    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};