/******************************************************************************|
 *                             Курс ПО                                         *
 *******************************************************************************
 * File name     : Buildings.cpp                                               *
 * Language      : CPP                                                         *
 * Programmers   : Машков Никита Артемович                                     *
 * Comment       : Отрисовка зданий и деревьев.                                *
 ******************************************************************************/

#include "Buildings.h"
#include "Util.h"

namespace
{
    // Окно светится, если игрок рядом или на улице темно
    void Window(int l, int t, int r, int b, bool lit)
    {
        if (lit || Gfx::Brightness() < 0.7) Gfx::FillBoxLit(l, t, r, b, RGB(255, 225, 110));
        else                                Gfx::FillBox(l, t, r, b, RGB(120, 150, 175));
    }
}

/*----------------------------------------*/
/*        МЕТОДЫ КЛАССА House             */
/*----------------------------------------*/
House::House(int InitX, int InitY) : Object(InitX, InitY, 70, 52) {}

void House::Draw()
{
    {
        Gfx::Pencil p(RGB(139, 69, 19), 2, RGB(210, 180, 140));
        Rectangle(hdc, X, Y, X + width, Y + height);
        POINT roof[3] = { { X - 6, Y }, { X + width / 2, Y - 24 }, { X + width + 6, Y } };
        Polygon(hdc, roof, 3);
    }
    Window(X + 8, Y + 12, X + 20, Y + 28, lit);
    Window(X + 26, Y + 12, X + 38, Y + 28, lit);
    Gfx::FillBox(X + 46, Y + 22, X + 60, Y + height, RGB(101, 67, 33));
}

/*----------------------------------------*/
/*        МЕТОДЫ КЛАССА Bench             */
/*----------------------------------------*/
Bench::Bench(int InitX, int InitY) : Object(InitX, InitY, 46, 12) {}

void Bench::Draw()
{
    COLORREF wood = RGB(150, 100, 50);
    Gfx::Seg(X, Y, X + width, Y, wood, 3);             // сиденье
    Gfx::Seg(X, Y - 10, X + width, Y - 10, wood, 2);   // спинка
    Gfx::Seg(X + 6, Y, X + 6, Y + height, wood, 2);    // ножки
    Gfx::Seg(X + width - 6, Y, X + width - 6, Y + height, wood, 2);
}

/*----------------------------------------*/
/*        МЕТОДЫ КЛАССА Shop              */
/*----------------------------------------*/
Shop::Shop(int InitX, int InitY) : Object(InitX, InitY, 64, 48) {}

void Shop::Draw()
{
    {
        Gfx::Pencil p(RGB(70, 130, 180), 2, RGB(135, 206, 235));
        Rectangle(hdc, X, Y, X + width, Y + height);
    }
    if (lit || Gfx::Brightness() < 0.7) Gfx::FillBoxLit(X + 4, Y - 15, X + width - 4, Y, RGB(255, 255, 0));   // вывеска горит
    else                                Gfx::FillBox(X + 4, Y - 15, X + width - 4, Y, RGB(170, 160, 60));
    Gfx::Text(X + width / 2, Y - 15, L"МАГАЗИН", Col::Black, Gfx::FontSize::Small, Gfx::Align::Center);
    Gfx::FillBox(X + 24, Y + 18, X + 40, Y + height, RGB(139, 69, 19));
    Window(X + 6, Y + 10, X + 20, Y + 26, lit);
    Window(X + 44, Y + 10, X + 58, Y + 26, lit);
}

/*----------------------------------------*/
/*        МЕТОДЫ КЛАССА Hospital          */
/*----------------------------------------*/
Hospital::Hospital(int InitX, int InitY) : Object(InitX, InitY, 84, 56) {}

void Hospital::Draw()
{
    {
        Gfx::Pencil p(RGB(170, 170, 180), 2, RGB(235, 235, 240));
        Rectangle(hdc, X, Y, X + width, Y + height);
    }
    int cx = X + width / 2, cy = Y + 18;                       // красный крест
    Gfx::FillBox(cx - 3, cy - 10, cx + 3, cy + 10, Col::Red);
    Gfx::FillBox(cx - 10, cy - 3, cx + 10, cy + 3, Col::Red);
    Gfx::FillBox(X + width / 2 - 8, Y + 34, X + width / 2 + 8, Y + height, RGB(90, 140, 200));
    Window(X + 8, Y + 22, X + 22, Y + 36, lit);
    Window(X + width - 22, Y + 22, X + width - 8, Y + 36, lit);
    Gfx::Text(X + width / 2, Y - 16, L"БОЛЬНИЦА", Col::White, Gfx::FontSize::Small, Gfx::Align::Center);
}

/*----------------------------------------*/
/*        МЕТОДЫ КЛАССА AppleTree         */
/*----------------------------------------*/
// Положения яблок в кроне относительно центра кроны
static const int APPLE_POS[Cfg::StartApples][2] = {
    { -28, -10 }, { -10, -24 }, { 14, -20 }, { 30, -4 },
    { -32, 12 },  { -4, -2 },   { 20, 14 },  { -16, 22 }
};

AppleTree::AppleTree(int InitX, int InitY) : Object(InitX, InitY, 10, 12)
{
    apples = Cfg::StartApples;
}

bool AppleTree::TakeApple()
{
    if (apples <= 0) return false;
    apples--;
    return true;
}

void AppleTree::ReturnApple()
{
    if (apples < Cfg::StartApples) apples++;
}

void AppleTree::Reset()
{
    apples = Cfg::StartApples;
}

void AppleTree::Draw()
{
    Gfx::FillBox(X + 1, Y, X + width - 1, Y + height, RGB(100, 65, 30));    // ствол
    Gfx::Oval(CrownX(), CrownY(), 46, 38, RGB(30, 110, 50), RGB(20, 80, 35)); // крона
    for (int i = 0; i < apples; i++)
        Gfx::Oval(CrownX() + APPLE_POS[i][0], CrownY() + APPLE_POS[i][1], 4, 4, Col::Red, RGB(140, 20, 20));
}

/*----------------------------------------*/
/*        МЕТОДЫ КЛАССА Tree              */
/*----------------------------------------*/
Tree::Tree(int InitX, int InitY) : Object(InitX, InitY, 10, 12) {}

void Tree::Draw()
{
    Gfx::FillBox(X + 1, Y, X + width - 1, Y + height, RGB(80, 55, 30));
    Gfx::Oval(X + width / 2, Y - 10, 18, 18, RGB(24, 88, 40), RGB(18, 66, 30));
}

/*----------------------------------------*/
/*        МЕТОДЫ КЛАССА Puddle            */
/*----------------------------------------*/
Puddle::Puddle(int cx, int cy) : Object(cx - 35, cy - 17, 70, 34)
{
    life = Util::RandInt(1800, 3000);        // 30-50 секунд
    Visible = true;
}

// В последние 5 секунд лужа сжимается - высыхает
double Puddle::Scale() const
{
    return life < 300 ? 0.3 + 0.7 * life / 300.0 : 1.0;
}

void Puddle::Draw()
{
    int cx = X + width / 2, cy = Y + height / 2;
    int rx = (int)(width / 2 * Scale());
    int ry = (int)(height / 2 * Scale());
    Gfx::Oval(cx, cy, rx, ry, RGB(70, 130, 200), RGB(40, 90, 160));
    Gfx::Oval(cx - rx / 3, cy - ry / 3, rx / 4 + 1, ry / 4 + 1, RGB(150, 200, 240), RGB(150, 200, 240));   // блик
}

bool Puddle::Contains(int px, int py) const
{
    double rx = width / 2 * Scale();
    double ry = height / 2 * Scale();
    double dx = (px - (X + width / 2)) / rx;
    double dy = (py - (Y + height / 2)) / ry;
    return dx * dx + dy * dy <= 1.0;
}