#pragma once

#include "BoardGame_Framework.h"
#include <array>
#include <memory>
#include <string>
#include <vector>

namespace bgf {

    class PyramidBoard : public Board<char> {
    private:
        char blank_symbol;
        char void_symbol;

        bool is_pyramid_cell(int r, int c) const;
        bool check_line(char sym, int r1, int c1, int r2, int c2, int r3, int c3) const;
        bool has_win_line(char sym) const;

    public:
        PyramidBoard(char blank = '.', char void_cell = ' ');

        bool update_board(const Move<char>& move) override;
        bool undo_move(const Move<char>& move) override;
        bool is_win(const Player<char>& player) const override;
        bool is_draw(const Player<char>& player) const override;
        std::vector<Move<char>> get_valid_moves(char symbol) const override;
        std::unique_ptr<Board<char>> clone() const override;
    };

    class PyramidSmartPlayer : public Player<char> {
    private:
        char opponent_symbol() const;
        int minimax(Board<char>& sim_board, int depth, bool is_maximizing, int alpha, int beta) const;

    public:
        PyramidSmartPlayer(std::string name, char symbol);

        std::optional<Move<char>> choose_move() override;
    };

    class PyramidConsoleUI : public ConsoleUI<char> {
    public:
        PyramidConsoleUI();

        void display_board_matrix(const std::vector<std::vector<char>>& matrix) const override;
        std::array<std::shared_ptr<Player<char>>, 2> setup_players() override;
        std::optional<Move<char>> get_human_move(const Player<char>& player) override;
    };

}