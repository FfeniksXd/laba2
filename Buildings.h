/******************************************************************************|
 *                             Курс ПО                                         *
 *******************************************************************************
 * File name     : Buildings.h                                                 *
 * Language      : CPP                                                         *
 * Programmers   : Машков Никита Артемович                                     *
 * Comment       : Здания и предметы сцены (наследники абстрактного Object).   *
 ******************************************************************************/

#pragma once
#include "Human.h"

/*-----------------------  Класс ДОМ -------------------------*/
class House : public Object {
public:
    House(int InitX, int InitY);
    virtual void Draw() override;
    virtual int CostumeId() const override { return COS_STICK; }
};

/*-----------------------  Класс ЛАВКА -------------------------*/
class Bench : public Object {
public:
    Bench(int InitX, int InitY);
    virtual void Draw() override;
    virtual int CostumeId() const override { return COS_HAT; }
};

/*-----------------------  Класс МАГАЗИН -------------------------*/
// Рядом с магазином клавиша E покупает сети
class Shop : public Object {
public:
    Shop(int InitX, int InitY);
    virtual void Draw() override;
    virtual int CostumeId() const override { return COS_BACKPACK; }
};

/*-----------------------  Класс БОЛЬНИЦА -------------------------*/
// Рядом с больницей здоровье постепенно восстанавливается
class Hospital : public Object {
public:
    Hospital(int InitX, int InitY);
    virtual void Draw() override;
};

/*-----------------------  Класс ЯБЛОНЯ -------------------------*/
// Дерево с яблоками. Птицы воруют яблоки, пойманная птица возвращает яблоко.
class AppleTree : public Object {
private:
    int apples;

public:
    AppleTree(int InitX, int InitY);
    virtual void Draw() override;

    int  Apples() const { return apples; }
    bool TakeApple();                       // false - яблок нет
    void ReturnApple();
    void Reset();
    int  CrownX() const { return X + width / 2; }
    int  CrownY() const { return Y - 34; }
};

/*-----------------------  Класс ДЕРЕВО (фон) -------------------------*/
class Tree : public Object {
public:
    Tree(int InitX, int InitY);
    virtual void Draw() override;
    virtual bool IsSolid() const override { return false; }
};

/*-----------------------  Класс ЛУЖА -------------------------*/
// Лужа замедляет игрока, а его ноги становятся синими, пока не высохнут.
// Сама лужа со временем тоже высыхает (уменьшается и исчезает).
class Puddle : public Object {
private:
    int life;
    double Scale() const;

public:
    Puddle(int cx, int cy);                  // центр лужи
    virtual void Draw() override;
    virtual bool IsSolid() const override { return false; }
    void Update() { if (life > 0) life--; }
    bool Dried() const { return life <= 0; }
    bool Contains(int px, int py) const;     // точка внутри лужи (эллипс)
};