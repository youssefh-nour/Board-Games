#pragma once

#include "BoardGame_Framework.h"
#include <array>
#include <memory>
#include <string>
#include <vector>

namespace bgf {

    class FourByFourBoard : public Board<char> {
    private:
        char blank_symbol;

        bool has_three_in_line(char sym) const;
        bool has_any_move(char sym) const;

    public:
        FourByFourBoard(char blank = ' ');

        bool update_board(const Move<char>& move) override;
        bool undo_move(const Move<char>& move) override;
        bool is_win(const Player<char>& player) const override;
        bool is_draw(const Player<char>& player) const override;
        std::vector<Move<char>> get_valid_moves(char symbol) const override;
        std::unique_ptr<Board<char>> clone() const override;
    };

    class FourByFourSmartPlayer : public Player<char> {
    private:
        char opponent_symbol() const;
        int evaluate_board(const Board<char>& sim_board) const;
        int minimax(Board<char>& sim_board, int depth, int max_depth, bool is_maximizing, int alpha, int beta) const;

    public:
        FourByFourSmartPlayer(std::string name, char symbol);

        std::optional<Move<char>> choose_move() override;
    };

    class FourByFourConsoleUI : public ConsoleUI<char> {
    public:
        FourByFourConsoleUI();

        std::array<std::shared_ptr<Player<char>>, 2> setup_players() override;
        std::optional<Move<char>> get_human_move(const Player<char>& player) override;
    };

}