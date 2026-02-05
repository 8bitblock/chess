#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOGDI
#define NOUSER
#endif

#include <iostream>
#include <thread>
#include <chrono>
#include "game.h"
#include "network.h"
#include "utils.h"
#include "ui.h"

#ifdef USE_RAYLIB
#include "raylib.h"

void RunGame() {
    InitWindow(800, 600, "LAN Chess P2P");
    SetTargetFPS(60);
    
    Game game;
    UI ui(game);
    ui.Init(); // Initialize UI (load assets)
    NetworkManager net;
    
    ui.onHostClick = [&]() {
        std::string code;
        // Try port 8888
        if (net.Host(8888, code)) {
            ui.SetLobbyCode(code);
            ui.SetStatusMessage("Hosting... Code: " + code);
            ui.SetLocalPlayerWhite(true);
            ui.SetScreen(UI::GAME);
        } else {
            ui.SetStatusMessage("Failed to Host (Port 8888 in use?)");
        }
    };
    
    ui.onJoinClick = [&](std::string code) {
        ui.SetStatusMessage("Connecting...");
        // Force draw
        BeginDrawing();
        ClearBackground(RAYWHITE);
        DrawText("Connecting...", 350, 280, 20, BLACK);
        EndDrawing();
        
        if (net.Join(code)) {
            ui.SetStatusMessage("Connected!");
            ui.SetLocalPlayerWhite(false);
            ui.SetScreen(UI::GAME);
            ui.SetLobbyCode(code);
        } else {
            ui.SetStatusMessage("Failed to Join!");
        }
    };
    
    ui.onMoveMade = [&](std::string move) {
        if (game.ApplyMove(move)) {
            net.SendMove(move);
        }
    };
    
    net.OnMoveReceived = [&](std::string move) {
        game.ApplyMove(move);
    };
    
    net.OnConnect = [&](bool success) {
        if (!success) ui.SetStatusMessage("Disconnected.");
        else ui.SetStatusMessage("Connected.");
    };

    while (!WindowShouldClose()) {
        net.Update();
        ui.Update();
        ui.Draw();
    }
    
    CloseWindow();
}
#endif

// --- Testing Functions ---

void RunHeadlessTest() {
    std::cout << "Running Headless Logic Test..." << std::endl;
    Game game;
    game.Init();
    // Fool's Mate
    if (!game.ApplyMove("f2f3")) return;
    if (!game.ApplyMove("e7e5")) return;
    if (!game.ApplyMove("g2g4")) return;
    if (!game.ApplyMove("d8h4")) return;
    if (game.IsCheckmate()) std::cout << "Checkmate detected! Test PASSED." << std::endl;
    else std::cout << "Checkmate NOT detected! Test FAILED." << std::endl;
}

void RunNetworkHost() {
    NetworkManager net;
    std::string code;
    if (net.Host(8888, code)) {
        std::cout << "HOST_CODE:" << code << std::endl;
        while (!net.IsConnected()) {
            net.Update();
            std::this_thread::sleep_for(std::chrono::milliseconds(100));
        }
        std::cout << "HOST_CONNECTED" << std::endl;
        net.SendMove("HOST_GREETING");
        bool received = false;
        net.OnMoveReceived = [&](std::string msg) { received = true; };
        while (!received) { net.Update(); std::this_thread::sleep_for(std::chrono::milliseconds(10)); }
    }
}

void RunNetworkJoin(std::string code) {
    NetworkManager net;
    std::this_thread::sleep_for(std::chrono::milliseconds(500));
    if (net.Join(code)) {
        std::cout << "CLIENT_CONNECTED" << std::endl;
        net.SendMove("CLIENT_HELLO");
        bool received = false;
        net.OnMoveReceived = [&](std::string msg) { received = true; };
        while (!received) { net.Update(); std::this_thread::sleep_for(std::chrono::milliseconds(10)); }
    }
}

void RunNetworkLocal() {
    std::thread hostThread([](){ RunNetworkHost(); });
    std::this_thread::sleep_for(std::chrono::seconds(1));
    std::string code = LobbyCodec::Encode("127.0.0.1", 8888);
    std::thread clientThread([code](){ RunNetworkJoin(code); });
    hostThread.join();
    clientThread.join();
}

int main(int argc, char* argv[]) {
    try {
        if (argc > 1) {
            std::string mode = argv[1];
            if (mode == "--host") { RunNetworkHost(); return 0; }
            if (mode == "--join") { RunNetworkJoin(argv[2]); return 0; }
            if (mode == "--local") { RunNetworkLocal(); return 0; }
            if (mode == "--logic") { RunHeadlessTest(); return 0; }
        }

        std::cout << "Starting LAN Chess..." << std::endl;
#ifdef HEADLESS
        std::cout << "Mode: HEADLESS (Explicitly defined)" << std::endl;
        RunHeadlessTest();
#else
    #ifdef USE_RAYLIB
        std::cout << "Mode: GUI (Raylib)" << std::endl;
        RunGame();
    #else
        std::cout << "Mode: HEADLESS (Fallback - USE_RAYLIB not defined)" << std::endl;
        std::cout << "Verify that Raylib was fetched and built correctly in CMake." << std::endl;
        RunHeadlessTest();
    #endif
#endif
    } catch (const std::exception& e) {
        std::cerr << "Fatal Error: " << e.what() << std::endl;
        std::cout << "Press Enter to exit...";
        std::cin.get();
        return 1;
    } catch (...) {
        std::cerr << "Unknown Fatal Error occurred." << std::endl;
        std::cout << "Press Enter to exit...";
        std::cin.get();
        return 1;
    }

    // Pause before closing to allow reading logs/output
    std::cout << "Application finished. Press Enter to exit..." << std::endl;
    std::cin.get();

    return 0;
}
