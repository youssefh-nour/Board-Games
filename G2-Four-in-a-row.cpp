#include "G2-Four-in-a-row.h"
#include <cctype>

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