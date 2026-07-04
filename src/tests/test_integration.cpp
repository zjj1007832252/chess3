#include <iostream>
#include <string>
#include <limits>
#include "../model/board.h"
#include "../model/rules.h"
#include "../model/ai.h"

static int testsPassed = 0;
static int testsFailed = 0;

void check(bool condition, const std::string& testName) {
    if (condition) {
        std::cout << "  [PASS] " << testName << std::endl;
        testsPassed++;
    } else {
        std::cout << "  [FAIL] " << testName << std::endl;
        testsFailed++;
    }
}

void testBoardInitialization() {
    std::cout << "\n=== Test: Board Initialization ===" << std::endl;
    Board board;

    Piece redKing = board.getPiece(9, 4);
    check(redKing.type == PieceType::King && redKing.color == Color::Red, "Red King at (9,4)");
    check(board.findKing(Color::Red).row == 9 && board.findKing(Color::Red).col == 4, "findKing(Red) returns (9,4)");

    Piece blackKing = board.getPiece(0, 4);
    check(blackKing.type == PieceType::King && blackKing.color == Color::Black, "Black King at (0,4)");
    check(board.findKing(Color::Black).row == 0 && board.findKing(Color::Black).col == 4, "findKing(Black) returns (0,4)");

    Piece emptyCell = board.getPiece(4, 4);
    check(emptyCell.type == PieceType::None, "Center (4,4) is empty");

    Piece redRook = board.getPiece(9, 0);
    check(redRook.type == PieceType::Rook && redRook.color == Color::Red, "Red Rook at (9,0)");

    Piece blackCannon = board.getPiece(2, 1);
    check(blackCannon.type == PieceType::Cannon && blackCannon.color == Color::Black, "Black Cannon at (2,1)");

    Piece redPawn3 = board.getPiece(6, 4);
    check(redPawn3.type == PieceType::Pawn && redPawn3.color == Color::Red, "Red Pawn at (6,4)");

    Piece blackPawn1 = board.getPiece(3, 0);
    check(blackPawn1.type == PieceType::Pawn && blackPawn1.color == Color::Black, "Black Pawn at (3,0)");

    Piece outOfBounds = board.getPiece(-1, 0);
    check(outOfBounds.type == PieceType::None, "Out of bounds returns None");

    Piece outOfBounds2 = board.getPiece(10, 0);
    check(outOfBounds2.type == PieceType::None, "Row 10 out of bounds returns None");
}

void testBoardReset() {
    std::cout << "\n=== Test: Board Reset ===" << std::endl;
    Board board;
    board.setPiece(5, 5, Piece{PieceType::Rook, Color::Red});
    check(board.getPiece(5, 5).type == PieceType::Rook, "Piece set before reset");

    board.reset();
    check(board.getPiece(5, 5).type == PieceType::None, "Cell (5,5) empty after reset");
    check(board.findKing(Color::Red).row == 9, "Red King back at row 9 after reset");
    check(board.findKing(Color::Black).row == 0, "Black King back at row 0 after reset");
}

void testRulesGenerateMoves() {
    std::cout << "\n=== Test: Rules - Generate Moves ===" << std::endl;
    Rules rules;
    Board board;

    std::vector<Move> redMoves = rules.generateMoves(board, Color::Red);
    check(!redMoves.empty(), "Red has legal moves at start");
    std::cout << "    Red initial moves: " << redMoves.size() << std::endl;

    std::vector<Move> blackMoves = rules.generateMoves(board, Color::Black);
    check(!blackMoves.empty(), "Black has legal moves at start");
    std::cout << "    Black initial moves: " << blackMoves.size() << std::endl;
}

void testRulesValidMove() {
    std::cout << "\n=== Test: Rules - Valid Move ===" << std::endl;
    Rules rules;
    Board board;

    Move validPawn = {{6, 4}, {5, 4}};
    check(rules.isValidMove(board, validPawn), "Red pawn (6,4) -> (5,4) is valid");

    Move invalidForward2 = {{6, 4}, {4, 4}};
    check(!rules.isValidMove(board, invalidForward2), "Red pawn (6,4) -> (4,4) is invalid (can't move 2 forward)");

    Move invalidBackward = {{6, 4}, {7, 4}};
    check(!rules.isValidMove(board, invalidBackward), "Red pawn (6,4) -> (7,4) is invalid (can't move backward)");

    Move emptyFrom = {{5, 5}, {4, 5}};
    check(!rules.isValidMove(board, emptyFrom), "Move from empty cell is invalid");

    Move friendlyFire = {{9, 0}, {9, 1}};
    check(!rules.isValidMove(board, friendlyFire), "Rook can't move to cell with own piece");
}

void testRulesHorseMovement() {
    std::cout << "\n=== Test: Rules - Horse Movement ===" << std::endl;
    Rules rules;
    Board board;

    Move horseMove = {{9, 1}, {7, 0}};
    check(rules.isValidMove(board, horseMove), "Red horse (9,1) -> (7,0) is valid (L-shape)");

    Move horseIllegal = {{9, 1}, {7, 1}};
    check(!rules.isValidMove(board, horseIllegal), "Horse can't move in straight line");

    Board emptyBoard;
    emptyBoard.reset();
    for (int r = 0; r < 10; ++r)
        for (int c = 0; c < 9; ++c)
            if (r != 5 || c != 4)
                emptyBoard.setPiece(r, c, Piece{});

    emptyBoard.setPiece(5, 4, Piece{PieceType::Horse, Color::Red});

    std::vector<Move> horseMoves = rules.generateMoves(emptyBoard, Color::Red);
    check(horseMoves.size() == 8, "Horse in center of empty board has 8 moves");
}

void testRulesKingMovement() {
    std::cout << "\n=== Test: Rules - King Movement ===" << std::endl;
    Rules rules;
    Board board;

    Move kingValid = {{9, 4}, {8, 4}};
    check(rules.isValidMove(board, kingValid), "Red King (9,4) -> (8,4) is valid");

    Move kingDiagonal = {{9, 4}, {8, 3}};
    check(!rules.isValidMove(board, kingDiagonal), "Red King can't move diagonally");

    Move kingOutPalace = {{9, 4}, {9, 6}};
    check(!rules.isValidMove(board, kingOutPalace), "Red King can't leave palace");
}

void testRulesCheckDetection() {
    std::cout << "\n=== Test: Rules - Check Detection ===" << std::endl;
    Rules rules;
    Board board;

    check(!rules.isInCheck(board, Color::Red), "Red not in check at start");
    check(!rules.isInCheck(board, Color::Black), "Black not in check at start");
    check(!rules.isCheckmate(board, Color::Red), "Red not in checkmate at start");
    check(!rules.isCheckmate(board, Color::Black), "Black not in checkmate at start");
}

void testRulesKingFacing() {
    std::cout << "\n=== Test: Rules - King Facing ===" << std::endl;
    Rules rules;
    Board board;

    check(!rules.isKingFacing(board), "Kings not facing at start (blocked by pieces)");

    Board openBoard;
    for (int r = 0; r < 10; ++r)
        for (int c = 0; c < 9; ++c)
            openBoard.setPiece(r, c, Piece{});

    openBoard.setPiece(4, 4, Piece{PieceType::King, Color::Black});
    openBoard.setPiece(5, 4, Piece{PieceType::King, Color::Red});

    check(rules.isKingFacing(openBoard), "Kings facing with no pieces between them on same column");

    Board blockedBoard;
    for (int r = 0; r < 10; ++r)
        for (int c = 0; c < 9; ++c)
            blockedBoard.setPiece(r, c, Piece{});

    blockedBoard.setPiece(4, 4, Piece{PieceType::King, Color::Black});
    blockedBoard.setPiece(5, 4, Piece{PieceType::Pawn, Color::Red});
    blockedBoard.setPiece(6, 4, Piece{PieceType::King, Color::Red});

    check(!rules.isKingFacing(blockedBoard), "Kings not facing when piece between them");
}

void testAIFindsMove() {
    std::cout << "\n=== Test: AI - Find Best Move ===" << std::endl;
    AI ai(Difficulty::Easy);
    Board board;
    Rules rules;

    Move bestMove = ai.findBestMove(board, Color::Red);
    check(bestMove.from.row != -1, "AI found a move for Red");
    check(bestMove.from.row >= 0 && bestMove.from.row < 10, "AI move from.row in range");
    check(bestMove.from.col >= 0 && bestMove.from.col < 9, "AI move from.col in range");
    check(bestMove.to.row >= 0 && bestMove.to.row < 10, "AI move to.row in range");
    check(bestMove.to.col >= 0 && bestMove.to.col < 9, "AI move to.col in range");
    check(rules.isValidMove(board, bestMove), "AI move is a valid move");

    std::cout << "    AI move: (" << bestMove.from.row << "," << bestMove.from.col
              << ") -> (" << bestMove.to.row << "," << bestMove.to.col << ")" << std::endl;
}

void testAIDifficultyLevels() {
    std::cout << "\n=== Test: AI - Difficulty Levels ===" << std::endl;
    AI aiEasy(Difficulty::Easy);
    AI aiMedium(Difficulty::Medium);
    AI aiHard(Difficulty::Hard);

    check(aiEasy.getDifficulty() == Difficulty::Easy, "Easy difficulty stored");
    check(aiMedium.getDifficulty() == Difficulty::Medium, "Medium difficulty stored");
    check(aiHard.getDifficulty() == Difficulty::Hard, "Hard difficulty stored");

    aiMedium.setDifficulty(Difficulty::Hard);
    check(aiMedium.getDifficulty() == Difficulty::Hard, "setDifficulty works");
}

void testAIMovesAreLegal() {
    std::cout << "\n=== Test: AI - Easy Mode Legal Move ===" << std::endl;
    Rules rules;
    Board board;

    AI ai(Difficulty::Easy);
    Move bestMove = ai.findBestMove(board, Color::Red);
    check(rules.isValidMove(board, bestMove), "AI Easy returns legal move");

    Board simpleBoard;
    simpleBoard.reset();
    for (int r = 0; r < Board::ROWS; ++r)
        for (int c = 0; c < Board::COLS; ++c)
            simpleBoard.setPiece(r, c, Piece{});

    simpleBoard.setPiece(9, 4, Piece{PieceType::King, Color::Red});
    simpleBoard.setPiece(5, 4, Piece{PieceType::King, Color::Black});
    simpleBoard.setPiece(5, 5, Piece{PieceType::Rook, Color::Red});

    Move captureMove = ai.findBestMove(simpleBoard, Color::Red);
    check(captureMove.to.row == 5 && captureMove.to.col == 4, "AI captures exposed opponent king");
}

void testDirectAttackDetection() {
    std::cout << "\n=== Test: Rules - Direct Attack Detection ===" << std::endl;
    Rules rules;
    Board board;

    Board rookBoard;
    rookBoard.reset();
    for (int r = 0; r < Board::ROWS; ++r)
        for (int c = 0; c < Board::COLS; ++c)
            rookBoard.setPiece(r, c, Piece{});

    rookBoard.setPiece(5, 0, Piece{PieceType::Rook, Color::Black});
    rookBoard.setPiece(5, 4, Piece{PieceType::King, Color::Red});
    check(rules.isInCheck(rookBoard, Color::Red), "Rook gives check on same row");

    Board cannonBoard;
    cannonBoard.reset();
    for (int r = 0; r < Board::ROWS; ++r)
        for (int c = 0; c < Board::COLS; ++c)
            cannonBoard.setPiece(r, c, Piece{});

    cannonBoard.setPiece(0, 4, Piece{PieceType::Cannon, Color::Red});
    cannonBoard.setPiece(4, 4, Piece{PieceType::Pawn, Color::Red});
    cannonBoard.setPiece(5, 4, Piece{PieceType::King, Color::Black});
    check(rules.isInCheck(cannonBoard, Color::Black), "Cannon jumps pawn to give check");

    Board kingBoard;
    kingBoard.reset();
    for (int r = 0; r < Board::ROWS; ++r)
        for (int c = 0; c < Board::COLS; ++c)
            kingBoard.setPiece(r, c, Piece{});

    kingBoard.setPiece(9, 4, Piece{PieceType::King, Color::Red});
    kingBoard.setPiece(0, 4, Piece{PieceType::King, Color::Black});
    check(!rules.isInCheck(kingBoard, Color::Red), "Kings facing is not check on Red");
    check(!rules.isInCheck(kingBoard, Color::Black), "Kings facing is not check on Black");
}

void testCannonMovement() {
    std::cout << "\n=== Test: Rules - Cannon Movement ===" << std::endl;
    Rules rules;
    Board board;

    Move cannonForward = {{7, 1}, {6, 1}};
    check(rules.isValidMove(board, cannonForward), "Cannon can move forward (no capture)");
}

void testRookMovement() {
    std::cout << "\n=== Test: Rules - Rook Movement ===" << std::endl;
    Rules rules;
    Board board;

    Move rookForward = {{9, 0}, {8, 0}};
    check(rules.isValidMove(board, rookForward), "Red Rook (9,0) -> (8,0) is valid");

    Board openBoard;
    for (int r = 0; r < 10; ++r)
        for (int c = 0; c < 9; ++c)
            openBoard.setPiece(r, c, Piece{});
    openBoard.setPiece(5, 0, Piece{PieceType::Rook, Color::Red});

    Move rookLong = {{5, 0}, {1, 0}};
    check(rules.isValidMove(openBoard, rookLong), "Red Rook can move multiple squares on empty column");
}

void testPawnCrossRiver() {
    std::cout << "\n=== Test: Rules - Pawn Cross River ===" << std::endl;
    Rules rules;
    Board board;

    board.setPiece(4, 3, Piece{PieceType::Pawn, Color::Red});
    Move pawnSide = {{4, 3}, {4, 2}};
    check(rules.isValidMove(board, pawnSide), "Red pawn can move sideways after crossing river");

    Move pawnSideRight = {{4, 3}, {4, 4}};
    check(rules.isValidMove(board, pawnSideRight), "Red pawn can move sideways (right) after crossing river");

    Move pawnBack = {{4, 3}, {5, 3}};
    check(!rules.isValidMove(board, pawnBack), "Red pawn can't move backward");
}

void testElephantMovement() {
    std::cout << "\n=== Test: Rules - Elephant Movement ===" << std::endl;
    Rules rules;
    Board board;

    Move elephantValid = {{9, 2}, {7, 0}};
    check(rules.isValidMove(board, elephantValid), "Red elephant (9,2) -> (7,0) is valid");

    Move elephantAcrossRiver = {{9, 2}, {5, 0}};
    check(!rules.isValidMove(board, elephantAcrossRiver), "Elephant can't cross river");
}

void testAdvisorMovement() {
    std::cout << "\n=== Test: Rules - Advisor Movement ===" << std::endl;
    Rules rules;
    Board board;

    Move advisorValid = {{9, 3}, {8, 4}};
    check(rules.isValidMove(board, advisorValid), "Red advisor (9,3) -> (8,4) is valid (diagonal in palace)");

    Move advisorOutPalace = {{9, 3}, {6, 0}};
    check(!rules.isValidMove(board, advisorOutPalace), "Advisor can't move outside palace");
}

int main() {
    std::cout << "============================================" << std::endl;
    std::cout << "   Chinese Chess Integration Tests" << std::endl;
    std::cout << "============================================" << std::endl;

    testBoardInitialization();
    testBoardReset();
    testRulesGenerateMoves();
    testRulesValidMove();
    testRulesHorseMovement();
    testRulesKingMovement();
    testRulesCheckDetection();
    testRulesKingFacing();
    testCannonMovement();
    testRookMovement();
    testPawnCrossRiver();
    testElephantMovement();
    testAdvisorMovement();
    testAIFindsMove();
    testAIDifficultyLevels();
    testAIMovesAreLegal();
    testDirectAttackDetection();

    std::cout << "\n============================================" << std::endl;
    std::cout << "Results: " << testsPassed << " passed, " << testsFailed << " failed" << std::endl;
    std::cout << "============================================" << std::endl;

    return testsFailed > 0 ? 1 : 0;
}
