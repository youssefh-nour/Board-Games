#include "G3_5x5_tic_tac_toe.h"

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