/******************************************************************************|
 *                             Курс ПО                                         *
 *******************************************************************************
 * File name     : Game.cpp                                                    *
 * Language      : CPP                                                         *
 * Programmers   : Машков Никита Артемович                                     *
 * Comment       : Реализация менеджера игры.                                  *
 ******************************************************************************/

#include "Game.h"
#include "Util.h"
#include <algorithm>

using std::wstring;
using std::to_wstring;

namespace
{
    // пересечение круга и прямоугольника (удар птицы по игроку)
    bool CircleHitsRect(double cx, double cy, double r, const RECT& rc)
    {
        double nx = std::max((double)rc.left, std::min(cx, (double)rc.right));
        double ny = std::max((double)rc.top, std::min(cy, (double)rc.bottom));
        return Util::Dist(cx, cy, nx, ny) <= r;
    }
}

Game::Game(HWND window)
    : hwnd(window), focused(true), player(Cfg::WorldW / 2, 700),
      tree(nullptr), hospital(nullptr), shop(nullptr)
{
    for (int i = 0; i < 256; i++) prevKeys[i] = false;

    // деревья для фона (не мешают ходить)
    const int trees[][2] = {
        { 260, 440 }, { 1100, 520 }, { 1300, 660 }, { 520, 650 }, { 180, 610 },
        { 1480, 450 }, { 60, 320 }, { 1520, 790 }, { 700, 800 }, { 1000, 120 }, { 330, 80 }
    };
    for (size_t i = 0; i < sizeof(trees) / sizeof(trees[0]); i++)
        decor.push_back(std::make_unique<Tree>(trees[i][0], trees[i][1]));

    // здания и яблоня
    std::unique_ptr<Hospital> h = std::make_unique<Hospital>(110, 170);
    std::unique_ptr<Shop> s = std::make_unique<Shop>(1380, 180);
    std::unique_ptr<AppleTree> t = std::make_unique<AppleTree>(795, 430);
    hospital = h.get();
    shop = s.get();
    tree = t.get();

    world.push_back(std::move(h));
    world.push_back(std::move(s));
    world.push_back(std::move(t));
    world.push_back(std::make_unique<House>(430, 190));
    world.push_back(std::make_unique<Bench>(900, 570));

    for (size_t i = 0; i < decor.size(); i++) decor[i]->Show();
    for (size_t i = 0; i < world.size(); i++) world[i]->Show();

    Reset();
}

void Game::Reset()
{
    birds.clear();
    nets.clear();
    tree->Reset();
    player.Reset(Cfg::WorldW / 2, 700);
    gameOver = false;
    endText.clear();
    status.clear();
    statusTimer = 0;
    spawnTimer = 90;
    spawnInterval = 240;
    healTick = 0;

    items.clear();
    itemTimer = 300;
    for (int i = 0; i < 3; i++)
        SpawnItem(0, true);                  // несколько камней лежат с самого начала

    sky.Reset();
    puddles.clear();
    puddleTimer = 600;
    inPuddle = false;
    SpawnPuddle();
    SpawnPuddle();
}

bool Game::Pressed(int vk)
{
    bool down = focused && KEY_DOWN(vk);
    bool edge = down && !prevKeys[vk];
    prevKeys[vk] = down;
    return edge;
}

void Game::SetStatus(const wstring& s)
{
    status = s;
    statusTimer = 120;
}

/*----------------------------------------*/
/*        ГЛАВНОЕ ОБНОВЛЕНИЕ              */
/*----------------------------------------*/
bool Game::Update()
{
    focused = (GetForegroundWindow() == hwnd);

    // каждая клавиша опрашивается ровно один раз за тик
    bool fire = Pressed(VK_SPACE);
    bool use = Pressed('E');
    bool restart = Pressed('R');
    bool esc = Pressed(VK_ESCAPE);

    if (esc) return false;
    if (gameOver)
    {
        if (restart) Reset();
        return true;
    }
    sky.Update();

    // ходьба
    int dx = 0, dy = 0;
    if (focused)
    {
        if (KEY_DOWN(VK_LEFT)  || KEY_DOWN('A')) dx -= 1;
        if (KEY_DOWN(VK_RIGHT) || KEY_DOWN('D')) dx += 1;
        if (KEY_DOWN(VK_UP)    || KEY_DOWN('W')) dy -= 1;
        if (KEY_DOWN(VK_DOWN)  || KEY_DOWN('S')) dy += 1;
    }
    UpdatePuddles();
    player.Update(dx, dy, world);

    if (fire && !player.Fire(nets))
        SetStatus(L"Нет сетей! Купите в магазине (E)");

    if (use && player.InZone(shop->Zone(18)))
    {
        BuyResult r = player.BuyNets();
        if (r == BuyResult::Ok)           SetStatus(L"Куплено сетей: " + to_wstring(Cfg::NetPackSize));
        else if (r == BuyResult::Full)    SetStatus(L"У вас уже полный запас сетей");
        else                              SetStatus(L"Не хватает денег");
    }

    // птицы появляются периодически, всё чаще
    if (--spawnTimer <= 0 && (int)birds.size() < Cfg::MaxBirds)
    {
        SpawnBird();
        spawnInterval = std::max(100, spawnInterval - 6);
        spawnTimer = spawnInterval;
    }

    UpdateBirds();
    UpdateNets();
    CheckNetHits();
    CheckBirdHits();
    CheckBuildings();
    UpdateItems();
    UpdateBuildingLights();
    CheckGameOver();

    if (statusTimer > 0) statusTimer--;
    return true;
}

void Game::SpawnBird()
{
    double x, y;
    int side = Util::RandInt(0, 2);
    if (side == 0)      { x = Util::RandReal(100, Cfg::WorldW - 100); y = -30; }
    else if (side == 1) { x = -30;               y = Util::RandReal(60, 400); }
    else                { x = Cfg::WorldW + 30;  y = Util::RandReal(60, 400); }

    if (Util::RandInt(0, 99) < (sky.Night() ? 50 : 70)) birds.push_back(std::make_unique<Sparrow>(x, y));   // ночью больше ворон
    else                           birds.push_back(std::make_unique<Crow>(x, y));
}

void Game::UpdateBirds()
{
    BirdContext c;
    c.tree = tree;
    c.playerX = player.CenterX();
    c.playerY = player.CenterY();
    c.scareRadius = player.Body().ScareRadius();
    c.noticeScale = 1.0 - sky.Fog();         // в тумане птицы видят яблоню хуже
    c.night = sky.Night();

    for (size_t i = 0; i < birds.size(); i++)
        birds[i]->Update(c);

    birds.erase(std::remove_if(birds.begin(), birds.end(),
                [](const std::unique_ptr<Bird>& b) { return b->IsDead(); }), birds.end());
}

void Game::UpdateNets()
{
    for (size_t i = 0; i < nets.size(); i++)
        nets[i]->Update();
    nets.erase(std::remove_if(nets.begin(), nets.end(),
               [](const std::unique_ptr<Net>& n) { return !n->Alive(); }), nets.end());
}

/*----------------------------------------*/
/*        ВЗАИМОДЕЙСТВИЯ ОБЪЕКТОВ         */
/*----------------------------------------*/
// Сеть - птица: птица поймана; если она несла яблоко, яблоко возвращается на дерево
void Game::CheckNetHits()
{
    for (size_t i = 0; i < nets.size(); i++)
    {
        Net& n = *nets[i];
        for (size_t j = 0; j < birds.size(); j++)
        {
            Bird& b = *birds[j];
            if (b.IsDead()) continue;
            if (Util::Dist(n.Px(), n.Py(), b.FX(), b.FY()) < n.GetRadius() + b.Size())
            {
                bool hadApple = b.Carrying();
                if (hadApple) tree->ReturnApple();
                player.AddMoney(b.Reward());
                player.AddCaught();
                b.OnNet();
                n.Kill();
                SetStatus(hadApple ? L"Поймана! Яблоко вернулось на дерево" : L"Поймана!");
                break;
            }
        }
    }
}

// Птица - игрок: столкновение или бросок вороны отнимает здоровье
void Game::CheckBirdHits()
{
    RECT hit = player.Body().HitBox();
    for (size_t i = 0; i < birds.size(); i++)
    {
        Bird& b = *birds[i];
        if (!b.CanHurt()) continue;
        if (CircleHitsRect(b.FX(), b.FY(), b.Size(), hit) && player.TakeDamage(b.ContactDamage()))
        {
            b.OnHitPlayer();
            player.HurtAt((int)b.FX(), (int)b.FY());      // та часть тела, куда ударила птица, краснеет
            SetStatus(L"Птица ударила! -" + to_wstring(b.ContactDamage()) + L" HP");
        }
    }
}

// Игрок - здания: больница лечит. Покупка в магазине идёт по клавише E.
void Game::CheckBuildings()
{
    // у больницы восстанавливаются и здоровье, и цвет пострадавших частей тела
    bool needsCare = player.S().hp < Cfg::MaxHp || player.HurtMask() != 0;
    if (player.InZone(hospital->Zone(16)) && needsCare)
    {
        if (++healTick >= 20)
        {
            healTick = 0;
            player.Heal(2);
            player.HealOnePart();
        }
    }
    else healTick = 0;
}

// Подбирает случайное место для предмета или лужи (half - половина размера),
// чтобы они не появлялись внутри зданий
bool Game::FindFreeSpot(int& x, int& y, int half)
{
    for (int tries = 0; tries < 10; tries++)
    {
        x = Util::RandInt(60, Cfg::WorldW - 60);
        y = Util::RandInt(150, Cfg::WorldH - 80);
        RECT r = { x - half, y - half, x + half, y + half };

        bool free = true;
        for (size_t i = 0; i < world.size(); i++)
            if (world[i]->IsSolid() && Util::RectsOverlap(r, world[i]->Zone(10)))
                free = false;
        if (free) return true;
    }
    return false;
}

void Game::SpawnPuddle()
{
    int x = 0, y = 0;
    if (FindFreeSpot(x, y, 40))
        puddles.push_back(std::make_unique<Puddle>(x, y));
}

// Игрок - лужа: в луже он идёт медленнее и мочит ноги
void Game::UpdatePuddles()
{
    // время от времени появляется новая лужа
    if (--puddleTimer <= 0)
    {
        // в дождь лужи появляются чаще, и их может быть больше
        puddleTimer = sky.Raining() ? Util::RandInt(120, 300) : Util::RandInt(600, 1200);
        if (puddles.size() < (size_t)(sky.Raining() ? 8 : 5)) SpawnPuddle();
    }

    RECT f = player.Body().FeetBox();
    int px = (f.left + f.right) / 2, py = (f.top + f.bottom) / 2;

    bool in = false;
    for (size_t i = 0; i < puddles.size(); i++)
    {
        puddles[i]->Update();
        if (puddles[i]->Contains(px, py)) in = true;
    }
    puddles.erase(std::remove_if(puddles.begin(), puddles.end(),
                  [](const std::unique_ptr<Puddle>& p) { return p->Dried(); }), puddles.end());

    if (in && !inPuddle) SetStatus(L"Лужа! Вы замедлились, ноги промокли");
    inPuddle = in;
    player.SetInPuddle(in);
}

// Падающие предметы: появляются в случайных местах, не внутри зданий
void Game::SpawnItem(int kind, bool landed)
{
    int x = 0, gy = 0;
    if (!FindFreeSpot(x, gy, 14)) return;

    if (kind == 0) items.push_back(std::make_unique<Rock>(x, gy));
    else           items.push_back(std::make_unique<Medkit>(x, gy));
    if (landed) items.back()->Land();
}

void Game::UpdateItems()
{
    // раз в несколько секунд сверху падает камень (2 из 3) или аптечка
    if (--itemTimer <= 0)
    {
        itemTimer = Util::RandInt(240, 480);
        if (items.size() < 10) SpawnItem(Util::RandInt(0, 2) < 2 ? 0 : 1, false);
    }

    for (size_t i = 0; i < items.size(); i++)
        items[i]->Update();
    CheckItemHits();
    items.erase(std::remove_if(items.begin(), items.end(),
                [](const std::unique_ptr<Item>& it) { return it->Expired(); }), items.end());
}

// Предмет - игрок: что случится, решает сам предмет (виртуальный OnTouch)
void Game::CheckItemHits()
{
    RECT hit = player.Body().HitBox();
    for (size_t i = 0; i < items.size(); i++)
    {
        if (!Util::RectsOverlap(hit, items[i]->Bounds())) continue;

        wstring msg;
        if (items[i]->OnTouch(player, msg)) items[i]->Vanish();
        if (!msg.empty()) SetStatus(msg);
    }
}

// Здания реагируют на игрока: когда он рядом, в окнах загорается свет
void Game::UpdateBuildingLights()
{
    for (size_t i = 0; i < world.size(); i++)
        world[i]->SetLit(player.InZone(world[i]->Zone(60)));
}

void Game::CheckGameOver()
{
    if (player.S().hp <= 0)
    {
        gameOver = true;
        endText = L"Вас заклевали";
        return;
    }

    // яблок нет, и ни одна птица не несёт яблоко (вернуть уже нечего)
    if (tree->Apples() == 0)
    {
        for (size_t i = 0; i < birds.size(); i++)
            if (birds[i]->Carrying()) return;
        gameOver = true;
        endText = L"Все яблоки украдены";
    }
}

/*----------------------------------------*/
/*        ОТРИСОВКА                       */
/*----------------------------------------*/
void Game::Render()
{
    Gfx::SetAtmosphere(sky.Brightness(), sky.Fog());     // освещение и туман для всего кадра
    Gfx::BeginFrame();

    for (size_t i = 0; i < puddles.size(); i++) puddles[i]->Render();
    for (size_t i = 0; i < decor.size(); i++) decor[i]->Render();
    for (size_t i = 0; i < world.size(); i++) world[i]->Render();
    for (size_t i = 0; i < items.size(); i++) items[i]->Render();
    player.Render();
    for (size_t i = 0; i < nets.size(); i++) nets[i]->Render();
    for (size_t i = 0; i < birds.size(); i++) birds[i]->Render();
    sky.DrawRain();

    // интерфейс: две строки сверху и подсказка снизу
    const Stats& s = player.S();
    Gfx::Text(16, 12, L"HP: " + to_wstring(s.hp) + L"/" + to_wstring(Cfg::MaxHp) +
                      L"    Сети: " + to_wstring(s.nets) + L"/" + to_wstring(player.Body().NetCapacity()) +
                      L"    Деньги: " + to_wstring(s.money) + L" $" +
                      L"    Яблоки: " + to_wstring(tree->Apples()) +
                      L"    Поймано птиц: " + to_wstring(s.caught), Col::White);
    Gfx::Text(16, 36, wstring(L"Костюм: ") + player.Body().Name(), Col::Yellow, Gfx::FontSize::Small);
    Gfx::Text(Cfg::WorldW - 300, 12, wstring(L"Время: ") + sky.TimeName() + L"    Погода: " + sky.WeatherName(), Col::White);
    if (statusTimer > 0)
        Gfx::Text(Cfg::WorldW / 2, 70, status, Col::Yellow, Gfx::FontSize::Normal, Gfx::Align::Center);
    Gfx::Text(Cfg::WorldW / 2, Cfg::WorldH - 24,
              L"Стрелки/WASD - ходьба   Пробел - сеть   E у магазина - купить сети   "
              L"Подойдите к птице, чтобы прогнать   Упритесь в дом/лавку/магазин на секунду - смена костюма   Esc - выход",
              Col::Gray, Gfx::FontSize::Small, Gfx::Align::Center);

    if (gameOver)
    {
        Gfx::Text(Cfg::WorldW / 2, 380, endText, Col::Red, Gfx::FontSize::Big, Gfx::Align::Center);
        Gfx::Text(Cfg::WorldW / 2, 430, L"Поймано птиц: " + to_wstring(s.caught) + L"    R - заново",
                  Col::White, Gfx::FontSize::Normal, Gfx::Align::Center);
    }

    Gfx::Present();
}