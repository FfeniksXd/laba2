/******************************************************************************|
 *                             Курс ПО                                         *
 *******************************************************************************
 * File name     : Items.cpp                                                   *
 * Language      : CPP                                                         *
 * Programmers   : Машков Никита Артемович                                     *
 * Comment       : Реализация падающих предметов.                              *
 ******************************************************************************/

#include "Items.h"

/*----------------------------------------*/
/*        МЕТОДЫ КЛАССА Item              */
/*----------------------------------------*/
Item::Item(int x, int ground, int hw, int hh, int lifetime) : Point(x, -20)
{
    fy = -20;
    groundY = ground;
    falling = true;
    life = lifetime;
    halfW = hw;
    halfH = hh;
    Visible = true;
}

void Item::Update()
{
    if (falling)
    {
        fy += 5;
        if (fy >= groundY) { fy = groundY; falling = false; }
        Y = (int)fy;
    }
    else if (life > 0) life--;
}

void Item::Draw()
{
    if (falling)
        Gfx::Oval(X, groundY, halfW, halfH / 2 + 1, RGB(18, 36, 22), RGB(18, 36, 22));   // тень там, куда упадёт
    else if (life < 180 && (life / 10) % 2 == 0)
        return;                                                                         // скоро исчезнет - мигает
    DrawBody();
}

/*----------------------------------------*/
/*        МЕТОДЫ КЛАССА Rock              */
/*----------------------------------------*/
Rock::Rock(int x, int ground) : Item(x, ground, 9, 6, 2400) {}

bool Rock::OnTouch(Player& p, std::wstring& msg)
{
    int dmg = falling ? 10 : 5;
    if (!p.TakeDamage(dmg)) return false;       // игрок ещё неуязвим после прошлого удара

    if (falling) p.HurtAt(X, Y);                // куда попал, та часть тела и краснеет
    else         p.HurtLeg(X);                  // споткнулся - пострадала нога

    msg = falling ? L"Камень упал на вас! -10 HP" : L"Вы споткнулись о камень! -5 HP";
    return falling;                             // упавший камень разбивается, лежащий остаётся
}

void Rock::DrawBody() const
{
    Gfx::Oval(X, Y, halfW, halfH, RGB(125, 125, 130), RGB(70, 70, 75));
    Gfx::Oval(X - 3, Y - 2, 3, 2, RGB(165, 165, 170), RGB(165, 165, 170));
}

/*----------------------------------------*/
/*        МЕТОДЫ КЛАССА Medkit            */
/*----------------------------------------*/
Medkit::Medkit(int x, int ground) : Item(x, ground, 8, 8, 900) {}

bool Medkit::OnTouch(Player& p, std::wstring& msg)
{
    if (p.S().hp >= Cfg::MaxHp) return false;   // здоровье полное - аптечка подождёт

    p.Heal(25);
    msg = L"Аптечка! +25 HP";
    return true;
}

void Medkit::DrawBody() const
{
    Gfx::FillBox(X - 8, Y - 8, X + 8, Y + 8, Col::White);
    Gfx::FillBox(X - 2, Y - 6, X + 2, Y + 6, Col::Red);
    Gfx::FillBox(X - 6, Y - 2, X + 6, Y + 2, Col::Red);
}