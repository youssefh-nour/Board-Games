
#include "Diamond_TicTacToe.h"
#include <algorithm>
#include <iostream>
#include <limits>
#include <cstdlib>

//Board representation and rules

// Create a 5x5 board and mark cells outside the diamond.
DiamondTicTacToeBoard::DiamondTicTacToeBoard()
    : Board<char>(5, 5, ' ')
{
    for (int row = 0; row < 5; row++)
    {
        for (int col = 0; col < 5; col++)
        {
            if (!is_valid_cell(row, col))
                board[row][col] = '#';
        }
    }
}

// A cell belongs to the diamond if its Manhattan distance from the center (2,2) is at most 2.
bool DiamondTicTacToeBoard::is_valid_cell(int row, int column) const
{
    return abs(row - 2) + abs(column - 2) <= 2;
}

//Update the board with a move, return true if successful
bool DiamondTicTacToeBoard::update_board(const Move<char>& move)
{
    int row = move.get_x();
    int col = move.get_y();
    char symbol = move.get_symbol();

    //Check if the cell is within bounds, valid, and empty
    if (!in_bounds(row, col))
        return false;

        if (!is_valid_cell(row, col))
        return false;

    if (board[row][col] != ' ')
        return false;

    board[row][col] = symbol;
    n_moves++;

    return true;
}

/*
Check whether the player has completed:
    - A line of 3 marks in one direction.
    - A line of 4 marks in another direction
*/
bool DiamondTicTacToeBoard::is_win(const Player<char>& player) const
{
    char symbol = player.get_symbol();

    //The four possible line directions
    int rowDir[] = { 0, 1, 1, 1 };
    int colDir[] = { 1, 0, 1, -1 };

    // These arrays store which directions contain complete lines of 3 or 4 marks
    bool hasThree[4] = { false, false, false, false };
    bool hasFour[4] = { false, false, false, false };

    //Examine every cell as a possible starting point
    for (int row = 0; row < 5; row++)
    {
        for (int col = 0; col < 5; col++)
        {
            if (!is_valid_cell(row, col))
                continue;

            if (board[row][col] != symbol)
                continue;

            //Try all four directions
            for (int d = 0; d < 4; d++)
            {
                //check if the next 3 cells form a line.
                bool threeInLine = true;

                for (int k = 1; k < 3; k++)
                {
                    int nextRow = row + k * rowDir[d];
                    int nextCol = col + k * colDir[d];

                    if (!in_bounds(nextRow, nextCol) ||
                        !is_valid_cell(nextRow, nextCol) ||
                        board[nextRow][nextCol] != symbol)
                    {
                        threeInLine = false;
                        break;
                    }
                }

                if (threeInLine)
                    hasThree[d] = true;

                //Check if the next 4 cells form a line
                bool fourInLine = true;

                for (int k = 1; k < 4; k++)
                {
                    int nextRow = row + k * rowDir[d];
                    int nextCol = col + k * colDir[d];

                    if (!in_bounds(nextRow, nextCol) ||
                        !is_valid_cell(nextRow, nextCol) ||
                        board[nextRow][nextCol] != symbol)
                    {
                        fourInLine = false;
                        break;
                    }
                }

                if (fourInLine)
                    hasFour[d] = true;
            }
        }
    }

    // The two completed lines must have different directions.
    for (int threeDir = 0; threeDir < 4; threeDir++)
    {
        for (int fourDir = 0; fourDir < 4; fourDir++)
        {
            if (threeDir != fourDir &&
                hasThree[threeDir] &&
                hasFour[fourDir])
            {
                return true;
            }
        }
    }

    return false;
}

// Check for draw after full board, no winner.
bool DiamondTicTacToeBoard::is_draw(const Player<char>& player) const
{
    return n_moves == 13;
}

//Return empty cells for random player or AI to choose from
vector<Move<char>> DiamondTicTacToeBoard::get_valid_moves(char symbol) const
{
    vector<Move<char>> moves;

    for (int row = 0; row < 5; row++)
    {
        for (int col = 0; col < 5; col++)
        {
            if (is_valid_cell(row, col) && board[row][col] == ' ')
            {
                moves.push_back(Move<char>(row, col, symbol));
            }
        }
    }

    return moves;
}

bool DiamondTicTacToeBoard::undo_move(const Move<char>& move)
{
    int row = move.get_x();
    int col = move.get_y();

    if (!in_bounds(row, col) || !is_valid_cell(row, col) || board[row][col] == ' ')
        return false;

    board[row][col] = ' ';
    n_moves--;
    return true;
}

unique_ptr<Board<char>> DiamondTicTacToeBoard::clone() const
{
    return make_unique<DiamondTicTacToeBoard>(*this);
}


//Smart AI player

DiamondSmartPlayer::DiamondSmartPlayer(string name, char symbol)
    : Player<char>(name, symbol, PlayerType::AI)
{
}

char DiamondSmartPlayer::opponent_symbol() const
{
    return (symbol == 'X') ? 'O' : 'X';
}

int DiamondSmartPlayer::evaluate_board(const Board<char>& sim_board) const
{
    char opp = opponent_symbol();
    int rowDir[] = { 0, 1, 1, 1 };
    int colDir[] = { 1, 0, 1, -1 };

    auto in_diamond = [](int r, int c)
    {
        return r >= 0 && r < 5 && c >= 0 && c < 5 && (abs(r - 2) + abs(c - 2) <= 2);
    };

    int score = 0;

    if (sim_board.get_cell(2, 2) == symbol)
        score += 4;
    else if (sim_board.get_cell(2, 2) == opp)
        score -= 4;

    bool selfThree[4] = { false, false, false, false };
    bool selfFour[4] = { false, false, false, false };
    bool oppThree[4] = { false, false, false, false };
    bool oppFour[4] = { false, false, false, false };

    for (int row = 0; row < 5; row++)
    {
        for (int col = 0; col < 5; col++)
        {
            if (!in_diamond(row, col))
                continue;

            for (int d = 0; d < 4; d++)
            {
                // Score 3-cell segments
                if (in_diamond(row + 2 * rowDir[d], col + 2 * colDir[d]))
                {
                    int selfCount = 0;
                    int oppCount = 0;
                    for (int k = 0; k < 3; k++)
                    {
                        char cell = sim_board.get_cell(row + k * rowDir[d], col + k * colDir[d]);
                        if (cell == symbol) selfCount++;
                        else if (cell == opp) oppCount++;
                    }

                    if (oppCount == 0)
                    {
                        if (selfCount == 3) selfThree[d] = true;
                        else if (selfCount == 2) score += 8;
                        else if (selfCount == 1) score += 1;
                    }
                    else if (selfCount == 0)
                    {
                        if (oppCount == 3) oppThree[d] = true;
                        else if (oppCount == 2) score -= 10;
                        else if (oppCount == 1) score -= 1;
                    }
                }

                // Score 4-cell segments
                if (in_diamond(row + 3 * rowDir[d], col + 3 * colDir[d]))
                {
                    int selfCount = 0;
                    int oppCount = 0;
                    for (int k = 0; k < 4; k++)
                    {
                        char cell = sim_board.get_cell(row + k * rowDir[d], col + k * colDir[d]);
                        if (cell == symbol) selfCount++;
                        else if (cell == opp) oppCount++;
                    }

                    if (oppCount == 0)
                    {
                        if (selfCount == 4) selfFour[d] = true;
                        else if (selfCount == 3) score += 45;
                        else if (selfCount == 2) score += 10;
                        else if (selfCount == 1) score += 2;
                    }
                    else if (selfCount == 0)
                    {
                        if (oppCount == 4) oppFour[d] = true;
                        else if (oppCount == 3) score -= 55;
                        else if (oppCount == 2) score -= 12;
                        else if (oppCount == 1) score -= 2;
                    }
                }
            }
        }
    }

    for (int d = 0; d < 4; d++)
    {
        if (selfThree[d]) score += 35;
        if (selfFour[d]) score += 80;
        if (oppThree[d]) score -= 40;
        if (oppFour[d]) score -= 90;
    }

    return score;
}

int DiamondSmartPlayer::minimax(Board<char>& sim_board, int depth, int max_depth, bool is_maximizing, int alpha, int beta) const
{
    Player<char> self_probe(name, symbol, PlayerType::AI);
    Player<char> opp_probe("Opponent", opponent_symbol(), PlayerType::HUMAN);

    if (sim_board.is_win(self_probe))
        return 1000 - depth;

    if (sim_board.is_win(opp_probe))
        return depth - 1000;

    if (sim_board.is_draw(self_probe))
        return 0;

    if (depth >= max_depth)
        return evaluate_board(sim_board);

    if (is_maximizing)
    {
        int best_score = numeric_limits<int>::min();

        for (const auto& move : sim_board.get_valid_moves(symbol))
        {
            sim_board.update_board(move);
            best_score = max(best_score, minimax(sim_board, depth + 1, max_depth, false, alpha, beta));
            sim_board.undo_move(move);

            alpha = max(alpha, best_score);
            if (beta <= alpha)
                break;
        }

        return best_score;
    }
    else
    {
        int best_score = numeric_limits<int>::max();

        for (const auto& move : sim_board.get_valid_moves(opponent_symbol()))
        {
            sim_board.update_board(move);
            best_score = min(best_score, minimax(sim_board, depth + 1, max_depth, true, alpha, beta));
            sim_board.undo_move(move);

            beta = min(beta, best_score);
            if (beta <= alpha)
                break;
        }

        return best_score;
    }
}

optional<Move<char>> DiamondSmartPlayer::choose_move()
{
    const Board<char>* board = get_board_ptr();
    if (!board)
        return nullopt;

    unique_ptr<Board<char>> sim_board = board->clone();
    if (!sim_board)
        return nullopt;

    vector<Move<char>> candidates = sim_board->get_valid_moves(symbol);
    if (candidates.empty())
        return nullopt;

    // Order moves from center outward to improve alpha-beta pruning
    sort(candidates.begin(), candidates.end(), [](const Move<char>& a, const Move<char>& b)
    {
        int da = abs(a.get_x() - 2) + abs(a.get_y() - 2);
        int db = abs(b.get_x() - 2) + abs(b.get_y() - 2);
        return da < db;
    });

    int max_depth = (candidates.size() <= 7) ? 13 : (candidates.size() >= 12 ? 4 : 5);
    int best_score = numeric_limits<int>::min();
    optional<Move<char>> best_move = candidates.front();

    for (const auto& move : candidates)
    {
        sim_board->update_board(move);
        int score = minimax(*sim_board, 0, max_depth, false, numeric_limits<int>::min(), numeric_limits<int>::max());
        sim_board->undo_move(move);

        if (score > best_score)
        {
            best_score = score;
            best_move = move;
        }
    }

    return best_move;
}


//User interface

// Set the display width for a 5x5 board.
DiamondTicTacToeUI::DiamondTicTacToeUI()
    : ConsoleUI<char>(5)
{
}

//player setup
array<shared_ptr<Player<char>>, 2> DiamondTicTacToeUI::setup_players()
{
    array<shared_ptr<Player<char>>, 2> players;

    string name;
    string type_input;

    for (int i = 0; i < 2; i++)
    {
        char symbol = (i == 0) ? 'X' : 'O';

        cout << "Enter Player " << i + 1 << " name: ";
        getline(cin >> ws, name);

        cout << "Choose player type:\n";
        cout << "1. Human\n";
        cout << "2. Random Computer\n";
        cout << "3. Smart AI\n";
        cout << "Your choice: ";

        getline(cin >> ws, type_input);

        while (type_input != "1" && type_input != "2" && type_input != "3")
        {
            cout << "Invalid choice. Enter 1, 2, or 3: ";
            getline(cin >> ws, type_input);
        }

        if (type_input == "1")
        {
            players[i] = make_shared<Player<char>>(
                name, symbol, PlayerType::HUMAN
            );
        }
        else if (type_input == "3")
        {
            players[i] = make_shared<DiamondSmartPlayer>(
                name, symbol
            );
        }
        else
        {
            players[i] = make_shared<RandomPlayer<char>>(
                name, symbol
            );
        }
    }

    return players;
}

//Read move from human player, validate input, and return a Move object
optional<Move<char>> DiamondTicTacToeUI::get_human_move(
    const Player<char>& player)
{
    int row, col;

    cout << player.get_name() << " (" << player.get_symbol() << "), ";
    cout << "enter row and column (0-4): ";

    while (!(cin >> row >> col))
    {
        cout << "Invalid input. Enter two numbers: ";

        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
    }

    if (row < 0 || row > 4 || col < 0 || col > 4)
    {
        cout << "Coordinates must be between 0 and 4.\n";
        return nullopt;
    }

    return Move<char>(row, col, player.get_symbol());
}
