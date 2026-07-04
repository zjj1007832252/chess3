#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QLabel>
#include <QListWidget>
#include "../model/board.h"
#include "../model/rules.h"

class BoardWidget;
class GameController;

class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    explicit MainWindow(QWidget *parent = nullptr);

private slots:
    void newGameTwoPlayer();
    void newGameVsAI();
    void undoMove();
    void updateStatus(Color color);
    void onGameOver(Color winner);
    void onMoveMade(Move move);
    void saveGame();
    void loadGame();

private:
    void setupUI();
    void setupMenuBar();
    void updateMoveList();

    BoardWidget *boardWidget_;
    GameController *controller_;
    QListWidget *moveListWidget_;
    QLabel *statusLabel_;
    QLabel *turnLabel_;
};

#endif // MAINWINDOW_H
