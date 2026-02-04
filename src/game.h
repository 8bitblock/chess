#pragma once
#include "thc.h"
#include <vector>
#include <string>
#include <iostream>

class Game {
public:
    Game();
    void Init();
    void Reset();

    // Returns true if move was valid and applied
    bool ApplyMove(const std::string& lanMove); // Long Algebraic Notation (e.g., "e2e4", "e7e8q")
    bool ApplyMove(const thc::Move& move);
    
    std::vector<thc::Move> GetLegalMoves();
    
    // Check if a move is valid without applying it
    bool IsValidMove(const std::string& lanMove);

    // Board State
    // square is 0-63. a8=0, h8=7, ..., h1=63 (Standard reading order? No, check THC docs)
    // THC uses: a8=0, b8=1 ... h8=7, a7=8 ... h1=63.
    char GetPieceAt(int square) const;
    char GetPieceAt(int file, int rank) const; // file 0-7 (a-h), rank 0-7 (8-1) note rank 0 is '8' in THC 

    bool IsWhiteTurn() const;
    bool IsCheck() const;
    bool IsCheckmate() const;
    bool IsDraw() const;

    // Helper to print board to console
    void PrintBoard() const;
    
    // For UI Highlighting
    std::string GetFen() const;

    const std::vector<std::string>& GetMoveHistory() const { return moveHistory; }

    // Returns a string of characters representing captured pieces
    // if whiteCaptured is true, returns pieces White has captured (i.e. Black pieces off the board)
    std::string GetCapturedPieces(bool whiteCaptured) const;

private:
    thc::ChessRules cr;
    std::vector<std::string> moveHistory;
};
