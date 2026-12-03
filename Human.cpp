/******************************************************************************|
 *                             Курс ПО                                         *
 *******************************************************************************
 * File name     : Human.cpp                                                   *
 * Language      : CPP                                                         *
 * Programmers   : Машков Никита Артемович                                     *
 * Created       : 22.11.2025                                                  *
 * Last Revision : 22.11.2025                                                  *
 * Comment       : Реализация базовых графических классов и человечков.        *
 ******************************************************************************/

#include "Human.h"
#include <iostream>
#include <functional>
using namespace std;

void (*RedrawHook)() = nullptr;

namespace
{
    // Общий цикл буксировки для всех классов (раньше был скопирован 4 раза)
    void DragLoop(int step, const function<void(int, int)>& mover)
    {
        while (true)
        {
            if (KEY_DOWN(VK_ESCAPE)) break;

            int dx = 0, dy = 0;
            if (KEY_DOWN(VK_LEFT))  dx = -step;
            if (KEY_DOWN(VK_RIGHT)) dx = step;
            if (KEY_DOWN(VK_UP))    dy = -step;
            if (KEY_DOWN(VK_DOWN))  dy = step;

            if (dx != 0 || dy != 0)
            {
                mover(dx, dy);
                if (RedrawHook) RedrawHook();
            }
            Sleep(30);
        }
    }
}

/*----------------------------------------*/
/*        МЕТОДЫ КЛАССА Location          */
/*----------------------------------------*/
Location::Location(int InitX, int InitY)
{
    X = InitX;
    Y = InitY;
}

/*----------------------------------------*/
/*        МЕТОДЫ КЛАССА Point             */
/*----------------------------------------*/
Point::Point(int InitX, int InitY) : Location(InitX, InitY)
{
    Visible = false;
}

void Point::Draw()
{
    Gfx::FillBox(X, Y, X + 2, Y + 2, Col::White);
}

void Point::Show()
{
    Visible = true;
    Draw();
}

void Point::Hide()
{
    // буфер очищается каждый кадр, поэтому стирать ничего не нужно
    Visible = false;
}

void Point::MoveTo(int NewX, int NewY)
{
    X = NewX;
    Y = NewY;
}

void Point::Drag(int step)
{
    cout << "Буксировка точки. Используйте стрелки для перемещения, ESC для выхода" << endl;
    DragLoop(step, [this](int dx, int dy) { MoveTo(X + dx, Y + dy); });
}

/*----------------------------------------*/
/*        МЕТОДЫ КЛАССА Circle            */
/*----------------------------------------*/
Circle::Circle(int InitX, int InitY, int InitRadius) : Point(InitX, InitY)
{
    Radius = InitRadius;
    color = Col::White;
}

void Circle::Draw()
{
    Gfx::Pencil p(color, 2);
    Ellipse(hdc, X - Radius, Y - Radius, X + Radius, Y + Radius);
}

void Circle::Expand(int DeltaRad)
{
    Radius += DeltaRad;
    if (Radius < 1) Radius = 1;
}

void Circle::Reduce(int DeltaRad)
{
    Expand(-DeltaRad);
}

void Circle::Drag(int step)
{
    cout << "Буксировка круга. Используйте стрелки для перемещения, ESC для выхода" << endl;
    DragLoop(step, [this](int dx, int dy) { MoveTo(X + dx, Y + dy); });
}

/*----------------------------------------*/
/*        МЕТОДЫ КЛАССА Line              */
/*----------------------------------------*/
Line::Line(int InitX1, int InitY1, int InitX2, int InitY2) : Location(InitX1, InitY1)
{
    X2 = InitX2;
    Y2 = InitY2;
    Visible = false;
    color = Col::White;
}

void Line::Draw()
{
    Gfx::Seg(X, Y, X2, Y2, color, 3);
}

void Line::Show()
{
    Visible = true;
    Draw();
}

void Line::Hide()
{
    Visible = false;
}

void Line::MoveTo(int NewX1, int NewY1, int NewX2, int NewY2)
{
    X = NewX1;
    Y = NewY1;
    X2 = NewX2;
    Y2 = NewY2;
}

void Line::Drag(int step)
{
    cout << "Буксировка линии. Используйте стрелки для перемещения, ESC для выхода" << endl;
    DragLoop(step, [this](int dx, int dy) { MoveTo(X + dx, Y + dy, X2 + dx, Y2 + dy); });
}

/*----------------------------------------*/
/*        МЕТОДЫ КЛАССА Object            */
/*----------------------------------------*/
Object::Object(int InitX, int InitY, int InitWidth, int InitHeight)
    : Point(InitX, InitY), width(InitWidth), height(InitHeight), lit(false)
{
}

/*----------------------------------------*/
/*        МЕТОДЫ КЛАССА Human             */
/*----------------------------------------*/
Human::Human(int headX, int headY, int bodyEndX, int bodyEndY, int headRadius)
    : Point(headX, headY)
{
    bodyX2 = bodyEndX;
    bodyY2 = bodyEndY;
    radius = headRadius;
    hurtMask = 0;
    wet = false;
}

// Общая часть отрисовки: голова, туловище, руки, ноги.
// Пострадавшие части тела рисуются красным.
void Human::DrawBody(COLORREF c) const
{
    COLORREF cl[PART_COUNT];
    for (int i = 0; i < PART_COUNT; i++)
        cl[i] = ((hurtMask >> i) & 1) ? Col::Hurt : c;

    // мокрые ноги синие, но красный цвет травмы важнее
    if (wet)
    {
        if (!((hurtMask >> PART_LEG_L) & 1)) cl[PART_LEG_L] = Col::Wet;
        if (!((hurtMask >> PART_LEG_R) & 1)) cl[PART_LEG_R] = Col::Wet;
    }

    int mid = BodyMidY();
    Gfx::Oval(X, Y, radius, radius, cl[PART_HEAD], cl[PART_HEAD]);
    Gfx::Seg(X, Y + radius, bodyX2, bodyY2, cl[PART_TORSO], 2);
    Gfx::Seg(X, mid, X - Cfg::ArmLen, mid - 4, cl[PART_ARM_L], 2);
    Gfx::Seg(X, mid, X + Cfg::ArmLen, mid - 4, cl[PART_ARM_R], 2);
    Gfx::Seg(bodyX2, bodyY2, bodyX2 - Cfg::LegSpread, bodyY2 + Cfg::LegLen, cl[PART_LEG_L], 2);
    Gfx::Seg(bodyX2, bodyY2, bodyX2 + Cfg::LegSpread, bodyY2 + Cfg::LegLen, cl[PART_LEG_R], 2);
}

void Human::Draw()
{
    DrawBody(Color());
    DrawAccessory(Color());
}

void Human::MoveTo(int NewHeadX, int NewHeadY, int NewBodyEndX, int NewBodyEndY)
{
    X = NewHeadX;
    Y = NewHeadY;
    bodyX2 = NewBodyEndX;
    bodyY2 = NewBodyEndY;
}

void Human::Move(int dx, int dy)
{
    X += dx; Y += dy;
    bodyX2 += dx; bodyY2 += dy;
}

// Какая часть тела находится в точке (px, py): так определяется, что именно
// задел камень или птица
int Human::PartAt(int px, int py) const
{
    if (py < Y + radius) return PART_HEAD;
    int mid = BodyMidY();
    if (py < mid + 4)
    {
        if (px < X - 4) return PART_ARM_L;
        if (px > X + 4) return PART_ARM_R;
        return PART_TORSO;
    }
    if (py < bodyY2) return PART_TORSO;
    return (px < bodyX2) ? PART_LEG_L : PART_LEG_R;
}

// Лечит одну пострадавшую часть (по очереди)
bool Human::HealOnePart()
{
    for (int i = 0; i < PART_COUNT; i++)
    {
        if ((hurtMask >> i) & 1)
        {
            hurtMask &= ~(1 << i);
            return true;
        }
    }
    return false;
}

RECT Human::FeetBox() const
{
    RECT r = { X - 7, bodyY2 - 4, X + 7, bodyY2 + Cfg::LegLen };
    return r;
}

RECT Human::HitBox() const
{
    RECT r = { X - 10, Y - radius, X + 10, bodyY2 + Cfg::LegLen };
    return r;
}

void Human::Drag(int step)
{
    cout << "Буксировка человечка. Используйте стрелки для перемещения, ESC для выхода" << endl;
    DragLoop(step, [this](int dx, int dy) { Move(dx, dy); });
}

/*----------------------------------------*/
/*        МЕТОДЫ КЛАССА HumanWithStick    */
/*----------------------------------------*/
HumanWithStick::HumanWithStick(int headX, int headY, int bodyEndX, int bodyEndY, int headRadius)
    : Human(headX, headY, bodyEndX, bodyEndY, headRadius) {
}

void HumanWithStick::DrawAccessory(COLORREF c) const
{
    int hx = X - Cfg::ArmLen;
    int hy = BodyMidY() - 4;
    Gfx::Seg(hx, hy, hx - 6, hy + 20, c, 2);
}

/*----------------------------------------*/
/*        МЕТОДЫ КЛАССА HumanWithHat      */
/*----------------------------------------*/
HumanWithHat::HumanWithHat(int headX, int headY, int bodyEndX, int bodyEndY, int headRadius)
    : Human(headX, headY, bodyEndX, bodyEndY, headRadius) {
}

void HumanWithHat::DrawAccessory(COLORREF c) const
{
    Gfx::Pencil p(c, 2, c);
    Rectangle(hdc, X - radius - 4, Y - radius - 3, X + radius + 4, Y - radius + 1);
    Rectangle(hdc, X - radius + 1, Y - radius - 9, X + radius - 1, Y - radius - 3);
}

/*----------------------------------------*/
/*        МЕТОДЫ КЛАССА HumanWithBackpack */
/*----------------------------------------*/
HumanWithBackpack::HumanWithBackpack(int headX, int headY, int bodyEndX, int bodyEndY, int headRadius)
    : Human(headX, headY, bodyEndX, bodyEndY, headRadius) {
}

void HumanWithBackpack::DrawAccessory(COLORREF c) const
{
    int mid = BodyMidY();
    Gfx::Pencil p(c, 2, c);
    Rectangle(hdc, X + 3, mid - 7, X + 13, mid + 7);
}