#include "gamecontroller.h"
#include "../view/boardwidget.h"
#include <QApplication>
#include <QTimer>
#include <algorithm>

GameController::GameController(BoardWidget *widget, QObject *parent)
    : QObject(parent), widget_(widget) {
    connect(widget_, &BoardWidget::moveRequested, this, &GameController::onMoveRequested);
    connect(widget_, &BoardWidget::pieceSelected, this, &GameController::onPieceSelected);
}

void GameController::newGame(GameMode mode, Difficulty difficulty) {
    mode_ = mode;
    currentTurn_ = Color::Red;
    gameOver_ = false;
    history_.clear();
    ai_.setDifficulty(difficulty);

    board_.reset();
    widget_->setBoard(&board_);
    widget_->setSelectedPiece({-1, -1});
    widget_->setHighlightedMoves({});
    widget_->setLastMove({{-1, -1}, {-1, -1}});

    emit turnChanged(currentTurn_);
}

bool GameController::makeMove(const Move &move) {
    if (gameOver_) return false;

    Piece piece = board_.getPiece(move.from.row, move.from.col);
    if (piece.color != currentTurn_) return false;

    if (!rules_.isValidMove(board_, move)) return false;

    Piece captured = board_.getPiece(move.to.row, move.to.col);
    history_.push_back({move, captured});

    board_.setPiece(move.to.row, move.to.col, piece);
    board_.setPiece(move.from.row, move.from.col, Piece{});

    widget_->setLastMove(move);
    widget_->setSelectedPiece({-1, -1});
    widget_->setHighlightedMoves({});

    emit moveMade(move);

    if (checkGameEnd()) return true;

    switchTurn();
    return true;
}

namespace {
    // Pop a single move from the history stack and restore the board.
    // Returns the piece that was moved (its color tells whose turn just ended).
    Piece undoOne(std::vector<MoveRecord>& history, Board& board) {
        MoveRecord record = history.back();
        history.pop_back();

        Piece piece = board.getPiece(record.move.to.row, record.move.to.col);
        board.setPiece(record.move.from.row, record.move.from.col, piece);
        board.setPiece(record.move.to.row, record.move.to.col, record.capturedPiece);

        return piece;
    }
}

bool GameController::undoMove() {
    if (history_.empty()) return false;

    // In VsAI mode a complete "round" is two moves: human (Red) then AI (Black).
    // We must pop both so the human gets back to their own decision point.
    int undos = (mode_ == GameMode::VsAI && history_.size() >= 2) ? 2 : 1;

    Piece lastMovedPiece;
    for (int i = 0; i < undos; ++i) {
        lastMovedPiece = undoOne(history_, board_);
    }

    // Turn always belongs to Red (the human) after a VsAI undo round.
    // In TwoPlayer mode, revert to the color whose move was just undone.
    currentTurn_ = (mode_ == GameMode::VsAI) ? Color::Red : lastMovedPiece.color;
    gameOver_ = false;
    aiThinking_ = false;

    widget_->setBoard(&board_);
    widget_->setSelectedPiece({-1, -1});
    widget_->setHighlightedMoves({});

    if (!history_.empty()) {
        widget_->setLastMove(history_.back().move);
    } else {
        widget_->setLastMove({{-1, -1}, {-1, -1}});
    }

    emit turnChanged(currentTurn_);
    return true;
}

GameMode GameController::getMode() const {
    return mode_;
}

Color GameController::getCurrentTurn() const {
    return currentTurn_;
}

bool GameController::isGameOver() const {
    return gameOver_;
}

std::vector<MoveRecord> GameController::getMoveHistory() const {
    return history_;
}

void GameController::onMoveRequested(Move move) {
    // Ignore clicks while AI is computing its reply (prevents stacking)
    if (aiThinking_) return;

    makeMove(move);

    if (!gameOver_ && mode_ == GameMode::VsAI && currentTurn_ == Color::Black) {
        handleAIMove();
    }
}

void GameController::onPieceSelected(Position pos) {
    Piece piece = board_.getPiece(pos.row, pos.col);
    if (piece.type == PieceType::None || piece.color != currentTurn_) return;

    std::vector<Move> allMoves = rules_.generateMoves(board_, currentTurn_);
    std::vector<Move> pieceMoves;
    for (const auto &m : allMoves) {
        if (m.from == pos) {
            pieceMoves.push_back(m);
        }
    }

    widget_->setSelectedPiece(pos);
    widget_->setHighlightedMoves(pieceMoves);
}

void GameController::handleAIMove() {
    aiThinking_ = true;
    QApplication::setOverrideCursor(Qt::WaitCursor);

    Move bestMove = ai_.findBestMove(board_, currentTurn_);

    QApplication::restoreOverrideCursor();
    aiThinking_ = false;

    if (bestMove.from.row == -1) {
        gameOver_ = true;
        Color other = (currentTurn_ == Color::Red) ? Color::Black : Color::Red;
        emit gameOver(other);
        return;
    }

    makeMove(bestMove);
}

void GameController::switchTurn() {
    currentTurn_ = (currentTurn_ == Color::Red) ? Color::Black : Color::Red;
    emit turnChanged(currentTurn_);
}

bool GameController::checkGameEnd() {
    Color opponent = (currentTurn_ == Color::Red) ? Color::Black : Color::Red;

    if (rules_.isCheckmate(board_, opponent)) {
        gameOver_ = true;
        emit gameOver(currentTurn_);
        return true;
    }

    if (board_.findKing(opponent).row == -1) {
        gameOver_ = true;
        emit gameOver(currentTurn_);
        return true;
    }

    return false;
}
