/******************************************************************************|
 *                             Курс ПО                                         *
 *******************************************************************************
 * File name     : Weapon.cpp                                                  *
 * Language      : CPP                                                         *
 * Programmers   : Машков Никита Артемович                                     *
 * Comment       : Реализация ружья и сети.                                    *
 ******************************************************************************/

#include "Weapon.h"

/*----------------------------------------*/
/*        МЕТОДЫ КЛАССА Net               */
/*----------------------------------------*/
Net::Net(double x, double y, double dirX, double dirY) : Circle((int)x, (int)y, 14)
{
    px = x;
    py = y;
    vx = dirX * 8.0;
    vy = dirY * 8.0;
    life = 35;                      // ~280 пикселей полёта
    color = RGB(240, 230, 150);
    Visible = true;
}

void Net::Update()
{
    if (life <= 0) return;
    px += vx;
    py += vy;
    X = (int)px;
    Y = (int)py;
    life--;
}

/*----------------------------------------*/
/*        МЕТОДЫ КЛАССА Gun               */
/*----------------------------------------*/
Gun::Gun() : Line(0, 0, 16, 0)
{
    ux = 1;
    uy = 0;
    color = RGB(200, 200, 210);
    Visible = true;
}

// Ствол просто направлен туда, куда человек шёл в последний раз
void Gun::Aim(int handX, int handY, int dirX, int dirY)
{
    double len = std::hypot((double)dirX, (double)dirY);
    if (len < 0.5) { dirX = 1; dirY = 0; len = 1; }
    ux = dirX / len;
    uy = dirY / len;
    MoveTo(handX, handY, handX + (int)(ux * 16), handY + (int)(uy * 16));
}

void Gun::Fire(std::vector<std::unique_ptr<Net>>& out)
{
    out.push_back(std::make_unique<Net>(X2, Y2, ux, uy));
}
