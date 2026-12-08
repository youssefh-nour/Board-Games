#include "NumericalBoard.h"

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