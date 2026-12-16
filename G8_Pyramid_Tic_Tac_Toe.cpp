#include "G8_Pyramid_Tic_Tac_Toe.h"
#include <algorithm>
#include <iostream>
#include <limits>

namespace bgf {

PyramidBoard::PyramidBoard(char blank, char void_cell)
    : Board<char>(3, 5, void_cell), blank_symbol(blank), void_symbol(void_cell) {
    for (int r = 0; r < rows; ++r) {
        for (int c = 0; c < columns; ++c) {
            if (is_pyramid_cell(r, c)) {
                board[r][c] = blank_symbol;
            }
        }
    }
}

bool PyramidBoard::is_pyramid_cell(int r, int c) const {
    if (r == 0) return c == 2;
    if (r == 1) return c >= 1 && c <= 3;
    if (r == 2) return c >= 0 && c <= 4;
    return false;
}

bool PyramidBoard::update_board(const Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    char sym = move.get_symbol();

    if (!in_bounds(x, y)) return false;
    if (!is_pyramid_cell(x, y)) return false;
    if (board[x][y] != blank_symbol) return false;

    board[x][y] = sym;
    ++n_moves;
    return true;
}

bool PyramidBoard::check_line(char sym, int r1, int c1, int r2, int c2, int r3, int c3) const {
    return board[r1][c1] == sym && board[r2][c2] == sym && board[r3][c3] == sym;
}

bool PyramidBoard::has_win_line(char sym) const {
    if (check_line(sym, 1, 1, 1, 2, 1, 3)) return true;

    if (check_line(sym, 2, 0, 2, 1, 2, 2)) return true;
    if (check_line(sym, 2, 1, 2, 2, 2, 3)) return true;
    if (check_line(sym, 2, 2, 2, 3, 2, 4)) return true;

    if (check_line(sym, 0, 2, 1, 2, 2, 2)) return true;

    if (check_line(sym, 0, 2, 1, 1, 2, 0)) return true;
    if (check_line(sym, 0, 2, 1, 3, 2, 4)) return true;

    return false;
}

bool PyramidBoard::is_win(const Player<char>& player) const {
    return has_win_line(player.get_symbol());
}

bool PyramidBoard::is_draw(const Player<char>& player) const {
    (void)player;
    if (has_win_line('X') || has_win_line('O')) return false;

    for (int r = 0; r < rows; ++r) {
        for (int c = 0; c < columns; ++c) {
            if (is_pyramid_cell(r, c) && board[r][c] == blank_symbol) {
                return false;
            }
        }
    }
    return true;
}

std::vector<Move<char>> PyramidBoard::get_valid_moves(char symbol) const {
    std::vector<Move<char>> moves;
    for (int r = 0; r < rows; ++r) {
        for (int c = 0; c < columns; ++c) {
            if (is_pyramid_cell(r, c) && board[r][c] == blank_symbol) {
                moves.emplace_back(r, c, symbol);
            }
        }
    }
    return moves;
}

std::unique_ptr<Board<char>> PyramidBoard::clone() const {
    return std::make_unique<PyramidBoard>(*this);
}

bool PyramidBoard::undo_move(const Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();

    if (!in_bounds(x, y) || !is_pyramid_cell(x, y) || board[x][y] == blank_symbol) {
        return false;
    }

    board[x][y] = blank_symbol;
    --n_moves;
    return true;
}

PyramidSmartPlayer::PyramidSmartPlayer(std::string name, char symbol)
    : Player<char>(std::move(name), symbol, PlayerType::AI) {}

char PyramidSmartPlayer::opponent_symbol() const {
    return (symbol == 'X') ? 'O' : 'X';
}

int PyramidSmartPlayer::minimax(
    Board<char>& sim_board, int depth, bool is_maximizing, int alpha, int beta) const {
    Player<char> self_probe(name, symbol, PlayerType::AI);
    Player<char> opp_probe("Opponent", opponent_symbol(), PlayerType::HUMAN);

    if (sim_board.is_win(self_probe)) return 10 - depth;
    if (sim_board.is_win(opp_probe)) return depth - 10;
    if (sim_board.is_draw(self_probe)) return 0;

    if (is_maximizing) {
        int best_score = std::numeric_limits<int>::min();
        for (const auto& move : sim_board.get_valid_moves(symbol)) {
            sim_board.update_board(move);
            best_score = std::max(best_score, minimax(sim_board, depth + 1, false, alpha, beta));
            sim_board.undo_move(move);
            alpha = std::max(alpha, best_score);
            if (beta <= alpha) break;
        }
        return best_score;
    } else {
        int best_score = std::numeric_limits<int>::max();
        for (const auto& move : sim_board.get_valid_moves(opponent_symbol())) {
            sim_board.update_board(move);
            best_score = std::min(best_score, minimax(sim_board, depth + 1, true, alpha, beta));
            sim_board.undo_move(move);
            beta = std::min(beta, best_score);
            if (beta <= alpha) break;
        }
        return best_score;
    }
}

std::optional<Move<char>> PyramidSmartPlayer::choose_move() {
    const Board<char>* board = get_board_ptr();
    if (!board) return std::nullopt;

    std::unique_ptr<Board<char>> sim_board = board->clone();
    if (!sim_board) return std::nullopt;

    std::vector<Move<char>> candidates = sim_board->get_valid_moves(symbol);
    if (candidates.empty()) return std::nullopt;

    int best_score = std::numeric_limits<int>::min();
    std::optional<Move<char>> best_move = std::nullopt;

    for (const auto& move : candidates) {
        sim_board->update_board(move);
        int score = minimax(*sim_board, 0, false, std::numeric_limits<int>::min(), std::numeric_limits<int>::max());
        sim_board->undo_move(move);

        if (score > best_score) {
            best_score = score;
            best_move = move;
        }
    }

    return best_move;
}

PyramidConsoleUI::PyramidConsoleUI() : ConsoleUI<char>(2) {}

void PyramidConsoleUI::display_board_matrix(const std::vector<std::vector<char>>& matrix) const {
    if (matrix.size() < 3 || matrix[0].size() < 5) return;

    std::cout << "\nPyramid Board (row col):\n";
    std::cout << "          [0,2:" << matrix[0][2] << "]\n";
    std::cout << "      [1,1:" << matrix[1][1] << "] [1,2:" << matrix[1][2] << "] [1,3:" << matrix[1][3] << "]\n";
    std::cout << "[2,0:" << matrix[2][0] << "] [2,1:" << matrix[2][1] << "] [2,2:" << matrix[2][2]
              << "] [2,3:" << matrix[2][3] << "] [2,4:" << matrix[2][4] << "]\n\n";
}

std::array<std::shared_ptr<Player<char>>, 2> PyramidConsoleUI::setup_players() {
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
            return std::make_shared<PyramidSmartPlayer>(n, sym);
        }
        return std::make_shared<Player<char>>(n, sym, PlayerType::HUMAN);
    };

    return {make_player(name1, 'X', type1), make_player(name2, 'O', type2)};
}

std::optional<Move<char>> PyramidConsoleUI::get_human_move(const Player<char>& player) {
    int r, c;
    std::cout << player.get_name() << " (" << player.get_symbol() << ") enter row and col: ";
    if (!(std::cin >> r >> c)) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        return std::nullopt;
    }
    return Move<char>(r, c, player.get_symbol());
}

}