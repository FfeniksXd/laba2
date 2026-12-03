/******************************************************************************|
 *                             Курс ПО                                         *
 *******************************************************************************
 * File name     : Game.h                                                      *
 * Language      : CPP                                                         *
 * Programmers   : Машков Никита Артемович                                     *
 * Comment       : Менеджер игры: сцена, появление птиц, взаимодействия        *
 *                 объектов (птицы - яблоня - игрок - сети - здания).          *
 ******************************************************************************/

#pragma once
#include "Config.h"
#include "Human.h"
#include "Buildings.h"
#include "Weapon.h"
#include "Bird.h"
#include "Player.h"
#include "Items.h"
#include "sky.h"
#include <memory>
#include <string>
#include <vector>

class Game
{
private:
    HWND hwnd;
    bool focused;
    bool prevKeys[256];

    std::vector<std::unique_ptr<Object>> decor;     // деревья для фона
    std::vector<std::unique_ptr<Object>> world;     // здания и яблоня
    std::vector<std::unique_ptr<Bird>>   birds;
    std::vector<std::unique_ptr<Net>>    nets;
    std::vector<std::unique_ptr<Item>>   items;     // камни и аптечки
    std::vector<std::unique_ptr<Puddle>> puddles;   // лужи
    Player player;
    Sky sky;                  // время суток и погода

    AppleTree* tree;          // указатели на объекты внутри world
    Hospital*  hospital;
    Shop*      shop;

    bool gameOver;
    std::wstring endText;
    std::wstring status;
    int statusTimer;
    int spawnTimer, spawnInterval;
    int healTick;
    int itemTimer;
    int puddleTimer;
    bool inPuddle;

    bool Pressed(int vk);                  // одиночное нажатие клавиши
    void Reset();
    void SetStatus(const std::wstring& s);
    void SpawnBird();
    void UpdateBirds();
    void UpdateNets();
    void CheckNetHits();                   // сеть - птица
    void CheckBirdHits();                  // птица - игрок
    void CheckBuildings();                 // игрок - больница и магазин
    void CheckGameOver();
    void SpawnItem(int kind, bool landed);   // kind: 0 - камень, 1 - аптечка
    void UpdateItems();
    void CheckItemHits();                  // предмет - игрок
    void UpdateBuildingLights();           // игрок рядом - здания оживают
    bool FindFreeSpot(int& x, int& y, int half);   // случайное место не внутри зданий
    void SpawnPuddle();
    void UpdatePuddles();                  // игрок - лужа

public:
    Game(HWND window);
    bool Update();            // false - выход из программы
    void Render();
};