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
    std::vector<Move> moves;
    for (int r = 0; r < Board::ROWS; ++r) {
        for (int c = 0; c < Board::COLS; ++c) {
            Piece piece = board.getPiece(r, c);
            if (piece.color != color) continue;

            std::vector<Move> pieceMoves;
            switch (piece.type) {
                case PieceType::King:    pieceMoves = generateKingMoves(board, r, c, color); break;
                case PieceType::Advisor: pieceMoves = generateAdvisorMoves(board, r, c, color); break;
                case PieceType::Elephant:pieceMoves = generateElephantMoves(board, r, c, color); break;
                case PieceType::Horse:   pieceMoves = generateHorseMoves(board, r, c, color); break;
                case PieceType::Rook:    pieceMoves = generateRookMoves(board, r, c, color); break;
                case PieceType::Cannon:  pieceMoves = generateCannonMoves(board, r, c, color); break;
                case PieceType::Pawn:    pieceMoves = generatePawnMoves(board, r, c, color); break;
                default: break;
            }
            moves.insert(moves.end(), pieceMoves.begin(), pieceMoves.end());
        }
    }

    // Filter out moves that leave own king in check or create king-facing
    std::vector<Move> legalMoves;
    legalMoves.reserve(moves.size());
    for (const Move& move : moves) {
        Board testBoard = board;
        Piece piece = testBoard.getPiece(move.from.row, move.from.col);
        testBoard.setPiece(move.to.row, move.to.col, piece);
        testBoard.setPiece(move.from.row, move.from.col, Piece{});

        if (isInCheck(testBoard, color)) continue;
        if (isKingFacing(testBoard)) continue;
        legalMoves.push_back(move);
    }
    return legalMoves;
}

bool Rules::isValidMove(const Board& board, const Move& move) const {
    Piece piece = board.getPiece(move.from.row, move.from.col);
    if (piece.color == Color::None) return false;
    if (piece.color == board.getPiece(move.to.row, move.to.col).color) return false;

    std::vector<Move> legalMoves = generateMoves(board, piece.color);
    return std::find(legalMoves.begin(), legalMoves.end(), move) != legalMoves.end();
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

// ─── Piece move generators ──────────────────────────────────────────────────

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

bool Rules::scanLine(const Board& board, Position pos, int dr, int dc,
                     Color attacker, bool (*predicate)(PieceType)) const {
    int r = pos.row + dr, c = pos.col + dc;
    while (board.isInBoard(r, c)) {
        Piece p = board.getPieceRef(r, c);
        if (p.type != PieceType::None) {
            if (p.color == attacker) {
                if (predicate(p.type)) {
                    // King vs King: skip past attacker's king and keep scanning
                    if (p.type == PieceType::King) {
                        r += dr; c += dc;
                        continue;
                    }
                    return true;
                }
            } else if (p.type == PieceType::King) {
                // Opponent's king facing us: not an attack, skip and keep scanning
                r += dr; c += dc;
                continue;
            }
            return false;
        }
        r += dr; c += dc;
    }
    return false;
}

bool Rules::isPositionAttacked(const Board& board, Position pos, Color attacker) const {
    // Rook/King: first piece in each direction blocks; attacker must be first piece
    for (const auto& dir : kLineDirs) {
        if (scanLine(board, pos, dir[0], dir[1], attacker, isLineAttacker))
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

// ─── Cached evaluation context ───────────────────────────────────────────────

EvaluateContext Rules::buildContext(const Board& board) const {
    EvaluateContext ctx;
    ctx.redMobility   = generateMoves(board, Color::Red).size();
    ctx.blackMobility = generateMoves(board, Color::Black).size();
    ctx.redInCheck    = isInCheck(board, Color::Red);
    ctx.blackInCheck  = isInCheck(board, Color::Black);
    return ctx;
}

std::string Rules::boardKey(const Board& board) {
    // Compact position key: one char per cell encoding (type, color).
    // Enough to detect identical positions for repetition rules.
    std::string key;
    key.reserve(Board::ROWS * Board::COLS);
    for (int r = 0; r < Board::ROWS; ++r) {
        for (int c = 0; c < Board::COLS; ++c) {
            const Piece& p = board.getPieceRef(r, c);
            // Encode as two bytes: color (0/1/2) and type (0..7)
            key.push_back(static_cast<char>(static_cast<uint8_t>(p.color)));
            key.push_back(static_cast<char>(static_cast<uint8_t>(p.type)));
        }
    }
    return key;
}

int Rules::evaluateFast(const Board& board, Color color, const EvaluateContext& ctx) const {
    Color opponent = (color == Color::Red) ? Color::Black : Color::Red;

    if (board.findKing(color).row == -1)    return -100000;
    if (board.findKing(opponent).row == -1) return 100000;

    int score = 0;
    for (int r = 0; r < Board::ROWS; ++r) {
        for (int c = 0; c < Board::COLS; ++c) {
            Piece piece = board.getPiece(r, c);
            if (piece.type == PieceType::None) continue;
            // Piece value + position value
            int val = 0;
            switch (piece.type) {
                case PieceType::King:     val = 10000; break;
                case PieceType::Rook:     val = 1000;  break;
                case PieceType::Horse:    val = 450;   break;
                case PieceType::Cannon:   val = 450;   break;
                case PieceType::Advisor:  val = 200;   break;
                case PieceType::Elephant: val = 200;   break;
                case PieceType::Pawn:     val = 100;   break;
                default:                  val = 0;     break;
            }
            score += (piece.color == color) ? val : -val;
        }
    }

    // Mobility from cached context
    score += ((color == Color::Red ? ctx.redMobility : ctx.blackMobility)
            - (color == Color::Red ? ctx.blackMobility : ctx.redMobility)) * 10;

    // Check bonuses from cached context
    if (color == Color::Red) {
        if (ctx.blackInCheck) score += 50;
        if (ctx.redInCheck)   score -= 50;
    } else {
        if (ctx.redInCheck)   score += 50;
        if (ctx.blackInCheck) score -= 50;
    }

    return score;
}
