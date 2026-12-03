/******************************************************************************|
 *                             Курс ПО                                         *
 *******************************************************************************
 * File name     : Player.h                                                    *
 * Language      : CPP                                                         *
 * Programmers   : Машков Никита Артемович                                     *
 * Comment       : Игрок. Хранит четыре человечка-костюма (полиморфизм) и      *
 *                 общие характеристики (HP, деньги, сети). Смена костюма      *
 *                 при касании здания характеристик не теряет.                 *
 ******************************************************************************/

#pragma once
#include "Human.h"
#include "Buildings.h"
#include "Weapon.h"
#include <memory>
#include <vector>

struct Stats
{
    int hp = Cfg::MaxHp;
    int money = 0;
    int nets = Cfg::StartNets;
    int caught = 0;       // поймано птиц
    int invuln = 0;       // тики неуязвимости после удара птицы
};

enum class BuyResult { Ok, Full, NoMoney };

class Player
{
private:
    std::unique_ptr<Human> bodies[COS_COUNT];
    Human* cur;
    Gun gun;
    Stats st;
    int dirX, dirY;       // куда смотрит человек (последнее движение)
    Object* pushObj;      // здание, в которое человек упирается
    int pushTicks;        // сколько тиков подряд он в него упирается
    bool inPuddle;        // стоит в луже (идёт медленнее)
    int wet;              // сколько тиков ещё мокрые ноги

    void SwitchCostume(int id);

public:
    Player(int x, int y);
    void Reset(int x, int y);

    // dx, dy: -1, 0 или 1 (нажатые стрелки)
    void Update(int dx, int dy, const std::vector<std::unique_ptr<Object>>& world);
    void Render();

    bool Fire(std::vector<std::unique_ptr<Net>>& nets);   // false - нет сетей
    BuyResult BuyNets();
    bool TakeDamage(int dmg);                              // false - неуязвим
    void Heal(int amount);
    void AddMoney(int amount) { st.money += amount; }
    void AddCaught() { st.caught++; }

    const Human& Body() const { return *cur; }
    const Stats& S() const { return st; }
    int  CenterX() const { return cur->CenterX(); }
    int  CenterY() const { return cur->CenterY(); }
    bool InZone(const RECT& zone) const;

    // Пострадавшие части тела (красные, пока не вылечит больница)
    void HurtAt(int x, int y);        // часть тела определяется по точке удара
    void HurtLeg(int x);              // споткнулся - пострадала нога
    bool HealOnePart();
    int  HurtMask() const { return cur->HurtMask(); }
    void SetInPuddle(bool b) { inPuddle = b; }
};