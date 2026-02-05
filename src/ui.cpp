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
#include "embedded_assets.h" // Include embedded assets
#include <iostream>

UI::UI(Game& g) : game(g), currentScreen(MENU), selectedSquare(-1), isLocalWhite(true), isFlipped(false), currentTheme(0), assetsLoaded(false) {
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

    // Dark Mode
    themes.push_back({
        "Dark",
        Color{ 24, 24, 24, 255 }, // Background: Dark Grey
        Color{ 110, 110, 110, 255 }, // Light Square: Grey
        Color{ 60, 60, 60, 255 }, // Dark Square: Darker Grey
        Color{ 200, 200, 0, 100 }, // Highlight
        Color{ 45, 45, 45, 255 }, // Sidebar Bg
        RAYWHITE // Text
    });
}

UI::~UI() {
    UnloadAssets();
}

void UI::SetLocalPlayerWhite(bool isWhite) {
    isLocalWhite = isWhite;
    isFlipped = !isWhite;
}

void UI::Init() {
    LoadAssets();
}

void UI::LoadAssets() {
    if (assetsLoaded) return;

    // Load Font
    // Using 32 as base size, but can scale
    customFont = LoadFontFromMemory(".ttf", ASSET_FONT_TTF, ASSET_FONT_TTF_len, 64, 0, 0);
    // Set texture filter to bilinear for better scaling
    SetTextureFilter(customFont.texture, TEXTURE_FILTER_BILINEAR);

    // Load Pieces
    // Helper lambda to load
    auto LoadPiece = [](const unsigned char* data, int len) {
        Image img = LoadImageFromMemory(".png", data, len);
        Texture2D tex = LoadTextureFromImage(img);
        UnloadImage(img);
        SetTextureFilter(tex, TEXTURE_FILTER_BILINEAR);
        return tex;
    };

    pieceTextures['P'] = LoadPiece(ASSET_PIECE_wP, ASSET_PIECE_wP_len);
    pieceTextures['N'] = LoadPiece(ASSET_PIECE_wN, ASSET_PIECE_wN_len);
    pieceTextures['B'] = LoadPiece(ASSET_PIECE_wB, ASSET_PIECE_wB_len);
    pieceTextures['R'] = LoadPiece(ASSET_PIECE_wR, ASSET_PIECE_wR_len);
    pieceTextures['Q'] = LoadPiece(ASSET_PIECE_wQ, ASSET_PIECE_wQ_len);
    pieceTextures['K'] = LoadPiece(ASSET_PIECE_wK, ASSET_PIECE_wK_len);

    pieceTextures['p'] = LoadPiece(ASSET_PIECE_bP, ASSET_PIECE_bP_len);
    pieceTextures['n'] = LoadPiece(ASSET_PIECE_bN, ASSET_PIECE_bN_len);
    pieceTextures['b'] = LoadPiece(ASSET_PIECE_bB, ASSET_PIECE_bB_len);
    pieceTextures['r'] = LoadPiece(ASSET_PIECE_bR, ASSET_PIECE_bR_len);
    pieceTextures['q'] = LoadPiece(ASSET_PIECE_bQ, ASSET_PIECE_bQ_len);
    pieceTextures['k'] = LoadPiece(ASSET_PIECE_bK, ASSET_PIECE_bK_len);

    assetsLoaded = true;
}

void UI::UnloadAssets() {
    if (!assetsLoaded) return;

    UnloadFont(customFont);
    for (auto& pair : pieceTextures) {
        UnloadTexture(pair.second);
    }
    pieceTextures.clear();
    assetsLoaded = false;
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
        DrawTextEx(customFont, statusMessage.c_str(), Vector2{10, (float)GetScreenHeight() - 30}, 20, 1, DARKGRAY);
    }
    
    EndDrawing();
}

void UI::DrawMenu() {
    // Background
    DrawRectangle(0, 0, GetScreenWidth(), GetScreenHeight(), CurTheme().background);

    DrawTextEx(customFont, "LAN CHESS", Vector2{100, 40}, 50, 2, CurTheme().text);

    Vector2 mouse = GetMousePosition();
    
    // Host Button
    Rectangle hostRect = { 100, 120, 200, 60 };
    bool hostHover = CheckCollisionPointRec(mouse, hostRect);
    DrawRectangleRounded(hostRect, 0.3f, 6, hostHover ? SKYBLUE : LIGHTGRAY);

    // Centering Text
    Vector2 textSize = MeasureTextEx(customFont, "HOST GAME", 20, 1);
    DrawTextEx(customFont, "HOST GAME", Vector2{hostRect.x + (hostRect.width - textSize.x)/2, hostRect.y + (hostRect.height - textSize.y)/2}, 20, 1, hostHover ? WHITE : BLACK);
    
    // Input Box
    DrawTextEx(customFont, "Enter Code to Join:", Vector2{100, 210}, 20, 1, CurTheme().text);
    DrawRectangleRounded(Rectangle{ 100, 240, 200, 50 }, 0.2f, 6, RAYWHITE);
    DrawRectangleRoundedLinesEx(Rectangle{ 100, 240, 200, 50 }, 0.2f, 6, 2, CurTheme().text);
    DrawTextEx(customFont, inputCode.c_str(), Vector2{115, 255}, 20, 1, BLACK);
    
    // Join Button
    Rectangle joinRect = { 100, 320, 200, 60 };
    bool joinHover = CheckCollisionPointRec(mouse, joinRect);
    DrawRectangleRounded(joinRect, 0.3f, 6, joinHover ? GREEN : LIGHTGRAY);

    textSize = MeasureTextEx(customFont, "JOIN GAME", 20, 1);
    DrawTextEx(customFont, "JOIN GAME", Vector2{joinRect.x + (joinRect.width - textSize.x)/2, joinRect.y + (joinRect.height - textSize.y)/2}, 20, 1, joinHover ? WHITE : BLACK);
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
        DrawTextEx(customFont, "CHECKMATE!", Vector2{300, 10}, 40, 2, RED);
    } else if (game.IsCheck()) {
        DrawTextEx(customFont, "CHECK!", Vector2{300, 10}, 40, 2, RED);
    }
}

void UI::DrawSidebar(int x, int y, int w, int h) {
    DrawRectangle(x, y, w, h, CurTheme().sidebarBg);
    DrawLine(x, 0, x, h, CurTheme().text);

    int margin = 20;
    int cursorY = y + margin;

    // Info
    DrawTextEx(customFont, "GAME INFO", Vector2{(float)x + margin, (float)cursorY}, 20, 1, CurTheme().text);
    cursorY += 30;
    if (!lobbyCode.empty()) DrawTextEx(customFont, ("Code: " + lobbyCode).c_str(), Vector2{(float)x + margin, (float)cursorY}, 20, 1, BLACK);
    cursorY += 30;
    DrawTextEx(customFont, isLocalWhite ? "Role: WHITE" : "Role: BLACK", Vector2{(float)x + margin, (float)cursorY}, 20, 1, CurTheme().text);
    cursorY += 40;

    // Turn
    bool myTurn = (game.IsWhiteTurn() == isLocalWhite);
    DrawRectangleRounded(Rectangle{(float)x + margin, (float)cursorY, (float)w - 2*margin, 40}, 0.3f, 6, myTurn ? GREEN : LIGHTGRAY);

    const char* turnText = myTurn ? "YOUR TURN" : "WAITING...";
    Vector2 ts = MeasureTextEx(customFont, turnText, 20, 1);
    DrawTextEx(customFont, turnText, Vector2{(float)x + margin + (w - 2*margin - ts.x)/2, (float)cursorY + (40 - ts.y)/2}, 20, 1, WHITE);
    cursorY += 60;

    // Captured Pieces
    DrawTextEx(customFont, "Captured:", Vector2{(float)x + margin, (float)cursorY}, 20, 1, CurTheme().text);
    cursorY += 25;

    std::string capByWhite = game.GetCapturedPieces(true); // Black pieces captured by White
    std::string capByBlack = game.GetCapturedPieces(false); // White pieces captured by Black

    int iconSize = 24;
    int iconGap = 8;

    // Captures by White
    DrawTextEx(customFont, "By White:", Vector2{(float)x + margin, (float)cursorY}, 15, 1, CurTheme().text);
    cursorY += 20;
    int cx = x + margin;
    for (char p : capByWhite) {
        DrawPiece(p, cx, cursorY, iconSize);
        cx += iconSize + iconGap;
        if (cx > x + w - margin - iconSize) { cx = x + margin; cursorY += iconSize + iconGap; }
    }
    cursorY += iconSize + 15;

    // Captures by Black
    DrawTextEx(customFont, "By Black:", Vector2{(float)x + margin, (float)cursorY}, 15, 1, CurTheme().text);
    cursorY += 20;
    cx = x + margin;
    for (char p : capByBlack) {
        DrawPiece(p, cx, cursorY, iconSize);
        cx += iconSize + iconGap;
        if (cx > x + w - margin - iconSize) { cx = x + margin; cursorY += iconSize + iconGap; }
    }
    cursorY += iconSize + 30;

    // Move History
    DrawTextEx(customFont, "History (Last 12):", Vector2{(float)x + margin, (float)cursorY}, 20, 1, CurTheme().text);
    cursorY += 25;
    const auto& history = game.GetMoveHistory();
    int startIdx = 0;
    if (history.size() > 12) startIdx = history.size() - 12;

    for (size_t i = startIdx; i < history.size(); i++) {
        std::string moveStr = std::to_string(i+1) + ". " + history[i];
        DrawTextEx(customFont, moveStr.c_str(), Vector2{(float)x + margin, (float)cursorY}, 20, 1, BLACK);
        cursorY += 22;
    }

    // Theme Button
    DrawRectangleRounded(Rectangle{(float)x + margin, (float)h - 60, (float)w - 2*margin, 40}, 0.3f, 6, LIGHTGRAY);
    std::string themeText = "Theme: " + CurTheme().name;
    ts = MeasureTextEx(customFont, themeText.c_str(), 20, 1);
    DrawTextEx(customFont, themeText.c_str(), Vector2{(float)x + margin + (w - 2*margin - ts.x)/2, (float)h - 60 + (40 - ts.y)/2}, 20, 1, BLACK);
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
        DrawTextEx(customFont, file, Vector2{(float)offsetX + i*cellSize + cellSize/2 - 5, (float)offsetY + boardSize + 5}, 20, 1, BLACK);

        // Vertical Labels (Ranks)
        int r = isFlipped ? (7-i) : i;
        char rank[] = { (char)('8' - r), '\0' };

        DrawTextEx(customFont, rank, Vector2{(float)offsetX - 20, (float)offsetY + i*cellSize + cellSize/2 - 10}, 20, 1, BLACK);
    }
}

void UI::DrawPiece(char piece, int x, int y, int size) {
    if (!assetsLoaded) return;

    auto it = pieceTextures.find(piece);
    if (it != pieceTextures.end()) {
        Texture2D& tex = it->second;
        // Draw centered in cell
        Rectangle src = { 0, 0, (float)tex.width, (float)tex.height };
        Rectangle dest = { (float)x, (float)y, (float)size, (float)size };
        // Small padding
        float padding = size * 0.05f;
        dest.x += padding;
        dest.y += padding;
        dest.width -= padding * 2;
        dest.height -= padding * 2;

        DrawTexturePro(tex, src, dest, Vector2{0,0}, 0.0f, WHITE);
    } else {
        // Fallback if texture missing
        DrawTextEx(customFont, "?", Vector2{(float)x + size/3, (float)y + size/4}, 40, 1, RED);
    }
}
