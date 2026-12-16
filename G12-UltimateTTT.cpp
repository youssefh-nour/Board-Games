#include "G12-UltimateTTT.h"
#include <cctype>

UltimateTTT_Board::UltimateTTT_Board() : bgf::Board<char>(9, 9, ' ') {
    for (int i = 0; i < 3; i++) {
        for (int j = 0; j < 3; j++) {
            main_board[i][j] = ' ';
        }
    }
}

int UltimateTTT_Board::get_next_bx() const {
    return next_bx;
}

int UltimateTTT_Board::get_next_by() const {
    return next_by;
}

char UltimateTTT_Board::get_main_cell(int r, int c) const {
    return main_board[r][c];
}

bool UltimateTTT_Board::check_small_win(int bx, int by, char sym) const {
    int start_r = bx * 3;
    int start_c = by * 3;

    for (int i = 0; i < 3; i++) {
        if (board[start_r + i][start_c] == sym &&
            board[start_r + i][start_c + 1] == sym &&
            board[start_r + i][start_c + 2] == sym) {
            return true;
        }
    }

    for (int j = 0; j < 3; j++) {
        if (board[start_r][start_c + j] == sym &&
            board[start_r + 1][start_c + j] == sym &&
            board[start_r + 2][start_c + j] == sym) {
            return true;
        }
    }

    if (board[start_r][start_c] == sym &&
        board[start_r + 1][start_c + 1] == sym &&
        board[start_r + 2][start_c + 2] == sym) {
        return true;
    }

    if (board[start_r][start_c + 2] == sym &&
        board[start_r + 1][start_c + 1] == sym &&
        board[start_r + 2][start_c] == sym) {
        return true;
    }

    return false;
}

bool UltimateTTT_Board::is_small_full(int bx, int by) const {
    int start_r = bx * 3;
    int start_c = by * 3;

    for (int i = 0; i < 3; i++) {
        for (int j = 0; j < 3; j++) {
            if (board[start_r + i][start_c + j] == ' ') {
                return false;
            }
        }
    }
    return true;
}

bool UltimateTTT_Board::is_small_playable(int bx, int by) const {
    return main_board[bx][by] == ' ' && !is_small_full(bx, by);
}

bool UltimateTTT_Board::check_main_win(char sym) const {
    for (int i = 0; i < 3; i++) {
        if (main_board[i][0] == sym && main_board[i][1] == sym && main_board[i][2] == sym) {
            return true;
        }
    }

    for (int j = 0; j < 3; j++) {
        if (main_board[0][j] == sym && main_board[1][j] == sym && main_board[2][j] == sym) {
            return true;
        }
    }

    if (main_board[0][0] == sym && main_board[1][1] == sym && main_board[2][2] == sym) {
        return true;
    }

    if (main_board[0][2] == sym && main_board[1][1] == sym && main_board[2][0] == sym) {
        return true;
    }

    return false;
}

bool UltimateTTT_Board::update_board(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    char sym = toupper(move.get_symbol());

    if (!in_bounds(x, y) || board[x][y] != ' ') {
        return false;
    }

    if (sym != 'X' && sym != 'O') {
        return false;
    }

    int bx = x / 3;
    int by = y / 3;

    if (next_bx != -1 && (bx != next_bx || by != next_by)) {
        return false;
    }

    if (!is_small_playable(bx, by)) {
        return false;
    }

    board[x][y] = sym;
    n_moves++;

    if (check_small_win(bx, by, sym)) {
        main_board[bx][by] = sym;
    }

    int target_bx = x % 3;
    int target_by = y % 3;

    if (is_small_playable(target_bx, target_by)) {
        next_bx = target_bx;
        next_by = target_by;
    } else {
        next_bx = -1;
        next_by = -1;
    }

    return true;
}

bool UltimateTTT_Board::is_win(const bgf::Player<char>& player) const {
    return check_main_win(player.get_symbol());
}

bool UltimateTTT_Board::is_draw(const bgf::Player<char>& player) const {
    if (is_win(player)) {
        return false;
    }
    return get_valid_moves(player.get_symbol()).empty();
}

std::vector<bgf::Move<char>> UltimateTTT_Board::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;

    for (int i = 0; i < 9; i++) {
        for (int j = 0; j < 9; j++) {
            int bx = i / 3;
            int by = j / 3;

            if (board[i][j] == ' ' && is_small_playable(bx, by)) {
                if (next_bx == -1 || (bx == next_bx && by == next_by)) {
                    moves.push_back(bgf::Move<char>(i, j, symbol));
                }
            }
        }
    }

    return moves;
}

UltimateTTT_UI::UltimateTTT_UI() : bgf::ConsoleUI<char>(2) {}

std::array<std::shared_ptr<bgf::Player<char>>, 2> UltimateTTT_UI::setup_players() {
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

std::optional<bgf::Move<char>> UltimateTTT_UI::get_human_move(const bgf::Player<char>& player) {
    const UltimateTTT_Board* u_board = dynamic_cast<const UltimateTTT_Board*>(player.get_board_ptr());
    if (u_board) {
        std::cout << "Main Board:\n";
        for (int i = 0; i < 3; i++) {
            std::cout << "  " << u_board->get_main_cell(i, 0) << " | "
                      << u_board->get_main_cell(i, 1) << " | "
                      << u_board->get_main_cell(i, 2) << "\n";
        }

        int bx = u_board->get_next_bx();
        int by = u_board->get_next_by();
        if (bx == -1) {
            std::cout << "Target sub-board: Any available sub-board\n";
        } else {
            std::cout << "Target sub-board: (" << bx << ", " << by << ") -> rows "
                      << bx * 3 << "-" << bx * 3 + 2 << ", cols "
                      << by * 3 << "-" << by * 3 + 2 << "\n";
        }
    }

    int x, y;
    std::cout << player.get_name() << " (" << player.get_symbol() << "), enter row and col (0-8): ";
    if (!(std::cin >> x >> y)) {
        std::cin.clear();
        std::cin.ignore(10000, '\n');
        return std::nullopt;
    }
    return bgf::Move<char>(x, y, player.get_symbol());
}