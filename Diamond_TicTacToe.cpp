
#include "Diamond_TicTacToe.h"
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
        cout << "Your choice: ";

        getline(cin >> ws, type_input);

        while (type_input != "1" && type_input != "2")
        {
            cout << "Invalid choice. Enter 1 or 2: ";
            getline(cin >> ws, type_input);
        }

        if (type_input == "1")
        {
            players[i] = make_shared<Player<char>>(
                name, symbol, PlayerType::HUMAN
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
