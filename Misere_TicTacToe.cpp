
#include "Misere_TicTacToe.h"
#include <algorithm>
#include <iostream>
#include <limits>

//Board rules

//empty 3x3 board creation
MisereTicTacToeBoard::MisereTicTacToeBoard()
    : Board<char>(3, 3, ' ')
{
}

//place player mark
bool MisereTicTacToeBoard::update_board(const Move<char>& move)
{
    int x = move.get_x();
    int y = move.get_y();
    char symbol = move.get_symbol();

    //validate bounds
    if (!in_bounds(x, y))
        return false;

    //validate empty cell
    if (board[x][y] != ' ')
        return false;

    //mark placement & increment count
    board[x][y] = symbol;
    n_moves++;

    return true;
}

//The framework implementation for reversing win & loss from regular tictactoe
bool MisereTicTacToeBoard::is_win(const Player<char>& player) const
{
    return false;
}

//Check whether this player has completed a line; loses if true
bool MisereTicTacToeBoard::is_lose(const Player<char>& player) const
{
    char symbol = player.get_symbol();

    //Check rows
    for (int i = 0; i < 3; i++)
    {
        if (board[i][0] == symbol &&
            board[i][1] == symbol &&
            board[i][2] == symbol)
            return true;
    }

    //Check columns
    for (int j = 0; j < 3; j++)
    {
        if (board[0][j] == symbol &&
            board[1][j] == symbol &&
            board[2][j] == symbol)
            return true;
    }

    //Check diagonals
    if (board[0][0] == symbol &&
        board[1][1] == symbol &&
        board[2][2] == symbol)
        return true;

    if (board[0][2] == symbol &&
        board[1][1] == symbol &&
        board[2][0] == symbol)
        return true;

    return false;
}

//Check for draw after full board, no winner
bool MisereTicTacToeBoard::is_draw(const Player<char>& player) const
{
    return n_moves == 9;
}

//Return every currently empty cell for random player or AI to choose from
vector<Move<char>> MisereTicTacToeBoard::get_valid_moves(char symbol) const
{
    vector<Move<char>> moves;

    for (int i = 0; i < 3; i++)
    {
        for (int j = 0; j < 3; j++)
        {
            if (board[i][j] == ' ')
                moves.push_back(Move<char>(i, j, symbol));
        }
    }

    return moves;
}

bool MisereTicTacToeBoard::undo_move(const Move<char>& move)
{
    int x = move.get_x();
    int y = move.get_y();

    if (!in_bounds(x, y) || board[x][y] == ' ')
        return false;

    board[x][y] = ' ';
    n_moves--;
    return true;
}

unique_ptr<Board<char>> MisereTicTacToeBoard::clone() const
{
    return make_unique<MisereTicTacToeBoard>(*this);
}


//Smart AI player

MisereSmartPlayer::MisereSmartPlayer(string name, char symbol)
    : Player<char>(name, symbol, PlayerType::AI)
{
}

char MisereSmartPlayer::opponent_symbol() const
{
    return (symbol == 'X') ? 'O' : 'X';
}

int MisereSmartPlayer::minimax(Board<char>& sim_board, int depth, bool is_maximizing, int alpha, int beta) const
{
    Player<char> self_probe(name, symbol, PlayerType::AI);
    Player<char> opp_probe("Opponent", opponent_symbol(), PlayerType::HUMAN);

    // Completing 3-in-a-row loses in Misere
    if (sim_board.is_lose(self_probe))
        return depth - 10;

    if (sim_board.is_lose(opp_probe))
        return 10 - depth;

    if (sim_board.is_draw(self_probe))
        return 0;

    if (is_maximizing)
    {
        int best_score = numeric_limits<int>::min();

        for (const auto& move : sim_board.get_valid_moves(symbol))
        {
            sim_board.update_board(move);
            best_score = max(best_score, minimax(sim_board, depth + 1, false, alpha, beta));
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
            best_score = min(best_score, minimax(sim_board, depth + 1, true, alpha, beta));
            sim_board.undo_move(move);

            beta = min(beta, best_score);
            if (beta <= alpha)
                break;
        }

        return best_score;
    }
}

optional<Move<char>> MisereSmartPlayer::choose_move()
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

    int best_score = numeric_limits<int>::min();
    optional<Move<char>> best_move = nullopt;

    for (const auto& move : candidates)
    {
        sim_board->update_board(move);
        int score = minimax(*sim_board, 0, false, numeric_limits<int>::min(), numeric_limits<int>::max());
        sim_board->undo_move(move);

        if (score > best_score)
        {
            best_score = score;
            best_move = move;
        }
    }

    return best_move;
}


//User Interface

// set display width
MisereTicTacToeUI::MisereTicTacToeUI()
    : ConsoleUI<char>(3)
{
}

//Player type setup
array<shared_ptr<Player<char>>, 2> MisereTicTacToeUI::setup_players()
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
            players[i] = make_shared<MisereSmartPlayer>(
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

//Move reader (human player)
optional<Move<char>> MisereTicTacToeUI::get_human_move(
    const Player<char>& player)
{
    int row, column;

    cout << player.get_name() << " (" << player.get_symbol() << "), ";
    cout << "enter row and column (0-2): ";

    //validate input
    while (!(cin >> row >> column))
    {
        cout << "Invalid input. Enter two numbers: ";

        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
    }

    //reject coord. outside board
    if (row < 0 || row > 2 || column < 0 || column > 2)
    {
        cout << "Coordinates must be between 0 and 2.\n";
        return nullopt;
    }

    return Move<char>(row, column, player.get_symbol());
}
