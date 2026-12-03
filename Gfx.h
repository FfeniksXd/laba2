/******************************************************************************|
 *                             Курс ПО                                         *
 *******************************************************************************
 * File name     : Gfx.h                                                       *
 * Language      : CPP                                                         *
 * Programmers   : Машков Никита Артемович                                     *
 * Comment       : Графика. Кадр рисуется во внеэкранный буфер (нет мерцания)  *
 *                 и растягивается на окно с сохранением пропорций.            *
 ******************************************************************************/

#pragma once
#include "Config.h"
#include <string>

// Глобальный контекст устройства (по условию задания). Теперь это контекст
// внеэкранного буфера, поэтому все Show()/Draw() рисуют "за кадром".
extern HDC hdc;

namespace Gfx
{
    enum class FontSize { Small = 0, Normal = 1, Big = 2 };
    enum class Align    { Left, Center };

    // Выбирает перо и кисть, а в деструкторе возвращает старые и удаляет свои
    // (исправляет утечки GDI из первой версии).
    class Pencil
    {
    public:
        Pencil(COLORREF line, int width, COLORREF fill);   // с заливкой
        Pencil(COLORREF line, int width);                  // без заливки
        ~Pencil();
        Pencil(const Pencil&) = delete;
        Pencil& operator=(const Pencil&) = delete;
    private:
        HPEN   pen_;
        HBRUSH brush_;
        HPEN   oldPen_;
        HBRUSH oldBrush_;
        bool   ownBrush_;
    };

    bool Init(HWND hwnd);
    void Shutdown();
    void OnResize();
    void BeginFrame();      // очистка и фон

    // Освещение и туман: применяются ко всем цветам кадра (кроме текста)
    void     SetAtmosphere(double brightness, double fog);
    COLORREF Shade(COLORREF c);
    double   Brightness();
    void Present();         // вывод буфера в окно

    void FillBox (int l, int t, int r, int b, COLORREF c);
    void FillBoxLit(int l, int t, int r, int b, COLORREF c);   // светится: ночью не темнеет
    void Seg     (int x1, int y1, int x2, int y2, COLORREF c, int w = 1);
    void Oval    (int cx, int cy, int rx, int ry, COLORREF fill, COLORREF line);
    void Text    (int x, int y, const std::wstring& s, COLORREF c,
                  FontSize f = FontSize::Normal, Align a = Align::Left);
}