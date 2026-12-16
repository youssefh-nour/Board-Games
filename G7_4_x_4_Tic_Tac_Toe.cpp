#include "G7_4_x_4_Tic_Tac_Toe.h"
#include <algorithm>
#include <cmath>
#include <iostream>
#include <limits>

namespace bgf {

FourByFourBoard::FourByFourBoard(char blank)
    : Board<char>(4, 4, blank), blank_symbol(blank) {
    board[0][0] = 'X';
    board[0][1] = 'O';
    board[0][2] = 'X';
    board[0][3] = 'O';

    board[3][0] = 'O';
    board[3][1] = 'X';
    board[3][2] = 'O';
    board[3][3] = 'X';
}

bool FourByFourBoard::update_board(const Move<char>& move) {
    if (!move.has_origin()) return false;

    auto orig = move.get_origin();
    int fx = orig->first;
    int fy = orig->second;
    int tx = move.get_x();
    int ty = move.get_y();
    char sym = move.get_symbol();

    if (!in_bounds(fx, fy) || !in_bounds(tx, ty)) return false;
    if (fx == tx && fy == ty) return false;
    if (board[fx][fy] != sym) return false;
    if (board[tx][ty] != blank_symbol) return false;

    int manhattan = std::abs(tx - fx) + std::abs(ty - fy);
    if (manhattan != 1) return false;

    board[tx][ty] = sym;
    board[fx][fy] = blank_symbol;
    ++n_moves;
    return true;
}

bool FourByFourBoard::has_three_in_line(char sym) const {
    for (int r = 0; r < 4; ++r) {
        for (int c = 0; c <= 1; ++c) {
            if (board[r][c] == sym && board[r][c + 1] == sym && board[r][c + 2] == sym) {
                return true;
            }
        }
    }

    for (int c = 0; c < 4; ++c) {
        for (int r = 0; r <= 1; ++r) {
            if (board[r][c] == sym && board[r + 1][c] == sym && board[r + 2][c] == sym) {
                return true;
            }
        }
    }

    for (int r = 0; r <= 1; ++r) {
        for (int c = 0; c <= 1; ++c) {
            if (board[r][c] == sym && board[r + 1][c + 1] == sym && board[r + 2][c + 2] == sym) {
                return true;
            }
        }
    }

    for (int r = 0; r <= 1; ++r) {
        for (int c = 2; c < 4; ++c) {
            if (board[r][c] == sym && board[r + 1][c - 1] == sym && board[r + 2][c - 2] == sym) {
                return true;
            }
        }
    }

    return false;
}

bool FourByFourBoard::is_win(const Player<char>& player) const {
    return has_three_in_line(player.get_symbol());
}

bool FourByFourBoard::has_any_move(char sym) const {
    const int dx[4] = {-1, 1, 0, 0};
    const int dy[4] = {0, 0, -1, 1};

    for (int r = 0; r < 4; ++r) {
        for (int c = 0; c < 4; ++c) {
            if (board[r][c] == sym) {
                for (int d = 0; d < 4; ++d) {
                    int nr = r + dx[d];
                    int nc = c + dy[d];
                    if (in_bounds(nr, nc) && board[nr][nc] == blank_symbol) {
                        return true;
                    }
                }
            }
        }
    }
    return false;
}

bool FourByFourBoard::is_draw(const Player<char>& player) const {
    (void)player;
    if (has_three_in_line('X') || has_three_in_line('O')) return false;
    return !has_any_move('X') && !has_any_move('O');
}

std::vector<Move<char>> FourByFourBoard::get_valid_moves(char symbol) const {
    std::vector<Move<char>> moves;
    const int dx[4] = {-1, 1, 0, 0};
    const int dy[4] = {0, 0, -1, 1};

    for (int r = 0; r < 4; ++r) {
        for (int c = 0; c < 4; ++c) {
            if (board[r][c] == symbol) {
                for (int d = 0; d < 4; ++d) {
                    int nr = r + dx[d];
                    int nc = c + dy[d];
                    if (in_bounds(nr, nc) && board[nr][nc] == blank_symbol) {
                        moves.emplace_back(nr, nc, symbol, r, c);
                    }
                }
            }
        }
    }
    return moves;
}

std::unique_ptr<Board<char>> FourByFourBoard::clone() const {
    return std::make_unique<FourByFourBoard>(*this);
}

bool FourByFourBoard::undo_move(const Move<char>& move) {
    if (!move.has_origin()) return false;

    auto orig = move.get_origin();
    int fx = orig->first;
    int fy = orig->second;
    int tx = move.get_x();
    int ty = move.get_y();
    char sym = move.get_symbol();

    if (!in_bounds(fx, fy) || !in_bounds(tx, ty)) return false;
    if (board[tx][ty] != sym || board[fx][fy] != blank_symbol) return false;

    board[fx][fy] = sym;
    board[tx][ty] = blank_symbol;
    --n_moves;
    return true;
}

FourByFourSmartPlayer::FourByFourSmartPlayer(std::string name, char symbol)
    : Player<char>(std::move(name), symbol, PlayerType::AI) {}

char FourByFourSmartPlayer::opponent_symbol() const {
    return (symbol == 'X') ? 'O' : 'X';
}

int FourByFourSmartPlayer::evaluate_board(const Board<char>& sim_board) const {
    char opp = opponent_symbol();
    int score = 0;

    auto score_window = [&](int r1, int c1, int r2, int c2, int r3, int c3) {
        char cells[3] = {
            sim_board.get_cell(r1, c1),
            sim_board.get_cell(r2, c2),
            sim_board.get_cell(r3, c3)
        };
        int self_cnt = 0;
        int opp_cnt = 0;
        for (char ch : cells) {
            if (ch == symbol) ++self_cnt;
            else if (ch == opp) ++opp_cnt;
        }
        if (opp_cnt == 0) {
            if (self_cnt == 2) score += 20;
            else if (self_cnt == 1) score += 2;
        } else if (self_cnt == 0) {
            if (opp_cnt == 2) score -= 25;
            else if (opp_cnt == 1) score -= 2;
        }
    };

    for (int r = 0; r < 4; ++r) {
        for (int c = 0; c <= 1; ++c) {
            score_window(r, c, r, c + 1, r, c + 2);
        }
    }
    for (int c = 0; c < 4; ++c) {
        for (int r = 0; r <= 1; ++r) {
            score_window(r, c, r + 1, c, r + 2, c);
        }
    }
    for (int r = 0; r <= 1; ++r) {
        for (int c = 0; c <= 1; ++c) {
            score_window(r, c, r + 1, c + 1, r + 2, c + 2);
        }
    }
    for (int r = 0; r <= 1; ++r) {
        for (int c = 2; c < 4; ++c) {
            score_window(r, c, r + 1, c - 1, r + 2, c - 2);
        }
    }

    for (int r = 1; r <= 2; ++r) {
        for (int c = 1; c <= 2; ++c) {
            if (sim_board.get_cell(r, c) == symbol) score += 3;
            else if (sim_board.get_cell(r, c) == opp) score -= 3;
        }
    }

    return score;
}

int FourByFourSmartPlayer::minimax(
    Board<char>& sim_board, int depth, int max_depth, bool is_maximizing, int alpha, int beta) const {
    Player<char> self_probe(name, symbol, PlayerType::AI);
    Player<char> opp_probe("Opponent", opponent_symbol(), PlayerType::HUMAN);

    if (sim_board.is_win(self_probe)) return 1000 - depth;
    if (sim_board.is_win(opp_probe)) return depth - 1000;
    if (sim_board.is_draw(self_probe)) return 0;
    if (depth >= max_depth) return evaluate_board(sim_board);

    if (is_maximizing) {
        int best_score = std::numeric_limits<int>::min();
        for (const auto& move : sim_board.get_valid_moves(symbol)) {
            sim_board.update_board(move);
            best_score = std::max(best_score, minimax(sim_board, depth + 1, max_depth, false, alpha, beta));
            sim_board.undo_move(move);
            alpha = std::max(alpha, best_score);
            if (beta <= alpha) break;
        }
        return best_score;
    } else {
        int best_score = std::numeric_limits<int>::max();
        for (const auto& move : sim_board.get_valid_moves(opponent_symbol())) {
            sim_board.update_board(move);
            best_score = std::min(best_score, minimax(sim_board, depth + 1, max_depth, true, alpha, beta));
            sim_board.undo_move(move);
            beta = std::min(beta, best_score);
            if (beta <= alpha) break;
        }
        return best_score;
    }
}

std::optional<Move<char>> FourByFourSmartPlayer::choose_move() {
    const Board<char>* board = get_board_ptr();
    if (!board) return std::nullopt;

    std::unique_ptr<Board<char>> sim_board = board->clone();
    if (!sim_board) return std::nullopt;

    std::vector<Move<char>> candidates = sim_board->get_valid_moves(symbol);
    if (candidates.empty()) return std::nullopt;

    int best_score = std::numeric_limits<int>::min();
    std::optional<Move<char>> best_move = candidates.front();

    for (const auto& move : candidates) {
        sim_board->update_board(move);
        int score = minimax(*sim_board, 0, 5, false, std::numeric_limits<int>::min(), std::numeric_limits<int>::max());
        sim_board->undo_move(move);

        if (score > best_score) {
            best_score = score;
            best_move = move;
        }
    }

    return best_move;
}

FourByFourConsoleUI::FourByFourConsoleUI() : ConsoleUI<char>(2) {}

std::array<std::shared_ptr<Player<char>>, 2> FourByFourConsoleUI::setup_players() {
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
            return std::make_shared<FourByFourSmartPlayer>(n, sym);
        }
        return std::make_shared<Player<char>>(n, sym, PlayerType::HUMAN);
    };

    return {make_player(name1, 'X', type1), make_player(name2, 'O', type2)};
}

std::optional<Move<char>> FourByFourConsoleUI::get_human_move(const Player<char>& player) {
    int fx, fy, tx, ty;
    std::cout << player.get_name() << " (" << player.get_symbol()
              << ") enter piece position (from_row from_col) and target (to_row to_col): ";
    if (!(std::cin >> fx >> fy >> tx >> ty)) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        return std::nullopt;
    }
    return Move<char>(tx, ty, player.get_symbol(), fx, fy);
}

}