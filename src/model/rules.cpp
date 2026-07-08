#include "rules.h"
#include <algorithm>

// ─── Direction tables ───────────────────────────────────────────────────────

namespace {
    constexpr int kKingDirs[4][2]      = {{-1,0},{1,0},{0,-1},{0,1}};
    constexpr int kAdvisorDirs[4][2]   = {{-1,-1},{-1,1},{1,-1},{1,1}};
    constexpr int kElephantDirs[4][2]  = {{-2,-2},{-2,2},{2,-2},{2,2}};
    constexpr int kElephantEye[4][2]   = {{-1,-1},{-1,1},{1,-1},{1,1}};
    constexpr int kLineDirs[4][2]      = {{-1,0},{1,0},{0,-1},{0,1}};
    constexpr int kHorseDirs[8][4]     = {
        {-1,0,-2,1},{-1,0,-2,-1},{1,0,2,1},{1,0,2,-1},
        {0,-1,-1,-2},{0,-1,1,-2},{0,1,-1,2},{0,1,1,2}
    };
}

// ─── Rules implementation ───────────────────────────────────────────────────

std::vector<Move> Rules::generateMoves(const Board& board, Color color) const {
    // Phase 1: generate pseudo-legal moves (no check/king-facing filter)
    std::vector<Move> moves;
    for (int r = 0; r < Board::ROWS; ++r) {
        for (int c = 0; c < Board::COLS; ++c) {
            Piece piece = board.getPieceRef(r, c);
            if (piece.color != color) continue;

            auto pieceMoves = generatePieceMoves(board, r, c);
            moves.insert(moves.end(), pieceMoves.begin(), pieceMoves.end());
        }
    }

    // Phase 2: filter using make/unmake on a single mutable copy (avoids N board copies)
    Board mutableBoard = board;
    std::vector<Move> legalMoves;
    legalMoves.reserve(moves.size());
    for (const Move& move : moves) {
        Piece piece = mutableBoard.getPieceRef(move.from.row, move.from.col);
        Piece captured = mutableBoard.getPieceRef(move.to.row, move.to.col);

        // make
        mutableBoard.setPiece(move.to.row, move.to.col, piece);
        mutableBoard.setPiece(move.from.row, move.from.col, Piece{});

        bool legal = !isInCheck(mutableBoard, color) && !isKingFacing(mutableBoard);

        // unmake
        mutableBoard.setPiece(move.from.row, move.from.col, piece);
        mutableBoard.setPiece(move.to.row, move.to.col, captured);

        if (legal) legalMoves.push_back(move);
    }
    return legalMoves;
}

bool Rules::isValidMove(const Board& board, const Move& move) const {
    // Validate coordinates
    if (!board.isInBoard(move.from.row, move.from.col)) return false;
    if (!board.isInBoard(move.to.row, move.to.col)) return false;

    Piece piece = board.getPiece(move.from.row, move.from.col);
    if (piece.color == Color::None) return false;
    if (piece.color == board.getPiece(move.to.row, move.to.col).color) return false;

    // Generate moves for just this piece (avoids generating ALL moves)
    auto pieceMoves = generatePieceMoves(board, move.from.row, move.from.col);
    bool found = std::find(pieceMoves.begin(), pieceMoves.end(), move) != pieceMoves.end();
    if (!found) return false;

    // Verify the move doesn't leave own king in check or create king-facing
    Board testBoard = board;
    testBoard.setPiece(move.to.row, move.to.col, piece);
    testBoard.setPiece(move.from.row, move.from.col, Piece{});

    if (isInCheck(testBoard, piece.color)) return false;
    if (isKingFacing(testBoard)) return false;

    return true;
}

bool Rules::isInCheck(const Board& board, Color color) const {
    Position kingPos = board.findKing(color);
    if (kingPos.row == -1) return false;

    Color opponent = (color == Color::Red) ? Color::Black : Color::Red;
    return isPositionAttacked(board, kingPos, opponent);
}

bool Rules::isCheckmate(const Board& board, Color color) const {
    return generateMoves(board, color).empty() && isInCheck(board, color);
}

bool Rules::isStalemate(const Board& board, Color color) const {
    return generateMoves(board, color).empty() && !isInCheck(board, color);
}

bool Rules::isKingFacing(const Board& board) const {
    Position redKing = board.findKing(Color::Red);
    Position blackKing = board.findKing(Color::Black);
    if (redKing.col != blackKing.col) return false;
    if (redKing.row == -1 || blackKing.row == -1) return false;

    int minRow = std::min(redKing.row, blackKing.row);
    int maxRow = std::max(redKing.row, blackKing.row);
    for (int r = minRow + 1; r < maxRow; ++r) {
        if (board.getPieceRef(r, redKing.col).type != PieceType::None) {
            return false;  // blocked → not facing
        }
    }
    return true;  // same column, no blockers → facing (illegal)
}

// ─── Piece move generation ──────────────────────────────────────────────────

std::vector<Move> Rules::generatePieceMoves(const Board& board, int row, int col) const {
    Piece piece = board.getPieceRef(row, col);
    if (piece.type == PieceType::None) return {};

    switch (piece.type) {
        case PieceType::King:    return generateKingMoves(board, row, col, piece.color);
        case PieceType::Advisor: return generateAdvisorMoves(board, row, col, piece.color);
        case PieceType::Elephant:return generateElephantMoves(board, row, col, piece.color);
        case PieceType::Horse:   return generateHorseMoves(board, row, col, piece.color);
        case PieceType::Rook:    return generateRookMoves(board, row, col, piece.color);
        case PieceType::Cannon:  return generateCannonMoves(board, row, col, piece.color);
        case PieceType::Pawn:    return generatePawnMoves(board, row, col, piece.color);
        default: return {};
    }
}

std::vector<Move> Rules::generateKingMoves(const Board& board, int row, int col, Color color) const {
    std::vector<Move> moves;
    for (const auto& dir : kKingDirs) {
        int nr = row + dir[0], nc = col + dir[1];
        if (!board.isInBoard(nr, nc)) continue;
        if (!isOwnPalace(nr, nc, color)) continue;
        if (board.getPieceRef(nr, nc).color == color) continue;
        moves.push_back({{row, col}, {nr, nc}});
    }
    return moves;
}

std::vector<Move> Rules::generateAdvisorMoves(const Board& board, int row, int col, Color color) const {
    std::vector<Move> moves;
    for (const auto& dir : kAdvisorDirs) {
        int nr = row + dir[0], nc = col + dir[1];
        if (!board.isInBoard(nr, nc)) continue;
        if (!isOwnPalace(nr, nc, color)) continue;
        if (board.getPieceRef(nr, nc).color == color) continue;
        moves.push_back({{row, col}, {nr, nc}});
    }
    return moves;
}

std::vector<Move> Rules::generateElephantMoves(const Board& board, int row, int col, Color color) const {
    std::vector<Move> moves;
    int riverRow = getRiverRow();
    for (int i = 0; i < 4; ++i) {
        int nr = row + kElephantDirs[i][0];
        int nc = col + kElephantDirs[i][1];
        if (!board.isInBoard(nr, nc)) continue;
        if (color == Color::Red && nr < riverRow) continue;
        if (color == Color::Black && nr > riverRow) continue;
        // Elephant eye (bounds-checked)
        int er = row + kElephantEye[i][0];
        int ec = col + kElephantEye[i][1];
        if (!board.isInBoard(er, ec)) continue;
        if (board.getPieceRef(er, ec).type != PieceType::None) continue;
        if (board.getPieceRef(nr, nc).color == color) continue;
        moves.push_back({{row, col}, {nr, nc}});
    }
    return moves;
}

std::vector<Move> Rules::generateHorseMoves(const Board& board, int row, int col, Color color) const {
    std::vector<Move> moves;
    for (const auto& dir : kHorseDirs) {
        int legR = row + dir[0], legC = col + dir[1];
        if (!board.isInBoard(legR, legC)) continue;
        if (board.getPieceRef(legR, legC).type != PieceType::None) continue; // leg blocked

        int nr = row + dir[2], nc = col + dir[3];
        if (!board.isInBoard(nr, nc)) continue;
        if (board.getPieceRef(nr, nc).color == color) continue;
        moves.push_back({{row, col}, {nr, nc}});
    }
    return moves;
}

std::vector<Move> Rules::generateRookMoves(const Board& board, int row, int col, Color color) const {
    std::vector<Move> moves;
    for (const auto& dir : kLineDirs) {
        int nr = row + dir[0], nc = col + dir[1];
        while (board.isInBoard(nr, nc)) {
            Piece target = board.getPieceRef(nr, nc);
            if (target.type == PieceType::None) {
                moves.push_back({{row, col}, {nr, nc}});
            } else {
                if (target.color != color) moves.push_back({{row, col}, {nr, nc}});
                break;
            }
            nr += dir[0]; nc += dir[1];
        }
    }
    return moves;
}

std::vector<Move> Rules::generateCannonMoves(const Board& board, int row, int col, Color color) const {
    std::vector<Move> moves;
    for (const auto& dir : kLineDirs) {
        int nr = row + dir[0], nc = col + dir[1];
        bool jumped = false;
        while (board.isInBoard(nr, nc)) {
            Piece target = board.getPieceRef(nr, nc);
            if (!jumped) {
                if (target.type == PieceType::None) {
                    moves.push_back({{row, col}, {nr, nc}});
                } else {
                    jumped = true;
                }
            } else {
                if (target.type != PieceType::None) {
                    if (target.color != color) moves.push_back({{row, col}, {nr, nc}});
                    break;
                }
            }
            nr += dir[0]; nc += dir[1];
        }
    }
    return moves;
}

std::vector<Move> Rules::generatePawnMoves(const Board& board, int row, int col, Color color) const {
    std::vector<Move> moves;
    int riverRow = getRiverRow();
    bool crossedRiver = (color == Color::Red) ? (row <= riverRow) : (row > riverRow);

    if (color == Color::Red) {
        moves.push_back({{row, col}, {row - 1, col}});
        if (crossedRiver) {
            moves.push_back({{row, col}, {row, col - 1}});
            moves.push_back({{row, col}, {row, col + 1}});
        }
    } else {
        moves.push_back({{row, col}, {row + 1, col}});
        if (crossedRiver) {
            moves.push_back({{row, col}, {row, col - 1}});
            moves.push_back({{row, col}, {row, col + 1}});
        }
    }

    std::vector<Move> validMoves;
    validMoves.reserve(moves.size());
    for (const Move& move : moves) {
        if (!board.isInBoard(move.to.row, move.to.col)) continue;
        if (board.getPieceRef(move.to.row, move.to.col).color == color) continue;
        validMoves.push_back(move);
    }
    return validMoves;
}

// ─── Attack detection ────────────────────────────────────────────────────────

bool Rules::scanLineForRook(const Board& board, Position pos, int dr, int dc,
                             Color attacker) const {
    int r = pos.row + dr, c = pos.col + dc;
    while (board.isInBoard(r, c)) {
        Piece p = board.getPieceRef(r, c);
        if (p.type != PieceType::None) {
            // First piece blocks; if it's an attacker Rook, position is attacked
            return p.color == attacker && p.type == PieceType::Rook;
        }
        r += dr; c += dc;
    }
    return false;
}

bool Rules::isPositionAttacked(const Board& board, Position pos, Color attacker) const {
    // Rook: first piece in each direction blocks; attacker must be a Rook
    for (const auto& dir : kLineDirs) {
        if (scanLineForRook(board, pos, dir[0], dir[1], attacker))
            return true;
    }

    // Cannon: needs exactly one screen piece, then attacker cannon
    for (const auto& dir : kLineDirs) {
        int r = pos.row + dir[0], c = pos.col + dir[1];
        bool jumped = false;
        while (board.isInBoard(r, c)) {
            Piece p = board.getPieceRef(r, c);
            if (!jumped) {
                if (p.type != PieceType::None) jumped = true;
            } else {
                if (p.type != PieceType::None) {
                    if (p.color == attacker && p.type == PieceType::Cannon) return true;
                    break;
                }
            }
            r += dir[0]; c += dir[1];
        }
    }

    // Horse: leg must be clear, bounds-safe (legR/legC checked before getPieceRef)
    for (const auto& dir : kHorseDirs) {
        int legR = pos.row + dir[0], legC = pos.col + dir[1];
        if (!board.isInBoard(legR, legC)) continue;
        if (board.getPieceRef(legR, legC).type != PieceType::None) continue;
        int tr = pos.row + dir[2], tc = pos.col + dir[3];
        if (!board.isInBoard(tr, tc)) continue;
        if (board.getPieceRef(tr, tc).color == attacker &&
            board.getPieceRef(tr, tc).type == PieceType::Horse)
            return true;
    }

    // Advisor
    for (const auto& dir : kAdvisorDirs) {
        int r = pos.row + dir[0], c = pos.col + dir[1];
        if (!board.isInBoard(r, c)) continue;
        if (!isOwnPalace(r, c, attacker)) continue;
        if (board.getPieceRef(r, c).color == attacker &&
            board.getPieceRef(r, c).type == PieceType::Advisor)
            return true;
    }

    // Elephant (with eye check and river boundary)
    int riverRow = getRiverRow();
    for (int i = 0; i < 4; ++i) {
        int r = pos.row + kElephantDirs[i][0];
        int c = pos.col + kElephantDirs[i][1];
        if (!board.isInBoard(r, c)) continue;
        // Eye (bounds-checked)
        int er = pos.row + kElephantEye[i][0];
        int ec = pos.col + kElephantEye[i][1];
        if (!board.isInBoard(er, ec)) continue;
        if (board.getPieceRef(er, ec).type != PieceType::None) continue;
        if (attacker == Color::Red && r < riverRow) continue;
        if (attacker == Color::Black && r > riverRow) continue;
        if (board.getPieceRef(r, c).color == attacker &&
            board.getPieceRef(r, c).type == PieceType::Elephant)
            return true;
    }

    // Pawn
    if (attacker == Color::Red) {
        int r = pos.row + 1;
        if (board.isInBoard(r, pos.col) && board.getPieceRef(r, pos.col).color == attacker &&
            board.getPieceRef(r, pos.col).type == PieceType::Pawn) return true;
        if (pos.row <= riverRow) {
            if (board.isInBoard(pos.row, pos.col - 1) && board.getPieceRef(pos.row, pos.col - 1).color == attacker &&
                board.getPieceRef(pos.row, pos.col - 1).type == PieceType::Pawn) return true;
            if (board.isInBoard(pos.row, pos.col + 1) && board.getPieceRef(pos.row, pos.col + 1).color == attacker &&
                board.getPieceRef(pos.row, pos.col + 1).type == PieceType::Pawn) return true;
        }
    } else {
        int r = pos.row - 1;
        if (board.isInBoard(r, pos.col) && board.getPieceRef(r, pos.col).color == attacker &&
            board.getPieceRef(r, pos.col).type == PieceType::Pawn) return true;
        if (pos.row > riverRow) {
            if (board.isInBoard(pos.row, pos.col - 1) && board.getPieceRef(pos.row, pos.col - 1).color == attacker &&
                board.getPieceRef(pos.row, pos.col - 1).type == PieceType::Pawn) return true;
            if (board.isInBoard(pos.row, pos.col + 1) && board.getPieceRef(pos.row, pos.col + 1).color == attacker &&
                board.getPieceRef(pos.row, pos.col + 1).type == PieceType::Pawn) return true;
        }
    }

    return false;
}

// ─── Board key for repetition detection ─────────────────────────────────────

std::string Rules::boardKey(const Board& board) {
    // Compact position key: one byte per cell encoding (type | color<<4).
    std::string key;
    key.reserve(Board::ROWS * Board::COLS);
    for (int r = 0; r < Board::ROWS; ++r) {
        for (int c = 0; c < Board::COLS; ++c) {
            const Piece& p = board.getPieceRef(r, c);
            char code = static_cast<char>(
                static_cast<uint8_t>(p.type) |
                (static_cast<uint8_t>(p.color) << 4));
            key.push_back(code);
        }
    }
    return key;
}
