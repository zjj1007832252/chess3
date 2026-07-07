#ifndef RULES_H
#define RULES_H

#include "board.h"
#include <string>
#include <vector>

struct Move {
    Position from;
    Position to;
    constexpr bool operator==(const Move& other) const {
        return from == other.from && to == other.to;
    }
};

// Cached evaluation context to avoid redundant rule computations
struct EvaluateContext {
    int redMobility = 0;
    int blackMobility = 0;
    bool redInCheck = false;
    bool blackInCheck = false;
};

class Rules {
public:
    std::vector<Move> generateMoves(const Board& board, Color color) const;
    bool isValidMove(const Board& board, const Move& move) const;
    bool isInCheck(const Board& board, Color color) const;
    bool isCheckmate(const Board& board, Color color) const;
    bool isStalemate(const Board& board, Color color) const;
    bool isKingFacing(const Board& board) const;

    // Build a compact string key representing the current board position
    // (piece types only, no colors) for repetition detection.
    static std::string boardKey(const Board& board);

    // Build cached context once, then evaluate many positions cheaply
    EvaluateContext buildContext(const Board& board) const;
    int evaluateFast(const Board& board, Color color, const EvaluateContext& ctx) const;

private:
    std::vector<Move> generateKingMoves(const Board& board, int row, int col, Color color) const;
    std::vector<Move> generateAdvisorMoves(const Board& board, int row, int col, Color color) const;
    std::vector<Move> generateElephantMoves(const Board& board, int row, int col, Color color) const;
    std::vector<Move> generateHorseMoves(const Board& board, int row, int col, Color color) const;
    std::vector<Move> generateRookMoves(const Board& board, int row, int col, Color color) const;
    std::vector<Move> generateCannonMoves(const Board& board, int row, int col, Color color) const;
    std::vector<Move> generatePawnMoves(const Board& board, int row, int col, Color color) const;

    bool isPositionAttacked(const Board& board, Position pos, Color attacker) const;

    // Unified line scanner: scans from pos outward in direction (dr,dc).
    //   For rook/king attack: stops at the first piece; returns true if it's an attacker.
    //   Special case: when both pieces are kings and unblocked, they "face" each other
    //   (illegal but not counted as attack here); the scanner skips past and continues.
    bool scanLine(const Board& board, Position pos, int dr, int dc, Color attacker,
                  bool (*predicate)(PieceType)) const;

    static constexpr bool isLineAttacker(PieceType t) {
        return t == PieceType::Rook || t == PieceType::King;
    }
    static constexpr bool isCannonTarget(PieceType t) {
        return t == PieceType::Cannon;
    }

    constexpr bool isOwnPalace(int row, int col, Color color) const {
        if (col < 3 || col > 5) return false;
        if (color == Color::Red) return row >= 7 && row <= 9;
        if (color == Color::Black) return row >= 0 && row <= 2;
        return false;
    }

    static constexpr int getRiverRow() { return 4; }
};

#endif // RULES_H
