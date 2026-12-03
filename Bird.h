/******************************************************************************|
 *                             Курс ПО                                         *
 *******************************************************************************
 * File name     : Bird.h                                                      *
 * Language      : CPP                                                         *
 * Programmers   : Машков Никита Артемович                                     *
 * Comment       : Птицы. Летают случайно; заметив яблоню рядом, летят прямо   *
 *                 к ней, садятся, и через время улетают с яблоком.            *
 *                 Игрок может прогнать птицу, подойдя вплотную, или поймать   *
 *                 её сетью (тогда яблоко возвращается на дерево).             *
 ******************************************************************************/

#pragma once
#include "Human.h"
#include "Buildings.h"

enum class BirdState { Wander, ToTree, Sitting, Leaving, Fleeing, Dive, Dead };

// Данные о мире, которые Game передаёт птицам каждый тик
struct BirdContext {
    AppleTree* tree;
    double playerX, playerY;
    double scareRadius;         // на каком расстоянии игрок пугает птиц
    double noticeScale;         // в тумане птицы хуже видят яблоню (< 1)
    bool night;                 // ночью вороны нападают чаще
};

/*-----------------------  Класс ПТИЦА -------------------------*/
class Bird : public Point {
protected:
    double fx, fy;              // точная позиция
    int size, reward;
    BirdState state;
    int timer, flap, noticeCd, hitCd;
    double wpX, wpY;            // путевая точка блуждания
    double targetX, targetY;    // куда летим сейчас (место на дереве, выход, цель броска)
    double fleeX, fleeY;        // направление бегства
    double cruise;
    bool carrying, faceRight;

    virtual COLORREF BodyColor() const { return RGB(150, 110, 70); }
    virtual void OnWander(const BirdContext& c) { (void)c; }   // особое поведение вида

    double MoveToward(double tx, double ty, double speed);
    void NewWaypoint();
    void StartFlee(const BirdContext& c);
    void ChooseExit();
    void Sync() { X = (int)fx; Y = (int)fy; }

public:
    Bird(double x, double y, int sz, int rw);
    virtual ~Bird() = default;

    virtual int ContactDamage() const = 0;
    void Update(const BirdContext& c);
    virtual void Draw() override;

    bool CanHurt() const;       // может ли сейчас ударить игрока
    void OnHitPlayer();
    void OnNet() { state = BirdState::Dead; }

    bool IsDead() const { return state == BirdState::Dead; }
    bool Carrying() const { return carrying; }
    int  Reward() const { return reward; }
    double FX() const { return fx; }
    double FY() const { return fy; }
    int  Size() const { return size; }
};

/*-----------------------  Класс ВОРОБЕЙ -------------------------*/
class Sparrow : public Bird {
public:
    Sparrow(double x, double y);
    virtual int ContactDamage() const override { return 3; }
};

/*-----------------------  Класс ВОРОНА -------------------------*/
// Крупнее и злее: время от времени бросается на игрока
class Crow : public Bird {
private:
    int attackTimer;

protected:
    virtual COLORREF BodyColor() const override { return RGB(60, 60, 70); }
    virtual void OnWander(const BirdContext& c) override;

public:
    Crow(double x, double y);
    virtual int ContactDamage() const override { return 6; }
};