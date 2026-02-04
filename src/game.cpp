#include "game.h"
#include <map>

Game::Game() {
    Init();
}

void Game::Init() {
    Reset();
}

void Game::Reset() {
    cr.Forsyth("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1");
    moveHistory.clear();
}

bool Game::ApplyMove(const std::string& lanMove) {
    thc::Move mv;
    if (mv.TerseIn(&cr, lanMove.c_str())) {
        return ApplyMove(mv);
    }
    return false;
}

bool Game::ApplyMove(const thc::Move& move) {
    std::vector<thc::Move> legal_moves;
    cr.GenLegalMoveList(legal_moves);
    
    // Validate if move is in legal moves (strict check)
    bool found = false;
    for (const auto& m : legal_moves) {
        if (m == move) {
            found = true;
            break;
        }
    }
    
    if (found) {
        cr.PlayMove(move);
        thc::Move m = move;
        moveHistory.push_back(m.TerseOut());
        return true;
    }
    return false;
}

std::string Game::GetCapturedPieces(bool whiteCaptured) const {
    // Counts of initial pieces
    // White: P:8, R:2, N:2, B:2, Q:1, K:1
    // Black: p:8, r:2, n:2, b:2, q:1, k:1

    std::map<char, int> initial;
    if (whiteCaptured) {
        // We want to know what Black pieces are missing (Captured by White)
        initial = { {'p', 8}, {'r', 2}, {'n', 2}, {'b', 2}, {'q', 1}, {'k', 1} };
    } else {
        // We want to know what White pieces are missing (Captured by Black)
        initial = { {'P', 8}, {'R', 2}, {'N', 2}, {'B', 2}, {'Q', 1}, {'K', 1} };
    }

    std::map<char, int> current;
    for (int i = 0; i < 64; i++) {
        char p = cr.squares[i];
        if (p != ' ' && p != '.') {
            current[p]++;
        }
    }

    std::string captured = "";
    for (auto const& [piece, count] : initial) {
        int missing = count - current[piece];
        for (int i = 0; i < missing; i++) {
            captured += piece;
        }
    }
    return captured;
}

std::vector<thc::Move> Game::GetLegalMoves() {
    std::vector<thc::Move> moves;
    cr.GenLegalMoveList(moves);
    return moves;
}

bool Game::IsWhiteTurn() const {
    return cr.WhiteToPlay();
}

char Game::GetPieceAt(int square) const {
    if (square < 0 || square > 63) return ' ';
    return cr.squares[square];
}

char Game::GetPieceAt(int file, int rank) const {
    // rank 0 is top (a8), rank 7 is bottom (a1)
    if (file < 0 || file > 7 || rank < 0 || rank > 7) return ' ';
    return GetPieceAt(rank * 8 + file);
}

bool Game::IsCheck() const {
    // We need to check if the current player's king is under attack.
    bool white = cr.WhiteToPlay();
    int king_square = -1;
    char kingChar = white ? 'K' : 'k';
    
    for (int i=0; i<64; i++) {
        if (cr.squares[i] == kingChar) {
            king_square = i;
            break;
        }
    }
    
    if (king_square == -1) return false; // Should not happen in valid chess
    
    // AttackedSquare checks if 'square' is attacked by 'enemy'
    // Note: AttackedSquare might be non-const in some versions?
    // Let's use a copy to be safe if needed, but AttackedSquare is likely const.
    // If not, we copy.
    thc::ChessRules temp = cr;
    return temp.AttackedSquare((thc::Square)king_square, !white);
}

bool Game::IsCheckmate() const {
    thc::ChessRules temp = cr;
    std::vector<thc::Move> moves;
    temp.GenLegalMoveList(moves);
    
    if (moves.empty() && IsCheck()) return true;
    return false;
}

bool Game::IsDraw() const {
    thc::ChessRules temp = cr;
    std::vector<thc::Move> moves;
    temp.GenLegalMoveList(moves);
    
    // Stalemate
    if (moves.empty() && !IsCheck()) return true;
    
    // 50-move rule and repetition require history which ChessRules might not track fully 
    // unless we push moves correctly.
    // For now, Stalemate is sufficient for basic logic.
    return false;
}

void Game::PrintBoard() const {
    thc::ChessRules temp = cr;
    std::string s = temp.ToDebugStr();
    std::cout << s << std::endl;
}

std::string Game::GetFen() const {
    thc::ChessRules temp = cr;
    return temp.ForsythPublish();
}

bool Game::IsValidMove(const std::string& lanMove) {
     thc::Move mv;
    if (mv.TerseIn(&cr, lanMove.c_str())) {
        std::vector<thc::Move> legal_moves;
        // Need mutable to gen moves
        thc::ChessRules temp = cr;
        temp.GenLegalMoveList(legal_moves);
        for(auto& m : legal_moves) {
            if (m == mv) return true;
        }
    }
    return false;
}
