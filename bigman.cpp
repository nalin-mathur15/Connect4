#include <bits/stdc++.h>
using namespace std;

// ----- Board constants -----
static constexpr int COLS = 7;
static constexpr int ROWS = 6;
static constexpr int MAX_MOVES = COLS * ROWS;
// Column order for better pruning (center-first)
static constexpr int ORDER[COLS] = {3, 2, 4, 1, 5, 0, 6};

// We pack each column into 7 bits (6 rows + 1 sentinel bit), total 7*7=49 bits used.
// This is the classic fast bitboard layout popularized for Connect 4.
// mask: all played cells (both players)
// current: current player's stones
struct Position {
    uint64_t current = 0ULL;
    uint64_t mask = 0ULL;
    int heights[COLS]; // next free bit index per column
    int moves = 0;     // number of stones played

    Position() {
        for (int c = 0; c < COLS; ++c) heights[c] = c * 7; // sentinel layout
    }

    inline bool canPlay(int col) const {
        // top cell is at heights[col] + ROWS - 1; sentinel is the 6th index.
        return (mask & (1ULL << (heights[col] + ROWS))) == 0ULL; // not past sentinel
    }

    inline void play(int col) {
        // Drop at the column's current height
        uint64_t move = 1ULL << heights[col];
        mask ^= move;         // add to occupancy
        current ^= mask;      // swap perspective: current always the side to move
        heights[col]++;
        moves++;
    }

    inline void undo(int col) {
        heights[col]--;
        moves--;
        uint64_t move = 1ULL << heights[col];
        current ^= mask;      // revert perspective swap
        mask ^= move;         // remove from occupancy
    }

    // To test win, compute alignment on the player who just moved.
    // In this representation, after play() we swapped perspective, so the last player is (current ^ mask)
    inline bool isWinFor(uint64_t bb) const {
        // horizontal
        uint64_t m = bb & (bb >> 7); // shift by column stride
        if ( (m & (m >> 14)) ) return true;
        // diagonal (/): shift by 6
        m = bb & (bb >> 6);
        if ( (m & (m >> 12)) ) return true;
        // diagonal (\): shift by 8
        m = bb & (bb >> 8);
        if ( (m & (m >> 16)) ) return true;
        // vertical: shift by 1
        m = bb & (bb >> 1);
        if ( (m & (m >> 2)) ) return true;
        return false;
    }

    inline bool isWinningMove(int col) {
        uint64_t move = 1ULL << heights[col];
        uint64_t bb = current ^ mask; // last player's stones
        bb |= move;                   // pretend last player plays here
        // But careful: after play, perspective flips. An easier trick is to build
        // the stones of the side to move after placing. We'll simulate directly:
        // Simulate play(col), then test win for the previous player.
        // Do cheaper check: test win for bb with that move.
        return isWinFor(bb);
    }

    inline bool isDraw() const { return moves >= MAX_MOVES; }
};

// Zobrist hashing for TT
struct ZKey {
    uint64_t side_mask; // combine both bitboards into a single key
};

struct TTEntry { int depth; int value; unsigned char flag; }; // flag: 0=exact,1=lower,2=upper

struct TransTable {
    static constexpr size_t SZ = 1<<22; // ~4M entries (tweak as needed)
    struct Cell { uint64_t key=0; TTEntry e{0,0,0}; };
    vector<Cell> t; TransTable(): t(SZ) {}
    inline void store(uint64_t key, const TTEntry& e){ t[key & (SZ-1)] = {key, e}; }
    inline bool probe(uint64_t key, TTEntry& out) const{
        const auto &c = t[key & (SZ-1)];
        if (c.key == key) { out = c.e; return true; } return false;
    }
};

static uint64_t Z_SIDE_TO_MOVE = 0x9e3779b97f4a7c15ULL; // random-ish constant
static array<uint64_t, COLS*ROWS*2> Z_SQUARE{}; // not strictly needed here; we key by (current,mask)

inline uint64_t hashPosition(const Position& P){
    // A simple, robust hash: combine current and mask.
    // (Perfect hashing exists for this encoding, but XOR-mix is fine.)
    uint64_t h = std::hash<uint64_t>{}(P.current);
    h ^= (std::hash<uint64_t>{}(P.mask) + 0x9e3779b97f4a7c15ULL + (h<<6) + (h>>2));
    if (P.moves & 1) h ^= Z_SIDE_TO_MOVE;
    return h;
}

// Evaluation: quick pattern-based heuristic (only used on depth cutoff)
int evaluate(const Position& P){
    // Light heuristic: prefer center occupancy and more potential 4s for side-to-move.
    // For brevity we just count center column stones and penalize opponent's potential.
    // Real evaluation can be much richer.
    auto countBits = [](uint64_t x){ return (int)std::popcount(x); };
    // reconstruct both sides from (current, mask)
    uint64_t side = P.current;            // side to move stones
    uint64_t other = P.current ^ P.mask;  // opponent stones

    // center column mask (column 3)
    uint64_t col3 = 0ULL; for (int r=0;r<ROWS;r++) col3 |= 1ULL << (3*7 + r);
    int score = 3 * (countBits(side & col3) - countBits(other & col3));
    // small bias for immediate wins
    for (int c: ORDER) if (P.canPlay(c) && P.isWinningMove(c)) score += 1000;
    return score;
}

// Negamax with alpha-beta and TT; scores are from the perspective of side-to-move.
// Returns value in range [-1e9,1e9]. Terminal wins are scored big; draws = 0.
int negamax(Position& P, int depth, int alpha, int beta, TransTable& TT){
    // Terminal check: previous move winning?
    // Reconstruct previous player's stones (other)
    uint64_t other = P.current ^ P.mask;
    if (P.isWinFor(other)) return -100000 + P.moves; // losing for side-to-move; faster mate preferred
    if (P.isDraw()) return 0;

    if (depth == 0) return evaluate(P);

    // TT probe
    uint64_t key = hashPosition(P);
    TTEntry ent;
    if (TT.probe(key, ent) && ent.depth >= depth) {
        if (ent.flag == 0) return ent.value;
        else if (ent.flag == 1 && ent.value > alpha) alpha = ent.value;
        else if (ent.flag == 2 && ent.value < beta)  beta  = ent.value;
        if (alpha >= beta) return ent.value;
    }

    int bestVal = -1'000'000'000;
    int nodeFlag = 2; // assume upper bound

    // Move ordering: immediate winning moves first
    vector<int> moves; moves.reserve(COLS);
    for (int c: ORDER) if (P.canPlay(c)) moves.push_back(c);

    // try immediate wins
    for (size_t i=0;i<moves.size();++i){
        int c = moves[i];
        if (P.isWinningMove(c)){
            P.play(c);
            int val = 100000 - P.moves; // swift win is better
            P.undo(c);
            // store exact
            TT.store(key, TTEntry{depth, val, 0});
            return val;
        }
    }

    for (int c: moves){
        P.play(c);
        int val = -negamax(P, depth-1, -beta, -alpha, TT);
        P.undo(c);
        if (val > bestVal) bestVal = val;
        if (val > alpha){ alpha = val; nodeFlag = 0; }
        if (alpha >= beta){ nodeFlag = 1; break; }
    }

    TT.store(key, TTEntry{depth, bestVal, (unsigned char)(nodeFlag==0?0: (alpha>=beta?1:2))});
    return bestVal;
}

int bestMove(Position& P, int depth, TransTable& TT){
    int bestC = -1; int bestV = -1'000'000'000;
    for (int c: ORDER){
        if (!P.canPlay(c)) continue;
        // immediate win shortcut
        if (P.isWinningMove(c)) return c;
        P.play(c);
        int val = -negamax(P, depth-1, -1'000'000'000, 1'000'000'000, TT);
        P.undo(c);
        if (val > bestV){ bestV = val; bestC = c; }
    }
    return bestC; // -1 if no moves (draw)
}

// Parse a string of moves like "3342" where each char is a column index 0..6.
void applyMoves(Position& P, const string& s){
    for (char ch: s){
        if (ch < '0' || ch > '6') continue;
        int c = ch - '0';
        if (!P.canPlay(c)) { cerr << "Illegal move in input: " << c << "\n"; break; }
        P.play(c);
    }
}

void printBoard(const Position& P){
    uint64_t side = P.current;            // side to move
    uint64_t other = P.current ^ P.mask;  // opponent
    for (int r = ROWS-1; r >= 0; --r){
        for (int c = 0; c < COLS; ++c){
            uint64_t bit = 1ULL << (c*7 + r);
            char ch = '.';
            if (other & bit) ch = 'O';
            else if (side & bit) ch = 'X';
            cout << ch << ' ';
        }
        cout << '\n';
    }
    cout << "0 1 2 3 4 5 6" << '\n';
}

int main(int argc, char** argv){
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    cerr << "Usage: ./c4 <moves_string> <depth>\n";
    cerr << "Example: ./c4 3342 12\n\n";

    string moves = (argc >= 2)? string(argv[1]) : "";
    int depth = (argc >= 3)? max(1, atoi(argv[2])) : 12;

    Position P; applyMoves(P, moves);
    printBoard(P);

    TransTable TT;
    int bm = bestMove(P, depth, TT);
    if (bm < 0) { cout << "draw/no move\n"; return 0; }

    cout << "Best column: " << bm << "\n";
    return 0;
}