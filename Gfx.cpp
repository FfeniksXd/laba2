/******************************************************************************|
 *                             Курс ПО                                         *
 *******************************************************************************
 * File name     : Gfx.cpp                                                     *
 * Language      : CPP                                                         *
 * Programmers   : Машков Никита Артемович                                     *
 * Comment       : Реализация графики: буфер, примитивы, текст.                *
 ******************************************************************************/

#include "Gfx.h"
#include <algorithm>

HDC hdc = nullptr;

namespace
{
    HWND    g_hwnd = nullptr;
    HDC     g_mem = nullptr;
    HBITMAP g_bmp = nullptr;
    HBITMAP g_oldBmp = nullptr;
    HFONT   g_fonts[3] = { nullptr, nullptr, nullptr };
    RECT    g_dest = { 0, 0, 0, 0 };

    HFONT MakeFont(int height)
    {
        return CreateFontW(height, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
                           DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                           ANTIALIASED_QUALITY, DEFAULT_PITCH | FF_SWISS, L"Segoe UI");
    }
}

/*----------------------------------------*/
/*        КЛАСС Pencil                    */
/*----------------------------------------*/
Gfx::Pencil::Pencil(COLORREF line, int width, COLORREF fill)
{
    pen_ = CreatePen(PS_SOLID, width, Shade(line));
    brush_ = CreateSolidBrush(Shade(fill));
    ownBrush_ = true;
    oldPen_ = (HPEN)SelectObject(hdc, pen_);
    oldBrush_ = (HBRUSH)SelectObject(hdc, brush_);
}

Gfx::Pencil::Pencil(COLORREF line, int width)
{
    pen_ = CreatePen(PS_SOLID, width, Shade(line));
    brush_ = (HBRUSH)GetStockObject(NULL_BRUSH);
    ownBrush_ = false;
    oldPen_ = (HPEN)SelectObject(hdc, pen_);
    oldBrush_ = (HBRUSH)SelectObject(hdc, brush_);
}

Gfx::Pencil::~Pencil()
{
    SelectObject(hdc, oldPen_);
    SelectObject(hdc, oldBrush_);
    DeleteObject(pen_);
    if (ownBrush_) DeleteObject(brush_);
}

/*----------------------------------------*/
/*        БУФЕР И ВЫВОД В ОКНО            */
/*----------------------------------------*/
bool Gfx::Init(HWND hwnd)
{
    g_hwnd = hwnd;
    HDC win = GetDC(hwnd);
    g_mem = CreateCompatibleDC(win);
    g_bmp = CreateCompatibleBitmap(win, Cfg::WorldW, Cfg::WorldH);
    ReleaseDC(hwnd, win);
    if (!g_mem || !g_bmp) return false;

    g_oldBmp = (HBITMAP)SelectObject(g_mem, g_bmp);
    hdc = g_mem;
    SetBkMode(g_mem, TRANSPARENT);

    g_fonts[0] = MakeFont(13);
    g_fonts[1] = MakeFont(17);
    g_fonts[2] = MakeFont(36);

    OnResize();
    return true;
}

void Gfx::Shutdown()
{
    for (int i = 0; i < 3; i++)
        if (g_fonts[i]) { DeleteObject(g_fonts[i]); g_fonts[i] = nullptr; }
    if (g_mem)
    {
        SelectObject(g_mem, g_oldBmp);
        DeleteObject(g_bmp);
        DeleteDC(g_mem);
    }
    g_mem = nullptr; g_bmp = nullptr; hdc = nullptr;
}

// Считает, в какую область окна растягивать картинку (чёрные поля по краям)
void Gfx::OnResize()
{
    if (!g_hwnd) return;
    RECT rc;
    GetClientRect(g_hwnd, &rc);
    int cw = rc.right, ch = rc.bottom;
    if (cw <= 0 || ch <= 0) { g_dest = RECT{ 0, 0, 0, 0 }; return; }

    double s = std::min((double)cw / Cfg::WorldW, (double)ch / Cfg::WorldH);
    int dw = (int)(Cfg::WorldW * s);
    int dh = (int)(Cfg::WorldH * s);
    g_dest.left = (cw - dw) / 2;
    g_dest.top = (ch - dh) / 2;
    g_dest.right = g_dest.left + dw;
    g_dest.bottom = g_dest.top + dh;
}

void Gfx::BeginFrame()
{
    FillBox(0, 0, Cfg::WorldW, Cfg::WorldH, Col::Ground);
    FillBox(0, 340, Cfg::WorldW, 384, Col::Path);       // тропинка
}

void Gfx::Present()
{
    int dw = g_dest.right - g_dest.left;
    int dh = g_dest.bottom - g_dest.top;
    if (!g_mem || dw <= 0 || dh <= 0) return;

    HDC win = GetDC(g_hwnd);
    RECT rc;
    GetClientRect(g_hwnd, &rc);
    HBRUSH black = (HBRUSH)GetStockObject(BLACK_BRUSH);

    RECT l = { 0, 0, g_dest.left, rc.bottom };
    RECT r = { g_dest.right, 0, rc.right, rc.bottom };
    RECT t = { 0, 0, rc.right, g_dest.top };
    RECT b = { 0, g_dest.bottom, rc.right, rc.bottom };
    FillRect(win, &l, black);
    FillRect(win, &r, black);
    FillRect(win, &t, black);
    FillRect(win, &b, black);

    SetStretchBltMode(win, COLORONCOLOR);
    StretchBlt(win, g_dest.left, g_dest.top, dw, dh,
               g_mem, 0, 0, Cfg::WorldW, Cfg::WorldH, SRCCOPY);
    ReleaseDC(g_hwnd, win);
}

/*----------------------------------------*/
/*        ПРИМИТИВЫ                       */
/*----------------------------------------*/
/*----------------------------------------*/
/*        ОСВЕЩЕНИЕ И ТУМАН               */
/*----------------------------------------*/
static double g_bright = 1.0;     // 1 - день, меньше - темнее
static double g_fog = 0.0;        // 0 - нет тумана, больше - цвета бледнее

void Gfx::SetAtmosphere(double brightness, double fog)
{
    g_bright = brightness;
    g_fog = fog;
}

double Gfx::Brightness()
{
    return g_bright;
}

// Туман смешивает цвет с серым, затем всё затемняется по времени суток
COLORREF Gfx::Shade(COLORREF c)
{
    double r = GetRValue(c), g = GetGValue(c), b = GetBValue(c);
    r = (r + (190.0 - r) * g_fog) * g_bright;
    g = (g + (190.0 - g) * g_fog) * g_bright;
    b = (b + (190.0 - b) * g_fog) * g_bright;
    return RGB((int)r, (int)g, (int)b);
}

static void RawFill(int l, int t, int r, int b, COLORREF c)
{
    RECT rc = { l, t, r, b };
    HBRUSH br = CreateSolidBrush(c);
    FillRect(hdc, &rc, br);
    DeleteObject(br);
}

void Gfx::FillBox(int l, int t, int r, int b, COLORREF c)
{
    RawFill(l, t, r, b, Shade(c));
}

void Gfx::FillBoxLit(int l, int t, int r, int b, COLORREF c)
{
    RawFill(l, t, r, b, c);
}

void Gfx::Seg(int x1, int y1, int x2, int y2, COLORREF c, int w)
{
    Pencil p(c, w);
    MoveToEx(hdc, x1, y1, NULL);
    LineTo(hdc, x2, y2);
}

void Gfx::Oval(int cx, int cy, int rx, int ry, COLORREF fill, COLORREF line)
{
    Pencil p(line, 1, fill);
    Ellipse(hdc, cx - rx, cy - ry, cx + rx, cy + ry);
}

void Gfx::Text(int x, int y, const std::wstring& s, COLORREF c, FontSize f, Align a)
{
    HFONT old = (HFONT)SelectObject(hdc, g_fonts[(int)f]);
    SetTextAlign(hdc, TA_TOP | (a == Align::Left ? TA_LEFT : TA_CENTER));
    SetTextColor(hdc, Col::Black);                       // тень для читаемости
    TextOutW(hdc, x + 1, y + 1, s.c_str(), (int)s.size());
    SetTextColor(hdc, c);
    TextOutW(hdc, x, y, s.c_str(), (int)s.size());
    SelectObject(hdc, old);
}