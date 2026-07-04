#ifndef AI_H
#define AI_H

#include "board.h"
#include "rules.h"

enum class Difficulty {
    Easy,
    Medium,
    Hard
};

class AI {
public:
    AI(Difficulty difficulty = Difficulty::Medium);

    Move findBestMove(const Board& board, Color color);
    void setDifficulty(Difficulty difficulty);
    Difficulty getDifficulty() const;

private:
    // Lightweight board-evaluation for recursive search:
    // sums piece-square values directly (O(pieces)), no move-generation.
    int evaluateBoard(const Board& board, Color color) const;

    int alphaBeta(Board& board, Rules& rules, int depth, int alpha, int beta,
                  Color color, bool maximizing);
    int getPieceValue(PieceType type) const;
    int getPositionValue(PieceType type, int row, int col, Color color) const;
    int getSearchDepth() const;

    Difficulty difficulty_;
};

#endif // AI_H
