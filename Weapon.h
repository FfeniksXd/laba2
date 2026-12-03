/******************************************************************************|
 *                             Курс ПО                                         *
 *******************************************************************************
 * File name     : Weapon.h                                                    *
 * Language      : CPP                                                         *
 * Programmers   : Машков Никита Артемович                                     *
 * Comment       : Ружьё (Gun - наследник Line) и сеть (Net - наследник        *
 *                 Circle). Сеть летит по прямой в сторону, куда смотрит       *
 *                 человек, и ловит первую птицу на пути.                      *
 ******************************************************************************/

#pragma once
#include "Human.h"
#include <memory>
#include <vector>

/*-----------------------  Класс СЕТЬ -------------------------*/
class Net : public Circle {
private:
    double px, py;      // точная позиция
    double vx, vy;      // скорость за тик
    int life;           // сколько тиков ещё летит

public:
    Net(double x, double y, double dirX, double dirY);
    void Update();
    bool   Alive() const { return life > 0; }
    void   Kill() { life = 0; }
    double Px() const { return px; }
    double Py() const { return py; }
};

/*-----------------------  Класс РУЖЬЁ -------------------------*/
class Gun : public Line {
private:
    double ux, uy;      // направление выстрела

public:
    Gun();
    void Aim(int handX, int handY, int dirX, int dirY);
    void Fire(std::vector<std::unique_ptr<Net>>& out);
};
