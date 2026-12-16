#include "G2-Four-in-a-row.h"
#include <algorithm>
#include <cctype>
#include <limits>

FourInARow_Board::FourInARow_Board() : bgf::Board<char>(6, 7, ' ') {}

bool FourInARow_Board::update_board(const bgf::Move<char>& move) {
    int col = move.get_y();
    char sym = toupper(move.get_symbol());

    if (col < 0 || col >= 7) {
        return false;
    }

    for (int row = 5; row >= 0; row--) {
        if (board[row][col] == ' ') {
            board[row][col] = sym;
            n_moves++;
            return true;
        }
    }

    return false;
}

bool FourInARow_Board::check_win(char sym) const {
    for (int r = 0; r < 6; r++) {
        for (int c = 0; c <= 3; c++) {
            if (board[r][c] == sym && board[r][c + 1] == sym &&
                board[r][c + 2] == sym && board[r][c + 3] == sym) {
                return true;
            }
        }
    }

    for (int r = 0; r <= 2; r++) {
        for (int c = 0; c < 7; c++) {
            if (board[r][c] == sym && board[r + 1][c] == sym &&
                board[r + 2][c] == sym && board[r + 3][c] == sym) {
                return true;
            }
        }
    }

    for (int r = 0; r <= 2; r++) {
        for (int c = 0; c <= 3; c++) {
            if (board[r][c] == sym && board[r + 1][c + 1] == sym &&
                board[r + 2][c + 2] == sym && board[r + 3][c + 3] == sym) {
                return true;
            }
        }
    }

    for (int r = 3; r < 6; r++) {
        for (int c = 0; c <= 3; c++) {
            if (board[r][c] == sym && board[r - 1][c + 1] == sym &&
                board[r - 2][c + 2] == sym && board[r - 3][c + 3] == sym) {
                return true;
            }
        }
    }

    return false;
}

bool FourInARow_Board::is_win(const bgf::Player<char>& player) const {
    return check_win(player.get_symbol());
}

bool FourInARow_Board::is_draw(const bgf::Player<char>& player) const {
    return (n_moves == 42 && !is_win(player));
}

std::vector<bgf::Move<char>> FourInARow_Board::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;
    for (int col = 0; col < 7; col++) {
        if (board[0][col] == ' ') {
            moves.push_back(bgf::Move<char>(0, col, symbol));
        }
    }
    return moves;
}

bool FourInARow_Board::undo_move(const bgf::Move<char>& move) {
    int col = move.get_y();
    if (col < 0 || col >= 7) {
        return false;
    }

    for (int row = 0; row < 6; row++) {
        if (board[row][col] != ' ') {
            board[row][col] = ' ';
            n_moves--;
            return true;
        }
    }

    return false;
}

std::unique_ptr<bgf::Board<char>> FourInARow_Board::clone() const {
    return std::make_unique<FourInARow_Board>(*this);
}

FourInARow_SmartPlayer::FourInARow_SmartPlayer(std::string name, char symbol)
    : bgf::Player<char>(std::move(name), symbol, bgf::PlayerType::AI) {}

char FourInARow_SmartPlayer::opponent_symbol() const {
    return (symbol == 'X') ? 'O' : 'X';
}

int FourInARow_SmartPlayer::evaluate_board(const bgf::Board<char>& sim_board) const {
    char opp = opponent_symbol();
    int score = 0;

    for (int r = 0; r < 6; r++) {
        char c = sim_board.get_cell(r, 3);
        if (c == symbol) score += 4;
        else if (c == opp) score -= 4;
    }

    auto score_window = [&](int r, int c, int dr, int dc) {
        int self_cnt = 0;
        int opp_cnt = 0;
        for (int k = 0; k < 4; k++) {
            char ch = sim_board.get_cell(r + k * dr, c + k * dc);
            if (ch == symbol) self_cnt++;
            else if (ch == opp) opp_cnt++;
        }
        if (opp_cnt == 0) {
            if (self_cnt == 3) score += 30;
            else if (self_cnt == 2) score += 6;
        } else if (self_cnt == 0) {
            if (opp_cnt == 3) score -= 35;
            else if (opp_cnt == 2) score -= 6;
        }
    };

    for (int r = 0; r < 6; r++) {
        for (int c = 0; c <= 3; c++) score_window(r, c, 0, 1);
    }
    for (int r = 0; r <= 2; r++) {
        for (int c = 0; c < 7; c++) score_window(r, c, 1, 0);
    }
    for (int r = 0; r <= 2; r++) {
        for (int c = 0; c <= 3; c++) score_window(r, c, 1, 1);
    }
    for (int r = 3; r < 6; r++) {
        for (int c = 0; c <= 3; c++) score_window(r, c, -1, 1);
    }

    return score;
}

int FourInARow_SmartPlayer::minimax(
    bgf::Board<char>& sim_board, int depth, int max_depth, bool is_maximizing, int alpha, int beta) const {
    bgf::Player<char> self_probe(name, symbol, bgf::PlayerType::AI);
    bgf::Player<char> opp_probe("Opponent", opponent_symbol(), bgf::PlayerType::HUMAN);

    if (sim_board.is_win(self_probe)) return 10000 - depth;
    if (sim_board.is_win(opp_probe)) return depth - 10000;
    if (sim_board.is_draw(self_probe)) return 0;
    if (depth >= max_depth) return evaluate_board(sim_board);

    auto ordered_moves = [&](char sym) {
        std::vector<bgf::Move<char>> moves = sim_board.get_valid_moves(sym);
        std::sort(moves.begin(), moves.end(), [](const bgf::Move<char>& a, const bgf::Move<char>& b) {
            return std::abs(a.get_y() - 3) < std::abs(b.get_y() - 3);
        });
        return moves;
    };

    if (is_maximizing) {
        int best_score = std::numeric_limits<int>::min();
        for (const auto& move : ordered_moves(symbol)) {
            sim_board.update_board(move);
            best_score = std::max(best_score, minimax(sim_board, depth + 1, max_depth, false, alpha, beta));
            sim_board.undo_move(move);
            alpha = std::max(alpha, best_score);
            if (beta <= alpha) break;
        }
        return best_score;
    } else {
        int best_score = std::numeric_limits<int>::max();
        for (const auto& move : ordered_moves(opponent_symbol())) {
            sim_board.update_board(move);
            best_score = std::min(best_score, minimax(sim_board, depth + 1, max_depth, true, alpha, beta));
            sim_board.undo_move(move);
            beta = std::min(beta, best_score);
            if (beta <= alpha) break;
        }
        return best_score;
    }
}

std::optional<bgf::Move<char>> FourInARow_SmartPlayer::choose_move() {
    const bgf::Board<char>* board = get_board_ptr();
    if (!board) return std::nullopt;

    std::unique_ptr<bgf::Board<char>> sim_board = board->clone();
    if (!sim_board) return std::nullopt;

    std::vector<bgf::Move<char>> candidates = sim_board->get_valid_moves(symbol);
    if (candidates.empty()) return std::nullopt;

    std::sort(candidates.begin(), candidates.end(), [](const bgf::Move<char>& a, const bgf::Move<char>& b) {
        return std::abs(a.get_y() - 3) < std::abs(b.get_y() - 3);
    });

    int best_score = std::numeric_limits<int>::min();
    std::optional<bgf::Move<char>> best_move = candidates.front();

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

FourInARow_UI::FourInARow_UI() : bgf::ConsoleUI<char>(3) {}

std::array<std::shared_ptr<bgf::Player<char>>, 2> FourInARow_UI::setup_players() {
    std::array<std::shared_ptr<bgf::Player<char>>, 2> players;
    char symbols[2] = { 'X', 'O' };

    for (int i = 0; i < 2; i++) {
        std::string label = "Player " + std::to_string(i + 1) + " (" + symbols[i] + ")";
        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);

        if (type == bgf::PlayerType::HUMAN) {
            players[i] = std::make_shared<bgf::Player<char>>(name, symbols[i], bgf::PlayerType::HUMAN);
        } else if (type == bgf::PlayerType::AI) {
            players[i] = std::make_shared<FourInARow_SmartPlayer>(name, symbols[i]);
        } else {
            players[i] = std::make_shared<bgf::RandomPlayer<char>>(name, symbols[i]);
        }
    }

    return players;
}

std::optional<bgf::Move<char>> FourInARow_UI::get_human_move(const bgf::Player<char>& player) {
    int col;
    std::cout << player.get_name() << " (" << player.get_symbol() << "), enter column (0-6): ";
    if (!(std::cin >> col)) {
        std::cin.clear();
        std::cin.ignore(10000, '\n');
        return std::nullopt;
    }
    return bgf::Move<char>(0, col, player.get_symbol());
}