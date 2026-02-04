#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOGDI
#define NOUSER
#endif

// Force USE_RAYLIB since this file is only compiled in GUI mode
#ifndef USE_RAYLIB
#define USE_RAYLIB
#endif

#include "ui.h"
#include <iostream>

UI::UI(Game& g) : game(g), currentScreen(MENU), selectedSquare(-1) {
    lightSquare = Color{ 240, 217, 181, 255 };
    darkSquare = Color{ 181, 136, 99, 255 };
    highlight = Color{ 255, 255, 0, 100 };
}

void UI::Init() {
    // nothing specific
}

void UI::SetScreen(Screen s) {
    currentScreen = s;
}

void UI::SetLobbyCode(const std::string& code) {
    lobbyCode = code;
}

void UI::SetStatusMessage(const std::string& msg) {
    statusMessage = msg;
}

void UI::Update() {
    if (currentScreen == MENU) {
        // Handle input for code
        int key = GetCharPressed();
        while (key > 0) {
            if ((key >= 32) && (key <= 125) && (inputCode.length() < 10)) {
                inputCode += (char)key;
            }
            key = GetCharPressed();
        }
        if (IsKeyPressed(KEY_BACKSPACE) && !inputCode.empty()) {
            inputCode.pop_back();
        }
        
        Vector2 mouse = GetMousePosition();
        if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
            // Check buttons
            // Host Button
            if (CheckCollisionPointRec(mouse, Rectangle{ 100, 100, 200, 50 })) {
                if (onHostClick) onHostClick();
            }
            // Join Button
            if (CheckCollisionPointRec(mouse, Rectangle{ 100, 300, 200, 50 })) {
                if (onJoinClick) onJoinClick(inputCode);
            }
        }
    } else {
        // GAME
        if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
            Vector2 mouse = GetMousePosition();
            int screenWidth = GetScreenWidth();
            int screenHeight = GetScreenHeight();
            
            int boardSize = (screenHeight < screenWidth ? screenHeight : screenWidth) - 100;
            int offsetX = (screenWidth - boardSize) / 2;
            int offsetY = (screenHeight - boardSize) / 2;
            
            int cellSize = boardSize / 8;
            
            if (mouse.x >= offsetX && mouse.x < offsetX + boardSize &&
                mouse.y >= offsetY && mouse.y < offsetY + boardSize) {
                
                int file = (mouse.x - offsetX) / cellSize;
                int rank = (mouse.y - offsetY) / cellSize; // 0=Top=Rank 8
                
                int clickedSq = rank * 8 + file;
                
                if (selectedSquare == -1) {
                    char p = game.GetPieceAt(clickedSq);
                    bool isWhitePiece = (p >= 'A' && p <= 'Z');
                    bool isBlackPiece = (p >= 'a' && p <= 'z');
                    
                    if ((game.IsWhiteTurn() && isWhitePiece) || (!game.IsWhiteTurn() && isBlackPiece)) {
                        selectedSquare = clickedSq;
                    }
                } else {
                    // Try move
                    int f1 = selectedSquare % 8;
                    int r1 = selectedSquare / 8;
                    int f2 = file;
                    int r2 = rank;
                    
                    char col1 = 'a' + f1;
                    char row1 = '8' - r1;
                    char col2 = 'a' + f2;
                    char row2 = '8' - r2;
                    
                    std::string mv;
                    mv += col1; mv += row1; mv += col2; mv += row2;
                    
                    // Check promotion (auto Queen for now)
                    char p = game.GetPieceAt(selectedSquare);
                    if ((p == 'P' && r2 == 0) || (p == 'p' && r2 == 7)) {
                        mv += 'q';
                    }
                    
                    // Client side validation (loose) - just send request
                    if (onMoveMade) onMoveMade(mv);
                    
                    selectedSquare = -1;
                }
            } else {
                selectedSquare = -1; // Deselect
            }
        }
    }
}

void UI::Draw() {
    BeginDrawing();
    ClearBackground(RAYWHITE);
    
    if (currentScreen == MENU) {
        DrawMenu();
    } else {
        DrawGame();
    }
    
    if (!statusMessage.empty()) {
        DrawText(statusMessage.c_str(), 10, GetScreenHeight() - 30, 20, DARKGRAY);
    }
    
    EndDrawing();
}

void UI::DrawMenu() {
    DrawText("LAN CHESS", 100, 40, 40, BLACK);
    
    // Host Button
    DrawRectangle(100, 100, 200, 50, LIGHTGRAY);
    DrawText("HOST GAME", 140, 115, 20, BLACK);
    
    // Input Box
    DrawRectangle(100, 200, 200, 50, LIGHTGRAY);
    DrawText("Code:", 100, 180, 20, BLACK);
    DrawText(inputCode.c_str(), 110, 215, 20, BLACK);
    
    // Join Button
    DrawRectangle(100, 300, 200, 50, LIGHTGRAY);
    DrawText("JOIN GAME", 140, 315, 20, BLACK);
}

void UI::DrawGame() {
    DrawBoard();
    if (!lobbyCode.empty()) {
        DrawText(("Lobby: " + lobbyCode).c_str(), 10, 10, 20, BLACK);
    }
    if (game.IsCheckmate()) {
        DrawText("CHECKMATE!", 300, 10, 40, RED);
    } else if (game.IsCheck()) {
        DrawText("CHECK!", 300, 10, 40, RED);
    }
}

void UI::DrawBoard() {
    int screenWidth = GetScreenWidth();
    int screenHeight = GetScreenHeight();
    int boardSize = (screenHeight < screenWidth ? screenHeight : screenWidth) - 100;
    int offsetX = (screenWidth - boardSize) / 2;
    int offsetY = (screenHeight - boardSize) / 2;
    int cellSize = boardSize / 8;
    
    // Draw Board
    for (int r = 0; r < 8; r++) {
        for (int c = 0; c < 8; c++) {
            Color color = ((r + c) % 2 == 0) ? lightSquare : darkSquare;
            if ((r * 8 + c) == selectedSquare) color = highlight;
            
            DrawRectangle(offsetX + c * cellSize, offsetY + r * cellSize, cellSize, cellSize, color);
            
            char p = game.GetPieceAt(c, r);
            if (p != ' ' && p != '.') {
                DrawPiece(p, offsetX + c * cellSize, offsetY + r * cellSize, cellSize);
            }
        }
    }
    
    // Coords
    for(int i=0; i<8; i++) {
        char file[] = { (char)('a' + i), '\0' };
        char rank[] = { (char)('8' - i), '\0' };
        DrawText(file, offsetX + i*cellSize + cellSize/2 - 5, offsetY + boardSize + 5, 20, BLACK);
        DrawText(rank, offsetX - 20, offsetY + i*cellSize + cellSize/2 - 10, 20, BLACK);
    }
}

void UI::DrawPiece(char piece, int x, int y, int size) {
    bool white = (piece >= 'A' && piece <= 'Z');
    char type = white ? piece : (piece - 'a' + 'A');
    Color color = white ? RAYWHITE : BLACK;
    Color stroke = white ? BLACK : RAYWHITE;
    
    int cx = x + size/2;
    int cy = y + size/2;
    int s = size; 
    
    // Draw Text fallback for clarity? Or shapes?
    // Let's mix shapes and text for maximum clarity + style.
    // Pawn
    if (type == 'P') {
        DrawCircle(cx, cy, s/4, color);
        DrawCircleLines(cx, cy, s/4, stroke);
    }
    else if (type == 'R') {
        DrawRectangle(cx - s/4, cy - s/4, s/2, s/2, color);
        DrawRectangleLines(cx - s/4, cy - s/4, s/2, s/2, stroke);
    }
    else if (type == 'N') {
        // Knight
         DrawTriangle(Vector2{(float)cx - s/4, (float)cy + s/4},
                         Vector2{(float)cx + s/4, (float)cy + s/4},
                         Vector2{(float)cx, (float)cy - s/2}, color);
         DrawTriangleLines(Vector2{(float)cx - s/4, (float)cy + s/4},
                         Vector2{(float)cx + s/4, (float)cy + s/4},
                         Vector2{(float)cx, (float)cy - s/2}, stroke);
    }
    else if (type == 'B') {
        // Bishop
        DrawCircle(cx, cy, s/4, color);
         DrawCircleLines(cx, cy, s/4, stroke);
         // Mitre
         DrawLine(cx - s/6, cy - s/6, cx + s/6, cy + s/6, stroke);
    }
    else if (type == 'Q') {
        DrawCircle(cx, cy, s/3, color);
        DrawCircleLines(cx, cy, s/3, stroke);
        DrawCircle(cx, cy, s/5, stroke);
    }
    else if (type == 'K') {
        DrawRectangle(cx - s/6, cy - s/3, s/3, s/1.5, color);
        DrawRectangleLines(cx - s/6, cy - s/3, s/3, s/1.5, stroke);
        DrawLine(cx, cy - s/3, cx, cy + s/3, stroke);
        DrawLine(cx - s/6, cy - s/6, cx + s/6, cy - s/6, stroke); // Cross bar
    }
    
    // Overlay text for absolute clarity
    char buf[2] = {type, 0};
    DrawText(buf, cx - 5, cy - 10, 20, stroke);
}
