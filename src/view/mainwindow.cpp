#include "mainwindow.h"
#include "boardwidget.h"
#include "../controller/gamecontroller.h"

#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QSplitter>
#include <QMenuBar>
#include <QMenu>
#include <QAction>
#include <QMessageBox>
#include <QStatusBar>
#include <QFileDialog>
#include <QDataStream>
#include <QFile>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{
    setupUI();
    setupMenuBar();

    controller_ = new GameController(boardWidget_, this);

    connect(controller_, &GameController::turnChanged, this, &MainWindow::updateStatus);
    connect(controller_, &GameController::gameOver, this, &MainWindow::onGameOver);
    connect(controller_, &GameController::moveMade, this, &MainWindow::onMoveMade);

    controller_->newGame(GameMode::TwoPlayer);
    statusBar()->showMessage(tr("双人模式 | 红方走棋"));
}

void MainWindow::setupUI()
{
    QWidget *central = new QWidget(this);
    QHBoxLayout *mainLayout = new QHBoxLayout(central);

    boardWidget_ = new BoardWidget(this);

    QWidget *rightPanel = new QWidget(this);
    QVBoxLayout *rightLayout = new QVBoxLayout(rightPanel);

    turnLabel_ = new QLabel(tr("红方回合"), this);
    turnLabel_->setAlignment(Qt::AlignCenter);
    turnLabel_->setStyleSheet("font-size: 16px; font-weight: bold;");

    QLabel *moveListLabel = new QLabel(tr("走棋记录"), this);
    moveListLabel->setAlignment(Qt::AlignCenter);
    moveListWidget_ = new QListWidget(this);
    moveListWidget_->setMaximumWidth(250);

    rightLayout->addWidget(turnLabel_);
    rightLayout->addWidget(moveListLabel);
    rightLayout->addWidget(moveListWidget_);

    QSplitter *splitter = new QSplitter(Qt::Horizontal, this);
    splitter->addWidget(boardWidget_);
    splitter->addWidget(rightPanel);
    splitter->setStretchFactor(0, 1);
    splitter->setStretchFactor(1, 0);

    mainLayout->addWidget(splitter);
    setCentralWidget(central);

    setWindowTitle(tr("中国象棋"));
    resize(900, 650);
}

void MainWindow::setupMenuBar()
{
    QMenu *fileMenu = menuBar()->addMenu(tr("文件"));

    QAction *newGameAction = fileMenu->addAction(tr("新游戏"));
    newGameAction->setShortcut(QKeySequence::New);
    connect(newGameAction, &QAction::triggered, this, &MainWindow::newGameTwoPlayer);

    QAction *saveAction = fileMenu->addAction(tr("保存对局"));
    saveAction->setShortcut(QKeySequence::Save);
    connect(saveAction, &QAction::triggered, this, &MainWindow::saveGame);

    QAction *loadAction = fileMenu->addAction(tr("加载对局"));
    loadAction->setShortcut(QKeySequence::Open);
    connect(loadAction, &QAction::triggered, this, &MainWindow::loadGame);

    fileMenu->addSeparator();

    QAction *exitAction = fileMenu->addAction(tr("退出"));
    connect(exitAction, &QAction::triggered, this, &QWidget::close);

    QMenu *gameMenu = menuBar()->addMenu(tr("游戏"));

    QAction *twoPlayerAction = gameMenu->addAction(tr("新游戏（双人模式）"));
    connect(twoPlayerAction, &QAction::triggered, this, &MainWindow::newGameTwoPlayer);

    QAction *vsAIAction = gameMenu->addAction(tr("新游戏（人机模式）"));
    connect(vsAIAction, &QAction::triggered, this, &MainWindow::newGameVsAI);

    gameMenu->addSeparator();

    QAction *undoAction = gameMenu->addAction(tr("悔棋"));
    undoAction->setShortcut(QKeySequence::Undo);
    connect(undoAction, &QAction::triggered, this, &MainWindow::undoMove);

    QMenu *viewMenu = menuBar()->addMenu(tr("视图"));
    viewMenu->addAction(tr("最大化"))->setCheckable(false);

    QMenu *helpMenu = menuBar()->addMenu(tr("帮助"));
    helpMenu->addAction(tr("关于"), this, [this]() {
        QMessageBox::about(this, tr("关于中国象棋"), tr("中国象棋 v1.0\n基于 Qt6 实现"));
    });
}

void MainWindow::newGameTwoPlayer()
{
    controller_->newGame(GameMode::TwoPlayer);
    moveListWidget_->clear();
    statusBar()->showMessage(tr("双人模式 | 红方走棋"));
}

void MainWindow::newGameVsAI()
{
    controller_->newGame(GameMode::VsAI);
    moveListWidget_->clear();
    statusBar()->showMessage(tr("人机模式 | 红方走棋"));
}

void MainWindow::undoMove()
{
    if (controller_->undoMove()) {
        updateMoveList();
    } else {
        QMessageBox::information(this, tr("提示"), tr("没有可以悔棋的步骤"));
    }
}

void MainWindow::updateStatus(Color color)
{
    QString modeStr = (controller_->getMode() == GameMode::TwoPlayer) ? tr("双人模式") : tr("人机模式");
    QString colorStr = (color == Color::Red) ? tr("红方走棋") : tr("黑方走棋");
    statusBar()->showMessage(modeStr + " | " + colorStr);
    turnLabel_->setText((color == Color::Red) ? tr("红方回合") : tr("黑方回合"));
}

void MainWindow::onGameOver(Color winner)
{
    QString message;
    if (winner == Color::Red) {
        message = tr("红方获胜！");
    } else if (winner == Color::Black) {
        message = tr("黑方获胜！");
    } else {
        message = tr("和棋！");
    }
    QMessageBox::information(this, tr("游戏结束"), message);
}

void MainWindow::onMoveMade(Move move)
{
    int count = moveListWidget_->count() + 1;
    QString entry = QString("%1. (%2,%3) -> (%4,%5)")
        .arg(count)
        .arg(move.from.row).arg(move.from.col)
        .arg(move.to.row).arg(move.to.col);
    moveListWidget_->addItem(entry);
    moveListWidget_->scrollToBottom();
}

void MainWindow::updateMoveList()
{
    moveListWidget_->clear();
    auto history = controller_->getMoveHistory();
    for (int i = 0; i < static_cast<int>(history.size()); ++i) {
        const Move &m = history[i].move;
        QString entry = QString("%1. (%2,%3) -> (%4,%5)")
            .arg(i + 1)
            .arg(m.from.row).arg(m.from.col)
            .arg(m.to.row).arg(m.to.col);
        moveListWidget_->addItem(entry);
    }
}

void MainWindow::saveGame()
{
    QString fileName = QFileDialog::getSaveFileName(this, tr("保存对局"), "", tr("象棋文件 (*.chess)"));
    if (fileName.isEmpty()) return;

    QFile file(fileName);
    if (!file.open(QIODevice::WriteOnly)) {
        QMessageBox::warning(this, tr("错误"), tr("无法保存文件"));
        return;
    }

    QDataStream stream(&file);
    stream.setVersion(QDataStream::Qt_6_0);

    stream << static_cast<qint32>(controller_->getMode());
    stream << static_cast<qint32>(controller_->getCurrentTurn());
    stream << controller_->isGameOver();

    auto history = controller_->getMoveHistory();
    stream << static_cast<qint32>(history.size());
    for (const auto &record : history) {
        stream << record.move.from.row << record.move.from.col;
        stream << record.move.to.row << record.move.to.col;
        stream << static_cast<qint32>(record.capturedPiece.type);
        stream << static_cast<qint32>(record.capturedPiece.color);
    }
}

void MainWindow::loadGame()
{
    QString fileName = QFileDialog::getOpenFileName(this, tr("加载对局"), "", tr("象棋文件 (*.chess)"));
    if (fileName.isEmpty()) return;

    QFile file(fileName);
    if (!file.open(QIODevice::ReadOnly)) {
        QMessageBox::warning(this, tr("错误"), tr("无法打开文件"));
        return;
    }

    QDataStream stream(&file);
    stream.setVersion(QDataStream::Qt_6_0);

    qint32 mode, turn;
    bool gameOver;
    stream >> mode >> turn >> gameOver;

    qint32 moveCount;
    stream >> moveCount;

    controller_->newGame(static_cast<GameMode>(mode));
    moveListWidget_->clear();

    // Block moveMade signal to avoid per-move list rebuild (O(n²) → O(1))
    disconnect(controller_, &GameController::moveMade, this, &MainWindow::onMoveMade);

    for (qint32 i = 0; i < moveCount; ++i) {
        qint32 fromRow, fromCol, toRow, toCol;
        qint32 capType, capColor;
        stream >> fromRow >> fromCol >> toRow >> toCol;
        stream >> capType >> capColor;
        Move m;
        m.from.row = fromRow;
        m.from.col = fromCol;
        m.to.row = toRow;
        m.to.col = toCol;
        if (!controller_->makeMove(m)) {
            // Reconnect signal before returning
            connect(controller_, &GameController::moveMade, this, &MainWindow::onMoveMade);
            QMessageBox::warning(this, tr("错误"), tr("加载失败：第 %1 步走法非法").arg(i + 1));
            return;
        }
    }

    // Reconnect and do a single full rebuild of the move list
    connect(controller_, &GameController::moveMade, this, &MainWindow::onMoveMade);
    updateMoveList();
}
