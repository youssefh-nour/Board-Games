#include "G3_5x5_tic_tac_toe.h"

#include <algorithm>
#include <cstdlib>
#include <iostream>
#include <limits>
#include <string>

using namespace std;
using namespace bgf;

G3_5x5_tic_tac_toe::G3_5x5_tic_tac_toe() : Board<char>(5, 5, '.') {}

int G3_5x5_tic_tac_toe::count_sequences(char sym) const {
    int cnt = 0;
    for (int i = 0; i < 5; ++i) {
        for (int j = 0; j < 3; ++j) {
            if (board[i][j] == sym && board[i][j + 1] == sym && board[i][j + 2] == sym) {
                ++cnt;
            }
        }
    }
    for (int i = 0; i < 3; ++i) {
        for (int j = 0; j < 5; ++j) {
            if (board[i][j] == sym && board[i + 1][j] == sym && board[i + 2][j] == sym) {
                ++cnt;
            }
        }
    }
    for (int i = 0; i < 3; ++i) {
        for (int j = 0; j < 3; ++j) {
            if (board[i][j] == sym && board[i + 1][j + 1] == sym && board[i + 2][j + 2] == sym) {
                ++cnt;
            }
        }
    }
    for (int i = 0; i < 3; ++i) {
        for (int j = 2; j < 5; ++j) {
            if (board[i][j] == sym && board[i + 1][j - 1] == sym && board[i + 2][j - 2] == sym) {
                ++cnt;
            }
        }
    }
    return cnt;
}

char G3_5x5_tic_tac_toe::opponent_symbol(char sym) const {
    return (sym == 'X') ? 'O' : 'X';
}

bool G3_5x5_tic_tac_toe::update_board(const Move<char>& move) {
    if (n_moves >= 24) return false;
    int x = move.get_x();
    int y = move.get_y();
    if (!in_bounds(x, y) || board[x][y] != blank) return false;
    board[x][y] = move.get_symbol();
    ++n_moves;
    return true;
}

bool G3_5x5_tic_tac_toe::is_win(const Player<char>& player) const {
    if (n_moves < 24) return false;
    char me = player.get_symbol();
    return count_sequences(me) > count_sequences(opponent_symbol(me));
}

bool G3_5x5_tic_tac_toe::is_lose(const Player<char>& player) const {
    if (n_moves < 24) return false;
    char me = player.get_symbol();
    return count_sequences(me) < count_sequences(opponent_symbol(me));
}

bool G3_5x5_tic_tac_toe::is_draw(const Player<char>& player) const {
    if (n_moves < 24) return false;
    char me = player.get_symbol();
    return count_sequences(me) == count_sequences(opponent_symbol(me));
}

vector<Move<char>> G3_5x5_tic_tac_toe::get_valid_moves(char symbol) const {
    vector<Move<char>> moves;
    if (n_moves >= 24) return moves;
    for (int i = 0; i < 5; ++i) {
        for (int j = 0; j < 5; ++j) {
            if (board[i][j] == blank) {
                moves.emplace_back(i, j, symbol);
            }
        }
    }
    return moves;
}

bool G3_5x5_tic_tac_toe::undo_move(const Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    if (!in_bounds(x, y) || board[x][y] == blank) return false;
    board[x][y] = blank;
    --n_moves;
    return true;
}

unique_ptr<Board<char>> G3_5x5_tic_tac_toe::clone() const {
    return make_unique<G3_5x5_tic_tac_toe>(*this);
}

G3_5x5_SmartPlayer::G3_5x5_SmartPlayer(string name, char symbol)
    : Player<char>(move(name), symbol, PlayerType::AI) {}

char G3_5x5_SmartPlayer::opponent_symbol() const {
    return (symbol == 'X') ? 'O' : 'X';
}

int G3_5x5_SmartPlayer::evaluate_board(const Board<char>& sim_board) const {
    char opp = opponent_symbol();
    int score = 0;

    auto score_window = [&](int r, int c, int dr, int dc) {
        int self_cnt = 0;
        int opp_cnt = 0;
        for (int k = 0; k < 3; ++k) {
            char ch = sim_board.get_cell(r + k * dr, c + k * dc);
            if (ch == symbol) ++self_cnt;
            else if (ch == opp) ++opp_cnt;
        }
        if (opp_cnt == 0) {
            if (self_cnt == 3) score += 100;
            else if (self_cnt == 2) score += 12;
            else if (self_cnt == 1) score += 1;
        } else if (self_cnt == 0) {
            if (opp_cnt == 3) score -= 100;
            else if (opp_cnt == 2) score -= 12;
            else if (opp_cnt == 1) score -= 1;
        }
    };

    for (int i = 0; i < 5; ++i) {
        for (int j = 0; j < 3; ++j) score_window(i, j, 0, 1);
    }
    for (int i = 0; i < 3; ++i) {
        for (int j = 0; j < 5; ++j) score_window(i, j, 1, 0);
    }
    for (int i = 0; i < 3; ++i) {
        for (int j = 0; j < 3; ++j) score_window(i, j, 1, 1);
    }
    for (int i = 0; i < 3; ++i) {
        for (int j = 2; j < 5; ++j) score_window(i, j, 1, -1);
    }

    return score;
}

int G3_5x5_SmartPlayer::minimax(
    Board<char>& sim_board, int depth, int max_depth, bool is_maximizing, int alpha, int beta) const {
    if (sim_board.get_n_moves() >= 24 || depth >= max_depth) {
        return evaluate_board(sim_board);
    }

    if (is_maximizing) {
        int best_score = numeric_limits<int>::min();
        for (const auto& m : sim_board.get_valid_moves(symbol)) {
            sim_board.update_board(m);
            best_score = max(best_score, minimax(sim_board, depth + 1, max_depth, false, alpha, beta));
            sim_board.undo_move(m);
            alpha = max(alpha, best_score);
            if (beta <= alpha) break;
        }
        return best_score;
    } else {
        int best_score = numeric_limits<int>::max();
        for (const auto& m : sim_board.get_valid_moves(opponent_symbol())) {
            sim_board.update_board(m);
            best_score = min(best_score, minimax(sim_board, depth + 1, max_depth, true, alpha, beta));
            sim_board.undo_move(m);
            beta = min(beta, best_score);
            if (beta <= alpha) break;
        }
        return best_score;
    }
}

optional<Move<char>> G3_5x5_SmartPlayer::choose_move() {
    const Board<char>* board = get_board_ptr();
    if (!board) return nullopt;

    unique_ptr<Board<char>> sim_board = board->clone();
    if (!sim_board) return nullopt;

    vector<Move<char>> candidates = sim_board->get_valid_moves(symbol);
    if (candidates.empty()) return nullopt;

    sort(candidates.begin(), candidates.end(), [](const Move<char>& a, const Move<char>& b) {
        int da = abs(a.get_x() - 2) + abs(a.get_y() - 2);
        int db = abs(b.get_x() - 2) + abs(b.get_y() - 2);
        return da < db;
    });

    int rem = 24 - sim_board->get_n_moves();
    int max_depth = (rem <= 6) ? 6 : 3;

    int best_score = numeric_limits<int>::min();
    optional<Move<char>> best_move = candidates.front();

    for (const auto& m : candidates) {
        sim_board->update_board(m);
        int score = minimax(*sim_board, 0, max_depth, false, numeric_limits<int>::min(), numeric_limits<int>::max());
        sim_board->undo_move(m);

        if (score > best_score) {
            best_score = score;
            best_move = m;
        }
    }

    return best_move;
}

G3_5x5_tic_tac_toe_UI::G3_5x5_tic_tac_toe_UI() : ConsoleUI<char>(1) {}

array<shared_ptr<Player<char>>, 2> G3_5x5_tic_tac_toe_UI::setup_players() {
    string name1 = prompt_player_name("Player 1 (X)");
    PlayerType type1 = prompt_player_type("Player 1 (X)");
    string name2 = prompt_player_name("Player 2 (O)");
    PlayerType type2 = prompt_player_type("Player 2 (O)");

    auto make_p = [](const string& name, char sym, PlayerType t) -> shared_ptr<Player<char>> {
        if (t == PlayerType::RANDOM) {
            return make_shared<RandomPlayer<char>>(name, sym);
        }
        if (t == PlayerType::AI) {
            return make_shared<G3_5x5_SmartPlayer>(name, sym);
        }
        return make_shared<Player<char>>(name, sym, PlayerType::HUMAN);
    };

    return { make_p(name1, 'X', type1), make_p(name2, 'O', type2) };
}

optional<Move<char>> G3_5x5_tic_tac_toe_UI::get_human_move(const Player<char>& player) {
    int x, y;
    cout << player.get_name() << " (" << player.get_symbol() << "), enter row and col (0-4): ";
    if (!(cin >> x >> y)) {
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        return nullopt;
    }
    return Move<char>(x, y, player.get_symbol());
}