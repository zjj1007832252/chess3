#ifndef GAMECONTROLLER_H
#define GAMECONTROLLER_H

#include <QObject>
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
};

#endif // GAMECONTROLLER_H
