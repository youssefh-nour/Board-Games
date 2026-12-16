#include "G4_word_tic_tac_toe.h"
#include <cctype>
#include <fstream>
#include <iostream>
#include <limits>
#include <string>
using namespace std;
using namespace bgf;

G4_Word_tic_tac_toe::G4_Word_tic_tac_toe(const string& dict_file) : Board<char>(3, 3, '.') {
    dict = {
        "CAT", "CAR", "BAT", "DOG", "FOX", "COW", "HEN", "PIG", "RAT", "OWL",
        "ANT", "BEE", "APE", "ELK", "EMU", "YAK", "MAN", "BOY", "SUN", "SKY",
        "SEA", "MAP", "PEN", "CUP", "BAG", "BOX", "BED", "BUS", "VAN", "JET",
        "TOP", "POT", "PAN", "JAR", "KEY", "LOG", "NUT", "PIE", "TEA", "ICE"
    };
    load_dictionary(dict_file);
}

void G4_Word_tic_tac_toe::load_dictionary(const string& filename) {
    ifstream in(filename);
    if (!in.is_open()) return;

    string word;
    while (in >> word) {
        if (word.size() == 3) {
            string norm;
            for (char c : word) {
                unsigned char uc = static_cast<unsigned char>(c);
                if (isalpha(uc)) {
                    norm.push_back(static_cast<char>(toupper(uc)));
                }
            }
            if (norm.size() == 3) {
                dict.insert(norm);
            }
        }
    }
}

bool G4_Word_tic_tac_toe::has_valid_word() const {
    const string lines[8] = {
        {board[0][0], board[0][1], board[0][2]},
        {board[1][0], board[1][1], board[1][2]},
        {board[2][0], board[2][1], board[2][2]},
        {board[0][0], board[1][0], board[2][0]},
        {board[0][1], board[1][1], board[2][1]},
        {board[0][2], board[1][2], board[2][2]},
        {board[0][0], board[1][1], board[2][2]},
        {board[0][2], board[1][1], board[2][0]}
    };

    for (const auto& s : lines) {
        if (s[0] != blank && s[1] != blank && s[2] != blank) {
            if (dict.count(s) > 0) {
                return true;
            }
        }
    }
    return false;
}

bool G4_Word_tic_tac_toe::update_board(const Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    unsigned char uc = static_cast<unsigned char>(move.get_symbol());
    char ch = static_cast<char>(toupper(uc));

    if (!in_bounds(x, y) || board[x][y] != blank) return false;
    if (!isalpha(uc)) return false;

    board[x][y] = ch;
    ++n_moves;
    return true;
}

bool G4_Word_tic_tac_toe::is_win(const Player<char>& /*player*/) const {
    return has_valid_word();
}

bool G4_Word_tic_tac_toe::is_lose(const Player<char>& /*player*/) const {
    return false;
}

bool G4_Word_tic_tac_toe::is_draw(const Player<char>& player) const {
    return !is_win(player) && n_moves >= 9;
}

vector<Move<char>> G4_Word_tic_tac_toe::get_valid_moves(char /*symbol*/) const {
    vector<Move<char>> moves;
    if (has_valid_word() || n_moves >= 9) return moves;
    for (int i = 0; i < 3; ++i) {
        for (int j = 0; j < 3; ++j) {
            if (board[i][j] == blank) {
                for (char c = 'A'; c <= 'Z'; ++c) {
                    moves.emplace_back(i, j, c);
                }
            }
        }
    }
    return moves;
}

const unordered_set<string>& G4_Word_tic_tac_toe::get_dictionary() const {
    return dict;
}

bool G4_Word_tic_tac_toe::undo_move(const Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    if (!in_bounds(x, y) || board[x][y] == blank) return false;
    board[x][y] = blank;
    --n_moves;
    return true;
}

unique_ptr<Board<char>> G4_Word_tic_tac_toe::clone() const {
    return make_unique<G4_Word_tic_tac_toe>(*this);
}

G4_Word_SmartPlayer::G4_Word_SmartPlayer(string name, char symbol)
    : Player<char>(move(name), symbol, PlayerType::AI) {}

optional<Move<char>> G4_Word_SmartPlayer::choose_move() {
    const Board<char>* board = get_board_ptr();
    if (!board) return nullopt;

    const G4_Word_tic_tac_toe* word_board = dynamic_cast<const G4_Word_tic_tac_toe*>(board);
    if (!word_board) {
        auto moves = board->get_valid_moves(symbol);
        if (moves.empty()) return nullopt;
        return moves.front();
    }

    const auto& dict = word_board->get_dictionary();
    char grid[3][3];
    for (int i = 0; i < 3; ++i) {
        for (int j = 0; j < 3; ++j) {
            grid[i][j] = board->get_cell(i, j);
        }
    }

    static const int lines[8][3][2] = {
        {{0,0},{0,1},{0,2}}, {{1,0},{1,1},{1,2}}, {{2,0},{2,1},{2,2}},
        {{0,0},{1,0},{2,0}}, {{0,1},{1,1},{2,1}}, {{0,2},{1,2},{2,2}},
        {{0,0},{1,1},{2,2}}, {{0,2},{1,1},{2,0}}
    };

    auto has_word = [&]() {
        for (const auto& ln : lines) {
            char a = grid[ln[0][0]][ln[0][1]];
            char b = grid[ln[1][0]][ln[1][1]];
            char c = grid[ln[2][0]][ln[2][1]];
            if (a != '.' && b != '.' && c != '.') {
                string w = { a, b, c };
                if (dict.count(w) > 0) return true;
            }
        }
        return false;
    };

    auto count_opp_winning_replies = [&]() {
        int wins = 0;
        for (const auto& ln : lines) {
            int blanks = 0;
            int blank_idx = -1;
            for (int k = 0; k < 3; ++k) {
                if (grid[ln[k][0]][ln[k][1]] == '.') {
                    ++blanks;
                    blank_idx = k;
                }
            }
            if (blanks == 1) {
                string w = {
                    grid[ln[0][0]][ln[0][1]],
                    grid[ln[1][0]][ln[1][1]],
                    grid[ln[2][0]][ln[2][1]]
                };
                for (char ch = 'A'; ch <= 'Z'; ++ch) {
                    w[blank_idx] = ch;
                    if (dict.count(w) > 0) {
                        ++wins;
                        break;
                    }
                }
            }
        }
        return wins;
    };

    auto count_open_patterns = [&]() {
        int score = 0;
        for (const auto& ln : lines) {
            char a = grid[ln[0][0]][ln[0][1]];
            char b = grid[ln[1][0]][ln[1][1]];
            char c = grid[ln[2][0]][ln[2][1]];
            int filled = (a != '.') + (b != '.') + (c != '.');
            if (filled == 1 || filled == 2) {
                for (const string& w : dict) {
                    if ((a == '.' || a == w[0]) &&
                        (b == '.' || b == w[1]) &&
                        (c == '.' || c == w[2])) {
                        score += filled;
                    }
                }
            }
        }
        return score;
    };

    // Immediate winning word
    for (int i = 0; i < 3; ++i) {
        for (int j = 0; j < 3; ++j) {
            if (grid[i][j] != '.') continue;
            for (char ch = 'A'; ch <= 'Z'; ++ch) {
                grid[i][j] = ch;
                if (has_word()) return Move<char>(i, j, ch);
                grid[i][j] = '.';
            }
        }
    }

    int best_score = numeric_limits<int>::min();
    optional<Move<char>> best_move = nullopt;

    for (int i = 0; i < 3; ++i) {
        for (int j = 0; j < 3; ++j) {
            if (grid[i][j] != '.') continue;
            for (char ch = 'A'; ch <= 'Z'; ++ch) {
                grid[i][j] = ch;
                int opp_wins = count_opp_winning_replies();
                int score = (opp_wins == 0 ? 10000 : -10000 * opp_wins);
                score += count_open_patterns();
                if (i == 1 && j == 1) score += 20;
                grid[i][j] = '.';

                if (!best_move || score > best_score) {
                    best_score = score;
                    best_move = Move<char>(i, j, ch);
                }
            }
        }
    }

    return best_move;
}

G4_Word_tic_tac_toe_UI::G4_Word_tic_tac_toe_UI() : ConsoleUI<char>(1) {}

array<shared_ptr<Player<char>>, 2> G4_Word_tic_tac_toe_UI::setup_players() {
    string name1 = prompt_player_name("Player 1");
    PlayerType type1 = prompt_player_type("Player 1");
    string name2 = prompt_player_name("Player 2");
    PlayerType type2 = prompt_player_type("Player 2");

    auto make_p = [](const string& name, PlayerType t) -> shared_ptr<Player<char>> {
        if (t == PlayerType::RANDOM) {
            return make_shared<RandomPlayer<char>>(name, 'A');
        }
        if (t == PlayerType::AI) {
            return make_shared<G4_Word_SmartPlayer>(name, 'A');
        }
        return make_shared<Player<char>>(name, 'A', PlayerType::HUMAN);
    };

    return { make_p(name1, type1), make_p(name2, type2) };
}
optional<Move<char>> G4_Word_tic_tac_toe_UI::get_human_move(const Player<char>& player) {
    int x, y;
    char ch;
    cout << player.get_name() << ", enter row, col (0-2) and letter (e.g. 0 0 C): ";
    if (!(cin >> x >> y >> ch)) {
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        return nullopt;
    }
    return Move<char>(x, y, ch);
}