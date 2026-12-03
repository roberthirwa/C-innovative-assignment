
#include <iostream>
#include <string>
using namespace std;

int main() {

    char board[3][3] = {
        {'1','2','3'},
        {'4','5','6'},
        {'7','8','9'}
    };

    const char playerX = 'X';
    const char playerO = 'O';
    char currentPlayer = playerX;

    int position;
    char winner = ' ';

    for(int i = 0; i < 9; i++) {

        // Print the board
        cout << "     |     |     " << endl;
        cout << "  " << board[0][0] << "  |  "
             << board[0][1] << "  |  " << board[0][2] << endl;
        cout << "_____|_____|_____" << endl;

        cout << "     |     |     " << endl;
        cout << "  " << board[1][0] << "  |  "
             << board[1][1] << "  |  " << board[1][2] << endl;
        cout << "_____|_____|_____" << endl;

        cout << "     |     |     " << endl;
        cout << "  " << board[2][0] << "  |  "
             << board[2][1] << "  |  " << board[2][2] << endl;
        cout << "     |     |     " << endl;

        // Get player input
        cout << "\nCurrent Player is " << currentPlayer << endl;

        while(true) {

            cout << "Choose a position (1-9): ";
            cin >> position;

            if(cin.fail()) {
                cout << "Please enter a number!" << endl;
                cin.clear();
                cin.ignore(10000, '\n');
                continue;
            }

            if(position < 1 || position > 9) {
                cout << "Invalid position!" << endl;
                continue;
            }

            int r = (position - 1) / 3;
            int c = (position - 1) % 3;

            if(board[r][c] == 'X' || board[r][c] == 'O') {
                cout << "Tile is full, try another position!" << endl;
                continue;
            }

            board[r][c] = currentPlayer;
            break;
        }

        // Check rows
        for(int r = 0; r < 3; r++) {
            if((board[r][0] == 'X' || board[r][0] == 'O') &&
               board[r][0] == board[r][1] &&
               board[r][1] == board[r][2]) {

                winner = board[r][0];
                break;
            }
        }

        // Check columns
        if(winner == ' ') {
            for(int c = 0; c < 3; c++) {
                if((board[0][c] == 'X' || board[0][c] == 'O') &&
                   board[0][c] == board[1][c] &&
                   board[1][c] == board[2][c]) {

                    winner = board[0][c];
                    break;
                }
            }
        }

        // Check diagonals
        if(winner == ' ') {
            if((board[0][0] == 'X' || board[0][0] == 'O') &&
               board[0][0] == board[1][1] &&
               board[1][1] == board[2][2]) {

                winner = board[0][0];
            }

            else if((board[0][2] == 'X' || board[0][2] == 'O') &&
                    board[0][2] == board[1][1] &&
                    board[1][1] == board[2][0]) {

                winner = board[0][2];
            }
        }

        // Stop if someone wins
        if(winner != ' ') {
            break;
        }

        // Switch players
        currentPlayer = (currentPlayer == playerX) ? playerO : playerX;

    } // End of for loop


    // Display final board
    cout << "\nFINAL BOARD\n";

    for(int r = 0; r < 3; r++) {
        cout << " ";
        for(int c = 0; c < 3; c++) {
            cout << board[r][c];
            if(c < 2) cout << " | ";
        }
        cout << endl;

        if(r < 2) cout << "-----------" << endl;
    }

    // Display result
    if(winner != ' ') {
        cout << "\nPlayer " << winner << " is the winner!" << endl;
    }
    else {
        cout << "\nIt's a tie!" << endl;
    }

    return 0;
}
