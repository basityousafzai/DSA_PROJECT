#include <iostream> // For input (cin) and output (cout)
#include <cstdlib>  // For rand() and srand() random numbers
#include <ctime>    // For time(0) to seed random numbers
#include <vector>   // For dynamic 2D vectors (board and mines)
#include <queue>    // For queue (FIFO) used when opening 0-mine cells
#include <stack>    // For stack (LIFO) used to undo moves with 'u'
#include <utility>  // For pair<int, int> to store coordinates and snapshots
using namespace std;

int main() {
    srand(time(0)); // Seed random generator using current time so mines change each run

    int level; // Stores difficulty chosen by player
    cout << "Choose Level: " << endl;
    cout << "1: Basic (3x3)" << endl;
    cout << "2: Hard (9x9)" << endl;
    cin >> level; // Read player's level choice

    int size = (level == 1) ? 3 : 9;         // 3x3 for Basic (1), 9x9 for Hard (2)
    int totalMines = (level == 1) ? 3 : 10; // 3 mines for Basic, 10 mines for Hard

    // Dynamic 2D grid of size x size; '#' means closed cell
    vector<vector<char>> board(size, vector<char>(size, '#'));

    // Dynamic 2D grid of size x size; true = mine, false = safe
    vector<vector<bool>> mines(size, vector<bool>(size, false));

    int placed = 0; // Counts how many mines have been placed so far
    while (placed < totalMines) {
        int r = rand() % size; // Random row in range 0 .. size-1
        int c = rand() % size; // Random col in range 0 .. size-1
        if (!mines[r][c]) {    // Place mine only if cell does not already have one
            mines[r][c] = true;
            placed++;
        }
    }

    int safeCells = size * size - totalMines; // Total safe squares needed to win
    int openedSafe = 0;                       // Counts how many safe squares are opened

    // Stores saved (board, openedSafe) states before each move; top() is the latest move
    stack<pair<vector<vector<char>>, int>> history;
    int undosLeft = 3; // Maximum of 3 undos allowed per game

    bool gameOver = false; // Controls whether the game loop keeps running
    while (!gameOver) {
        // Print column numbers across the top
        cout << "  ";
        for (int c = 0; c < size; c++) {
            cout << c << " ";
        }
        cout << endl;

        // Print row number on the left + each cell in that row
        for (int r = 0; r < size; r++) {
            cout << r << " ";
            for (int c = 0; c < size; c++) {
                cout << board[r][c] << " ";
            }
            cout << endl;
        }

        cout << "Enter (o) open, (f) flag/unflag, (u) undo, or (q) quit: ";
        char cmd; // Stores player's command letter
        cin >> cmd;

        // Accept only valid commands: o/O, f/F, u/U, or q/Q
        if (cmd != 'o' && cmd != 'O' && cmd != 'f' && cmd != 'F' &&
            cmd != 'u' && cmd != 'U' && cmd != 'q' && cmd != 'Q') {
            cout << "Invalid input! Try again." << endl;
            continue;
        }

        // Quit immediately if player chooses q or Q
        if (cmd == 'q' || cmd == 'Q') {
            gameOver = true;
            continue;
        }

        // Undo last move if player chooses u or U (up to 3 times per game)
        if (cmd == 'u' || cmd == 'U') {
            if (undosLeft <= 0) {
                cout << "No undos left! (Max 3 per game)" << endl;
            } else if (history.empty()) {
                cout << "Nothing to undo!" << endl;
            } else {
                board = history.top().first;       // Restore board from top of stack
                openedSafe = history.top().second; // Restore openedSafe count
                history.pop();                     // Remove used snapshot from stack
                undosLeft--;                       // Use up 1 of the 3 allowed undos
                cout << "Last move undone. Undos left: " << undosLeft << endl;
            }
            continue;
        }

        int r, c; // Row and column chosen by player
        cout << "Enter row, column: ";
        cin >> r >> c;

        // Check that (r, c) is inside valid board boundaries
        if (r < 0 || r >= size || c < 0 || c >= size) {
            cout << "Invalid row or col!" << endl;
            continue;
        }

        // Handle flag / unflag command
        if (cmd == 'f' || cmd == 'F') {
            if (board[r][c] == '#') {
                history.push({board, openedSafe}); // Save state before placing flag
                board[r][c] = 'F';
            } else if (board[r][c] == 'F') {
                history.push({board, openedSafe}); // Save state before removing flag
                board[r][c] = '#';
            } else {
                cout << "Cannot flag an already opened cell!" << endl;
            }
            continue;
        }

        // Do not let 'o' open a flagged cell by accident
        if (board[r][c] == 'F') {
            cout << "Cell is flagged! Unflag it first to open." << endl;
            continue;
        }

        // Prevent opening a cell that already shows a number
        if (board[r][c] != '#') {
            cout << "Already opened! Choose another cell." << endl;
            continue;
        }

        // Save board and openedSafe before opening cell (r, c)
        history.push({board, openedSafe});

        // Check if chosen cell contains a mine
        if (mines[r][c]) {
            cout << "BOOM! Mine hit! Game Over." << endl;

            for (int gr = 0; gr < size; gr++) {
                for (int gc = 0; gc < size; gc++) {
                    if (mines[gr][gc]) {
                        board[gr][gc] = '*';
                    }
                }
            }

            cout << "  ";
            for (int col = 0; col < size; col++) {
                cout << col << " ";
            }
            cout << endl;
            for (int row = 0; row < size; row++) {
                cout << row << " ";
                for (int col = 0; col < size; col++) {
                    cout << board[row][col] << " ";
                }
                cout << endl;
            }

            gameOver = true;
        } else {
            // Count mines in the 8 surrounding cells
            int nearby = 0;
            for (int nr = r - 1; nr <= r + 1; nr++) {
                for (int nc = c - 1; nc <= c + 1; nc++) {
                    if (nr >= 0 && nr < size && nc >= 0 && nc < size && mines[nr][nc]) {
                        nearby++;
                    }
                }
            }

            board[r][c] = '0' + nearby;
            openedSafe++;

            // If cell has 0 nearby mines, expand to connected safe neighbors using a queue
            if (nearby == 0) {
                queue<pair<int, int>> q;
                q.push({r, c});

                while (!q.empty()) {
                    int curR = q.front().first;
                    int curC = q.front().second;
                    q.pop();

                    for (int nr = curR - 1; nr <= curR + 1; nr++) {
                        for (int nc = curC - 1; nc <= curC + 1; nc++) {
                            if (nr >= 0 && nr < size && nc >= 0 && nc < size &&
                                board[nr][nc] == '#' && !mines[nr][nc]) {
                                int nMines = 0;
                                for (int kR = nr - 1; kR <= nr + 1; kR++) {
                                    for (int kC = nc - 1; kC <= nc + 1; kC++) {
                                        if (kR >= 0 && kR < size && kC >= 0 && kC < size &&
                                            mines[kR][kC]) {
                                            nMines++;
                                        }
                                    }
                                }

                                board[nr][nc] = '0' + nMines;
                                openedSafe++;

                                if (nMines == 0) {
                                    q.push({nr, nc});
                                }
                            }
                        }
                    }
                }
            }

            // Win condition: every safe cell on the board has been revealed
            if (openedSafe == safeCells) {
                cout << "You opened all safe cells! You Win!" << endl;

                for (int gr = 0; gr < size; gr++) {
                    for (int gc = 0; gc < size; gc++) {
                        if (mines[gr][gc]) {
                            board[gr][gc] = '*';
                        }
                    }
                }

                cout << "  ";
                for (int col = 0; col < size; col++) {
                    cout << col << " ";
                }
                cout << endl;
                for (int row = 0; row < size; row++) {
                    cout << row << " ";
                    for (int col = 0; col < size; col++) {
                        cout << board[row][col] << " ";
                    }
                    cout << endl;
                }

                gameOver = true;
            }
        }
    }

    return 0;
}