#include "Memory_TicTacToe.h"
#include <iostream>
#include <limits>

using namespace std;
using namespace bgf;


// -------------------- BOARD CONSTRUCTOR --------------------

MemoryTicTacToeBoard::MemoryTicTacToeBoard()
    : Board<char>(3, 3, ' ')
{
}


// -------------------- UPDATE BOARD --------------------

bool MemoryTicTacToeBoard::update_board(const Move<char>& move)
{
    // Get the row, column, and symbol from the move.
    int x = move.get_x();
    int y = move.get_y();
    char symbol = move.get_symbol();

    // Reject the move if the coordinates are outside the board.
    if (!in_bounds(x, y))
    {
        return false;
    }

    // Reject the move if the selected cell is already occupied.
    if (board[x][y] != ' ')
    {
        return false;
    }

    // Place the player's symbol in the selected cell.
    board[x][y] = symbol;

    // Increase the number of moves made.
    n_moves++;

    return true;
}


// -------------------- CHECK FOR A WIN --------------------

bool MemoryTicTacToeBoard::is_win(const Player<char>& player) const
{
    // Get the symbol belonging to the player.
    char symbol = player.get_symbol();

    // Check all three rows.
    for (int i = 0; i < 3; i++)
    {
        if (board[i][0] == symbol &&
            board[i][1] == symbol &&
            board[i][2] == symbol)
        {
            return true;
        }
    }

    // Check all three columns.
    for (int j = 0; j < 3; j++)
    {
        if (board[0][j] == symbol &&
            board[1][j] == symbol &&
            board[2][j] == symbol)
        {
            return true;
        }
    }

    // Check the diagonal from top-left to bottom-right.
    if (board[0][0] == symbol &&
        board[1][1] == symbol &&
        board[2][2] == symbol)
    {
        return true;
    }

    // Check the diagonal from top-right to bottom-left.
    if (board[0][2] == symbol &&
        board[1][1] == symbol &&
        board[2][0] == symbol)
    {
        return true;
    }

    // No winning combination was found.
    return false;
}


// -------------------- CHECK FOR A DRAW --------------------

bool MemoryTicTacToeBoard::is_draw(const Player<char>& player) const
{
    // A draw happens when all nine cells are occupied
    // and the current player has not won.
    return n_moves == 9 && !is_win(player);
}


// -------------------- DISPLAY BOARD --------------------


vector<vector<char>> MemoryTicTacToeBoard::get_display_matrix() const
{
    // Check whether the board contains a winning line.
    auto has_winning_line = [this](char symbol)
    {
        // Check rows.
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

        // Check diagonals.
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

    // Check whether either player has won.
    bool someone_won =
        has_winning_line('X') || has_winning_line('O');

    // Check whether the board is completely full.
    bool board_full = (n_moves == 9);

    // Reveal the entire board when the game ends.
    if (someone_won || board_full)
    {
        return board;
    }

    // Otherwise, keep every cell hidden.
    vector<vector<char>> display(3, vector<char>(3, ' '));

    return display;
}

// -------------------- GET VALID MOVES --------------------

vector<Move<char>> MemoryTicTacToeBoard::get_valid_moves(char symbol) const
{
    // This vector will contain all currently available moves.
    vector<Move<char>> moves;

    // Visit every row.
    for (int i = 0; i < 3; i++)
    {
        // Visit every column.
        for (int j = 0; j < 3; j++)
        {
            // If the cell is empty, it is a valid move.
            if (board[i][j] == ' ')
            {
                // Add that position to the list of valid moves.
                moves.push_back(Move<char>(i, j, symbol));
            }
        }
    }

    // Return all available moves.
    return moves;
}


// -------------------- UI CONSTRUCTOR --------------------

MemoryTicTacToeUI::MemoryTicTacToeUI()
    : ConsoleUI<char>(3)
{
}


// -------------------- SETUP PLAYERS --------------------

array<shared_ptr<Player<char>>, 2> MemoryTicTacToeUI::setup_players()
{
    // This function creates one player at a time.
    auto create_player = [this](const string& label, char symbol)
        -> shared_ptr<Player<char>>
    {
        // Ask the player for their name.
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

        // Create a random computer player if option 2 was selected.
        if (choice == 2)
        {
            return make_shared<RandomPlayer<char>>(name, symbol);
        }

        // Otherwise, create a normal human player.
        return make_shared<Player<char>>(name, symbol, PlayerType::HUMAN);
    };

    // Create both players, assigning X to the first and O to the second.
    return {
        create_player("Player 1", 'X'),
        create_player("Player 2", 'O')
    };
}


// -------------------- GET HUMAN MOVE --------------------

optional<Move<char>> MemoryTicTacToeUI::get_human_move(
    const Player<char>& player)
{
    // Variables to store the selected row and column.
    int x, y;

    // Keep asking until valid coordinates are entered.
    while (true)
    {
        cout << player.get_name() << " (" << player.get_symbol() << ")";
        cout << ", enter row and column (0-2): ";

        // Read the player's coordinates.
        if (!(cin >> x >> y))
        {
            // Handle non-numeric input.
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

        // Create and return the move using the player's symbol.
        // The board will separately check whether the cell is occupied.
        return Move<char>(x, y, player.get_symbol());
    }
}