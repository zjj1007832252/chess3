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

class Rules {
public:
    std::vector<Move> generateMoves(const Board& board, Color color) const;
    bool isValidMove(const Board& board, const Move& move) const;
    bool isInCheck(const Board& board, Color color) const;
    bool isCheckmate(const Board& board, Color color) const;
    bool isStalemate(const Board& board, Color color) const;
    bool isKingFacing(const Board& board) const;

    // Build a compact string key representing the current board position
    // for repetition detection.
    static std::string boardKey(const Board& board);

private:
    // Generate pseudo-legal moves for a single piece at (row, col).
    // Does NOT filter for check or king-facing.
    std::vector<Move> generatePieceMoves(const Board& board, int row, int col) const;

    std::vector<Move> generateKingMoves(const Board& board, int row, int col, Color color) const;
    std::vector<Move> generateAdvisorMoves(const Board& board, int row, int col, Color color) const;
    std::vector<Move> generateElephantMoves(const Board& board, int row, int col, Color color) const;
    std::vector<Move> generateHorseMoves(const Board& board, int row, int col, Color color) const;
    std::vector<Move> generateRookMoves(const Board& board, int row, int col, Color color) const;
    std::vector<Move> generateCannonMoves(const Board& board, int row, int col, Color color) const;
    std::vector<Move> generatePawnMoves(const Board& board, int row, int col, Color color) const;

    bool isPositionAttacked(const Board& board, Position pos, Color attacker) const;

    // Scan from pos outward in direction (dr,dc). Returns true if the first
    // piece encountered is an attacker Rook.
    bool scanLineForRook(const Board& board, Position pos, int dr, int dc, Color attacker) const;

    static constexpr bool isLineAttacker(PieceType t) {
        return t == PieceType::Rook;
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
