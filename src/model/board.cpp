#include "board.h"

namespace {
const Piece kInitialLayout[Board::ROWS][Board::COLS] = {
    {{PieceType::Rook, Color::Black}, {PieceType::Horse, Color::Black}, {PieceType::Elephant, Color::Black}, {PieceType::Advisor, Color::Black}, {PieceType::King, Color::Black}, {PieceType::Advisor, Color::Black}, {PieceType::Elephant, Color::Black}, {PieceType::Horse, Color::Black}, {PieceType::Rook, Color::Black}},
    {{PieceType::None, Color::None}, {PieceType::None, Color::None}, {PieceType::None, Color::None}, {PieceType::None, Color::None}, {PieceType::None, Color::None}, {PieceType::None, Color::None}, {PieceType::None, Color::None}, {PieceType::None, Color::None}, {PieceType::None, Color::None}},
    {{PieceType::None, Color::None}, {PieceType::Cannon, Color::Black}, {PieceType::None, Color::None}, {PieceType::None, Color::None}, {PieceType::None, Color::None}, {PieceType::None, Color::None}, {PieceType::None, Color::None}, {PieceType::Cannon, Color::Black}, {PieceType::None, Color::None}},
    {{PieceType::Pawn, Color::Black}, {PieceType::None, Color::None}, {PieceType::Pawn, Color::Black}, {PieceType::None, Color::None}, {PieceType::Pawn, Color::Black}, {PieceType::None, Color::None}, {PieceType::Pawn, Color::Black}, {PieceType::None, Color::None}, {PieceType::Pawn, Color::Black}},
    {{PieceType::None, Color::None}, {PieceType::None, Color::None}, {PieceType::None, Color::None}, {PieceType::None, Color::None}, {PieceType::None, Color::None}, {PieceType::None, Color::None}, {PieceType::None, Color::None}, {PieceType::None, Color::None}, {PieceType::None, Color::None}},
    {{PieceType::None, Color::None}, {PieceType::None, Color::None}, {PieceType::None, Color::None}, {PieceType::None, Color::None}, {PieceType::None, Color::None}, {PieceType::None, Color::None}, {PieceType::None, Color::None}, {PieceType::None, Color::None}, {PieceType::None, Color::None}},
    {{PieceType::Pawn, Color::Red}, {PieceType::None, Color::None}, {PieceType::Pawn, Color::Red}, {PieceType::None, Color::None}, {PieceType::Pawn, Color::Red}, {PieceType::None, Color::None}, {PieceType::Pawn, Color::Red}, {PieceType::None, Color::None}, {PieceType::Pawn, Color::Red}},
    {{PieceType::None, Color::None}, {PieceType::Cannon, Color::Red}, {PieceType::None, Color::None}, {PieceType::None, Color::None}, {PieceType::None, Color::None}, {PieceType::None, Color::None}, {PieceType::None, Color::None}, {PieceType::Cannon, Color::Red}, {PieceType::None, Color::None}},
    {{PieceType::None, Color::None}, {PieceType::None, Color::None}, {PieceType::None, Color::None}, {PieceType::None, Color::None}, {PieceType::None, Color::None}, {PieceType::None, Color::None}, {PieceType::None, Color::None}, {PieceType::None, Color::None}, {PieceType::None, Color::None}},
    {{PieceType::Rook, Color::Red}, {PieceType::Horse, Color::Red}, {PieceType::Elephant, Color::Red}, {PieceType::Advisor, Color::Red}, {PieceType::King, Color::Red}, {PieceType::Advisor, Color::Red}, {PieceType::Elephant, Color::Red}, {PieceType::Horse, Color::Red}, {PieceType::Rook, Color::Red}},
};
}

Board::Board() {
    reset();
}

void Board::reset() {
    for (int r = 0; r < ROWS; ++r) {
        for (int c = 0; c < COLS; ++c) {
            grid_[r][c] = kInitialLayout[r][c];
        }
    }
}

Piece Board::getPiece(int row, int col) const {
    if (!isInBoard(row, col)) {
        return Piece{};
    }
    return grid_[row][col];
}

void Board::setPiece(int row, int col, const Piece& piece) {
    if (!isInBoard(row, col)) {
        return;
    }
    grid_[row][col] = piece;
}

Position Board::findKing(Color color) const {
    for (int r = 0; r < ROWS; ++r) {
        for (int c = 0; c < COLS; ++c) {
            if (grid_[r][c].type == PieceType::King && grid_[r][c].color == color) {
                return {r, c};
            }
        }
    }
    return {-1, -1};
}
