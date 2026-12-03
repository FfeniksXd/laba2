/******************************************************************************|
 *                             Курс ПО                                         *
 *******************************************************************************
 * File name     : Bird.cpp                                                    *
 * Language      : CPP                                                         *
 * Programmers   : Машков Никита Артемович                                     *
 * Comment       : Реализация птиц (конечный автомат поведения).               *
 ******************************************************************************/

#include "Bird.h"
#include "Util.h"
#include <algorithm>

namespace
{
    const double NoticeDist = 200;   // с такого расстояния птица замечает яблоню
}

/*----------------------------------------*/
/*        МЕТОДЫ КЛАССА Bird              */
/*----------------------------------------*/
Bird::Bird(double x, double y, int sz, int rw) : Point((int)x, (int)y)
{
    fx = x;
    fy = y;
    size = sz;
    reward = rw;
    state = BirdState::Wander;
    timer = 0;
    flap = Util::RandInt(0, 20);
    noticeCd = 0;
    hitCd = 0;
    targetX = targetY = 0;
    fleeX = fleeY = 0;
    cruise = 2.0;
    carrying = false;
    faceRight = true;
    Visible = true;
    NewWaypoint();
}

void Bird::NewWaypoint()
{
    wpX = Util::RandReal(60, Cfg::WorldW - 60);
    wpY = Util::RandReal(50, Cfg::WorldH - 140);
}

// Летит к точке; возвращает расстояние, которое было до цели
double Bird::MoveToward(double tx, double ty, double speed)
{
    double dx = tx - fx, dy = ty - fy;
    double d = std::hypot(dx, dy);
    if (d > 0.001)
    {
        double step = std::min(speed, d);
        fx += dx / d * step;
        fy += dy / d * step;
        if (dx > 0.3) faceRight = true;
        else if (dx < -0.3) faceRight = false;
    }
    return d;
}

// Птица испугалась игрока и улетает от него
void Bird::StartFlee(const BirdContext& c)
{
    double dx = fx - c.playerX, dy = fy - c.playerY;
    double d = std::hypot(dx, dy);
    if (d < 1) { dx = 1; dy = 0; d = 1; }
    fleeX = dx / d;
    fleeY = dy / d;
    timer = 90;
    state = BirdState::Fleeing;
}

// Выбирает ближайший край экрана, чтобы улететь с яблоком
void Bird::ChooseExit()
{
    double l = fx, r = Cfg::WorldW - fx, t = fy, b = Cfg::WorldH - fy;
    double m = std::min(std::min(l, r), std::min(t, b));
    if (m == l)      { targetX = -80;               targetY = fy; }
    else if (m == r) { targetX = Cfg::WorldW + 80;  targetY = fy; }
    else if (m == t) { targetX = fx;                targetY = -80; }
    else             { targetX = fx;                targetY = Cfg::WorldH + 80; }
}

bool Bird::CanHurt() const
{
    return hitCd == 0 && (state == BirdState::Wander || state == BirdState::ToTree ||
                          state == BirdState::Dive   || state == BirdState::Leaving);
}

void Bird::OnHitPlayer()
{
    hitCd = 60;
    if (state == BirdState::Dive) { state = BirdState::Wander; NewWaypoint(); }
}

void Bird::Update(const BirdContext& c)
{
    flap++;
    if (noticeCd > 0) noticeCd--;
    if (hitCd > 0) hitCd--;

    double playerDist = Util::Dist(fx, fy, c.playerX, c.playerY);
    double crownX = c.tree->CrownX(), crownY = c.tree->CrownY();

    switch (state)
    {
    case BirdState::Wander:
        // летает случайно между точками
        if (MoveToward(wpX, wpY, cruise) < 12) NewWaypoint();
        // заметила яблоню с яблоками - летит прямо к ней
        if (c.tree->Apples() > 0 && noticeCd == 0 &&
            Util::Dist(fx, fy, crownX, crownY) < NoticeDist * c.noticeScale)
        {
            targetX = crownX + Util::RandReal(-25, 25);
            targetY = crownY + Util::RandReal(-20, 20);
            state = BirdState::ToTree;
        }
        else OnWander(c);
        break;

    case BirdState::ToTree:
        if (c.tree->Apples() == 0) { state = BirdState::Wander; NewWaypoint(); break; }
        if (playerDist < c.scareRadius) { StartFlee(c); break; }
        if (MoveToward(targetX, targetY, cruise * 1.5) < 5)
        {
            state = BirdState::Sitting;
            timer = Util::RandInt(150, 240);
        }
        break;

    case BirdState::Sitting:
        if (playerDist < c.scareRadius) { StartFlee(c); break; }     // игрок прогнал
        if (--timer <= 0)
        {
            if (c.tree->TakeApple()) { carrying = true; ChooseExit(); state = BirdState::Leaving; }
            else { state = BirdState::Wander; NewWaypoint(); }
        }
        break;

    case BirdState::Leaving:
        MoveToward(targetX, targetY, cruise * 1.6);
        if (fx < -60 || fx > Cfg::WorldW + 60 || fy < -60 || fy > Cfg::WorldH + 60)
            state = BirdState::Dead;                                 // улетела - яблоко потеряно
        break;

    case BirdState::Fleeing:
        fx += fleeX * 3.2;
        fy += fleeY * 3.2;
        faceRight = fleeX > 0;
        if (--timer <= 0) { state = BirdState::Wander; noticeCd = 240; NewWaypoint(); }
        break;

    case BirdState::Dive:
        if (MoveToward(targetX, targetY, 5.5) < 8 || --timer <= 0)
        {
            state = BirdState::Wander;
            NewWaypoint();
        }
        break;

    case BirdState::Dead:
        break;
    }

    if (state != BirdState::Leaving)
    {
        fx = std::max(-50.0, std::min(fx, Cfg::WorldW + 50.0));
        fy = std::max(-50.0, std::min(fy, Cfg::WorldH - 30.0));
    }
    Sync();
}

void Bird::Draw()
{
    if (state == BirdState::Dead) return;

    int s = size;
    int dir = faceRight ? 1 : -1;
    COLORREF body = BodyColor();

    // крыло: машет, пока птица летит, и сложено, когда сидит
    int wingY = (state == BirdState::Sitting || (flap / 8) % 2 == 0) ? s / 2 : -s;
    Gfx::Seg(X, Y, X - dir * s / 2, Y + wingY, Col::Black, 2);

    Gfx::Oval(X, Y, s, (int)(s * 0.6) + 1, body, Col::Black);                        // туловище
    Gfx::Oval(X + dir * s, Y - s / 2, s / 2 + 1, s / 2 + 1, body, Col::Black);       // голова
    Gfx::Seg(X + dir * (s + s / 2), Y - s / 2, X + dir * (s * 2), Y - s / 2 + 2,
             RGB(255, 170, 40), 2);                                                  // клюв

    if (carrying)
        Gfx::Oval(X, Y + s, 4, 4, Col::Red, RGB(140, 20, 20));                       // яблоко в лапах
}

/*----------------------------------------*/
/*        МЕТОДЫ КЛАССА Sparrow           */
/*----------------------------------------*/
Sparrow::Sparrow(double x, double y) : Bird(x, y, 7, 5)
{
    cruise = 2.4;
}

/*----------------------------------------*/
/*        МЕТОДЫ КЛАССА Crow              */
/*----------------------------------------*/
Crow::Crow(double x, double y) : Bird(x, y, 11, 10)
{
    cruise = 1.8;
    attackTimer = Util::RandInt(150, 300);
}

void Crow::OnWander(const BirdContext& c)
{
    attackTimer -= c.night ? 2 : 1;          // ночью таймер атаки бежит вдвое быстрее
    if (attackTimer > 0) return;
    attackTimer = Util::RandInt(250, 400);

    // если игрок рядом - бросается на него
    if (Util::Dist(fx, fy, c.playerX, c.playerY) < 500)
    {
        targetX = c.playerX;
        targetY = c.playerY;
        timer = 70;
        state = BirdState::Dive;
    }
}