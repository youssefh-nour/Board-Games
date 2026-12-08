#include "Memory_TicTacToe.h"
#include <iostream>
#include <limits>

using namespace std;
using namespace bgf;


//Board constructor

MemoryTicTacToeBoard::MemoryTicTacToeBoard()
    : Board<char>(3, 3, ' ')
{
}


// Update board

bool MemoryTicTacToeBoard::update_board(const Move<char>& move)
{
    // Get the row, column, and symbol from the move
    int x = move.get_x();
    int y = move.get_y();
    char symbol = move.get_symbol();

    // Reject the move if coord. outside board
    if (!in_bounds(x, y))
    {
        return false;
    }

    // Reject the move if the selected cell is occupied
    if (board[x][y] != ' ')
    {
        return false;
    }

    // Place the player's symbol in selected cell
    board[x][y] = symbol;

    // Increase the number of moves made
    n_moves++;

    return true;
}


//Checking for a win

bool MemoryTicTacToeBoard::is_win(const Player<char>& player) const
{
    char symbol = player.get_symbol();

    // Check all three rows
    for (int i = 0; i < 3; i++)
    {
        if (board[i][0] == symbol &&
            board[i][1] == symbol &&
            board[i][2] == symbol)
        {
            return true;
        }
    }

    // Check all columns
    for (int j = 0; j < 3; j++)
    {
        if (board[0][j] == symbol &&
            board[1][j] == symbol &&
            board[2][j] == symbol)
        {
            return true;
        }
    }

    // Check diagonal from top-left to bottom-right
    if (board[0][0] == symbol &&
        board[1][1] == symbol &&
        board[2][2] == symbol)
    {
        return true;
    }

    // Check the diagonal from top-right to bottom-left
    if (board[0][2] == symbol &&
        board[1][1] == symbol &&
        board[2][0] == symbol)
    {
        return true;
    }

    // No winning combination was found.
    return false;
}


//Check for a draw

bool MemoryTicTacToeBoard::is_draw(const Player<char>& player) const
{
    // A draw happens when all nine cells are occupied
    // and the current player has not won.
    return n_moves == 9 && !is_win(player);
}


// Display board


vector<vector<char>> MemoryTicTacToeBoard::get_display_matrix() const
{
    // Check whether the board contains a winning line.
    auto has_winning_line = [this](char symbol)
    {
        // Check rows
        for (int i = 0; i < 3; i++)
        {
            if (board[i][0] == symbol &&
                board[i][1] == symbol &&
                board[i][2] == symbol)
            {
                return true;
            }
        }

        // Check columns.
        for (int j = 0; j < 3; j++)
        {
            if (board[0][j] == symbol &&
                board[1][j] == symbol &&
                board[2][j] == symbol)
            {
                return true;
            }
        }

        // Check diagonals
        if (board[0][0] == symbol &&
            board[1][1] == symbol &&
            board[2][2] == symbol)
        {
            return true;
        }

        if (board[0][2] == symbol &&
            board[1][1] == symbol &&
            board[2][0] == symbol)
        {
            return true;
        }

        return false;
    };

    // Check if either player has won
    bool someone_won =
        has_winning_line('X') || has_winning_line('O');

    // Check if board is full
    bool board_full = (n_moves == 9);

    // Reveal the entire board when the game ends, otherwise keep it hidden
    if (someone_won || board_full)
    {
        return board;
    }
    vector<vector<char>> display(3, vector<char>(3, ' '));

    return display;
}

// Get valid moves

vector<Move<char>> MemoryTicTacToeBoard::get_valid_moves(char symbol) const
{
    // This vector will contain all currently available moves
    vector<Move<char>> moves;

    // Visit every row
    for (int i = 0; i < 3; i++)
    {
        // Visit every column.
        for (int j = 0; j < 3; j++)
        {
            // If the cell is empty, it is valid 
            if (board[i][j] == ' ')
            {
                // Add that position to list of valid moves
                moves.push_back(Move<char>(i, j, symbol));
            }
        }
    }

    // Return all available moves
    return moves;
}


// UI consrtuctor

MemoryTicTacToeUI::MemoryTicTacToeUI()
    : ConsoleUI<char>(3)
{
}


//Setup players

array<shared_ptr<Player<char>>, 2> MemoryTicTacToeUI::setup_players()
{
    // func. create one player at a time
    auto create_player = [this](const string& label, char symbol)
        -> shared_ptr<Player<char>>
    {
        // Ask the player for their name
        string name = prompt_player_name(label);

        // Ask whether this player is human or computer-controlled.
        int choice;

        cout << "Choose " << label << " type:\n";
        cout << "1. Human\n";
        cout << "2. Random Computer\n";
        cout << "> ";

        // Keep asking until the player enters a valid choice.
        while (!(cin >> choice) || (choice != 1 && choice != 2))
        {
            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');

            cout << "Invalid choice. Enter 1 or 2: ";
        }

        // option 2 -> create random computer. otherwise, normal human
        if (choice == 2)
        {
            return make_shared<RandomPlayer<char>>(name, symbol);
        }
        return make_shared<Player<char>>(name, symbol, PlayerType::HUMAN);
    };

    // Create both players, assign X to the first and O to the second
    return {
        create_player("Player 1", 'X'),
        create_player("Player 2", 'O')
    };
}


// Get human move

optional<Move<char>> MemoryTicTacToeUI::get_human_move(
    const Player<char>& player)
{
    // row&column variables
    int x, y;

    // Keep asking until valid coordinates are entered
    while (true)
    {
        cout << player.get_name() << " (" << player.get_symbol() << ")";
        cout << ", enter row and column (0-2): ";

        // Read player coordinates
        if (!(cin >> x >> y))
        {
            // Handle non-numeric input
            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');

            cout << "Invalid input. Please enter two numbers.\n";
            continue;
        }

        // Check whether the coordinates are inside the board.
        //note: for some reason if (!in_bounds(x, y)) does not work here, so I will just check the range manually
        if (x < 0 || x > 2 || y < 0 || y > 2)
        {
            cout << "Invalid position. Row and column must be between 0 and 2.\n";
            continue;
        }

        // Create and return the move using the player symbol
        // The board will separately check whether the cell is occupied.
        return Move<char>(x, y, player.get_symbol());
    }
}
