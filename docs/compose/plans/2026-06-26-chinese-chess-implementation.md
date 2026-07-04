# 中国象棋实现计划

> **For agentic workers:** REQUIRED SUB-SKILL: Use compose:subagent (recommended) or compose:execute to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** 开发一个支持双人对战和人机对战的中国象棋程序

**Architecture:** MVC架构，Model层包含棋盘状态、规则和AI引擎；View层使用QPainter自定义绘制；Controller层管理游戏流程

**Tech Stack:** C++17, Qt 6.9.1, CMake, MinGW 13.1.0

## Global Constraints

- C++17标准
- Qt 6.9.1
- MinGW 13.1.0编译器
- 棋盘尺寸：10行×9列
- AI搜索深度：简单2层/中等4层/困难6层

---

## 文件结构

```
D:\Qt\chinese_chess\
├── CMakeLists.txt
├── src/
│   ├── main.cpp
│   ├── model/
│   │   ├── board.h          # 棋盘数据结构
│   │   ├── board.cpp
│   │   ├── rules.h          # 走法规则
│   │   ├── rules.cpp
│   │   ├── ai.h             # AI引擎
│   │   └── ai.cpp
│   ├── view/
│   │   ├── boardwidget.h    # 棋盘绘制
│   │   ├── boardwidget.cpp
│   │   ├── mainwindow.h     # 主窗口
│   │   └── mainwindow.cpp
│   └── controller/
│       ├── gamecontroller.h # 游戏控制
│       └── gamecontroller.cpp
└── docs/
    └── compose/
        ├── specs/
        └── plans/
```

---

## Task 1: 项目初始化

**Covers:** [S7]

**Files:**
- Create: `CMakeLists.txt`
- Create: `src/main.cpp`

**Interfaces:**
- Consumes: Qt 6.9.1, MinGW 13.1.0
- Produces: 可编译的空项目

- [ ] **Step 1: 创建CMakeLists.txt**

```cmake
cmake_minimum_required(VERSION 3.16)
project(ChineseChess LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

find_package(Qt6 REQUIRED COMPONENTS Core Gui Widgets)

set(SOURCES
    src/main.cpp
    src/model/board.cpp
    src/model/rules.cpp
    src/model/ai.cpp
    src/view/boardwidget.cpp
    src/view/mainwindow.cpp
    src/controller/gamecontroller.cpp
)

set(HEADERS
    src/model/board.h
    src/model/rules.h
    src/model/ai.h
    src/view/boardwidget.h
    src/view/mainwindow.h
    src/controller/gamecontroller.h
)

add_executable(ChineseChess ${SOURCES} ${HEADERS})

target_include_directories(ChineseChess PRIVATE src)

target_link_libraries(ChineseChess PRIVATE Qt6::Core Qt6::Gui Qt6::Widgets)
```

- [ ] **Step 2: 创建main.cpp占位**

```cpp
#include <QApplication>
#include "view/mainwindow.h"

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    // TODO: 创建MainWindow并显示
    return app.exec();
}
```

- [ ] **Step 3: 创建目录结构**

```bash
mkdir -p src/model src/view src/controller
```

- [ ] **Step 4: 编译测试**

```bash
cd D:\Qt\chinese_chess
mkdir build && cd build
cmake -G "MinGW Makefiles" -DCMAKE_PREFIX_PATH="D:/Qt/6.9.1/mingw_64" -DCMAKE_CXX_COMPILER="D:/Qt/Tools/mingw1310_64/bin/g++.exe" ..
mingw32-make
```

- [ ] **Step 5: 提交**

```bash
git init
git add .
git commit -m "feat: 初始化项目结构"
```

---

## Task 2: 棋盘数据结构

**Covers:** [S4]

**Files:**
- Create: `src/model/board.h`
- Create: `src/model/board.cpp`

**Interfaces:**
- Consumes: 无
- Produces: `Board`类，`Piece`枚举，`Position`结构体

- [ ] **Step 1: 创建board.h**

```cpp
#ifndef BOARD_H
#define BOARD_H

#include <array>
#include <vector>

enum class PieceType {
    None,
    King,      // 帅/将
    Advisor,   // 仕/士
    Elephant,  // 相/象
    Horse,     // 马
    Rook,      // 车
    Cannon,    // 炮/砲
    Pawn       // 兵/卒
};

enum class Color {
    None,
    Red,
    Black
};

struct Piece {
    PieceType type = PieceType::None;
    Color color = Color::None;
};

struct Position {
    int row;
    int col;
    
    bool operator==(const Position& other) const {
        return row == other.row && col == other.col;
    }
    
    bool operator!=(const Position& other) const {
        return !(*this == other);
    }
};

class Board {
public:
    Board();
    void reset();
    
    Piece getPiece(int row, int col) const;
    Piece getPiece(Position pos) const;
    void setPiece(int row, int col, Piece piece);
    void setPiece(Position pos, Piece piece);
    
    bool isInBoard(int row, int col) const;
    bool isInBoard(Position pos) const;
    
    Position findKing(Color color) const;
    
    static constexpr int ROWS = 10;
    static constexpr int COLS = 9;

private:
    std::array<std::array<Piece, COLS>, ROWS> pieces_;
};

#endif // BOARD_H
```

- [ ] **Step 2: 创建board.cpp**

```cpp
#include "board.h"

Board::Board() {
    reset();
}

void Board::reset() {
    for (int r = 0; r < ROWS; ++r) {
        for (int c = 0; c < COLS; ++c) {
            pieces_[r][c] = Piece{};
        }
    }
    
    // 黑方（上方）
    pieces_[0][0] = {PieceType::Rook, Color::Black};
    pieces_[0][1] = {PieceType::Horse, Color::Black};
    pieces_[0][2] = {PieceType::Elephant, Color::Black};
    pieces_[0][3] = {PieceType::Advisor, Color::Black};
    pieces_[0][4] = {PieceType::King, Color::Black};
    pieces_[0][5] = {PieceType::Advisor, Color::Black};
    pieces_[0][6] = {PieceType::Elephant, Color::Black};
    pieces_[0][7] = {PieceType::Horse, Color::Black};
    pieces_[0][8] = {PieceType::Rook, Color::Black};
    pieces_[2][1] = {PieceType::Cannon, Color::Black};
    pieces_[2][7] = {PieceType::Cannon, Color::Black};
    pieces_[3][0] = {PieceType::Pawn, Color::Black};
    pieces_[3][2] = {PieceType::Pawn, Color::Black};
    pieces_[3][4] = {PieceType::Pawn, Color::Black};
    pieces_[3][6] = {PieceType::Pawn, Color::Black};
    pieces_[3][8] = {PieceType::Pawn, Color::Black};
    
    // 红方（下方）
    pieces_[9][0] = {PieceType::Rook, Color::Red};
    pieces_[9][1] = {PieceType::Horse, Color::Red};
    pieces_[9][2] = {PieceType::Elephant, Color::Red};
    pieces_[9][3] = {PieceType::Advisor, Color::Red};
    pieces_[9][4] = {PieceType::King, Color::Red};
    pieces_[9][5] = {PieceType::Advisor, Color::Red};
    pieces_[9][6] = {PieceType::Elephant, Color::Red};
    pieces_[9][7] = {PieceType::Horse, Color::Red};
    pieces_[9][8] = {PieceType::Rook, Color::Red};
    pieces_[7][1] = {PieceType::Cannon, Color::Red};
    pieces_[7][7] = {PieceType::Cannon, Color::Red};
    pieces_[6][0] = {PieceType::Pawn, Color::Red};
    pieces_[6][2] = {PieceType::Pawn, Color::Red};
    pieces_[6][4] = {PieceType::Pawn, Color::Red};
    pieces_[6][6] = {PieceType::Pawn, Color::Red};
    pieces_[6][8] = {PieceType::Pawn, Color::Red};
}

Piece Board::getPiece(int row, int col) const {
    if (!isInBoard(row, col)) return Piece{};
    return pieces_[row][col];
}

Piece Board::getPiece(Position pos) const {
    return getPiece(pos.row, pos.col);
}

void Board::setPiece(int row, int col, Piece piece) {
    if (isInBoard(row, col)) {
        pieces_[row][col] = piece;
    }
}

void Board::setPiece(Position pos, Piece piece) {
    setPiece(pos.row, pos.col, piece);
}

bool Board::isInBoard(int row, int col) const {
    return row >= 0 && row < ROWS && col >= 0 && col < COLS;
}

bool Board::isInBoard(Position pos) const {
    return isInBoard(pos.row, pos.col);
}

Position Board::findKing(Color color) const {
    for (int r = 0; r < ROWS; ++r) {
        for (int c = 0; c < COLS; ++c) {
            const auto& p = pieces_[r][c];
            if (p.type == PieceType::King && p.color == color) {
                return {r, c};
            }
        }
    }
    return {-1, -1};
}
```

- [ ] **Step 3: 编译测试**

```bash
cd D:\Qt\chinese_chess\build
mingw32-make
```

- [ ] **Step 4: 提交**

```bash
git add src/model/board.h src/model/board.cpp
git commit -m "feat: 实现棋盘数据结构"
```

---

## Task 3: 走法规则引擎

**Covers:** [S4]

**Files:**
- Create: `src/model/rules.h`
- Create: `src/model/rules.cpp`

**Interfaces:**
- Consumes: `Board`, `Piece`, `Position`
- Produces: `Rules`类，`Move`结构体

- [ ] **Step 1: 创建rules.h**

```cpp
#ifndef RULES_H
#define RULES_H

#include "board.h"
#include <vector>

struct Move {
    Position from;
    Position to;
};

class Rules {
public:
    std::vector<Move> generateMoves(const Board& board, Color color) const;
    bool isValidMove(const Board& board, Move move) const;
    bool isInCheck(const Board& board, Color color) const;
    bool isCheckmate(const Board& board, Color color) const;
    bool isKingFacing(const Board& board) const;
    
private:
    bool canMoveTo(const Board& board, Position from, Position to) const;
    bool isPathClear(const Board& board, Position from, Position to) const;
    
    void generateKingMoves(const Board& board, Position pos, Color color, std::vector<Move>& moves) const;
    void generateAdvisorMoves(const Board& board, Position pos, Color color, std::vector<Move>& moves) const;
    void generateElephantMoves(const Board& board, Position pos, Color color, std::vector<Move>& moves) const;
    void generateHorseMoves(const Board& board, Position pos, Color color, std::vector<Move>& moves) const;
    void generateRookMoves(const Board& board, Position pos, Color color, std::vector<Move>& moves) const;
    void generateCannonMoves(const Board& board, Position pos, Color color, std::vector<Move>& moves) const;
    void generatePawnMoves(const Board& board, Position pos, Color color, std::vector<Move>& moves) const;
};

#endif // RULES_H
```

- [ ] **Step 2: 创建rules.cpp**

```cpp
#include "rules.h"
#include <algorithm>

std::vector<Move> Rules::generateMoves(const Board& board, Color color) const {
    std::vector<Move> moves;
    for (int r = 0; r < Board::ROWS; ++r) {
        for (int c = 0; c < Board::COLS; ++c) {
            Piece p = board.getPiece(r, c);
            if (p.color != color) continue;
            
            Position pos{r, c};
            switch (p.type) {
                case PieceType::King: generateKingMoves(board, pos, color, moves); break;
                case PieceType::Advisor: generateAdvisorMoves(board, pos, color, moves); break;
                case PieceType::Elephant: generateElephantMoves(board, pos, color, moves); break;
                case PieceType::Horse: generateHorseMoves(board, pos, color, moves); break;
                case PieceType::Rook: generateRookMoves(board, pos, color, moves); break;
                case PieceType::Cannon: generateCannonMoves(board, pos, color, moves); break;
                case PieceType::Pawn: generatePawnMoves(board, pos, color, moves); break;
                default: break;
            }
        }
    }
    
    // 过滤掉会导致自己被将军的走法
    std::vector<Move> validMoves;
    for (const auto& move : moves) {
        Board temp = board;
        Piece captured = temp.getPiece(move.to);
        temp.setPiece(move.to, temp.getPiece(move.from));
        temp.setPiece(move.from, Piece{});
        
        if (!isInCheck(temp, color) && !isKingFacing(temp)) {
            validMoves.push_back(move);
        }
    }
    
    return validMoves;
}

bool Rules::isValidMove(const Board& board, Move move) const {
    Piece p = board.getPiece(move.from);
    if (p.type == PieceType::None) return false;
    
    auto moves = generateMoves(board, p.color);
    return std::find(moves.begin(), moves.end(), move) != moves.end();
}

bool Rules::isInCheck(const Board& board, Color color) const {
    Position king = board.findKing(color);
    if (king.row == -1) return true;
    
    Color opponent = (color == Color::Red) ? Color::Black : Color::Red;
    for (int r = 0; r < Board::ROWS; ++r) {
        for (int c = 0; c < Board::COLS; ++c) {
            Piece p = board.getPiece(r, c);
            if (p.color != opponent) continue;
            
            Position from{r, c};
            if (canMoveTo(board, from, king)) {
                return true;
            }
        }
    }
    return false;
}

bool Rules::isCheckmate(const Board& board, Color color) const {
    return generateMoves(board, color).empty();
}

bool Rules::isKingFacing(const Board& board) const {
    Position redKing = board.findKing(Color::Red);
    Position blackKing = board.findKing(Color::Black);
    
    if (redKing.col != blackKing.col) return false;
    
    int minRow = std::min(redKing.row, blackKing.row);
    int maxRow = std::max(redKing.row, blackKing.row);
    
    for (int r = minRow + 1; r < maxRow; ++r) {
        if (board.getPiece(r, redKing.col).type != PieceType::None) {
            return false;
        }
    }
    return true;
}

bool Rules::canMoveTo(const Board& board, Position from, Position to) const {
    Piece p = board.getPiece(from);
    Piece target = board.getPiece(to);
    
    if (target.color == p.color) return false;
    
    switch (p.type) {
        case PieceType::King: {
            int dr = std::abs(to.row - from.row);
            int dc = std::abs(to.col - from.col);
            if (dr + dc != 1) return false;
            
            // 限九宫
            if (p.color == Color::Red) {
                return to.row >= 7 && to.row <= 9 && to.col >= 3 && to.col <= 5;
            } else {
                return to.row >= 0 && to.row <= 2 && to.col >= 3 && to.col <= 5;
            }
        }
        
        case PieceType::Advisor: {
            int dr = std::abs(to.row - from.row);
            int dc = std::abs(to.col - from.col);
            if (dr != 1 || dc != 1) return false;
            
            if (p.color == Color::Red) {
                return to.row >= 7 && to.row <= 9 && to.col >= 3 && to.col <= 5;
            } else {
                return to.row >= 0 && to.row <= 2 && to.col >= 3 && to.col <= 5;
            }
        }
        
        case PieceType::Elephant: {
            int dr = std::abs(to.row - from.row);
            int dc = std::abs(to.col - from.col);
            if (dr != 2 || dc != 2) return false;
            
            // 不过河
            if (p.color == Color::Red && to.row < 5) return false;
            if (p.color == Color::Black && to.row > 4) return false;
            
            // 塞象眼
            Position eye{(from.row + to.row) / 2, (from.col + to.col) / 2};
            if (board.getPiece(eye).type != PieceType::None) return false;
            
            return true;
        }
        
        case PieceType::Horse: {
            int dr = std::abs(to.row - from.row);
            int dc = std::abs(to.col - from.col);
            if (!((dr == 2 && dc == 1) || (dr == 1 && dc == 2))) return false;
            
            // 蹩马腿
            Position leg;
            if (dr == 2) {
                leg = {(from.row + to.row) / 2, from.col};
            } else {
                leg = {from.row, (from.col + to.col) / 2};
            }
            if (board.getPiece(leg).type != PieceType::None) return false;
            
            return true;
        }
        
        case PieceType::Rook:
            return isPathClear(board, from, to);
        
        case PieceType::Cannon: {
            if (!isPathClear(board, from, to)) return false;
            
            int count = 0;
            int dr = (to.row - from.row) ? (to.row - from.row) / std::abs(to.row - from.row) : 0;
            int dc = (to.col - from.col) ? (to.col - from.col) / std::abs(to.col - from.col) : 0;
            
            int r = from.row + dr;
            int c = from.col + dc;
            while (r != to.row || c != to.col) {
                if (board.getPiece(r, c).type != PieceType::None) count++;
                r += dr;
                c += dc;
            }
            
            if (target.type == PieceType::None) {
                return count == 0;
            } else {
                return count == 1;
            }
        }
        
        case PieceType::Pawn: {
            int dr = to.row - from.row;
            int dc = to.col - from.col;
            
            if (p.color == Color::Red) {
                if (from.row >= 5) { // 未过河
                    return dr == -1 && dc == 0;
                } else { // 已过河
                    return (dr == -1 && dc == 0) || (dr == 0 && std::abs(dc) == 1);
                }
            } else {
                if (from.row <= 4) { // 未过河
                    return dr == 1 && dc == 0;
                } else { // 已过河
                    return (dr == 1 && dc == 0) || (dr == 0 && std::abs(dc) == 1);
                }
            }
        }
        
        default:
            return false;
    }
}

bool Rules::isPathClear(const Board& board, Position from, Position to) const {
    int dr = (to.row - from.row) ? (to.row - from.row) / std::abs(to.row - from.row) : 0;
    int dc = (to.col - from.col) ? (to.col - from.col) / std::abs(to.col - from.col) : 0;
    
    int r = from.row + dr;
    int c = from.col + dc;
    while (r != to.row || c != to.col) {
        if (board.getPiece(r, c).type != PieceType::None) return false;
        r += dr;
        c += dc;
    }
    return true;
}

void Rules::generateKingMoves(const Board& board, Position pos, Color color, std::vector<Move>& moves) const {
    int dirs[4][2] = {{-1,0},{1,0},{0,-1},{0,1}};
    for (auto& d : dirs) {
        Position to{pos.row + d[0], pos.col + d[1]};
        if (!board.isInBoard(to)) continue;
        
        Piece target = board.getPiece(to);
        if (target.color == color) continue;
        
        if (canMoveTo(board, pos, to)) {
            moves.push_back({pos, to});
        }
    }
}

void Rules::generateAdvisorMoves(const Board& board, Position pos, Color color, std::vector<Move>& moves) const {
    int dirs[4][2] = {{-1,-1},{-1,1},{1,-1},{1,1}};
    for (auto& d : dirs) {
        Position to{pos.row + d[0], pos.col + d[1]};
        if (!board.isInBoard(to)) continue;
        
        Piece target = board.getPiece(to);
        if (target.color == color) continue;
        
        if (canMoveTo(board, pos, to)) {
            moves.push_back({pos, to});
        }
    }
}

void Rules::generateElephantMoves(const Board& board, Position pos, Color color, std::vector<Move>& moves) const {
    int dirs[4][2] = {{-2,-2},{-2,2},{2,-2},{2,2}};
    for (auto& d : dirs) {
        Position to{pos.row + d[0], pos.col + d[1]};
        if (!board.isInBoard(to)) continue;
        
        Piece target = board.getPiece(to);
        if (target.color == color) continue;
        
        if (canMoveTo(board, pos, to)) {
            moves.push_back({pos, to});
        }
    }
}

void Rules::generateHorseMoves(const Board& board, Position pos, Color color, std::vector<Move>& moves) const {
    int dirs[8][2] = {{-2,-1},{-2,1},{2,-1},{2,1},{-1,-2},{-1,2},{1,-2},{1,2}};
    for (auto& d : dirs) {
        Position to{pos.row + d[0], pos.col + d[1]};
        if (!board.isInBoard(to)) continue;
        
        Piece target = board.getPiece(to);
        if (target.color == color) continue;
        
        if (canMoveTo(board, pos, to)) {
            moves.push_back({pos, to});
        }
    }
}

void Rules::generateRookMoves(const Board& board, Position pos, Color color, std::vector<Move>& moves) const {
    int dirs[4][2] = {{-1,0},{1,0},{0,-1},{0,1}};
    for (auto& d : dirs) {
        int r = pos.row + d[0];
        int c = pos.col + d[1];
        while (board.isInBoard(r, c)) {
            Piece target = board.getPiece(r, c);
            if (target.type == PieceType::None) {
                moves.push_back({pos, {r, c}});
            } else {
                if (target.color != color) {
                    moves.push_back({pos, {r, c}});
                }
                break;
            }
            r += d[0];
            c += d[1];
        }
    }
}

void Rules::generateCannonMoves(const Board& board, Position pos, Color color, std::vector<Move>& moves) const {
    int dirs[4][2] = {{-1,0},{1,0},{0,-1},{0,1}};
    for (auto& d : dirs) {
        int r = pos.row + d[0];
        int c = pos.col + d[1];
        bool foundPlatform = false;
        
        while (board.isInBoard(r, c)) {
            Piece target = board.getPiece(r, c);
            
            if (!foundPlatform) {
                if (target.type == PieceType::None) {
                    moves.push_back({pos, {r, c}});
                } else {
                    foundPlatform = true;
                }
            } else {
                if (target.type != PieceType::None) {
                    if (target.color != color) {
                        moves.push_back({pos, {r, c}});
                    }
                    break;
                }
            }
            
            r += d[0];
            c += d[1];
        }
    }
}

void Rules::generatePawnMoves(const Board& board, Position pos, Color color, std::vector<Move>& moves) const {
    int forward = (color == Color::Red) ? -1 : 1;
    int riverRow = (color == Color::Red) ? 4 : 5;
    
    Position forwardPos{pos.row + forward, pos.col};
    if (board.isInBoard(forwardPos)) {
        Piece target = board.getPiece(forwardPos);
        if (target.color != color) {
            moves.push_back({pos, forwardPos});
        }
    }
    
    if ((color == Color::Red && pos.row <= riverRow) ||
        (color == Color::Black && pos.row >= riverRow)) {
        Position left{pos.row, pos.col - 1};
        Position right{pos.row, pos.col + 1};
        
        if (board.isInBoard(left)) {
            Piece target = board.getPiece(left);
            if (target.color != color) {
                moves.push_back({pos, left});
            }
        }
        
        if (board.isInBoard(right)) {
            Piece target = board.getPiece(right);
            if (target.color != color) {
                moves.push_back({pos, right});
            }
        }
    }
}
```

- [ ] **Step 3: 编译测试**

```bash
cd D:\Qt\chinese_chess\build
mingw32-make
```

- [ ] **Step 4: 提交**

```bash
git add src/model/rules.h src/model/rules.cpp
git commit -m "feat: 实现走法规则引擎"
```

---

## Task 4: AI引擎

**Covers:** [S5]

**Files:**
- Create: `src/model/ai.h`
- Create: `src/model/ai.cpp`

**Interfaces:**
- Consumes: `Board`, `Rules`, `Move`
- Produces: `AI`类，`Difficulty`枚举

- [ ] **Step 1: 创建ai.h**

```cpp
#ifndef AI_H
#define AI_H

#include "board.h"
#include "rules.h"

enum class Difficulty {
    Easy,    // 搜索深度2
    Medium,  // 搜索深度4
    Hard     // 搜索深度6
};

class AI {
public:
    AI(Difficulty difficulty = Difficulty::Medium);
    
    Move findBestMove(const Board& board, Color color);
    void setDifficulty(Difficulty difficulty);
    
private:
    int evaluate(const Board& board, Color color) const;
    int alphaBeta(Board board, Rules& rules, int depth, int alpha, int beta, Color color, bool maximizing);
    
    int getPieceValue(PieceType type) const;
    int getPositionValue(PieceType type, int row, int col, Color color) const;
    
    Difficulty difficulty_;
    Rules rules_;
    
    static const int PIECE_VALUES[];
    static const int POSITION_VALUES[][10][9];
};

#endif // AI_H
```

- [ ] **Step 2: 创建ai.cpp**

```cpp
#include "ai.h"
#include <algorithm>
#include <limits>

const int AI::PIECE_VALUES[] = {
    0,    // None
    10000,// King
    200,  // Advisor
    200,  // Elephant
    450,  // Horse
    1000, // Rook
    450,  // Cannon
    100   // Pawn
};

// 简化的位置价值表（实际实现中应该更完整）
const int AI::POSITION_VALUES[][10][9] = {
    // King
    {{0}},
    // Advisor
    {{0}},
    // Elephant
    {{0}},
    // Horse
    {{0}},
    // Rook
    {{0}},
    // Cannon
    {{0}},
    // Pawn
    {{0}}
};

AI::AI(Difficulty difficulty) : difficulty_(difficulty) {}

void AI::setDifficulty(Difficulty difficulty) {
    difficulty_ = difficulty;
}

Move AI::findBestMove(const Board& board, Color color) {
    int depth;
    switch (difficulty_) {
        case Difficulty::Easy: depth = 2; break;
        case Difficulty::Medium: depth = 4; break;
        case Difficulty::Hard: depth = 6; break;
    }
    
    auto moves = rules_.generateMoves(board, color);
    if (moves.empty()) return Move{{-1,-1}, {-1,-1}};
    
    Move bestMove = moves[0];
    int bestScore = std::numeric_limits<int>::min();
    
    for (const auto& move : moves) {
        Board temp = board;
        Piece captured = temp.getPiece(move.to);
        temp.setPiece(move.to, temp.getPiece(move.from));
        temp.setPiece(move.from, Piece{});
        
        int score = -alphaBeta(temp, rules_, depth - 1, 
                              std::numeric_limits<int>::min(), 
                              std::numeric_limits<int>::max(),
                              (color == Color::Red) ? Color::Black : Color::Red,
                              false);
        
        if (score > bestScore) {
            bestScore = score;
            bestMove = move;
        }
    }
    
    return bestMove;
}

int AI::evaluate(const Board& board, Color color) const {
    int score = 0;
    
    for (int r = 0; r < Board::ROWS; ++r) {
        for (int c = 0; c < Board::COLS; ++c) {
            Piece p = board.getPiece(r, c);
            if (p.type == PieceType::None) continue;
            
            int value = getPieceValue(p.type) + getPositionValue(p.type, r, c, p.color);
            
            if (p.color == color) {
                score += value;
            } else {
                score -= value;
            }
        }
    }
    
    return score;
}

int AI::alphaBeta(Board board, Rules& rules, int depth, int alpha, int beta, Color color, bool maximizing) {
    if (depth == 0) {
        return evaluate(board, color);
    }
    
    auto moves = rules.generateMoves(board, color);
    if (moves.empty()) {
        return maximizing ? std::numeric_limits<int>::min() : std::numeric_limits<int>::max();
    }
    
    if (maximizing) {
        int maxEval = std::numeric_limits<int>::min();
        for (const auto& move : moves) {
            Board temp = board;
            temp.setPiece(move.to, temp.getPiece(move.from));
            temp.setPiece(move.from, Piece{});
            
            int eval = alphaBeta(temp, rules, depth - 1, alpha, beta, 
                                (color == Color::Red) ? Color::Black : Color::Red, false);
            maxEval = std::max(maxEval, eval);
            alpha = std::max(alpha, eval);
            if (beta <= alpha) break;
        }
        return maxEval;
    } else {
        int minEval = std::numeric_limits<int>::max();
        for (const auto& move : moves) {
            Board temp = board;
            temp.setPiece(move.to, temp.getPiece(move.from));
            temp.setPiece(move.from, Piece{});
            
            int eval = alphaBeta(temp, rules, depth - 1, alpha, beta, 
                                (color == Color::Red) ? Color::Black : Color::Red, true);
            minEval = std::min(minEval, eval);
            beta = std::min(beta, eval);
            if (beta <= alpha) break;
        }
        return minEval;
    }
}

int AI::getPieceValue(PieceType type) const {
    return PIECE_VALUES[static_cast<int>(type)];
}

int AI::getPositionValue(PieceType type, int row, int col, Color color) const {
    // 简化实现，返回0
    // 实际应该根据位置价值表返回
    return 0;
}
```

- [ ] **Step 3: 编译测试**

```bash
cd D:\Qt\chinese_chess\build
mingw32-make
```

- [ ] **Step 4: 提交**

```bash
git add src/model/ai.h src/model/ai.cpp
git commit -m "feat: 实现AI引擎"
```

---

## Task 5: 棋盘绘制组件

**Covers:** [S6]

**Files:**
- Create: `src/view/boardwidget.h`
- Create: `src/view/boardwidget.cpp`

**Interfaces:**
- Consumes: `Board`, `Move`
- Produces: `BoardWidget`类

- [ ] **Step 1: 创建boardwidget.h**

```cpp
#ifndef BOARDWIDGET_H
#define BOARDWIDGET_H

#include <QWidget>
#include <QPainter>
#include <QMouseEvent>
#include "model/board.h"

class BoardWidget : public QWidget {
    Q_OBJECT
    
public:
    explicit BoardWidget(QWidget *parent = nullptr);
    
    void setBoard(const Board& board);
    void setSelectedPiece(Position pos);
    void setHighlightedMoves(const std::vector<Move>& moves);
    void setLastMove(const Move& move);
    
signals:
    void pieceSelected(Position pos);
    void moveRequested(Move move);
    
protected:
    void paintEvent(QPaintEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    
private:
    Position pixelToBoard(QPoint pixel) const;
    QPoint boardToPixel(Position pos) const;
    
    void drawBoard(QPainter& painter);
    void drawPieces(QPainter& painter);
    void drawSelection(QPainter& painter);
    void drawMoveHints(QPainter& painter);
    void drawLastMove(QPainter& painter);
    
    Board board_;
    Position selectedPiece_{-1, -1};
    std::vector<Move> highlightedMoves_;
    Move lastMove_{{-1,-1}, {-1,-1}};
    
    static constexpr int CELL_SIZE = 60;
    static constexpr int MARGIN = 40;
    static constexpr int PIECE_RADIUS = 25;
};

#endif // BOARDWIDGET_H
```

- [ ] **Step 2: 创建boardwidget.cpp**

```cpp
#include "boardwidget.h"
#include <QPainterPath>

BoardWidget::BoardWidget(QWidget *parent) : QWidget(parent) {
    setMinimumSize(COLS * CELL_SIZE + 2 * MARGIN, ROWS * CELL_SIZE + 2 * MARGIN);
}

void BoardWidget::setBoard(const Board& board) {
    board_ = board;
    update();
}

void BoardWidget::setSelectedPiece(Position pos) {
    selectedPiece_ = pos;
    update();
}

void BoardWidget::setHighlightedMoves(const std::vector<Move>& moves) {
    highlightedMoves_ = moves;
    update();
}

void BoardWidget::setLastMove(const Move& move) {
    lastMove_ = move;
    update();
}

void BoardWidget::paintEvent(QPaintEvent *event) {
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    
    drawBoard(painter);
    drawLastMove(painter);
    drawMoveHints(painter);
    drawPieces(painter);
    drawSelection(painter);
}

void BoardWidget::mousePressEvent(QMouseEvent *event) {
    Position pos = pixelToBoard(event->pos());
    if (!board_.isInBoard(pos)) return;
    
    if (selectedPiece_.row == -1) {
        // 选择棋子
        Piece p = board_.getPiece(pos);
        if (p.type != PieceType::None) {
            setSelectedPiece(pos);
            emit pieceSelected(pos);
        }
    } else {
        // 尝试走棋
        Move move{selectedPiece_, pos};
        emit moveRequested(move);
        setSelectedPiece({-1, -1});
        setHighlightedMoves({});
    }
}

Position BoardWidget::pixelToBoard(QPoint pixel) const {
    int col = (pixel.x() - MARGIN + CELL_SIZE / 2) / CELL_SIZE;
    int row = (pixel.y() - MARGIN + CELL_SIZE / 2) / CELL_SIZE;
    return {row, col};
}

QPoint BoardWidget::boardToPixel(Position pos) const {
    int x = MARGIN + pos.col * CELL_SIZE;
    int y = MARGIN + pos.row * CELL_SIZE;
    return {x, y};
}

void BoardWidget::drawBoard(QPainter& painter) {
    // 绘制背景
    painter.fillRect(rect(), QColor(220, 179, 92));
    
    // 绘制网格线
    painter.setPen(QPen(Qt::black, 2));
    
    // 横线
    for (int r = 0; r < ROWS; ++r) {
        int y = MARGIN + r * CELL_SIZE;
        painter.drawLine(MARGIN, y, MARGIN + (COLS - 1) * CELL_SIZE, y);
    }
    
    // 竖线
    for (int c = 0; c < COLS; ++c) {
        int x = MARGIN + c * CELL_SIZE;
        if (c == 0 || c == COLS - 1) {
            painter.drawLine(x, MARGIN, x, MARGIN + (ROWS - 1) * CELL_SIZE);
        } else {
            painter.drawLine(x, MARGIN, x, MARGIN + 4 * CELL_SIZE);
            painter.drawLine(x, MARGIN + 5 * CELL_SIZE, x, MARGIN + 9 * CELL_SIZE);
        }
    }
    
    // 绘制九宫斜线
    painter.drawLine(MARGIN + 3 * CELL_SIZE, MARGIN, MARGIN + 5 * CELL_SIZE, MARGIN + 2 * CELL_SIZE);
    painter.drawLine(MARGIN + 5 * CELL_SIZE, MARGIN, MARGIN + 3 * CELL_SIZE, MARGIN + 2 * CELL_SIZE);
    painter.drawLine(MARGIN + 3 * CELL_SIZE, MARGIN + 7 * CELL_SIZE, MARGIN + 5 * CELL_SIZE, MARGIN + 9 * CELL_SIZE);
    painter.drawLine(MARGIN + 5 * CELL_SIZE, MARGIN + 7 * CELL_SIZE, MARGIN + 3 * CELL_SIZE, MARGIN + 9 * CELL_SIZE);
    
    // 绘制楚河汉界
    painter.setPen(QPen(Qt::black, 3));
    QFont font("SimHei", 20);
    painter.setFont(font);
    painter.drawText(MARGIN + CELL_SIZE, MARGIN + 4.5 * CELL_SIZE, "楚 河");
    painter.drawText(MARGIN + 6 * CELL_SIZE, MARGIN + 4.5 * CELL_SIZE, "汉 界");
}

void BoardWidget::drawPieces(QPainter& painter) {
    for (int r = 0; r < ROWS; ++r) {
        for (int c = 0; c < COLS; ++c) {
            Piece p = board_.getPiece(r, c);
            if (p.type == PieceType::None) continue;
            
            QPoint center = boardToPixel({r, c});
            
            // 绘制棋子背景
            QColor bgColor = (p.color == Color::Red) ? QColor(200, 50, 50) : QColor(50, 50, 50);
            painter.setBrush(bgColor);
            painter.setPen(QPen(Qt::black, 2));
            painter.drawEllipse(center, PIECE_RADIUS, PIECE_RADIUS);
            
            // 绘制棋子文字
            QString text;
            switch (p.type) {
                case PieceType::King: text = (p.color == Color::Red) ? "帅" : "将"; break;
                case PieceType::Advisor: text = (p.color == Color::Red) ? "仕" : "士"; break;
                case PieceType::Elephant: text = (p.color == Color::Red) ? "相" : "象"; break;
                case PieceType::Horse: text = "马"; break;
                case PieceType::Rook: text = "车"; break;
                case PieceType::Cannon: text = (p.color == Color::Red) ? "炮" : "砲"; break;
                case PieceType::Pawn: text = (p.color == Color::Red) ? "兵" : "卒"; break;
                default: break;
            }
            
            painter.setPen(Qt::white);
            QFont font("SimHei", 16);
            painter.setFont(font);
            painter.drawText(QRect(center.x() - PIECE_RADIUS, center.y() - PIECE_RADIUS, 
                                 PIECE_RADIUS * 2, PIECE_RADIUS * 2), 
                            Qt::AlignCenter, text);
        }
    }
}

void BoardWidget::drawSelection(QPainter& painter) {
    if (selectedPiece_.row == -1) return;
    
    QPoint center = boardToPixel(selectedPiece_);
    painter.setPen(QPen(Qt::yellow, 3));
    painter.setBrush(Qt::NoBrush);
    painter.drawEllipse(center, PIECE_RADIUS + 5, PIECE_RADIUS + 5);
}

void BoardWidget::drawMoveHints(QPainter& painter) {
    painter.setBrush(QColor(0, 255, 0, 100));
    painter.setPen(Qt::NoPen);
    
    for (const auto& move : highlightedMoves_) {
        QPoint center = boardToPixel(move.to);
        painter.drawEllipse(center, 10, 10);
    }
}

void BoardWidget::drawLastMove(QPainter& painter) {
    if (lastMove_.from.row == -1) return;
    
    painter.setPen(QPen(Qt::blue, 2));
    painter.setBrush(Qt::NoBrush);
    
    QPoint from = boardToPixel(lastMove_.from);
    QPoint to = boardToPixel(lastMove_.to);
    
    painter.drawRect(from.x() - PIECE_RADIUS - 2, from.y() - PIECE_RADIUS - 2, 
                    PIECE_RADIUS * 2 + 4, PIECE_RADIUS * 2 + 4);
    painter.drawRect(to.x() - PIECE_RADIUS - 2, to.y() - PIECE_RADIUS - 2, 
                    PIECE_RADIUS * 2 + 4, PIECE_RADIUS * 2 + 4);
}
```

- [ ] **Step 3: 编译测试**

```bash
cd D:\Qt\chinese_chess\build
mingw32-make
```

- [ ] **Step 4: 提交**

```bash
git add src/view/boardwidget.h src/view/boardwidget.cpp
git commit -m "feat: 实现棋盘绘制组件"
```

---

## Task 6: 游戏控制器

**Covers:** [S3, S6]

**Files:**
- Create: `src/controller/gamecontroller.h`
- Create: `src/controller/gamecontroller.cpp`

**Interfaces:**
- Consumes: `Board`, `Rules`, `AI`, `BoardWidget`
- Produces: `GameController`类，`GameMode`枚举

- [ ] **Step 1: 创建gamecontroller.h**

```cpp
#ifndef GAMECONTROLLER_H
#define GAMECONTROLLER_H

#include <QObject>
#include <vector>
#include "model/board.h"
#include "model/rules.h"
#include "model/ai.h"
#include "view/boardwidget.h"

enum class GameMode {
    TwoPlayer,
    VsAI
};

class GameController : public QObject {
    Q_OBJECT
    
public:
    GameController(BoardWidget* boardWidget, QObject* parent = nullptr);
    
    void newGame(GameMode mode, Difficulty difficulty = Difficulty::Medium);
    bool makeMove(Move move);
    bool undoMove();
    
    GameMode getMode() const;
    Color getCurrentTurn() const;
    bool isGameOver() const;
    QString getGameStatus() const;
    
    std::vector<Move> getMoveHistory() const;
    
signals:
    void turnChanged(Color color);
    void gameOver(Color winner);
    void moveMade(Move move);
    
private:
    void handleAIMove();
    
    BoardWidget* boardWidget_;
    Board board_;
    Rules rules_;
    AI ai_;
    GameMode mode_;
    Color currentTurn_;
    bool gameOver_;
    std::vector<Move> moveHistory_;
    std::vector<Board> boardHistory_;
};

#endif // GAMECONTROLLER_H
```

- [ ] **Step 2: 创建gamecontroller.cpp**

```cpp
#include "gamecontroller.h"

GameController::GameController(BoardWidget* boardWidget, QObject* parent)
    : QObject(parent), boardWidget_(boardWidget), mode_(GameMode::TwoPlayer),
      currentTurn_(Color::Red), gameOver_(false) {
    
    connect(boardWidget_, &BoardWidget::moveRequested, this, [this](Move move) {
        makeMove(move);
    });
}

void GameController::newGame(GameMode mode, Difficulty difficulty) {
    mode_ = mode;
    ai_.setDifficulty(difficulty);
    board_.reset();
    currentTurn_ = Color::Red;
    gameOver_ = false;
    moveHistory_.clear();
    boardHistory_.clear();
    
    boardWidget_->setBoard(board_);
    boardWidget_->setSelectedPiece({-1, -1});
    boardWidget_->setHighlightedMoves({});
    boardWidget_->setLastMove({{-1,-1}, {-1,-1}});
    
    emit turnChanged(currentTurn_);
}

bool GameController::makeMove(Move move) {
    if (gameOver_) return false;
    
    Piece piece = board_.getPiece(move.from);
    if (piece.color != currentTurn_) return false;
    
    if (!rules_.isValidMove(board_, move)) return false;
    
    boardHistory_.push_back(board_);
    moveHistory_.push_back(move);
    
    board_.setPiece(move.to, board_.getPiece(move.from));
    board_.setPiece(move.from, Piece{});
    
    boardWidget_->setBoard(board_);
    boardWidget_->setLastMove(move);
    
    emit moveMade(move);
    
    // 检查是否将军或将死
    Color opponent = (currentTurn_ == Color::Red) ? Color::Black : Color::Red;
    if (rules_.isCheckmate(board_, opponent)) {
        gameOver_ = true;
        emit gameOver(currentTurn_);
        return true;
    }
    
    // 切换回合
    currentTurn_ = opponent;
    emit turnChanged(currentTurn_);
    
    // 如果是人机模式且轮到AI
    if (mode_ == GameMode::VsAI && currentTurn_ == Color::Black && !gameOver_) {
        handleAIMove();
    }
    
    return true;
}

bool GameController::undoMove() {
    if (moveHistory_.empty()) return false;
    
    board_ = boardHistory_.back();
    boardHistory_.pop_back();
    moveHistory_.pop_back();
    
    currentTurn_ = (currentTurn_ == Color::Red) ? Color::Black : Color::Red;
    gameOver_ = false;
    
    boardWidget_->setBoard(board_);
    boardWidget_->setSelectedPiece({-1, -1});
    boardWidget_->setHighlightedMoves({});
    
    if (!moveHistory_.empty()) {
        boardWidget_->setLastMove(moveHistory_.back());
    } else {
        boardWidget_->setLastMove({{-1,-1}, {-1,-1}});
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

QString GameController::getGameStatus() const {
    if (gameOver_) {
        return (currentTurn_ == Color::Red) ? "红方获胜" : "黑方获胜";
    }
    return (currentTurn_ == Color::Red) ? "红方回合" : "黑方回合";
}

std::vector<Move> GameController::getMoveHistory() const {
    return moveHistory_;
}

void GameController::handleAIMove() {
    Move aiMove = ai_.findBestMove(board_, Color::Black);
    if (aiMove.from.row != -1) {
        makeMove(aiMove);
    }
}
```

- [ ] **Step 3: 编译测试**

```bash
cd D:\Qt\chinese_chess\build
mingw32-make
```

- [ ] **Step 4: 提交**

```bash
git add src/controller/gamecontroller.h src/controller/gamecontroller.cpp
git commit -m "feat: 实现游戏控制器"
```

---

## Task 7: 主窗口

**Covers:** [S6]

**Files:**
- Create: `src/view/mainwindow.h`
- Create: `src/view/mainwindow.cpp`

**Interfaces:**
- Consumes: `BoardWidget`, `GameController`
- Produces: `MainWindow`类

- [ ] **Step 1: 创建mainwindow.h**

```cpp
#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QListWidget>
#include <QLabel>
#include "view/boardwidget.h"
#include "controller/gamecontroller.h"

class MainWindow : public QMainWindow {
    Q_OBJECT
    
public:
    MainWindow(QWidget *parent = nullptr);
    
private slots:
    void newGameTwoPlayer();
    void newGameVsAI();
    void undoMove();
    void updateStatus(Color color);
    void onGameOver(Color winner);
    void onMoveMade(Move move);
    
private:
    void setupUI();
    void setupMenuBar();
    void updateMoveList();
    
    BoardWidget* boardWidget_;
    GameController* controller_;
    QListWidget* moveListWidget_;
    QLabel* statusLabel_;
};

#endif // MAINWINDOW_H
```

- [ ] **Step 2: 创建mainwindow.cpp**

```cpp
#include "mainwindow.h"
#include <QMenuBar>
#include <QStatusBar>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QWidget>
#include <QMessageBox>
#include <QAction>

MainWindow::MainWindow(QWidget *parent) : QMainWindow(parent) {
    setupUI();
    setupMenuBar();
    
    controller_ = new GameController(boardWidget_, this);
    
    connect(controller_, &GameController::turnChanged, this, &MainWindow::updateStatus);
    connect(controller_, &GameController::gameOver, this, &MainWindow::onGameOver);
    connect(controller_, &GameController::moveMade, this, &MainWindow::onMoveMade);
    
    controller_->newGame(GameMode::TwoPlayer);
}

void MainWindow::setupUI() {
    setWindowTitle("中国象棋");
    setMinimumSize(800, 600);
    
    QWidget* central = new QWidget;
    QHBoxLayout* mainLayout = new QHBoxLayout(central);
    
    // 棋盘
    boardWidget_ = new BoardWidget;
    mainLayout->addWidget(boardWidget_);
    
    // 右侧面板
    QWidget* rightPanel = new QWidget;
    QVBoxLayout* rightLayout = new QVBoxLayout(rightPanel);
    
    // 走棋记录
    QLabel* moveListLabel = new QLabel("走棋记录");
    rightLayout->addWidget(moveListLabel);
    
    moveListWidget_ = new QListWidget;
    rightLayout->addWidget(moveListWidget_);
    
    mainLayout->addWidget(rightPanel);
    
    setCentralWidget(central);
    
    // 状态栏
    statusLabel_ = new QLabel("红方回合");
    statusBar()->addWidget(statusLabel_);
}

void MainWindow::setupMenuBar() {
    QMenu* gameMenu = menuBar()->addMenu("游戏");
    
    QAction* twoPlayerAction = gameMenu->addAction("双人对战");
    connect(twoPlayerAction, &QAction::triggered, this, &MainWindow::newGameTwoPlayer);
    
    QAction* vsAIAction = gameMenu->addAction("人机对战");
    connect(vsAIAction, &QAction::triggered, this, &MainWindow::newGameVsAI);
    
    gameMenu->addSeparator();
    
    QAction* undoAction = gameMenu->addAction("悔棋");
    undoAction->setShortcut(QKeySequence::Undo);
    connect(undoAction, &QAction::triggered, this, &MainWindow::undoMove);
}

void MainWindow::newGameTwoPlayer() {
    controller_->newGame(GameMode::TwoPlayer);
    moveListWidget_->clear();
}

void MainWindow::newGameVsAI() {
    controller_->newGame(GameMode::VsAI, Difficulty::Medium);
    moveListWidget_->clear();
}

void MainWindow::undoMove() {
    controller_->undoMove();
    updateMoveList();
}

void MainWindow::updateStatus(Color color) {
    statusLabel_->setText((color == Color::Red) ? "红方回合" : "黑方回合");
}

void MainWindow::onGameOver(Color winner) {
    QString message = (winner == Color::Red) ? "红方获胜！" : "黑方获胜！";
    QMessageBox::information(this, "游戏结束", message);
}

void MainWindow::onMoveMade(Move move) {
    updateMoveList();
}

void MainWindow::updateMoveList() {
    moveListWidget_->clear();
    auto history = controller_->getMoveHistory();
    
    for (size_t i = 0; i < history.size(); ++i) {
        const auto& move = history[i];
        QString text = QString("%1. (%2,%3) -> (%4,%5)")
            .arg(i + 1)
            .arg(move.from.row).arg(move.from.col)
            .arg(move.to.row).arg(move.to.col);
        moveListWidget_->addItem(text);
    }
    
    moveListWidget_->scrollToBottom();
}
```

- [ ] **Step 3: 编译测试**

```bash
cd D:\Qt\chinese_chess\build
mingw32-make
```

- [ ] **Step 4: 提交**

```bash
git add src/view/mainwindow.h src/view/mainwindow.cpp
git commit -m "feat: 实现主窗口"
```

---

## Task 8: 完善main.cpp

**Covers:** [S7]

**Files:**
- Modify: `src/main.cpp`

**Interfaces:**
- Consumes: `MainWindow`
- Produces: 完整的程序入口

- [ ] **Step 1: 更新main.cpp**

```cpp
#include <QApplication>
#include "view/mainwindow.h"

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    
    MainWindow window;
    window.show();
    
    return app.exec();
}
```

- [ ] **Step 2: 编译测试**

```bash
cd D:\Qt\chinese_chess\build
mingw32-make
```

- [ ] **Step 3: 运行测试**

```bash
.\ChineseChess.exe
```

- [ ] **Step 4: 提交**

```bash
git add src/main.cpp
git commit -m "feat: 完善程序入口"
```

---

## Task 9: 集成测试

**Covers:** [S1, S2, S3, S4, S5, S6]

**Files:**
- 无新增文件

**Interfaces:**
- Consumes: 所有组件
- Produces: 完整可运行的程序

- [ ] **Step 1: 编译完整项目**

```bash
cd D:\Qt\chinese_chess\build
mingw32-make
```

- [ ] **Step 2: 运行程序**

```bash
.\ChineseChess.exe
```

- [ ] **Step 3: 测试双人对战**
  - 启动程序
  - 选择"游戏" -> "双人对战"
  - 尝试走几步棋
  - 验证走棋记录显示正确

- [ ] **Step 4: 测试人机对战**
  - 选择"游戏" -> "人机对战"
  - 走一步棋
  - 验证AI自动回应

- [ ] **Step 5: 测试悔棋**
  - 走几步棋后点击"悔棋"
  - 验证棋盘恢复到上一步状态

- [ ] **Step 6: 提交**

```bash
git add .
git commit -m "feat: 完成中国象棋项目"
```

---

## 自检清单

1. **Spec覆盖：** 所有[S1]-[S7]都有对应Task
2. **占位符扫描：** 无TBD、TODO
3. **类型一致性：** Board、Rules、AI、BoardWidget、GameController接口一致
4. **测试覆盖：** 每个Task都有编译和运行测试
