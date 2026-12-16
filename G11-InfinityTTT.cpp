#include "G11-InfinityTTT.h"
#include <algorithm>
#include <cctype>
#include <limits>

InfinityTTT_Board::InfinityTTT_Board() : bgf::Board<char>(3, 3, ' ') {}

bool InfinityTTT_Board::update_board(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    char sym = toupper(move.get_symbol());

    if (!in_bounds(x, y) || board[x][y] != ' ') {
        return false;
    }

    if (sym != 'X' && sym != 'O') {
        return false;
    }

    board[x][y] = sym;
    n_moves++;
    history.push({ x, y });

    if (history.size() > 6) {
        std::pair<int, int> oldest = history.front();
        history.pop();
        board[oldest.first][oldest.second] = ' ';
    }

    return true;
}

bool InfinityTTT_Board::check_win(char sym) const {
    for (int i = 0; i < 3; i++) {
        if (board[i][0] == sym && board[i][1] == sym && board[i][2] == sym) {
            return true;
        }
    }

    for (int j = 0; j < 3; j++) {
        if (board[0][j] == sym && board[1][j] == sym && board[2][j] == sym) {
            return true;
        }
    }

    if (board[0][0] == sym && board[1][1] == sym && board[2][2] == sym) {
        return true;
    }

    if (board[0][2] == sym && board[1][1] == sym && board[2][0] == sym) {
        return true;
    }

    return false;
}

bool InfinityTTT_Board::is_win(const bgf::Player<char>& player) const {
    return check_win(player.get_symbol());
}

bool InfinityTTT_Board::is_draw(const bgf::Player<char>& player) const {
    return false;
}

std::vector<bgf::Move<char>> InfinityTTT_Board::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;
    for (int i = 0; i < 3; i++) {
        for (int j = 0; j < 3; j++) {
            if (board[i][j] == ' ') {
                moves.push_back(bgf::Move<char>(i, j, symbol));
            }
        }
    }
    return moves;
}

std::unique_ptr<bgf::Board<char>> InfinityTTT_Board::clone() const {
    return std::make_unique<InfinityTTT_Board>(*this);
}

InfinityTTT_SmartPlayer::InfinityTTT_SmartPlayer(std::string name, char symbol)
    : bgf::Player<char>(std::move(name), symbol, bgf::PlayerType::AI) {}

char InfinityTTT_SmartPlayer::opponent_symbol() const {
    return (symbol == 'X') ? 'O' : 'X';
}

int InfinityTTT_SmartPlayer::evaluate_board(const bgf::Board<char>& sim_board) const {
    char opp = opponent_symbol();
    int score = 0;

    if (sim_board.get_cell(1, 1) == symbol) score += 3;
    else if (sim_board.get_cell(1, 1) == opp) score -= 3;

    static const int lines[8][3][2] = {
        {{0,0},{0,1},{0,2}}, {{1,0},{1,1},{1,2}}, {{2,0},{2,1},{2,2}},
        {{0,0},{1,0},{2,0}}, {{0,1},{1,1},{2,1}}, {{0,2},{1,2},{2,2}},
        {{0,0},{1,1},{2,2}}, {{0,2},{1,1},{2,0}}
    };

    for (const auto& ln : lines) {
        int self_cnt = 0;
        int opp_cnt = 0;
        for (int k = 0; k < 3; k++) {
            char ch = sim_board.get_cell(ln[k][0], ln[k][1]);
            if (ch == symbol) self_cnt++;
            else if (ch == opp) opp_cnt++;
        }
        if (opp_cnt == 0 && self_cnt == 2) score += 12;
        else if (self_cnt == 0 && opp_cnt == 2) score -= 14;
    }

    return score;
}

int InfinityTTT_SmartPlayer::minimax(
    const bgf::Board<char>& sim_board, int depth, int max_depth, bool is_maximizing, int alpha, int beta) const {
    bgf::Player<char> self_probe(name, symbol, bgf::PlayerType::AI);
    bgf::Player<char> opp_probe("Opponent", opponent_symbol(), bgf::PlayerType::HUMAN);

    if (sim_board.is_win(self_probe)) return 100 - depth;
    if (sim_board.is_win(opp_probe)) return depth - 100;
    if (depth >= max_depth) return evaluate_board(sim_board);

    if (is_maximizing) {
        int best_score = std::numeric_limits<int>::min();
        for (const auto& move : sim_board.get_valid_moves(symbol)) {
            auto next = sim_board.clone();
            next->update_board(move);
            best_score = std::max(best_score, minimax(*next, depth + 1, max_depth, false, alpha, beta));
            alpha = std::max(alpha, best_score);
            if (beta <= alpha) break;
        }
        return best_score;
    } else {
        int best_score = std::numeric_limits<int>::max();
        for (const auto& move : sim_board.get_valid_moves(opponent_symbol())) {
            auto next = sim_board.clone();
            next->update_board(move);
            best_score = std::min(best_score, minimax(*next, depth + 1, max_depth, true, alpha, beta));
            beta = std::min(beta, best_score);
            if (beta <= alpha) break;
        }
        return best_score;
    }
}

std::optional<bgf::Move<char>> InfinityTTT_SmartPlayer::choose_move() {
    const bgf::Board<char>* board = get_board_ptr();
    if (!board) return std::nullopt;

    std::vector<bgf::Move<char>> candidates = board->get_valid_moves(symbol);
    if (candidates.empty()) return std::nullopt;

    int best_score = std::numeric_limits<int>::min();
    std::optional<bgf::Move<char>> best_move = candidates.front();

    for (const auto& move : candidates) {
        auto next = board->clone();
        next->update_board(move);
        int score = minimax(*next, 0, 5, false, std::numeric_limits<int>::min(), std::numeric_limits<int>::max());

        if (score > best_score) {
            best_score = score;
            best_move = move;
        }
    }

    return best_move;
}

InfinityTTT_UI::InfinityTTT_UI() : bgf::ConsoleUI<char>(3) {}

std::array<std::shared_ptr<bgf::Player<char>>, 2> InfinityTTT_UI::setup_players() {
    std::array<std::shared_ptr<bgf::Player<char>>, 2> players;
    char symbols[2] = { 'X', 'O' };

    for (int i = 0; i < 2; i++) {
        std::string label = "Player " + std::to_string(i + 1) + " (" + symbols[i] + ")";
        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);

        if (type == bgf::PlayerType::HUMAN) {
            players[i] = std::make_shared<bgf::Player<char>>(name, symbols[i], bgf::PlayerType::HUMAN);
        } else if (type == bgf::PlayerType::AI) {
            players[i] = std::make_shared<InfinityTTT_SmartPlayer>(name, symbols[i]);
        } else {
            players[i] = std::make_shared<bgf::RandomPlayer<char>>(name, symbols[i]);
        }
    }

    return players;
}

std::optional<bgf::Move<char>> InfinityTTT_UI::get_human_move(const bgf::Player<char>& player) {
    int x, y;
    std::cout << player.get_name() << " (" << player.get_symbol() << "), enter row and col (0-2): ";
    if (!(std::cin >> x >> y)) {
        std::cin.clear();
        std::cin.ignore(10000, '\n');
        return std::nullopt;
    }
    return bgf::Move<char>(x, y, player.get_symbol());
}