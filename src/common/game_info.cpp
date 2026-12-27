#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <atomic>
#include "app/app.h"
#include "app/panel.h"
#include "core/input.h"
#include "game_names.h"

namespace {
// Only the game window feeds these states. The guest polls from another thread.
std::atomic_bool keys[256]{};
std::atomic<ULONGLONG> taps[256]{};
bool Message(void* hwnd, uint32_t msg, uintptr_t wp, intptr_t lp, intptr_t* result) {
    if (msg == WM_KILLFOCUS) {
        for (auto& key : keys) key = false;
        for (auto& until : taps) until = 0;
    }
    if (msg == WM_KEYUP && wp < 256) keys[wp] = false;
    if (app::panel::Message(hwnd, msg, wp, lp, result)) return true;
    if (msg == WM_KEYDOWN && wp < 256) {
        // A quick tap can begin and end between the game's 30 Hz polls.
        if (!keys[wp].exchange(true)) taps[wp] = GetTickCount64() + 65;
    }
    return false;
}

void PlayerInput(int port, input::Pad& pad) {
    if (port == input::KeyboardPort()) {
        static constexpr struct { int key; input::Button mask; } buttons[] = {
            {VK_UP,input::kDpadUp}, {VK_DOWN,input::kDpadDown},
            {VK_LEFT,input::kDpadLeft}, {VK_RIGHT,input::kDpadRight},
            {VK_RETURN,input::kStart}, {VK_BACK,input::kBack},
            {'J',input::kX}, {'I',input::kY}, {'K',input::kA}, {'L',input::kB},
            {'Q',input::kLeftShoulder}, {'E',input::kRightShoulder},
            {'C',input::kLeftThumb}, {'V',input::kRightThumb}
        };
        const auto now = GetTickCount64();
        for (auto b : buttons) if (keys[b.key] || now < taps[b.key]) pad.buttons |= b.mask;
        if (keys[VK_SHIFT]) pad.left_trigger = 255;
        if (keys[VK_SPACE]) pad.right_trigger = 255;
        auto stick = [](int16_t& x, int16_t& y, int dx, int dy) {
            if (!dx && !dy) return;
            int scale = dx && dy ? 23170 : 32767;
            x = int16_t(dx * scale);
            y = int16_t(dy * scale);
        };
        stick(pad.lx, pad.ly, keys['D'] - keys['A'], keys['W'] - keys['S']);
        stick(pad.rx, pad.ry, keys[VK_NUMPAD6] - keys[VK_NUMPAD4],
              keys[VK_NUMPAD8] - keys[VK_NUMPAD2]);
    }
    app::panel::Pad(port, pad);
}
}

// what the runtime asks of the game; strings must be set, hooks may stay null
// GAME_TITLE, GAME_EXE and GAME_XEX come from config/game.toml, L"" makes them wide
const app::GameInfo app::kGame = {
    .title = L"" GAME_TITLE " - XEX Recomp",        // window and splash
    .short_title = L"" GAME_TITLE " - XEX Recomp",  // message boxes
    .name = L"" GAME_EXE,                 // window classes, crash dumps, handover event
    .log = GAME_EXE,                      // log file prefix
    .settings = "settings.toml",          // settings file beside the exe
    .splash = L"splash",                  // optional splash.png or splash.bmp beside the exe
    .missing = L"Put one Fight Night Champion .zar archive or your complete extracted game "
               L"(default.xex and its folders) inside assets, then launch again.",
    .images = {{GAME_XEX, GAME_EXE}},     // each recompiled xex and its exe, for title launches
    .options = {},                        // game settings kept in the settings file
    .load = nullptr,                      // reads more from the settings file's toml::table
    .save = nullptr,                      // writes more into it
    .init = nullptr,                      // after the settings load, before the window and boot
    .loaded = nullptr,                    // image in memory, before its entry point runs
    .window = nullptr,                    // the game window is up
    .message = Message,
    .ui = app::panel::Draw,               // ImGui drawing each frame, the settings panel on F10
    .pad = PlayerInput,
    .rumble = nullptr,                    // changes a rumble before it is set
    .achievements = app::panel::ShowAchievements,  // the list the game asks the console for
    .sign_in = app::panel::ShowSignIn,    // asks for a profile name when the game wants one signed in
    .message_box = app::panel::ShowMessageBox,  // the questions it asks through the console
    .type_text = app::panel::ShowKeyboard,      // the text it asks for
    .font = nullptr,                      // reads a .ttf from the game's files for the F10 panel
    .picture_font = nullptr,              // or its letters as a picture
    .compiler_colours = {},               // first start compiler window, 0xFFRRGGBB as the F10 menu; 0 the default
    .keyboard = true,
};
