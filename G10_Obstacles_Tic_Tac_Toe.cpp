#include "G10_Obstacles_Tic_Tac_Toe.h"

#include "G10_Obstacles_Tic_Tac_Toe.h"
#include <iostream>
#include <limits>
#include <utility>

namespace bgf {

ObstaclesBoard::ObstaclesBoard(char blank, char obstacle)
    : Board<char>(6, 6, blank),
      blank_symbol(blank),
      obstacle_symbol(obstacle),
      completed_turns_in_round(0),
      rng(std::random_device{}()) {}

void ObstaclesBoard::add_random_obstacles(int count) {
    std::vector<std::pair<int, int>> free_cells;
    for (int r = 0; r < rows; ++r) {
        for (int c = 0; c < columns; ++c) {
            if (board[r][c] == blank_symbol) {
                free_cells.emplace_back(r, c);
            }
        }
    }

    int to_place = count;
    if (static_cast<int>(free_cells.size()) < to_place) {
        to_place = static_cast<int>(free_cells.size());
    }

    for (int i = 0; i < to_place; ++i) {
        std::uniform_int_distribution<int> dist(0, static_cast<int>(free_cells.size()) - 1);
        int idx = dist(rng);
        int r = free_cells[idx].first;
        int c = free_cells[idx].second;
        board[r][c] = obstacle_symbol;
        free_cells.erase(free_cells.begin() + idx);
    }
}

bool ObstaclesBoard::update_board(const Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    char sym = move.get_symbol();

    if (!in_bounds(x, y)) return false;
    if (board[x][y] != blank_symbol) return false;

    board[x][y] = sym;
    ++n_moves;
    ++completed_turns_in_round;

    if (!check_four_in_line(sym) && completed_turns_in_round == 2) {
        add_random_obstacles(2);
        completed_turns_in_round = 0;
    }

    return true;
}

bool ObstaclesBoard::check_four_in_line(char sym) const {
    for (int r = 0; r < rows; ++r) {
        for (int c = 0; c <= columns - 4; ++c) {
            if (board[r][c] == sym &&
                board[r][c + 1] == sym &&
                board[r][c + 2] == sym &&
                board[r][c + 3] == sym) {
                return true;
            }
        }
    }

    for (int c = 0; c < columns; ++c) {
        for (int r = 0; r <= rows - 4; ++r) {
            if (board[r][c] == sym &&
                board[r + 1][c] == sym &&
                board[r + 2][c] == sym &&
                board[r + 3][c] == sym) {
                return true;
            }
        }
    }

    for (int r = 0; r <= rows - 4; ++r) {
        for (int c = 0; c <= columns - 4; ++c) {
            if (board[r][c] == sym &&
                board[r + 1][c + 1] == sym &&
                board[r + 2][c + 2] == sym &&
                board[r + 3][c + 3] == sym) {
                return true;
            }
        }
    }

    for (int r = 0; r <= rows - 4; ++r) {
        for (int c = 3; c < columns; ++c) {
            if (board[r][c] == sym &&
                board[r + 1][c - 1] == sym &&
                board[r + 2][c - 2] == sym &&
                board[r + 3][c - 3] == sym) {
                return true;
            }
        }
    }

    return false;
}

bool ObstaclesBoard::is_win(const Player<char>& player) const {
    return check_four_in_line(player.get_symbol());
}

bool ObstaclesBoard::is_draw(const Player<char>& player) const {
    (void)player;
    if (check_four_in_line('X') || check_four_in_line('O')) return false;

    for (int r = 0; r < rows; ++r) {
        for (int c = 0; c < columns; ++c) {
            if (board[r][c] == blank_symbol) {
                return false;
            }
        }
    }
    return true;
}

std::vector<Move<char>> ObstaclesBoard::get_valid_moves(char symbol) const {
    std::vector<Move<char>> moves;
    for (int r = 0; r < rows; ++r) {
        for (int c = 0; c < columns; ++c) {
            if (board[r][c] == blank_symbol) {
                moves.emplace_back(r, c, symbol);
            }
        }
    }
    return moves;
}

std::unique_ptr<Board<char>> ObstaclesBoard::clone() const {
    return std::make_unique<ObstaclesBoard>(*this);
}

ObstaclesConsoleUI::ObstaclesConsoleUI() : ConsoleUI<char>(2) {}

std::array<std::shared_ptr<Player<char>>, 2> ObstaclesConsoleUI::setup_players() {
    auto ask_type = [](const std::string& label) -> PlayerType {
        while (true) {
            std::cout << "\nChoose " << label << " type:\n"
                      << "1. Human\n"
                      << "2. Random Computer\n"
                      << "Enter choice: ";
            int choice;
            if (!(std::cin >> choice)) {
                std::cin.clear();
                std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
                std::cout << "Invalid choice. Try again.\n";
                continue;
            }
            if (choice == 1) return PlayerType::HUMAN;
            if (choice == 2) return PlayerType::RANDOM;
            std::cout << "Invalid choice. Try again.\n";
        }
    };

    std::string name1 = prompt_player_name("Player 1 (X)");
    PlayerType type1 = ask_type("Player 1 (X)");

    std::string name2 = prompt_player_name("Player 2 (O)");
    PlayerType type2 = ask_type("Player 2 (O)");

    auto make_player = [](const std::string& n, char sym, PlayerType t) -> std::shared_ptr<Player<char>> {
        if (t == PlayerType::RANDOM) {
            return std::make_shared<RandomPlayer<char>>(n, sym);
        }
        return std::make_shared<Player<char>>(n, sym, PlayerType::HUMAN);
    };

    return {make_player(name1, 'X', type1), make_player(name2, 'O', type2)};
}

std::optional<Move<char>> ObstaclesConsoleUI::get_human_move(const Player<char>& player) {
    int r, c;
    std::cout << player.get_name() << " (" << player.get_symbol() << ") enter row and col (0-5): ";
    if (!(std::cin >> r >> c)) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        return std::nullopt;
    }
    return Move<char>(r, c, player.get_symbol());
}

}