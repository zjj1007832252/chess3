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

// Save-file format identifier and version
namespace {
    constexpr quint32 kSaveMagic = 0x4F434845;  // 'OCHE'
    constexpr quint32 kSaveVersion = 1;
}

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
    QAction *toggleMaxAction = viewMenu->addAction(tr("切换全屏"));
    toggleMaxAction->setShortcut(QKeySequence::FullScreen);
    connect(toggleMaxAction, &QAction::triggered, this, [this]() {
        if (isFullScreen()) showNormal();
        else showFullScreen();
    });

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

    // Write magic number and version for forward/backward compatibility
    stream << kSaveMagic << kSaveVersion;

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

    // Verify magic number and version
    quint32 magic, version;
    stream >> magic >> version;
    if (magic != kSaveMagic) {
        QMessageBox::warning(this, tr("错误"), tr("文件格式不正确"));
        return;
    }
    if (version != kSaveVersion) {
        QMessageBox::warning(this, tr("错误"), tr("不支持的文件版本: %1").arg(version));
        return;
    }

    // Read and validate header fields
    qint32 modeRaw, turnRaw;
    bool gameOver;
    stream >> modeRaw >> turnRaw >> gameOver;

    if (modeRaw < 0 || modeRaw > 1) {
        QMessageBox::warning(this, tr("错误"), tr("存档数据损坏：无效的游戏模式"));
        return;
    }
    if (turnRaw < 1 || turnRaw > 2) {
        QMessageBox::warning(this, tr("错误"), tr("存档数据损坏：无效的回合方"));
        return;
    }

    qint32 moveCount;
    stream >> moveCount;
    if (moveCount < 0 || moveCount > 10000) {
        QMessageBox::warning(this, tr("错误"), tr("存档数据损坏：走棋步数异常"));
        return;
    }

    GameMode mode = static_cast<GameMode>(modeRaw);

    // Save current state so we can roll back on failure
    GameMode savedMode = controller_->getMode();
    auto savedHistory = controller_->getMoveHistory();

    controller_->newGame(mode);
    moveListWidget_->clear();

    // Block moveMade signal to avoid per-move list rebuild (O(n²) → O(1))
    disconnect(controller_, &GameController::moveMade, this, &MainWindow::onMoveMade);

    for (qint32 i = 0; i < moveCount; ++i) {
        qint32 fromRow, fromCol, toRow, toCol;
        qint32 capType, capColor;
        stream >> fromRow >> fromCol >> toRow >> toCol;
        stream >> capType >> capColor;

        // Validate coordinate ranges before attempting the move
        if (fromRow < 0 || fromRow >= Board::ROWS || fromCol < 0 || fromCol >= Board::COLS ||
            toRow < 0 || toRow >= Board::ROWS || toCol < 0 || toCol >= Board::COLS) {
            connect(controller_, &GameController::moveMade, this, &MainWindow::onMoveMade);
            QMessageBox::warning(this, tr("错误"), tr("加载失败：第 %1 步坐标越界").arg(i + 1));
            // Roll back to previous state
            controller_->newGame(savedMode);
            for (const auto &rec : savedHistory) {
                controller_->makeMove(rec.move);
            }
            updateMoveList();
            return;
        }

        Move m;
        m.from.row = fromRow;
        m.from.col = fromCol;
        m.to.row = toRow;
        m.to.col = toCol;
        if (!controller_->makeMove(m)) {
            // Reconnect signal before returning
            connect(controller_, &GameController::moveMade, this, &MainWindow::onMoveMade);
            QMessageBox::warning(this, tr("错误"), tr("加载失败：第 %1 步走法非法").arg(i + 1));
            // Roll back to previous state
            controller_->newGame(savedMode);
            for (const auto &rec : savedHistory) {
                controller_->makeMove(rec.move);
            }
            updateMoveList();
            return;
        }
    }

    // Reconnect and do a single full rebuild of the move list
    connect(controller_, &GameController::moveMade, this, &MainWindow::onMoveMade);
    updateMoveList();
}
