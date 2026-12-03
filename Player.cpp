/******************************************************************************|
 *                             Курс ПО                                         *
 *******************************************************************************
 * File name     : Player.cpp                                                  *
 * Language      : CPP                                                         *
 * Programmers   : Машков Никита Артемович                                     *
 * Comment       : Реализация игрока: движение со скольжением вдоль стен,      *
 *                 смена костюма при касании здания, стрельба, покупка сетей.  *
 ******************************************************************************/

#include "Player.h"
#include "Util.h"

namespace
{
    std::unique_ptr<Human> MakeHuman(int id, int x, int y)
    {
        int by = y + Cfg::HeadR + Cfg::BodyLen;
        switch (id)
        {
        case COS_STICK:    return std::make_unique<HumanWithStick>(x, y, x, by, Cfg::HeadR);
        case COS_HAT:      return std::make_unique<HumanWithHat>(x, y, x, by, Cfg::HeadR);
        case COS_BACKPACK: return std::make_unique<HumanWithBackpack>(x, y, x, by, Cfg::HeadR);
        default:           return std::make_unique<Human>(x, y, x, by, Cfg::HeadR);
        }
    }
}

Player::Player(int x, int y) : cur(nullptr), dirX(1), dirY(0), pushObj(nullptr), pushTicks(0)
{
    Reset(x, y);
}

void Player::Reset(int x, int y)
{
    for (int i = 0; i < COS_COUNT; i++)
        bodies[i] = MakeHuman(i, x, y);
    cur = bodies[COS_PLAIN].get();
    cur->Show();
    gun.Show();
    st = Stats();
    dirX = 1;
    dirY = 0;
    pushObj = nullptr;
    pushTicks = 0;
    inPuddle = false;
    wet = 0;
}

void Player::SwitchCostume(int id)
{
    if (id < 0 || id >= COS_COUNT || cur == bodies[id].get()) return;

    Human* next = bodies[id].get();
    next->MoveTo(cur->GetX(), cur->GetY(), cur->GetBodyX2(), cur->GetBodyY2());
    next->SetHurtMask(cur->HurtMask());      // пострадавшие части не пропадают при смене костюма
    next->Show();
    cur->Hide();
    cur = next;

    if (st.nets > cur->NetCapacity()) st.nets = cur->NetCapacity();
}

bool Player::InZone(const RECT& zone) const
{
    return Util::RectsOverlap(cur->FeetBox(), zone);
}

void Player::Update(int dx, int dy, const std::vector<std::unique_ptr<Object>>& world)
{
    if (st.invuln > 0) st.invuln--;

    // в луже ноги намокают на 5 секунд; вне лужи постепенно сохнут
    if (inPuddle) wet = 300;
    else if (wet > 0) wet--;

    if (dx != 0 || dy != 0)
    {
        dirX = dx;
        dirY = dy;
    }
    int speed = (dx != 0 && dy != 0) ? 3 : Cfg::PlayerSpeed;
    if (inPuddle) speed = 2;                    // лужа замедляет

    // Возвращает здание, в которое упёрлись при сдвиге (или nullptr)
    auto blocker = [&](int ox, int oy) -> Object*
    {
        RECT f = cur->FeetBox();
        OffsetRect(&f, ox, oy);
        for (size_t i = 0; i < world.size(); i++)
            if (world[i]->IsSolid() && Util::RectsOverlap(f, world[i]->Bounds()))
                return world[i].get();
        return nullptr;
    };

    // Остаётся ли человек в пределах поля после сдвига
    auto inside = [&](int ox, int oy) -> bool
    {
        RECT f = cur->FeetBox();
        int top = cur->GetY() + oy - 24;
        return f.left + ox > 8 && f.right + ox < Cfg::WorldW - 8 &&
               top > 8 && f.bottom + oy < Cfg::WorldH - 8;
    };

    // Оси проверяются отдельно - игрок скользит вдоль стены, а не залипает
    Object* pushed = nullptr;
    int step[2][2] = { { dx * speed, 0 }, { 0, dy * speed } };
    for (int i = 0; i < 2; i++)
    {
        int ox = step[i][0], oy = step[i][1];
        if ((ox == 0 && oy == 0) || !inside(ox, oy)) continue;

        Object* o = blocker(ox, oy);
        if (o) pushed = o;
        else   cur->Move(ox, oy);
    }

    // Костюм меняется, только если упираться в здание около секунды.
    // Так можно спокойно подойти к магазину и не потерять свой костюм.
    if (pushed && pushed->CostumeId() >= 0)
    {
        if (pushed != pushObj) { pushObj = pushed; pushTicks = 0; }
        if (++pushTicks >= 45)
        {
            SwitchCostume(pushed->CostumeId());
            pushTicks = 0;
        }
    }
    else
    {
        pushObj = nullptr;
        pushTicks = 0;
    }

    cur->SetWet(wet > 0);

    // ружьё в правой руке смотрит туда, куда идёт человек
    gun.Aim(cur->GetX() + Cfg::ArmLen, cur->BodyMidY() - 4, dirX, dirY);
}

void Player::Render()
{
    // во время неуязвимости игрок мигает
    bool blink = (st.invuln > 0) && ((st.invuln / 4) % 2 == 0);
    if (!blink) cur->Render();
    gun.Render();
}

bool Player::Fire(std::vector<std::unique_ptr<Net>>& nets)
{
    if (st.nets <= 0) return false;
    st.nets--;
    gun.Fire(nets);
    return true;
}

BuyResult Player::BuyNets()
{
    if (st.nets >= cur->NetCapacity()) return BuyResult::Full;
    int cost = Cfg::NetPackCost * (100 - cur->Discount()) / 100;
    if (st.money < cost) return BuyResult::NoMoney;

    st.money -= cost;
    st.nets += Cfg::NetPackSize;
    if (st.nets > cur->NetCapacity()) st.nets = cur->NetCapacity();
    return BuyResult::Ok;
}

bool Player::TakeDamage(int dmg)
{
    if (st.invuln > 0) return false;
    st.hp -= dmg;
    if (st.hp < 0) st.hp = 0;
    st.invuln = 50;
    return true;
}

void Player::Heal(int amount)
{
    st.hp += amount;
    if (st.hp > Cfg::MaxHp) st.hp = Cfg::MaxHp;
}

void Player::HurtAt(int x, int y)
{
    cur->HurtPart(cur->PartAt(x, y));
}

void Player::HurtLeg(int x)
{
    cur->HurtPart(x < cur->GetBodyX2() ? PART_LEG_L : PART_LEG_R);
}

bool Player::HealOnePart()
{
    return cur->HealOnePart();
}