#include <iostream>
#include <vector>
#include <limits>
#include <array>

using namespace std;

// constants
constexpr bool yessir = true;
constexpr bool OHHELLNOO = false;
const int ROW_COUNT = 6;
const int COLUMN_COUNT = 7;
const char EMPTY_SLOT = '.';
const char PLAYER_PIECE = 'X';
const char AI_PIECE = 'O';

const int WINDOW_LENGTH = 4;

// board
using Board = array<array<char, COLUMN_COUNT>, ROW_COUNT>;

// helpers
Board create_board() {
    Board board;
    for (int r = 0; r < ROW_COUNT; r++) {
        for (int c = 0; c < COLUMN_COUNT; c++) {
            board[r][c] = EMPTY_SLOT;
        }
    }
    return board;
}

void print(const Board& board) {
    cout << endl;
    for (int c = 0; c < COLUMN_COUNT; c++) {
        cout << " " << c;
    }
    cout << endl << "---------------" << endl;

    for (int r = ROW_COUNT - 1; r >= 0; --r) {
        for (int c = 0; c < COLUMN_COUNT; c++) {
            cout << "|" << board[r][c];
        }
        cout << "|" << endl;
    }
    cout << "---------------" << endl;
}

bool validLocation(const Board& board, int col) {
    if (col < 0 || col >= COLUMN_COUNT) return OHHELLNOO;
    return board[ROW_COUNT - 1][col] == EMPTY_SLOT;
}

int get_next_open_row(const Board& board, int col) {
    for (int r = 0; r < ROW_COUNT; r++) {
        if (board[r][col] == EMPTY_SLOT) {
            return r;
        }
    }
    return -1;
}

void placeThing(Board& board, int row, int col, char piece) {
    board[row][col] = piece;
}

bool areYaWinningSon(const Board& board, char piece) {
    for (int c = 0; c < COLUMN_COUNT - 3; c++) {
        for (int r = 0; r < ROW_COUNT; r++) {
            if (board[r][c] == piece &&
                board[r][c + 1] == piece &&
                board[r][c + 2] == piece &&
                board[r][c + 3] == piece) {
                return yessir;
            }
        }
    }

    for (int c = 0; c < COLUMN_COUNT; c++) {
        for (int r = 0; r < ROW_COUNT - 3; r++) {
            if (board[r][c] == piece &&
                board[r + 1][c] == piece &&
                board[r + 2][c] == piece &&
                board[r + 3][c] == piece) {
                return yessir;
            }
        }
    }

    for (int c = 0; c < COLUMN_COUNT - 3; c++) {
        for (int r = 0; r < ROW_COUNT - 3; r++) {
            if (board[r][c] == piece &&
                board[r + 1][c + 1] == piece &&
                board[r + 2][c + 2] == piece &&
                board[r + 3][c + 3] == piece) {
                return yessir;
            }
        }
    }

    for (int c = 0; c < COLUMN_COUNT - 3; c++) {
        for (int r = 3; r < ROW_COUNT; r++) {
            if (board[r][c] == piece &&
                board[r - 1][c + 1] == piece &&
                board[r - 2][c + 2] == piece &&
                board[r - 3][c + 3] == piece) {
                return yessir;
            }
        }
    }
    return OHHELLNOO;
}

vector<int> canIgoherepls(const Board& board) {
    vector<int> valid_locations;
    for (int col = 0; col < COLUMN_COUNT; col++) {
        if (validLocation(board, col)) {
            valid_locations.push_back(col);
        }
    }
    return valid_locations;
}

bool terminal_node(const Board& board) {
    return areYaWinningSon(board, PLAYER_PIECE) ||
           areYaWinningSon(board, AI_PIECE) ||
           canIgoherepls(board).empty();
}

// evaluation
int evaluate_window(const vector<char>& window, char piece) {
    int score = 0;
    char theOpps = (piece == PLAYER_PIECE) ? AI_PIECE : PLAYER_PIECE;

    int piece_count = 0;
    int empty_count = 0;
    int opp_count = 0;

    for (char p : window) {
        if (p == piece) piece_count++;
        else if (p == EMPTY_SLOT) empty_count++;
        else if (p == theOpps) opp_count++;
    }

    if (piece_count == 4) {
        score += 100000; // win
    } else if (piece_count == 3 && empty_count == 1) {
        score += 100; // maybe win
    } else if (piece_count == 2 && empty_count == 2) {
        score += 10;
    }

    if (opp_count == 3 && empty_count == 1) {
        score -= 80; // block win
    }
    // (maybe) will add score for blocking opp_count == 2
    return score;
}

int score_position(const Board& board, char piece) {
    int score = 0;
    // (maybe) center column more winning opportunities.
    int center_count = 0;
    for (int r = 0; r < ROW_COUNT; r++) {
        if (board[r][COLUMN_COUNT / 2] == piece) {
            center_count++;
        }
    }
    score += center_count * 6;
    for (int r = 0; r < ROW_COUNT; r++) {
        for (int c = 0; c < COLUMN_COUNT - 3; c++) {
            std::vector<char> window;
            for (int i = 0; i < WINDOW_LENGTH; ++i) {
                window.push_back(board[r][c + i]);
            }
            score += evaluate_window(window, piece);
        }
    }

    for (int c = 0; c < COLUMN_COUNT; c++) {
        for (int r = 0; r < ROW_COUNT - 3; r++) {
            std::vector<char> window;
            for (int i = 0; i < WINDOW_LENGTH; ++i) {
                window.push_back(board[r + i][c]);
            }
            score += evaluate_window(window, piece);
        }
    }

    for (int r = 0; r < ROW_COUNT - 3; r++) {
        for (int c = 0; c < COLUMN_COUNT - 3; c++) {
            std::vector<char> window;
            for (int i = 0; i < WINDOW_LENGTH; ++i) {
                window.push_back(board[r + i][c + i]);
            }
            score += evaluate_window(window, piece);
        }
    }

    for (int r = 3; r < ROW_COUNT; r++) {
        for (int c = 0; c < COLUMN_COUNT - 3; c++) {
            std::vector<char> window;
            for (int i = 0; i < WINDOW_LENGTH; ++i) {
                window.push_back(board[r - i][c + i]);
            }
            score += evaluate_window(window, piece);
        }
    }
    return score;
}


// minmax

const int MIN_SCORE = numeric_limits<int>::min();
const int MAX_SCORE = numeric_limits<int>::max();

pair<int, int> minimax(Board board, int depth, int alpha, int beta, bool maximising_player) {
    vector<int> valid_locations = canIgoherepls(board);
    bool is_terminal = terminal_node(board);

    if (depth == 0 || is_terminal) {
        if (is_terminal) {
            if (areYaWinningSon(board, AI_PIECE)) {
                return {-1, MAX_SCORE / 2}; // AI wins
            } else if (areYaWinningSon(board, PLAYER_PIECE)) {
                return {-1, MIN_SCORE / 2}; // human wins
            } else { // draw
                return {-1, 0};
            }
        } else { // d=0
            return {-1, score_position(board, AI_PIECE)};
        }
    }

    if (maximising_player) {
        int value = MIN_SCORE;
        int best_col = valid_locations[0];

        for (int col : valid_locations) {
            int row = get_next_open_row(board, col);
            Board temp_board = board;
            placeThing(temp_board, row, col, AI_PIECE);
            
            int new_score = minimax(temp_board, depth - 1, alpha, beta, OHHELLNOO).second;

            if (new_score > value) {
                value = new_score;
                best_col = col;
            }
            alpha = std::max(alpha, value);
            if (alpha >= beta) {
                break;
            }
        }
        return {best_col, value};
    } 
    else {
        int value = MAX_SCORE;
        int best_col = valid_locations[0];

        for (int col : valid_locations) {
            int row = get_next_open_row(board, col);
            Board temp_board = board;
            placeThing(temp_board, row, col, PLAYER_PIECE);
            
            int new_score = minimax(temp_board, depth - 1, alpha, beta, yessir).second;
            
            if (new_score < value) {
                value = new_score;
                best_col = col;
            }
            beta = min(beta, value);
            if (alpha >= beta) {
                break;
            }
        }
        return {best_col, value};
    }
}

int whatDoIDo(const Board& board) {
    int depth = 6; 
    pair<int, int> result = minimax(board, depth, MIN_SCORE, MAX_SCORE, yessir);
    
    cout << "AI evaluating... (Score: " << result.second << ")" << std::endl;
    return result.first;
}


int main() {
    Board board = create_board();
    bool game_over = OHHELLNOO;
    int turn = 0; // 0 = me, 1 = AI

    print(board);

    while (!game_over) {
        if (turn == 0) {
            int col = -1;
            bool valid_move = OHHELLNOO;
            while (!valid_move) {
                cout << "Player " << PLAYER_PIECE << ", enter your move (0-" << COLUMN_COUNT - 1 << "): ";
                cin.clear();
                
                if (!(cin >> col)) {
                    cin.clear();
                    cin.ignore(numeric_limits<streamsize>::max(), '\n');
                    cout << "Invalid input. Please enter a number." << endl;
                    continue;
                }

                if (validLocation(board, col)) {
                    valid_move = yessir;
                } else {
                    cout << "Invalid move. Column " << col << " is full or out of bounds." << endl;
                }
            }

            int row = get_next_open_row(board, col);
            placeThing(board, row, col, PLAYER_PIECE);

            if (areYaWinningSon(board, PLAYER_PIECE)) {
                cout << "Congratulations! Player " << PLAYER_PIECE << " wins!" << endl;
                game_over = yessir;
            }
        }
        // ai
        else {
            cout << "AI " << AI_PIECE << " is thinking..." << endl;
            int col = whatDoIDo(board);

            if (validLocation(board, col)) {
                int row = get_next_open_row(board, col);
                placeThing(board, row, col, AI_PIECE);
                cout << "AI chose column " << col << endl;

                if (areYaWinningSon(board, AI_PIECE)) {
                    cout << "AI " << AI_PIECE << " wins! Better luck next time." << endl;
                    game_over = yessir;
                }
            } else {
                cout << "AI ERROR: Chose invalid move " << col << endl;
                game_over = yessir;
            }
        }

        print(board);
        if (!game_over && canIgoherepls(board).empty()) {
            cout << "It's a draw!" << endl;
            game_over = yessir;
        }
        turn = (turn + 1) % 2;
    }
    return 0;
}