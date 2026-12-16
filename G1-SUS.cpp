#include "G1-SUS.h"
#include <cctype>

SUS_Board::SUS_Board() : bgf::Board<char>(3, 3, ' ') {}

int SUS_Board::count_sus() const {
    int count = 0;

    for (int i = 0; i < 3; i++) {
        if (board[i][0] == 'S' && board[i][1] == 'U' && board[i][2] == 'S') {
            count++;
        }
    }

    for (int j = 0; j < 3; j++) {
        if (board[0][j] == 'S' && board[1][j] == 'U' && board[2][j] == 'S') {
            count++;
        }
    }

    if (board[0][0] == 'S' && board[1][1] == 'U' && board[2][2] == 'S') {
        count++;
    }

    if (board[0][2] == 'S' && board[1][1] == 'U' && board[2][0] == 'S') {
        count++;
    }

    return count;
}

int SUS_Board::get_score(char symbol) const {
    if (toupper(symbol) == 'S') {
        return score_S;
    }
    return score_U;
}

bool SUS_Board::update_board(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    char sym = toupper(move.get_symbol());

    if (!in_bounds(x, y) || board[x][y] != ' ') {
        return false;
    }

    if (sym != 'S' && sym != 'U') {
        return false;
    }

    int before = count_sus();
    board[x][y] = sym;
    n_moves++;
    int after = count_sus();

    if (sym == 'S') {
        score_S += (after - before);
    } else {
        score_U += (after - before);
    }

    return true;
}

bool SUS_Board::is_win(const bgf::Player<char>& player) const {
    if (n_moves < 9) {
        return false;
    }
    char my_sym = player.get_symbol();
    char opp_sym = (my_sym == 'S') ? 'U' : 'S';
    return get_score(my_sym) > get_score(opp_sym);
}

bool SUS_Board::is_lose(const bgf::Player<char>& player) const {
    if (n_moves < 9) {
        return false;
    }
    char my_sym = player.get_symbol();
    char opp_sym = (my_sym == 'S') ? 'U' : 'S';
    return get_score(my_sym) < get_score(opp_sym);
}

bool SUS_Board::is_draw(const bgf::Player<char>& player) const {
    return (n_moves == 9 && score_S == score_U);
}

std::vector<bgf::Move<char>> SUS_Board::get_valid_moves(char symbol) const {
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

SUS_UI::SUS_UI() : bgf::ConsoleUI<char>(3) {}

std::array<std::shared_ptr<bgf::Player<char>>, 2> SUS_UI::setup_players() {
    std::array<std::shared_ptr<bgf::Player<char>>, 2> players;
    char symbols[2] = { 'S', 'U' };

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

std::optional<bgf::Move<char>> SUS_UI::get_human_move(const bgf::Player<char>& player) {
    const SUS_Board* sus_board = dynamic_cast<const SUS_Board*>(player.get_board_ptr());
    if (sus_board) {
        std::cout << "Score -> S: " << sus_board->get_score('S')
                  << " | U: " << sus_board->get_score('U') << "\n";
    }

    int x, y;
    std::cout << player.get_name() << " (" << player.get_symbol() << "), enter row and col (0-2): ";
    if (!(std::cin >> x >> y)) {
        std::cin.clear();
        std::cin.ignore(10000, '\n');
        return std::nullopt;
    }
    return bgf::Move<char>(x, y, player.get_symbol());
}