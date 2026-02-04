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

UI::UI(Game& g) : game(g), currentScreen(MENU), selectedSquare(-1), isLocalWhite(true), isFlipped(false), currentTheme(0) {
    // Classic Wood
    themes.push_back({
        "Classic",
        Color{245, 245, 245, 255}, // Bg
        Color{ 240, 217, 181, 255 }, // Light
        Color{ 181, 136, 99, 255 },  // Dark
        Color{ 255, 255, 0, 100 },   // Highlight
        Color{ 240, 240, 240, 255 }, // Sidebar
        BLACK // Text
    });

    // Modern Blue
    themes.push_back({
        "Blue",
        Color{230, 230, 250, 255},
        Color{ 232, 235, 239, 255 },
        Color{ 125, 135, 150, 255 },
        Color{ 100, 255, 100, 100 },
        Color{ 220, 220, 240, 255 },
        DARKBLUE
    });

    // Green
    themes.push_back({
        "Green",
        Color{240, 255, 240, 255},
        Color{ 238, 238, 210, 255 },
        Color{ 118, 150, 86, 255 },
        Color{ 255, 255, 50, 100 },
        Color{ 230, 245, 230, 255 },
        DARKGREEN
    });
}

void UI::SetLocalPlayerWhite(bool isWhite) {
    isLocalWhite = isWhite;
    isFlipped = !isWhite;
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
            if (CheckCollisionPointRec(mouse, Rectangle{ 100, 120, 200, 60 })) {
                if (onHostClick) onHostClick();
            }
            // Join Button
            if (CheckCollisionPointRec(mouse, Rectangle{ 100, 320, 200, 60 })) {
                if (onJoinClick) onJoinClick(inputCode);
            }
        }
    } else {
        // GAME
        if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
            Vector2 mouse = GetMousePosition();
            int screenWidth = GetScreenWidth();
            int screenHeight = GetScreenHeight();
            
            // Check Sidebar Buttons
            int sidebarW = SIDEBAR_WIDTH;
            int sidebarX = screenWidth - sidebarW;

            // Theme Button (at bottom of sidebar)
            if (CheckCollisionPointRec(mouse, Rectangle{(float)sidebarX + 20, (float)screenHeight - 60, (float)sidebarW - 40, 40})) {
                currentTheme = (currentTheme + 1) % themes.size();
                return; // Don't process board click
            }

            // Replicate DrawBoard logic for offset
            int sidebarWidth = SIDEBAR_WIDTH;
            int boardAreaW = screenWidth - sidebarWidth;

            int boardSize = (screenHeight < boardAreaW ? screenHeight : boardAreaW) - 40;
            int offsetX = (boardAreaW - boardSize) / 2;
            int offsetY = (screenHeight - boardSize) / 2;
            
            int cellSize = boardSize / 8;
            
            if (mouse.x >= offsetX && mouse.x < offsetX + boardSize &&
                mouse.y >= offsetY && mouse.y < offsetY + boardSize) {
                
                int vFile = (mouse.x - offsetX) / cellSize;
                int vRank = (mouse.y - offsetY) / cellSize;
                
                int file = isFlipped ? (7 - vFile) : vFile;
                int rank = isFlipped ? (7 - vRank) : vRank; // 0 internally is Top (Rank 8)

                int clickedSq = rank * 8 + file;
                
                // Only allow interaction if it's my turn
                if (game.IsWhiteTurn() != isLocalWhite) return;

                if (selectedSquare == -1) {
                    char p = game.GetPieceAt(clickedSq);
                    bool isWhitePiece = (p >= 'A' && p <= 'Z');
                    
                    // Only select my own pieces
                    if (isWhitePiece == isLocalWhite) {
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
    // Background
    DrawRectangle(0, 0, GetScreenWidth(), GetScreenHeight(), CurTheme().background);

    DrawText("LAN CHESS", 100, 40, 50, CurTheme().text);

    Vector2 mouse = GetMousePosition();
    
    // Host Button
    Rectangle hostRect = { 100, 120, 200, 60 };
    bool hostHover = CheckCollisionPointRec(mouse, hostRect);
    DrawRectangleRounded(hostRect, 0.3f, 6, hostHover ? SKYBLUE : LIGHTGRAY);
    DrawText("HOST GAME", 140, 140, 20, hostHover ? WHITE : BLACK);
    
    // Input Box
    DrawText("Enter Code to Join:", 100, 210, 20, CurTheme().text);
    DrawRectangleRounded(Rectangle{ 100, 240, 200, 50 }, 0.2f, 6, RAYWHITE);
    DrawRectangleRoundedLinesEx(Rectangle{ 100, 240, 200, 50 }, 0.2f, 6, 2, CurTheme().text);
    DrawText(inputCode.c_str(), 115, 255, 20, BLACK);
    
    // Join Button
    Rectangle joinRect = { 100, 320, 200, 60 };
    bool joinHover = CheckCollisionPointRec(mouse, joinRect);
    DrawRectangleRounded(joinRect, 0.3f, 6, joinHover ? GREEN : LIGHTGRAY);
    DrawText("JOIN GAME", 140, 340, 20, joinHover ? WHITE : BLACK);
}

void UI::DrawGame() {
    int screenW = GetScreenWidth();
    int screenH = GetScreenHeight();

    int sidebarW = SIDEBAR_WIDTH;
    int sidebarX = screenW - sidebarW;

    DrawBoard();
    DrawSidebar(sidebarX, 0, sidebarW, screenH);

    // Global notifications
    if (game.IsCheckmate()) {
        DrawText("CHECKMATE!", 300, 10, 40, RED);
    } else if (game.IsCheck()) {
        DrawText("CHECK!", 300, 10, 40, RED);
    }
}

void UI::DrawSidebar(int x, int y, int w, int h) {
    DrawRectangle(x, y, w, h, CurTheme().sidebarBg);
    DrawLine(x, 0, x, h, CurTheme().text);

    int margin = 20;
    int cursorY = y + margin;

    // Info
    DrawText("GAME INFO", x + margin, cursorY, 20, CurTheme().text);
    cursorY += 30;
    if (!lobbyCode.empty()) DrawText(("Code: " + lobbyCode).c_str(), x + margin, cursorY, 20, BLACK);
    cursorY += 30;
    DrawText(isLocalWhite ? "Role: WHITE" : "Role: BLACK", x + margin, cursorY, 20, CurTheme().text);
    cursorY += 40;

    // Turn
    bool myTurn = (game.IsWhiteTurn() == isLocalWhite);
    DrawRectangleRounded(Rectangle{(float)x + margin, (float)cursorY, (float)w - 2*margin, 40}, 0.3f, 6, myTurn ? GREEN : LIGHTGRAY);
    DrawText(myTurn ? "YOUR TURN" : "WAITING...", x + margin + 15, cursorY + 10, 20, WHITE);
    cursorY += 60;

    // Captured Pieces
    DrawText("Captured:", x + margin, cursorY, 20, CurTheme().text);
    cursorY += 25;

    std::string capByWhite = game.GetCapturedPieces(true); // Black pieces captured by White
    std::string capByBlack = game.GetCapturedPieces(false); // White pieces captured by Black

    int iconSize = 24;
    int iconGap = 8;

    // Captures by White
    DrawText("By White:", x + margin, cursorY, 15, CurTheme().text);
    cursorY += 20;
    int cx = x + margin;
    for (char p : capByWhite) {
        DrawPiece(p, cx, cursorY, iconSize);
        cx += iconSize + iconGap;
        if (cx > x + w - margin - iconSize) { cx = x + margin; cursorY += iconSize + iconGap; }
    }
    cursorY += iconSize + 15;

    // Captures by Black
    DrawText("By Black:", x + margin, cursorY, 15, CurTheme().text);
    cursorY += 20;
    cx = x + margin;
    for (char p : capByBlack) {
        DrawPiece(p, cx, cursorY, iconSize);
        cx += iconSize + iconGap;
        if (cx > x + w - margin - iconSize) { cx = x + margin; cursorY += iconSize + iconGap; }
    }
    cursorY += iconSize + 30;

    // Move History
    DrawText("History (Last 12):", x + margin, cursorY, 20, CurTheme().text);
    cursorY += 25;
    const auto& history = game.GetMoveHistory();
    int startIdx = 0;
    if (history.size() > 12) startIdx = history.size() - 12;

    for (size_t i = startIdx; i < history.size(); i++) {
        std::string moveStr = std::to_string(i+1) + ". " + history[i];
        DrawText(moveStr.c_str(), x + margin, cursorY, 20, BLACK);
        cursorY += 22;
    }

    // Theme Button
    DrawRectangleRounded(Rectangle{(float)x + margin, (float)h - 60, (float)w - 2*margin, 40}, 0.3f, 6, LIGHTGRAY);
    std::string themeText = "Theme: " + CurTheme().name;
    DrawText(themeText.c_str(), x + margin + 10, h - 50, 20, BLACK);
}

void UI::DrawBoard() {
    int screenWidth = GetScreenWidth();
    int screenHeight = GetScreenHeight();

    int sidebarWidth = SIDEBAR_WIDTH;
    int boardAreaW = screenWidth - sidebarWidth;

    int boardSize = (screenHeight < boardAreaW ? screenHeight : boardAreaW) - 40;
    int offsetX = (boardAreaW - boardSize) / 2;
    int offsetY = (screenHeight - boardSize) / 2;
    int cellSize = boardSize / 8;
    
    // Border
    DrawRectangle(offsetX - 5, offsetY - 5, boardSize + 10, boardSize + 10, BROWN);

    // Draw Board
    for (int y = 0; y < 8; y++) {
        for (int x = 0; x < 8; x++) {
            // Logic coords
            int r = isFlipped ? (7 - y) : y;
            int c = isFlipped ? (7 - x) : x;

            // Color based on logical coords is standard
            // (r+c)%2 == 0 ? Light : Dark.
            Color color = ((r + c) % 2 == 0) ? CurTheme().lightSquare : CurTheme().darkSquare;

            // Highlight
            if ((r * 8 + c) == selectedSquare) color = CurTheme().highlight;
            
            DrawRectangle(offsetX + x * cellSize, offsetY + y * cellSize, cellSize, cellSize, color);
            
            char p = game.GetPieceAt(c, r);
            if (p != ' ' && p != '.') {
                DrawPiece(p, offsetX + x * cellSize, offsetY + y * cellSize, cellSize);
            }
        }
    }
    
    // Coords
    for(int i=0; i<8; i++) {
        // Horizontal Labels (Files)
        // If flipped, Left is 'h', Right is 'a'
        int fIdx = isFlipped ? (7-i) : i;
        char file[] = { (char)('a' + fIdx), '\0' };
        DrawText(file, offsetX + i*cellSize + cellSize/2 - 5, offsetY + boardSize + 5, 20, BLACK);

        // Vertical Labels (Ranks)
        // If flipped, Top is '1', Bottom is '8'
        int rIdx = isFlipped ? i : (7-i); // i=0(Top). Flipped->Rank 0(1). Normal->Rank 7(8).
        // Wait. Rank 0 is '8'. Rank 7 is '1'.
        // if Flipped: Top(i=0) -> Rank 1 (index 7).
        // if Normal: Top(i=0) -> Rank 8 (index 0).
        // My r calculation: r = isFlipped ? 7-y : y;
        // i corresponds to y.
        // r = isFlipped ? 7-i : i.
        // Label: r=0 -> '8', r=7 -> '1'.
        // So char = '8' - r.
        int r = isFlipped ? (7-i) : i;
        char rank[] = { (char)('8' - r), '\0' };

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
    float s = (float)size;

    // Nicer Rounded Shapes - Refined for better look
    
    float lineThick = 2.0f;

    if (type == 'P') { // Pawn
        // Head
        DrawCircle(cx, cy - s*0.15f, s*0.12f, color);
        DrawCircleLines(cx, cy - s*0.15f, s*0.12f, stroke);
        // Body (Triangle)
        Vector2 v1 = {(float)cx, (float)cy - s*0.15f};
        Vector2 v2 = {(float)cx - s*0.15f, (float)cy + s*0.35f};
        Vector2 v3 = {(float)cx + s*0.15f, (float)cy + s*0.35f};
        DrawTriangle(v2, v3, v1, color);
        DrawLineEx(v1, v2, lineThick, stroke);
        DrawLineEx(v2, v3, lineThick, stroke);
        DrawLineEx(v3, v1, lineThick, stroke);
    }
    else if (type == 'R') { // Rook
        // Top
        DrawRectangleRounded(Rectangle{(float)cx - s*0.2f, (float)cy - s*0.3f, s*0.4f, s*0.2f}, 0.2f, 4, color);
        DrawRectangleRoundedLinesEx(Rectangle{(float)cx - s*0.2f, (float)cy - s*0.3f, s*0.4f, s*0.2f}, 0.2f, 4, lineThick, stroke);
        // Base
        DrawRectangleRounded(Rectangle{(float)cx - s*0.2f, (float)cy - s*0.1f, s*0.4f, s*0.4f}, 0.2f, 4, color);
        DrawRectangleRoundedLinesEx(Rectangle{(float)cx - s*0.2f, (float)cy - s*0.1f, s*0.4f, s*0.4f}, 0.2f, 4, lineThick, stroke);
    }
    else if (type == 'N') { // Knight
         // Head (Circle/Oval ish)
         DrawCircle(cx - s*0.05f, cy - s*0.1f, s*0.18f, color);
         DrawCircleLines(cx - s*0.05f, cy - s*0.1f, s*0.18f, stroke);
         // Neck/Base
         DrawRectangleRounded(Rectangle{(float)cx - s*0.2f, (float)cy, s*0.4f, s*0.3f}, 0.4f, 4, color);
         DrawRectangleRoundedLinesEx(Rectangle{(float)cx - s*0.2f, (float)cy, s*0.4f, s*0.3f}, 0.4f, 4, lineThick, stroke);
    }
    else if (type == 'B') { // Bishop
        // Body (Oval-ish by using high rounded rect)
        DrawRectangleRounded(Rectangle{(float)cx - s*0.15f, (float)cy - s*0.2f, s*0.3f, s*0.5f}, 0.8f, 6, color);
        DrawRectangleRoundedLinesEx(Rectangle{(float)cx - s*0.15f, (float)cy - s*0.2f, s*0.3f, s*0.5f}, 0.8f, 6, lineThick, stroke);
        // Top Circle
        DrawCircle(cx, cy - s*0.25f, s*0.1f, color);
        DrawCircleLines(cx, cy - s*0.25f, s*0.1f, stroke);
        // Cross line
        DrawLineEx(Vector2{(float)cx - s*0.1f, (float)cy}, Vector2{(float)cx + s*0.1f, (float)cy}, lineThick, stroke);
    }
    else if (type == 'Q') { // Queen
        // Crown
        DrawCircle(cx, cy - s*0.1f, s*0.35f, color);
        DrawCircleLines(cx, cy - s*0.1f, s*0.35f, stroke);
        // Inner detail
        DrawCircle(cx, cy - s*0.1f, s*0.15f, stroke);
        // Base decoration
        DrawRectangle((int)(cx - s*0.2f), (int)(cy + s*0.25f), (int)(s*0.4f), (int)(s*0.1f), stroke);
    }
    else if (type == 'K') { // King
        // Body
        DrawRectangleRounded(Rectangle{(float)cx - s*0.2f, (float)cy - s*0.2f, s*0.4f, s*0.5f}, 0.3f, 4, color);
        DrawRectangleRoundedLinesEx(Rectangle{(float)cx - s*0.2f, (float)cy - s*0.2f, s*0.4f, s*0.5f}, 0.3f, 4, lineThick, stroke);
        // Cross
        DrawLineEx(Vector2{(float)cx, (float)cy - s*0.4f}, Vector2{(float)cx, (float)cy - s*0.2f}, lineThick, stroke);
        DrawLineEx(Vector2{(float)cx - s*0.1f, (float)cy - s*0.3f}, Vector2{(float)cx + s*0.1f, (float)cy - s*0.3f}, lineThick, stroke);
    }
}
