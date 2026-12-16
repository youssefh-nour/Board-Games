#include "G10_Obstacles_Tic_Tac_Toe.h"
#include <algorithm>
#include <cmath>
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

ObstaclesSmartPlayer::ObstaclesSmartPlayer(std::string name, char symbol)
    : Player<char>(std::move(name), symbol, PlayerType::AI) {}

char ObstaclesSmartPlayer::opponent_symbol() const {
    return (symbol == 'X') ? 'O' : 'X';
}

bool ObstaclesSmartPlayer::has_four_in_line(const std::vector<std::vector<char>>& grid, char sym) {
    int rows = static_cast<int>(grid.size());
    int cols = static_cast<int>(grid[0].size());

    for (int r = 0; r < rows; ++r) {
        for (int c = 0; c <= cols - 4; ++c) {
            if (grid[r][c] == sym && grid[r][c + 1] == sym &&
                grid[r][c + 2] == sym && grid[r][c + 3] == sym) return true;
        }
    }
    for (int c = 0; c < cols; ++c) {
        for (int r = 0; r <= rows - 4; ++r) {
            if (grid[r][c] == sym && grid[r + 1][c] == sym &&
                grid[r + 2][c] == sym && grid[r + 3][c] == sym) return true;
        }
    }
    for (int r = 0; r <= rows - 4; ++r) {
        for (int c = 0; c <= cols - 4; ++c) {
            if (grid[r][c] == sym && grid[r + 1][c + 1] == sym &&
                grid[r + 2][c + 2] == sym && grid[r + 3][c + 3] == sym) return true;
        }
    }
    for (int r = 0; r <= rows - 4; ++r) {
        for (int c = 3; c < cols; ++c) {
            if (grid[r][c] == sym && grid[r + 1][c - 1] == sym &&
                grid[r + 2][c - 2] == sym && grid[r + 3][c - 3] == sym) return true;
        }
    }
    return false;
}

int ObstaclesSmartPlayer::evaluate_grid(const std::vector<std::vector<char>>& grid) const {
    char opp = opponent_symbol();
    int score = 0;

    auto score_window = [&](int r, int c, int dr, int dc) {
        int self_cnt = 0;
        int opp_cnt = 0;
        for (int k = 0; k < 4; ++k) {
            char ch = grid[r + k * dr][c + k * dc];
            if (ch == symbol) ++self_cnt;
            else if (ch == opp) ++opp_cnt;
            else if (ch != ' ') return;
        }
        if (opp_cnt == 0) {
            if (self_cnt == 4) score += 10000;
            else if (self_cnt == 3) score += 120;
            else if (self_cnt == 2) score += 18;
            else if (self_cnt == 1) score += 2;
        } else if (self_cnt == 0) {
            if (opp_cnt == 4) score -= 10000;
            else if (opp_cnt == 3) score -= 150;
            else if (opp_cnt == 2) score -= 22;
            else if (opp_cnt == 1) score -= 2;
        }
    };

    for (int r = 0; r < 6; ++r) {
        for (int c = 0; c <= 2; ++c) score_window(r, c, 0, 1);
    }
    for (int c = 0; c < 6; ++c) {
        for (int r = 0; r <= 2; ++r) score_window(r, c, 1, 0);
    }
    for (int r = 0; r <= 2; ++r) {
        for (int c = 0; c <= 2; ++c) score_window(r, c, 1, 1);
    }
    for (int r = 0; r <= 2; ++r) {
        for (int c = 3; c < 6; ++c) score_window(r, c, 1, -1);
    }

    return score;
}

std::optional<Move<char>> ObstaclesSmartPlayer::choose_move() {
    const Board<char>* board = get_board_ptr();
    if (!board) return std::nullopt;

    std::vector<Move<char>> candidates = board->get_valid_moves(symbol);
    if (candidates.empty()) return std::nullopt;

    std::vector<std::vector<char>> grid = board->get_board_matrix();
    char opp = opponent_symbol();

    // Immediate win check
    for (const auto& m : candidates) {
        grid[m.get_x()][m.get_y()] = symbol;
        bool wins = has_four_in_line(grid, symbol);
        grid[m.get_x()][m.get_y()] = ' ';
        if (wins) return m;
    }

    // Immediate block check
    for (const auto& m : candidates) {
        grid[m.get_x()][m.get_y()] = opp;
        bool opp_wins = has_four_in_line(grid, opp);
        grid[m.get_x()][m.get_y()] = ' ';
        if (opp_wins) return m;
    }

    // 2-ply lookahead without mutating obstacles
    int best_score = std::numeric_limits<int>::min();
    Move<char> best_move = candidates.front();

    for (const auto& m : candidates) {
        grid[m.get_x()][m.get_y()] = symbol;

        int worst_reply = std::numeric_limits<int>::max();
        bool has_reply = false;

        for (int r = 0; r < 6; ++r) {
            for (int c = 0; c < 6; ++c) {
                if (grid[r][c] != ' ') continue;
                has_reply = true;
                grid[r][c] = opp;
                int val = has_four_in_line(grid, opp) ? -9000 : evaluate_grid(grid);
                grid[r][c] = ' ';
                if (val < worst_reply) worst_reply = val;
            }
        }

        if (!has_reply) worst_reply = evaluate_grid(grid);

        int center_bias = 5 - (std::abs(m.get_x() - 2) + std::abs(m.get_y() - 2));
        int total_score = worst_reply + center_bias;

        grid[m.get_x()][m.get_y()] = ' ';

        if (total_score > best_score) {
            best_score = total_score;
            best_move = m;
        }
    }

    return best_move;
}

ObstaclesConsoleUI::ObstaclesConsoleUI() : ConsoleUI<char>(2) {}

std::array<std::shared_ptr<Player<char>>, 2> ObstaclesConsoleUI::setup_players() {
    auto ask_type = [](const std::string& label) -> PlayerType {
        while (true) {
            std::cout << "\nChoose " << label << " type:\n"
                      << "1. Human\n"
                      << "2. Random Computer\n"
                      << "3. Smart AI\n"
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
            if (choice == 3) return PlayerType::AI;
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
        if (t == PlayerType::AI) {
            return std::make_shared<ObstaclesSmartPlayer>(n, sym);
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