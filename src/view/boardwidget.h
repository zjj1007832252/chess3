#ifndef BOARDWIDGET_H
#define BOARDWIDGET_H

#include <QWidget>
#include <QVariantAnimation>
#include "../model/board.h"
#include "../model/rules.h"

class BoardWidget : public QWidget {
    Q_OBJECT
public:
    explicit BoardWidget(QWidget *parent = nullptr);

    void setBoard(const Board *board);
    void setSelectedPiece(const Position &pos);
    void setHighlightedMoves(const std::vector<Move> &moves);
    void setLastMove(const Move &move);

signals:
    void pieceSelected(Position pos);
    void moveRequested(Move move);

protected:
    void paintEvent(QPaintEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;

private slots:
    void onAnimationValueChanged(const QVariant &value);
    void onAnimationFinished();

private:
    Position pixelToBoard(const QPoint &pixel) const;
    QPoint boardToPixel(const Position &pos) const;
    void drawBoard(QPainter &painter);
    void drawPieces(QPainter &painter);
    void drawPieceAt(QPainter &painter, const QPoint& center, const Piece& piece) const;
    void drawSelection(QPainter &painter);
    void drawMoveHints(QPainter &painter);
    void drawLastMove(QPainter &painter);
    void drawMovingPiece(QPainter &painter);

    static constexpr int CELL_SIZE = 60;
    static constexpr int MARGIN = 40;
    static constexpr int PIECE_RADIUS = 25;

    const Board *board_ = nullptr;
    Position selectedPos_ = {-1, -1};
    std::vector<Move> highlightedMoves_;
    Move lastMove_ = {{-1, -1}, {-1, -1}};

    // Animation state
    QVariantAnimation *moveAnimation_ = nullptr;
    Move animatingMove_ = {{-1, -1}, {-1, -1}};
    Piece animatingPiece_ = Piece{};
    bool isAnimating_ = false;
    qreal animationProgress_ = 0.0;
};

#endif // BOARDWIDGET_H
