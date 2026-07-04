#ifndef BOARD_H
#define BOARD_H

#include <array>
#include <cstdint>

enum class PieceType : uint8_t {
    None,
    King,
    Advisor,
    Elephant,
    Horse,
    Rook,
    Cannon,
    Pawn
};

enum class Color : uint8_t {
    None,
    Red,
    Black
};

struct Piece {
    PieceType type = PieceType::None;
    Color color = Color::None;
    constexpr bool operator==(const Piece& other) const {
        return type == other.type && color == other.color;
    }
    constexpr bool operator!=(const Piece& other) const {
        return !(*this == other);
    }
};

struct Position {
    int row = 0;
    int col = 0;
    constexpr bool operator==(const Position& other) const {
        return row == other.row && col == other.col;
    }
    constexpr bool operator!=(const Position& other) const {
        return !(*this == other);
    }
};

class Board {
public:
    static constexpr int ROWS = 10;
    static constexpr int COLS = 9;

    Board();

    void reset();

    Piece getPiece(int row, int col) const;
    void setPiece(int row, int col, const Piece& piece);

    constexpr bool isInBoard(int row, int col) const {
        return row >= 0 && row < ROWS && col >= 0 && col < COLS;
    }

    // Fast direct access for internal/hot paths (caller must ensure bounds)
    constexpr const Piece& getPieceRef(int row, int col) const {
        return grid_[row][col];
    }

    Position findKing(Color color) const;

private:
    std::array<std::array<Piece, COLS>, ROWS> grid_;
};

#endif // BOARD_H
