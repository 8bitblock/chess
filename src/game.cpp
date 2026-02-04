#include "game.h"

Game::Game() {
    Init();
}

void Game::Init() {
    Reset();
}

void Game::Reset() {
    cr.Forsyth("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1");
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
        return true;
    }
    return false;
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
