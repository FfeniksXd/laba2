/******************************************************************************|
 *                             Курс ПО                                         *
 *******************************************************************************
 * File name     : main.cpp                                                    *
 * Language      : CPP                                                         *
 * Programmers   : Машков Никита Артемович                                     *
 * Comment       : Точка входа: окно (на весь экран, можно растягивать) и      *
 *                 игровой цикл с фиксированным шагом логики.                  *
 ******************************************************************************/

#include <iostream>
#include <clocale>
#include "Config.h"
#include "Gfx.h"
#include "Human.h"
#include "Game.h"

using namespace std;

static Game* g_game = nullptr;

// Хук для блокирующих Drag(): перерисовать кадр
static void RedrawFrame()
{
    if (g_game) g_game->Render();
}

LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp)
{
    switch (msg)
    {
    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    case WM_SIZE:
        Gfx::OnResize();
        return 0;
    case WM_ERASEBKGND:
        return 1;                       // фон не стираем - иначе мерцание
    case WM_PAINT:
    {
        PAINTSTRUCT ps;
        BeginPaint(hwnd, &ps);
        Gfx::Present();
        EndPaint(hwnd, &ps);
        return 0;
    }
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

int main()
{
    setlocale(LC_ALL, "Russian");
    SetProcessDPIAware();               // без размытия на экранах с масштабом
    HINSTANCE hInst = GetModuleHandleW(nullptr);

    WNDCLASSW wc = {};
    wc.lpfnWndProc   = WndProc;
    wc.hInstance     = hInst;
    wc.lpszClassName = L"Lab2Window";
    wc.hbrBackground = (HBRUSH)GetStockObject(BLACK_BRUSH);
    wc.hCursor       = LoadCursorW(nullptr, MAKEINTRESOURCEW(32512));   // IDC_ARROW
    RegisterClassW(&wc);

    HWND hwnd = CreateWindowExW(0, L"Lab2Window", L"Lab 2 - Яблоня и птицы",
                                WS_OVERLAPPEDWINDOW,
                                CW_USEDEFAULT, CW_USEDEFAULT, 1280, 760,
                                nullptr, nullptr, hInst, nullptr);
    if (!hwnd) return 1;

    ShowWindow(hwnd, SW_SHOWMAXIMIZED);     // окно растянуто на весь экран
    UpdateWindow(hwnd);

    if (!Gfx::Init(hwnd)) return 2;

    Game game(hwnd);
    g_game = &game;
    RedrawHook = RedrawFrame;

    // ---- Главный цикл: фиксированный шаг логики + один кадр рисования ----
    bool running = true;
    ULONGLONG last = GetTickCount64();
    double acc = 0;

    while (running)
    {
        MSG msg;
        while (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE))
        {
            if (msg.message == WM_QUIT) { running = false; break; }
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
        if (!running) break;

        ULONGLONG now = GetTickCount64();
        acc += (double)(now - last);
        last = now;
        if (acc > 200) acc = 200;       // защита от слишком долгого кадра

        while (acc >= Cfg::TickMs)
        {
            if (!game.Update()) { running = false; break; }
            acc -= Cfg::TickMs;
        }
        if (!running) break;

        game.Render();
        Sleep(1);
    }

    g_game = nullptr;
    RedrawHook = nullptr;
    Gfx::Shutdown();
    DestroyWindow(hwnd);
    return 0;
}
