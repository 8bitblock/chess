#pragma once
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOGDI
#define NOUSER
#endif

#include "game.h"
#include <string>
#include <functional>
#include <vector>
#include <map>

#ifdef USE_RAYLIB
#include "raylib.h"
#else
// Mock Raylib for headless compile if needed
struct Color { unsigned char r, g, b, a; };
struct Texture2D { unsigned int id; int width; int height; int mipmaps; int format; };
struct Font { int baseSize; int glyphCount; int glyphPadding; void *texture; void *recs; void *glyphs; };
#endif

class UI {
public:
    UI(Game& game);
    ~UI(); // Added destructor for cleanup
    void Init();
    void Update();
    void Draw();

    enum Screen { MENU, GAME };
    void SetScreen(Screen s);
    Screen GetScreen() const { return currentScreen; }

    void SetLobbyCode(const std::string& code);
    void SetStatusMessage(const std::string& msg);
    void SetLocalPlayerWhite(bool isWhite);
    
    // Callbacks
    std::function<void()> onHostClick;
    std::function<void(std::string)> onJoinClick;
    std::function<void(std::string)> onMoveMade; // "e2e4"

    // Helper to convert mouse to move
    // void OnMouseClick(int x, int y);

private:
    Game& game;
    Screen currentScreen;
    std::string lobbyCode;
    std::string statusMessage;
    
    // Local Player State
    bool isLocalWhite;

    // Menu Input
    std::string inputCode; // Buffer for Join Code
    
    // Game Interaction
    int selectedSquare; // -1 if none
    bool isFlipped; // Derived from isLocalWhite usually
    
    // Assets
    std::map<char, Texture2D> pieceTextures;
    Font customFont;
    bool assetsLoaded;

    void LoadAssets();
    void UnloadAssets();

    void DrawMenu();
    void DrawGame();
    void DrawBoard();
    void DrawSidebar(int x, int y, int w, int h);
    void DrawPiece(char piece, int x, int y, int cellSize);
    
    struct Theme {
        std::string name;
        Color background;
        Color lightSquare;
        Color darkSquare;
        Color highlight;
        Color sidebarBg;
        Color text;
    };

    std::vector<Theme> themes;
    int currentTheme;

    // Helper to get current theme
    const Theme& CurTheme() const { return themes[currentTheme]; }

    static const int SIDEBAR_WIDTH = 300;
};
