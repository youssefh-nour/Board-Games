#pragma once

#include "BoardGame_Framework.h"
#include <array>
#include <memory>
#include <random>
#include <string>
#include <vector>

namespace bgf {

    class ObstaclesBoard : public Board<char> {
    private:
        char blank_symbol;
        char obstacle_symbol;
        int completed_turns_in_round;
        mutable std::mt19937 rng;

        bool check_four_in_line(char sym) const;
        void add_random_obstacles(int count);

    public:
        ObstaclesBoard(char blank = ' ', char obstacle = '#');

        bool update_board(const Move<char>& move) override;
        bool is_win(const Player<char>& player) const override;
        bool is_draw(const Player<char>& player) const override;
        std::vector<Move<char>> get_valid_moves(char symbol) const override;
        std::unique_ptr<Board<char>> clone() const override;
    };

    class ObstaclesSmartPlayer : public Player<char> {
    private:
        char opponent_symbol() const;
        static bool has_four_in_line(const std::vector<std::vector<char>>& grid, char sym);
        int evaluate_grid(const std::vector<std::vector<char>>& grid) const;

    public:
        ObstaclesSmartPlayer(std::string name, char symbol);

        std::optional<Move<char>> choose_move() override;
    };

    class ObstaclesConsoleUI : public ConsoleUI<char> {
    public:
        ObstaclesConsoleUI();

        std::array<std::shared_ptr<Player<char>>, 2> setup_players() override;
        std::optional<Move<char>> get_human_move(const Player<char>& player) override;
    };

}