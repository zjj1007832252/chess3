#ifndef GAMECONTROLLER_H
#define GAMECONTROLLER_H

#include <QObject>
#include <map>
#include <string>
#include <vector>
#include "../model/board.h"
#include "../model/rules.h"
#include "../model/ai.h"

class BoardWidget;

enum class GameMode {
    TwoPlayer,
    VsAI
};

struct MoveRecord {
    Move move;
    Piece capturedPiece;
};

// Worker that computes an AI move in a background thread.
// Owns a copy of the board and an AI instance so the computation
// is fully independent of the GUI thread.
class AIWorker : public QObject {
    Q_OBJECT
public:
    explicit AIWorker(const Board& board, Color color, Difficulty difficulty,
                      QObject* parent = nullptr);

public slots:
    void compute();

signals:
    void moveComputed(Move move);

private:
    Board board_;
    Color color_;
    Difficulty difficulty_;
};

class GameController : public QObject {
    Q_OBJECT
public:
    explicit GameController(BoardWidget *widget, QObject *parent = nullptr);

    void newGame(GameMode mode, Difficulty difficulty = Difficulty::Medium);
    bool makeMove(const Move &move);
    bool undoMove();

    GameMode getMode() const;
    Color getCurrentTurn() const;
    bool isGameOver() const;
    std::vector<MoveRecord> getMoveHistory() const;

signals:
    void turnChanged(Color color);
    void gameOver(Color winner);
    void moveMade(Move move);

private slots:
    void onMoveRequested(Move move);
    void onPieceSelected(Position pos);
    void onAIMoveComputed(Move move);

private:
    void handleAIMove();
    void switchTurn();
    bool checkGameEnd();

    BoardWidget *widget_;
    Board board_;
    Rules rules_;
    AI ai_;
    GameMode mode_ = GameMode::TwoPlayer;
    Color currentTurn_ = Color::Red;
    bool gameOver_ = false;
    bool aiThinking_ = false;   // while true, player input is ignored
    std::vector<MoveRecord> history_;

    // Draw-detection state
    int halfMoveClock_ = 0;  // half-moves since last capture or pawn advance
    std::map<std::string, int> positionCounts_;  // board-key → occurrence count
};

#endif // GAMECONTROLLER_H
