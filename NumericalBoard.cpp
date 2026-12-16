#include "NumericalBoard.h"
#include <algorithm>
#include <limits>

NumericalBoard::NumericalBoard() : bgf::Board<int>(3, 3, 0) {
}

bool NumericalBoard::has_number(int number) const {
    for (int i = 0; i < get_rows(); i++) {
        for (int j = 0; j < get_columns(); j++) {
            if (get_cell(i, j) == number) {
                return true;
            }
        }
    }
    return false;
}

bool NumericalBoard::has_line_sum_15() const {
    for (int i = 0; i < 3; i++) {
        if (get_cell(i, 0) != 0 && get_cell(i, 1) != 0 && get_cell(i, 2) != 0) {
            if (get_cell(i, 0) + get_cell(i, 1) + get_cell(i, 2) == 15) {
                return true;
            }
        }
    }

    for (int j = 0; j < 3; j++) {
        if (get_cell(0, j) != 0 && get_cell(1, j) != 0 && get_cell(2, j) != 0) {
            if (get_cell(0, j) + get_cell(1, j) + get_cell(2, j) == 15) {
                return true;
            }
        }
    }

    if (get_cell(0, 0) != 0 && get_cell(1, 1) != 0 && get_cell(2, 2) != 0) {
        if (get_cell(0, 0) + get_cell(1, 1) + get_cell(2, 2) == 15) {
            return true;
        }
    }

    if (get_cell(0, 2) != 0 && get_cell(1, 1) != 0 && get_cell(2, 0) != 0) {
        if (get_cell(0, 2) + get_cell(1, 1) + get_cell(2, 0) == 15) {
            return true;
        }
    }

    return false;
}

bool NumericalBoard::update_board(const bgf::Move<int>& move) {
    int x = move.get_x();
    int y = move.get_y();
    int number = move.get_symbol();

    if (!in_bounds(x, y)) {
        return false;
    }

    if (get_cell(x, y) != 0) {
        return false;
    }

    if (number < 1 || number > 9) {
        return false;
    }

    if (has_number(number)) {
        return false;
    }

    if (n_moves % 2 == 0 && number % 2 == 0) {
        return false;
    }

    if (n_moves % 2 == 1 && number % 2 != 0) {
        return false;
    }

    board[x][y] = number;
    n_moves++;
    return true;
}

bool NumericalBoard::is_win(const bgf::Player<int>& player) const {
    return has_line_sum_15();
}

bool NumericalBoard::is_draw(const bgf::Player<int>& player) const {
    return (n_moves == 9 && !has_line_sum_15());
}
std::vector<bgf::Move<int>> NumericalBoard::get_valid_moves(int symbol) const {
    std::vector<bgf::Move<int>> moves;

    for (int i = 0; i < get_rows(); i++) {
        for (int j = 0; j < get_columns(); j++) {
            if (get_cell(i, j) == 0) {
                if (symbol % 2 != 0) {
                    for (int num : {1, 3, 5, 7, 9}) {
                        if (!has_number(num)) {
                            moves.emplace_back(i, j, num);
                        }
                    }
                } else {
                    for (int num : {2, 4, 6, 8}) {
                        if (!has_number(num)) {
                            moves.emplace_back(i, j, num);
                        }
                    }
                }
            }
        }
    }

    return moves;
}

bool NumericalBoard::undo_move(const bgf::Move<int>& move) {
    int x = move.get_x();
    int y = move.get_y();

    if (!in_bounds(x, y) || board[x][y] == 0) {
        return false;
    }

    board[x][y] = 0;
    n_moves--;
    return true;
}

std::unique_ptr<bgf::Board<int>> NumericalBoard::clone() const {
    return std::make_unique<NumericalBoard>(*this);
}

NumericalSmartPlayer::NumericalSmartPlayer(std::string name, int symbol)
    : bgf::Player<int>(std::move(name), symbol, bgf::PlayerType::AI) {
}

int NumericalSmartPlayer::opponent_symbol() const {
    return (symbol % 2 != 0) ? 2 : 1;
}

int NumericalSmartPlayer::evaluate_board(const bgf::Board<int>& sim_board) const {
    std::array<bool, 10> used{};
    for (int r = 0; r < 3; r++) {
        for (int c = 0; c < 3; c++) {
            int v = sim_board.get_cell(r, c);
            if (v >= 1 && v <= 9) {
                used[v] = true;
            }
        }
    }

    bool self_odd = (symbol % 2 != 0);
    int score = 0;

    auto score_line = [&](int r1, int c1, int r2, int c2, int r3, int c3) {
        int vals[3] = {
            sim_board.get_cell(r1, c1),
            sim_board.get_cell(r2, c2),
            sim_board.get_cell(r3, c3)
        };
        int zeros = 0;
        int sum = 0;
        for (int v : vals) {
            if (v == 0) zeros++;
            else sum += v;
        }
        if (zeros == 1) {
            int need = 15 - sum;
            if (need >= 1 && need <= 9 && !used[need]) {
                bool need_odd = (need % 2 != 0);
                if (need_odd == self_odd) score += 40;
                else score -= 45;
            }
        }
    };

    for (int i = 0; i < 3; i++) {
        score_line(i, 0, i, 1, i, 2);
        score_line(0, i, 1, i, 2, i);
    }
    score_line(0, 0, 1, 1, 2, 2);
    score_line(0, 2, 1, 1, 2, 0);

    if (sim_board.get_cell(1, 1) != 0) {
        score += (sim_board.get_n_moves() % 2 != 0) ? 2 : 0;
    }

    return score;
}

int NumericalSmartPlayer::minimax(
    bgf::Board<int>& sim_board, int depth, int max_depth, bool is_maximizing, int alpha, int beta) const {
    bgf::Player<int> self_probe(name, symbol, bgf::PlayerType::AI);
    bgf::Player<int> opp_probe("Opponent", opponent_symbol(), bgf::PlayerType::HUMAN);

    if (sim_board.is_win(self_probe)) {
        return is_maximizing ? (depth - 1000) : (1000 - depth);
    }
    if (sim_board.is_draw(self_probe)) {
        return 0;
    }
    if (depth >= max_depth) {
        return evaluate_board(sim_board);
    }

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

std::optional<bgf::Move<int>> NumericalSmartPlayer::choose_move() {
    const bgf::Board<int>* board = get_board_ptr();
    if (!board) return std::nullopt;

    std::unique_ptr<bgf::Board<int>> sim_board = board->clone();
    if (!sim_board) return std::nullopt;

    std::vector<bgf::Move<int>> candidates = sim_board->get_valid_moves(symbol);
    if (candidates.empty()) return std::nullopt;

    int moves_done = sim_board->get_n_moves();
    int max_depth = (moves_done <= 2) ? 3 : ((moves_done <= 4) ? 4 : 9);

    int best_score = std::numeric_limits<int>::min();
    std::optional<bgf::Move<int>> best_move = candidates.front();

    for (const auto& move : candidates) {
        sim_board->update_board(move);
        int score = minimax(*sim_board, 0, max_depth, false, std::numeric_limits<int>::min(), std::numeric_limits<int>::max());
        sim_board->undo_move(move);

        if (score > best_score) {
            best_score = score;
            best_move = move;
        }
    }

    return best_move;
}