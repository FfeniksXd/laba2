/******************************************************************************|
 *                             Курс ПО                                         *
 *******************************************************************************
 * File name     : Items.h                                                     *
 * Language      : CPP                                                         *
 * Programmers   : Машков Никита Артемович                                     *
 * Comment       : Случайные предметы. Item - абстрактный предмет, который     *
 *                 падает сверху (на земле видна тень) и потом лежит. Что      *
 *                 происходит при касании игрока, решает наследник (OnTouch):  *
 *                 камень бьёт и красит часть тела, аптечка лечит.             *
 ******************************************************************************/

#pragma once
#include "Human.h"
#include "Player.h"
#include <string>

/*-----------------------  Класс ПРЕДМЕТ (абстрактный) -----------------*/
class Item : public Point {
protected:
    double fy;          // точная высота при падении
    int groundY;        // где предмет приземлится
    bool falling;
    int life;           // сколько тиков он ещё пролежит на земле
    int halfW, halfH;

    virtual void DrawBody() const = 0;

public:
    Item(int x, int ground, int hw, int hh, int lifetime);
    virtual ~Item() = default;

    virtual void Draw() override;
    void Update();
    void Land() { falling = false; fy = groundY; Y = groundY; }
    void Vanish() { life = 0; }
    bool Expired() const { return life <= 0; }
    RECT Bounds() const { RECT r = { X - halfW, Y - halfH, X + halfW, Y + halfH }; return r; }

    // true - предмет исчезает после касания; msg - что показать игроку
    virtual bool OnTouch(Player& p, std::wstring& msg) = 0;
};

/*-----------------------  Класс КАМЕНЬ -------------------------*/
// Лежащий камень: игрок спотыкается (-5 HP, нога краснеет).
// Падающий камень: сильнее (-10 HP), красит ту часть тела, куда попал.
class Rock : public Item {
protected:
    virtual void DrawBody() const override;
public:
    Rock(int x, int ground);
    virtual bool OnTouch(Player& p, std::wstring& msg) override;
};

/*-----------------------  Класс АПТЕЧКА -------------------------*/
class Medkit : public Item {
protected:
    virtual void DrawBody() const override;
public:
    Medkit(int x, int ground);
    virtual bool OnTouch(Player& p, std::wstring& msg) override;
};