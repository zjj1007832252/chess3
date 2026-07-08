#include "gamecontroller.h"
#include "../view/boardwidget.h"
#include <QApplication>
#include <QThread>
#include <QTimer>
#include <algorithm>

namespace {
    // The 50-move rule in Chinese chess: draw if 50 full moves (100 half-moves)
    // pass with no capture and no pawn advance.
    constexpr int kMaxHalfMovesWithoutProgress = 100;
    // Threefold repetition → draw (using the common "3-fold" rule).
    constexpr int kRepetitionDrawThreshold = 3;
}

// ─── AIWorker ────────────────────────────────────────────────────────────────

AIWorker::AIWorker(const Board& board, Color color, Difficulty difficulty,
                   QObject* parent)
    : QObject(parent), board_(board), color_(color), difficulty_(difficulty) {}

void AIWorker::compute() {
    AI ai(difficulty_);
    Move move = ai.findBestMove(board_, color_);
    emit moveComputed(move);
}

// ─── GameController ──────────────────────────────────────────────────────────

GameController::GameController(BoardWidget *widget, QObject *parent)
    : QObject(parent), widget_(widget) {
    connect(widget_, &BoardWidget::moveRequested, this, &GameController::onMoveRequested);
    connect(widget_, &BoardWidget::pieceSelected, this, &GameController::onPieceSelected);
}

void GameController::newGame(GameMode mode, Difficulty difficulty) {
    // Cancel any in-flight AI computation: mark it as no longer relevant.
    // The worker thread will still finish, but onAIMoveComputed will see
    // aiThinking_ == false and discard the stale result.
    if (aiThinking_) {
        aiThinking_ = false;
        QApplication::restoreOverrideCursor();
    }

    mode_ = mode;
    currentTurn_ = Color::Red;
    gameOver_ = false;
    history_.clear();
    halfMoveClock_ = 0;
    positionCounts_.clear();
    ai_.setDifficulty(difficulty);

    board_.reset();
    positionCounts_[Rules::boardKey(board_)] = 1;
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

    // Update 50-move clock: reset on capture or pawn advance, else increment
    if (captured.type != PieceType::None || piece.type == PieceType::Pawn) {
        halfMoveClock_ = 0;
    } else {
        ++halfMoveClock_;
    }

    // Update position-count map for repetition detection
    std::string key = Rules::boardKey(board_);
    ++positionCounts_[key];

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

    // Cancel any in-flight AI computation (see newGame for rationale)
    if (aiThinking_) {
        aiThinking_ = false;
        QApplication::restoreOverrideCursor();
    }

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

    // Recompute draw-detection state from scratch (simple and correct)
    halfMoveClock_ = 0;
    positionCounts_.clear();
    // Replay history to rebuild position counts and half-move clock
    Board replayBoard;
    replayBoard.reset();
    positionCounts_[Rules::boardKey(replayBoard)] = 1;
    int clock = 0;
    for (const auto& record : history_) {
        Piece p = replayBoard.getPiece(record.move.from.row, record.move.from.col);
        Piece cap = replayBoard.getPiece(record.move.to.row, record.move.to.col);
        replayBoard.setPiece(record.move.to.row, record.move.to.col, p);
        replayBoard.setPiece(record.move.from.row, record.move.from.col, Piece{});
        if (cap.type != PieceType::None || p.type == PieceType::Pawn) {
            clock = 0;
        } else {
            ++clock;
        }
        halfMoveClock_ = clock;
        ++positionCounts_[Rules::boardKey(replayBoard)];
    }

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

    // Generate all legal moves for the current side, then filter for the
    // selected piece. generateMoves already filters for check/king-facing.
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

    // Spin up a worker thread so the UI stays responsive during AI search.
    QThread* thread = new QThread(this);
    AIWorker* worker = new AIWorker(board_, currentTurn_, ai_.getDifficulty());
    worker->moveToThread(thread);

    connect(thread, &QThread::started, worker, &AIWorker::compute);
    connect(worker, &AIWorker::moveComputed, this, &GameController::onAIMoveComputed);
    connect(worker, &AIWorker::moveComputed, thread, &QThread::quit);
    connect(thread, &QThread::finished, worker, &QObject::deleteLater);
    connect(thread, &QThread::finished, thread, &QObject::deleteLater);

    thread->start();
}

void GameController::onAIMoveComputed(Move move) {
    // If AI was cancelled (new game / undo), discard the stale result.
    // The override cursor was already restored at cancellation time.
    if (!aiThinking_) return;

    QApplication::restoreOverrideCursor();
    aiThinking_ = false;

    if (move.from.row == -1) {
        gameOver_ = true;
        Color other = (currentTurn_ == Color::Red) ? Color::Black : Color::Red;
        emit gameOver(other);
        return;
    }

    makeMove(move);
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

    // Draw by stalemate: opponent has no legal move and is not in check
    if (rules_.isStalemate(board_, opponent)) {
        gameOver_ = true;
        emit gameOver(Color::None);  // None = draw
        return true;
    }

    // Draw by 50-move rule
    if (halfMoveClock_ >= kMaxHalfMovesWithoutProgress) {
        gameOver_ = true;
        emit gameOver(Color::None);
        return true;
    }

    // Draw by repetition: same position occurred ≥ 3 times
    std::string key = Rules::boardKey(board_);
    if (positionCounts_[key] >= kRepetitionDrawThreshold) {
        gameOver_ = true;
        emit gameOver(Color::None);
        return true;
    }

    return false;
}
