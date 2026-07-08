#include "ai.h"
#include <algorithm>
#include <limits>

AI::AI(Difficulty difficulty) : difficulty_(difficulty) {}

void AI::setDifficulty(Difficulty difficulty) {
    difficulty_ = difficulty;
}

Difficulty AI::getDifficulty() const {
    return difficulty_;
}

int AI::getSearchDepth() const {
    switch (difficulty_) {
        case Difficulty::Easy:   return 2;
        case Difficulty::Medium: return 4;
        case Difficulty::Hard:   return 6;
    }
    return 4;
}

int AI::getPieceValue(PieceType type) const {
    switch (type) {
        case PieceType::King:     return 10000;
        case PieceType::Rook:     return 1000;
        case PieceType::Horse:    return 450;
        case PieceType::Cannon:   return 450;
        case PieceType::Advisor:  return 200;
        case PieceType::Elephant: return 200;
        case PieceType::Pawn:     return 100;
        default:                  return 0;
    }
}

// ─── Position evaluation tables (constexpr for compile-time optimization) ────

namespace {
    // Pawn position table (row 0 = opponent's baseline, row 9 = own baseline)
    constexpr int pawnTable[10][9] = {
        {0,0,0,0,0,0,0,0,0},
        {0,0,0,0,0,0,0,0,0},
        {0,0,0,0,0,0,0,0,0},
        {10,0,0,0,0,0,0,0,10},
        {10,0,0,0,0,0,0,0,10},
        {20,30,40,50,50,50,40,30,20},
        {40,60,80,100,100,100,80,60,40},
        {80,100,120,140,150,140,120,100,80},
        {0,0,0,0,0,0,0,0,0},
        {0,0,0,0,0,0,0,0,0}
    };

    constexpr int horseTable[10][9] = {
        {0,0,0,0,0,0,0,0,0},
        {10,10,10,10,10,10,10,10,10},
        {10,20,20,30,30,30,20,20,10},
        {10,20,30,40,40,40,30,20,10},
        {10,20,30,40,50,40,30,20,10},
        {10,20,30,40,50,40,30,20,10},
        {10,20,30,40,40,40,30,20,10},
        {10,20,30,40,40,40,30,20,10},
        {10,20,20,20,20,20,20,20,10},
        {0,0,0,0,0,0,0,0,0}
    };

    constexpr int cannonTable[10][9] = {
        {0,0,0,0,0,0,0,0,0},
        {10,10,10,15,15,15,10,10,10},
        {10,10,10,15,20,15,10,10,10},
        {10,10,10,15,15,15,10,10,10},
        {10,10,10,15,15,15,10,10,10},
        {10,10,10,15,15,15,10,10,10},
        {10,10,10,15,15,15,10,10,10},
        {10,10,10,15,15,15,10,10,10},
        {10,10,10,10,10,10,10,10,10},
        {0,0,0,5,10,5,0,0,0}
    };

    constexpr int rookTable[10][9] = {
        {10,10,10,10,10,10,10,10,10},
        {10,20,20,20,20,20,20,20,10},
        {10,20,30,30,30,30,30,20,10},
        {10,20,30,40,40,40,30,20,10},
        {10,20,30,40,40,40,30,20,10},
        {10,20,30,40,40,40,30,20,10},
        {10,20,30,40,40,40,30,20,10},
        {10,20,30,40,40,40,30,20,10},
        {10,20,30,30,30,30,30,20,10},
        {10,10,10,15,15,15,10,10,10}
    };

    constexpr int kingTable[10][9] = {
        {0,0,0,0,0,0,0,0,0},
        {0,0,0,0,0,0,0,0,0},
        {0,0,0,0,0,0,0,0,0},
        {0,0,0,0,0,0,0,0,0},
        {0,0,0,0,0,0,0,0,0},
        {0,0,0,0,0,0,0,0,0},
        {0,0,0,0,0,0,0,0,0},
        {0,0,0,1,5,1,0,0,0},
        {0,0,0,5,10,5,0,0,0},
        {0,0,0,1,5,1,0,0,0}
    };

    constexpr int advisorTable[10][9] = {
        {0,0,0,0,0,0,0,0,0},
        {0,0,0,0,0,0,0,0,0},
        {0,0,0,0,0,0,0,0,0},
        {0,0,0,0,0,0,0,0,0},
        {0,0,0,0,0,0,0,0,0},
        {0,0,0,0,0,0,0,0,0},
        {0,0,0,0,0,0,0,0,0},
        {0,0,0,10,10,10,0,0,0},
        {0,0,0,10,10,10,0,0,0},
        {0,0,0,10,10,10,0,0,0}
    };

    constexpr int elephantTable[10][9] = {
        {0,0,0,0,0,0,0,0,0},
        {0,0,0,0,0,0,0,0,0},
        {0,0,0,0,0,0,0,0,0},
        {0,0,0,0,0,0,0,0,0},
        {0,0,0,0,0,0,0,0,0},
        {0,0,0,0,0,0,0,0,0},
        {0,0,10,0,0,0,10,0,0},
        {0,0,0,0,0,0,0,0,0},
        {0,10,0,0,0,0,0,10,0},
        {0,0,0,0,0,0,0,0,0}
    };
}

int AI::getPositionValue(PieceType type, int row, int col, Color color) const {
    // Mirror row for Black (Black's "forward" is row 0)
    int r = (color == Color::Red) ? (Board::ROWS - 1 - row) : row;

    switch (type) {
        case PieceType::Pawn:     return pawnTable[r][col];
        case PieceType::Horse:    return horseTable[r][col];
        case PieceType::Cannon:   return cannonTable[r][col];
        case PieceType::Rook:     return rookTable[r][col];
        case PieceType::King:     return kingTable[r][col];
        case PieceType::Advisor:  return advisorTable[r][col];
        case PieceType::Elephant: return elephantTable[r][col];
        default:                  return 0;
    }
}

// ─── Lightweight evaluation ─────────────────────────────────────────────────
// Piece-square sum: O(number of pieces) — no move-generation, no check tests.
// Safe to call millions of times inside recursive search.

int AI::evaluateBoard(const Board& board, Color color) const {
    Color opponent = (color == Color::Red) ? Color::Black : Color::Red;

    // Track king presence in a single pass instead of two findKing calls
    bool ownKing = false, oppKing = false;
    int score = 0;

    for (int r = 0; r < Board::ROWS; ++r) {
        for (int c = 0; c < Board::COLS; ++c) {
            Piece piece = board.getPieceRef(r, c);
            if (piece.type == PieceType::None) continue;

            if (piece.type == PieceType::King) {
                if (piece.color == color) ownKing = true;
                else oppKing = true;
            }

            int val = getPieceValue(piece.type)
                    + getPositionValue(piece.type, r, c, piece.color);
            score += (piece.color == color) ? val : -val;
        }
    }

    if (!ownKing)    return -100000;
    if (!oppKing)    return 100000;

    return score;
}

// ─── Alpha-beta search ───────────────────────────────────────────────────────

int AI::alphaBeta(Board& board, Rules& rules, int depth, int alpha, int beta,
                  Color color, bool maximizing) {
    if (depth == 0) {
        return evaluateBoard(board, color);
    }

    Color currentColor = maximizing ? color : ((color == Color::Red) ? Color::Black : Color::Red);
    std::vector<Move> moves = rules.generateMoves(board, currentColor);

    // Move ordering: captures first for better pruning
    std::sort(moves.begin(), moves.end(), [&](const Move& a, const Move& b) {
        Piece capturedA = board.getPieceRef(a.to.row, a.to.col);
        Piece capturedB = board.getPieceRef(b.to.row, b.to.col);
        int scoreA = (capturedA.type != PieceType::None) ? getPieceValue(capturedA.type) : 0;
        int scoreB = (capturedB.type != PieceType::None) ? getPieceValue(capturedB.type) : 0;
        return scoreA > scoreB;
    });

    if (moves.empty()) {
        // No legal moves: checkmate or stalemate, both are losses in Chinese chess
        int distance = getSearchDepth() - depth;
        return maximizing ? -100000 + distance : 100000 - distance;
    }

    if (maximizing) {
        int maxEval = std::numeric_limits<int>::min();
        for (const Move& move : moves) {
            Piece piece = board.getPieceRef(move.from.row, move.from.col);
            Piece captured = board.getPieceRef(move.to.row, move.to.col);
            board.setPiece(move.to.row, move.to.col, piece);
            board.setPiece(move.from.row, move.from.col, Piece{});

            int eval = alphaBeta(board, rules, depth - 1, alpha, beta, color, false);

            board.setPiece(move.from.row, move.from.col, piece);
            board.setPiece(move.to.row, move.to.col, captured);

            maxEval = std::max(maxEval, eval);
            alpha = std::max(alpha, eval);
            if (beta <= alpha) break;
        }
        return maxEval;
    } else {
        int minEval = std::numeric_limits<int>::max();
        for (const Move& move : moves) {
            Piece piece = board.getPieceRef(move.from.row, move.from.col);
            Piece captured = board.getPieceRef(move.to.row, move.to.col);
            board.setPiece(move.to.row, move.to.col, piece);
            board.setPiece(move.from.row, move.from.col, Piece{});

            int eval = alphaBeta(board, rules, depth - 1, alpha, beta, color, true);

            board.setPiece(move.from.row, move.from.col, piece);
            board.setPiece(move.to.row, move.to.col, captured);

            minEval = std::min(minEval, eval);
            beta = std::min(beta, eval);
            if (beta <= alpha) break;
        }
        return minEval;
    }
}

// ─── Find best move ──────────────────────────────────────────────────────────

Move AI::findBestMove(const Board& board, Color color) {
    Rules rules;
    std::vector<Move> moves = rules.generateMoves(board, color);
    if (moves.empty()) return {{-1, -1}, {-1, -1}};

    // Move ordering at root: captures first for better pruning
    std::sort(moves.begin(), moves.end(), [&](const Move& a, const Move& b) {
        Piece capturedA = board.getPiece(a.to.row, a.to.col);
        Piece capturedB = board.getPiece(b.to.row, b.to.col);
        int scoreA = (capturedA.type != PieceType::None) ? getPieceValue(capturedA.type) : 0;
        int scoreB = (capturedB.type != PieceType::None) ? getPieceValue(capturedB.type) : 0;
        return scoreA > scoreB;
    });

    Move bestMove = moves[0];
    int targetDepth = getSearchDepth();

    for (int depth = 1; depth <= targetDepth; ++depth) {
        int bestScore = std::numeric_limits<int>::min();
        Move depthBestMove = moves[0];

        // If we have a best move from the previous depth, try it first
        // to improve alpha-beta pruning (principal variation search)
        if (depth > 1) {
            auto it = std::find(moves.begin(), moves.end(), bestMove);
            if (it != moves.end() && it != moves.begin()) {
                std::iter_swap(moves.begin(), it);
            }
        }

        for (const Move& move : moves) {
            Board testBoard = board;
            Piece piece = testBoard.getPieceRef(move.from.row, move.from.col);
            Piece captured = testBoard.getPieceRef(move.to.row, move.to.col);
            testBoard.setPiece(move.to.row, move.to.col, piece);
            testBoard.setPiece(move.from.row, move.from.col, Piece{});

            // Use bestScore as alpha bound so sibling moves can prune
            int score = alphaBeta(testBoard, rules, depth - 1,
                                  bestScore,
                                  std::numeric_limits<int>::max(),
                                  color, false);

            if (score > bestScore) {
                bestScore = score;
                depthBestMove = move;
            }
        }

        bestMove = depthBestMove;
    }

    return bestMove;
}
