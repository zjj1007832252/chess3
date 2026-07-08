#include "boardwidget.h"
#include <QPainter>
#include <QMouseEvent>
#include <QFont>
#include <QEasingCurve>

BoardWidget::BoardWidget(QWidget *parent)
    : QWidget(parent) {
    setMinimumSize(600, 700);
}

void BoardWidget::setBoard(const Board *board) {
    board_ = board;
    update();
}

void BoardWidget::setSelectedPiece(const Position &pos) {
    selectedPos_ = pos;
    update();
}

void BoardWidget::setHighlightedMoves(const std::vector<Move> &moves) {
    highlightedMoves_ = moves;
    update();
}

void BoardWidget::setLastMove(const Move &move) {
    lastMove_ = move;

    // Start a slide animation if the move is valid and the from/to differ
    if (move.from.row != -1 && move.from != move.to && board_) {
        animatingMove_ = move;
        animatingPiece_ = board_->getPiece(move.to.row, move.to.col);
        isAnimating_ = true;
        animationProgress_ = 0.0;

        if (!moveAnimation_) {
            moveAnimation_ = new QVariantAnimation(this);
            moveAnimation_->setDuration(250);
            moveAnimation_->setEasingCurve(QEasingCurve::InOutQuad);
            connect(moveAnimation_, &QVariantAnimation::valueChanged,
                    this, &BoardWidget::onAnimationValueChanged);
            connect(moveAnimation_, &QVariantAnimation::finished,
                    this, &BoardWidget::onAnimationFinished);
        }
        moveAnimation_->stop();
        moveAnimation_->start();
    }

    update();
}

void BoardWidget::onAnimationValueChanged(const QVariant &value) {
    animationProgress_ = value.toReal();
    update();
}

void BoardWidget::onAnimationFinished() {
    isAnimating_ = false;
    animationProgress_ = 0.0;
    update();
}

Position BoardWidget::pixelToBoard(const QPoint &pixel) const {
    int col = (pixel.x() - MARGIN + CELL_SIZE / 2) / CELL_SIZE;
    int row = (pixel.y() - MARGIN + CELL_SIZE / 2) / CELL_SIZE;
    if (col < 0 || col >= Board::COLS || row < 0 || row >= Board::ROWS) {
        return {-1, -1};
    }
    return {row, col};
}

QPoint BoardWidget::boardToPixel(const Position &pos) const {
    int x = MARGIN + pos.col * CELL_SIZE;
    int y = MARGIN + pos.row * CELL_SIZE;
    return {x, y};
}

void BoardWidget::paintEvent(QPaintEvent *event) {
    Q_UNUSED(event);
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);

    painter.fillRect(rect(), QColor(222, 184, 135));

    drawBoard(painter);
    drawLastMove(painter);
    drawMoveHints(painter);
    drawSelection(painter);
    drawPieces(painter);
}

void BoardWidget::mousePressEvent(QMouseEvent *event) {
    if (!board_) return;

    Position clicked = pixelToBoard(event->pos());
    if (clicked.row == -1) return;

    if (selectedPos_.row != -1) {
        for (const auto &m : highlightedMoves_) {
            if (m.to == clicked) {
                emit moveRequested({selectedPos_, clicked});
                selectedPos_ = {-1, -1};
                highlightedMoves_.clear();
                update();
                return;
            }
        }
    }

    Piece piece = board_->getPiece(clicked.row, clicked.col);
    if (piece.type != PieceType::None) {
        emit pieceSelected(clicked);
    } else {
        selectedPos_ = {-1, -1};
        highlightedMoves_.clear();
        update();
    }
}

void BoardWidget::drawBoard(QPainter &painter) {
    painter.setPen(QPen(Qt::black, 2));

    for (int row = 0; row <= Board::ROWS - 1; ++row) {
        if (row == 4 || row == 5) {
            QPoint left1 = boardToPixel({row, 0});
            QPoint right1 = boardToPixel({row, 3});
            painter.drawLine(left1, right1);

            QPoint left2 = boardToPixel({row, 5});
            QPoint right2 = boardToPixel({row, Board::COLS - 1});
            painter.drawLine(left2, right2);
        } else {
            QPoint left = boardToPixel({row, 0});
            QPoint right = boardToPixel({row, Board::COLS - 1});
            painter.drawLine(left, right);
        }
    }

    for (int col = 0; col <= Board::COLS - 1; ++col) {
        QPoint top = boardToPixel({0, col});
        QPoint bottom = boardToPixel({Board::ROWS - 1, col});
        painter.drawLine(top, bottom);
    }

    QPoint diagStart1 = boardToPixel({0, 3});
    QPoint diagEnd1 = boardToPixel({2, 5});
    painter.drawLine(diagStart1, diagEnd1);
    QPoint diagStart2 = boardToPixel({0, 5});
    QPoint diagEnd2 = boardToPixel({2, 3});
    painter.drawLine(diagStart2, diagEnd2);

    QPoint diagStart3 = boardToPixel({7, 3});
    QPoint diagEnd3 = boardToPixel({9, 5});
    painter.drawLine(diagStart3, diagEnd3);
    QPoint diagStart4 = boardToPixel({7, 5});
    QPoint diagEnd4 = boardToPixel({9, 3});
    painter.drawLine(diagStart4, diagEnd4);

    int riverY1 = boardToPixel({4, 0}).y();
    int riverY2 = boardToPixel({5, 0}).y();
    int riverCenterY = (riverY1 + riverY2) / 2;

    QFont font("SimHei", 20, QFont::Bold);
    font.setStyleHint(QFont::AnyStyle, QFont::PreferMatch);
    font.setFamilies({"SimHei", "Microsoft YaHei", "WenQuanYi Micro Hei", "Noto Sans CJK SC", "PingFang SC", "Arial Unicode MS"});
    painter.setFont(font);
    painter.setPen(Qt::black);

    QPoint leftText(MARGIN + 2 * CELL_SIZE, riverCenterY + 7);
    painter.drawText(leftText, "楚 河");

    QPoint rightText(MARGIN + 5 * CELL_SIZE, riverCenterY + 7);
    painter.drawText(rightText, "漢 界");
}

void BoardWidget::drawPieces(QPainter &painter) {
    if (!board_) return;

    QFont font("SimHei", 22, QFont::Bold);
    font.setStyleHint(QFont::AnyStyle, QFont::PreferMatch);
    font.setFamilies({"SimHei", "Microsoft YaHei", "WenQuanYi Micro Hei", "Noto Sans CJK SC", "PingFang SC", "Arial Unicode MS"});
    painter.setFont(font);

    for (int row = 0; row < Board::ROWS; ++row) {
        for (int col = 0; col < Board::COLS; ++col) {
            // During animation, skip the destination cell — it is drawn separately
            // at the interpolated position.
            if (isAnimating_ && row == animatingMove_.to.row && col == animatingMove_.to.col)
                continue;

            Piece piece = board_->getPiece(row, col);
            if (piece.type == PieceType::None) continue;

            drawPieceAt(painter, boardToPixel({row, col}), piece);
        }
    }

    // Draw the piece that is currently sliding
    if (isAnimating_ && animatingPiece_.type != PieceType::None) {
        drawMovingPiece(painter);
    }
}

void BoardWidget::drawPieceAt(QPainter &painter, const QPoint& center, const Piece& piece) const {
    QColor bgColor = (piece.color == Color::Red) ? QColor(255, 220, 220) : QColor(200, 220, 255);
    painter.setBrush(bgColor);
    painter.setPen(QPen(Qt::black, 2));
    painter.drawEllipse(center, PIECE_RADIUS, PIECE_RADIUS);

    QString text;
    if (piece.color == Color::Red) {
        switch (piece.type) {
            case PieceType::King:    text = "帅"; break;
            case PieceType::Advisor: text = "仕"; break;
            case PieceType::Elephant:text = "相"; break;
            case PieceType::Horse:   text = "马"; break;
            case PieceType::Rook:    text = "车"; break;
            case PieceType::Cannon:  text = "炮"; break;
            case PieceType::Pawn:    text = "兵"; break;
            default: break;
        }
        painter.setPen(Qt::red);
    } else {
        switch (piece.type) {
            case PieceType::King:    text = "将"; break;
            case PieceType::Advisor: text = "士"; break;
            case PieceType::Elephant:text = "象"; break;
            case PieceType::Horse:   text = "马"; break;
            case PieceType::Rook:    text = "车"; break;
            case PieceType::Cannon:  text = "炮"; break;
            case PieceType::Pawn:    text = "卒"; break;
            default: break;
        }
        painter.setPen(Qt::black);
    }

    painter.drawText(QRect(center.x() - PIECE_RADIUS, center.y() - PIECE_RADIUS,
                           PIECE_RADIUS * 2, PIECE_RADIUS * 2),
                     Qt::AlignCenter, text);
}

void BoardWidget::drawMovingPiece(QPainter &painter) {
    QPoint from = boardToPixel(animatingMove_.from);
    QPoint to = boardToPixel(animatingMove_.to);
    QPoint interp(qRound(from.x() + (to.x() - from.x()) * animationProgress_),
                  qRound(from.y() + (to.y() - from.y()) * animationProgress_));
    drawPieceAt(painter, interp, animatingPiece_);
}

void BoardWidget::drawSelection(QPainter &painter) {
    if (selectedPos_.row == -1) return;

    QPoint center = boardToPixel(selectedPos_);
    painter.setPen(QPen(Qt::yellow, 3));
    painter.setBrush(Qt::NoBrush);
    painter.drawEllipse(center, PIECE_RADIUS + 3, PIECE_RADIUS + 3);
}

void BoardWidget::drawMoveHints(QPainter &painter) {
    painter.setBrush(QColor(0, 200, 0, 100));
    painter.setPen(Qt::NoPen);

    for (const auto &m : highlightedMoves_) {
        QPoint center = boardToPixel(m.to);
        painter.drawEllipse(center, 10, 10);
    }
}

void BoardWidget::drawLastMove(QPainter &painter) {
    if (lastMove_.from.row == -1) return;

    painter.setPen(QPen(QColor(0, 0, 255, 128), 3));
    painter.setBrush(Qt::NoBrush);

    QPoint fromCenter = boardToPixel(lastMove_.from);
    painter.drawRect(fromCenter.x() - PIECE_RADIUS - 5, fromCenter.y() - PIECE_RADIUS - 5,
                     (PIECE_RADIUS + 5) * 2, (PIECE_RADIUS + 5) * 2);

    QPoint toCenter = boardToPixel(lastMove_.to);
    painter.drawRect(toCenter.x() - PIECE_RADIUS - 5, toCenter.y() - PIECE_RADIUS - 5,
                     (PIECE_RADIUS + 5) * 2, (PIECE_RADIUS + 5) * 2);
}
