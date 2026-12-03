/******************************************************************************|
 *                             ПО                                              *
 *******************************************************************************
 * File name     : Human.h                                                     *
 * Language      : CPP                                                         *
 * Programmers   : Машков Никита Артемович                                     *
 * Created       : 19.11.2025                                                  *
 * Last Revision : 22.11.2025                                                  *
 * Comment       : Базовые графические классы и человечки.                     *
 *                 Show() делает объект видимым, Draw() рисует его в буфер,    *
 *                 Render() рисует только видимые объекты (каждый кадр).       *
 ******************************************************************************/

#pragma once
#include "Config.h"
#include "Gfx.h"

// Хук перерисовки: нужен только блокирующим методам Drag()
extern void (*RedrawHook)();

// Интерфейс для объектов, которые можно показать/скрыть
class IDrawable {
public:
    virtual ~IDrawable() = default;
    virtual void Show() = 0;
    virtual void Hide() = 0;
};

class Location {
protected:
    int X;
    int Y;

public:
    Location(int InitX, int InitY);
    virtual ~Location() = default;
    int GetX() const { return X; }
    int GetY() const { return Y; }
    void SetX(int newX) { X = newX; }
    void SetY(int newY) { Y = newY; }
};

/*-----------------------  Класс ТОЧКА ----------------------------------*/
class Point : public Location, public IDrawable {
protected:
    bool Visible;

public:
    Point(int InitX, int InitY);
    virtual ~Point() = default;
    virtual void Draw();                       // рисует объект в буфер
    virtual void Show() override;
    virtual void Hide() override;
    void Render() { if (Visible) Draw(); }
    virtual void Drag(int step);
    void MoveTo(int NewX, int NewY);
    bool IsVisible() const { return Visible; }
};

/*-----------------------  Класс КРУГ  ----------------------------------*/
class Circle : public Point {
protected:
    int Radius;
    COLORREF color;

public:
    Circle(int InitX, int InitY, int InitRadius);
    virtual ~Circle() = default;
    virtual void Draw() override;
    virtual void Drag(int step) override;
    void Expand(int DeltaRad);
    void Reduce(int DeltaRad);
    int  GetRadius() const { return Radius; }
    void SetColor(COLORREF c) { color = c; }
};

/*-----------------------  Класс ЛИНИЯ ----------------------------------*/
class Line : public Location, public IDrawable {
protected:
    int X2, Y2;
    bool Visible;
    COLORREF color;

public:
    Line(int InitX1, int InitY1, int InitX2, int InitY2);
    virtual ~Line() = default;
    virtual void Draw();
    virtual void Show() override;
    virtual void Hide() override;
    void Render() { if (Visible) Draw(); }
    virtual void Drag(int step);
    void MoveTo(int NewX1, int NewY1, int NewX2, int NewY2);
    void SetColor(COLORREF c) { color = c; }
    int GetX2() const { return X2; }
    int GetY2() const { return Y2; }
};

/*-----------------------  Класс ОБЪЕКТ -------------------------*/
class Object : public Point {
protected:
    int width;
    int height;
    bool lit;           // игрок рядом - здание "оживает" (горят окна)

public:
    Object(int InitX, int InitY, int InitWidth, int InitHeight);
    virtual ~Object() = default;
    virtual void Draw() override = 0;
    int GetWidth() const { return width; }
    int GetHeight() const { return height; }
    void SetLit(bool l) { lit = l; }

    RECT Bounds() const { RECT r = { X, Y, X + width, Y + height }; return r; }
    RECT Zone(int pad) const { RECT r = Bounds(); r.left -= pad; r.top -= pad; r.right += pad; r.bottom += pad; return r; }

    virtual int  CostumeId() const { return -1; }   // какой костюм даёт касание
    virtual bool IsSolid() const { return true; }   // можно ли пройти сквозь
};

/*-----------------------  Класс ЧЕЛОВЕК -------------------------*/
enum Costume { COS_PLAIN = 0, COS_STICK = 1, COS_HAT = 2, COS_BACKPACK = 3, COS_COUNT = 4 };

// Части тела: каждая может "пострадать" и стать красной
enum BodyPart { PART_HEAD = 0, PART_TORSO, PART_ARM_L, PART_ARM_R, PART_LEG_L, PART_LEG_R, PART_COUNT };

class Human : public Point {
protected:
    int radius;
    int bodyX2;
    int bodyY2;
    int hurtMask;       // бит i = часть тела i пострадала
    bool wet;           // ноги мокрые (после лужи) - рисуются синими

    void DrawBody(COLORREF c) const;
    virtual void DrawAccessory(COLORREF c) const { (void)c; }

public:
    Human(int headX, int headY, int bodyEndX, int bodyEndY, int headRadius);
    virtual ~Human() = default;
    int GetBodyX2() const { return bodyX2; }
    int GetBodyY2() const { return bodyY2; }
    int BodyMidY() const { return Y + radius + (bodyY2 - Y - radius) / 2; }

    virtual void Draw() override;
    virtual void Drag(int step) override;
    void MoveTo(int NewHeadX, int NewHeadY, int NewBodyEndX, int NewBodyEndY);
    void Move(int dx, int dy);

    RECT FeetBox() const;       // для столкновений со зданиями
    RECT HitBox() const;        // для ударов птиц
    int  CenterX() const { return X; }
    int  CenterY() const { return (Y + bodyY2) / 2; }

    // Пострадавшие части тела (меняют цвет, лечатся у больницы)
    int  PartAt(int px, int py) const;      // какая часть тела в этой точке
    void HurtPart(int part) { hurtMask |= (1 << part); }
    bool HealOnePart();                     // false - лечить нечего
    int  HurtMask() const { return hurtMask; }
    void SetHurtMask(int m) { hurtMask = m; }
    void SetWet(bool w) { wet = w; }

    // Свойства костюма (переопределяются в наследниках)
    virtual COLORREF Color() const { return RGB(255, 0, 255); }
    virtual int  CostumeId() const { return COS_PLAIN; }
    virtual const wchar_t* Name() const { return L"Обычный"; }
    virtual int  Discount() const { return 0; }        // скидка в магазине, %
    virtual int  NetCapacity() const { return 5; }     // сколько сетей можно нести
    virtual int  ScareRadius() const { return 30; }    // на каком расстоянии пугаются птицы
};

/*-----------------------  Класс ЧЕЛОВЕК С ПАЛКОЙ ----------------------*/
class HumanWithStick : public Human {
protected:
    virtual void DrawAccessory(COLORREF c) const override;
public:
    HumanWithStick(int headX, int headY, int bodyEndX, int bodyEndY, int headRadius);
    virtual COLORREF Color() const override { return RGB(0, 255, 0); }
    virtual int  CostumeId() const override { return COS_STICK; }
    virtual const wchar_t* Name() const override { return L"С палкой: птицы пугаются дальше"; }
    virtual int  ScareRadius() const override { return 55; }
};

/*-----------------------  Класс ЧЕЛОВЕК В ШЛЯПЕ -----------------------*/
class HumanWithHat : public Human {
protected:
    virtual void DrawAccessory(COLORREF c) const override;
public:
    HumanWithHat(int headX, int headY, int bodyEndX, int bodyEndY, int headRadius);
    virtual COLORREF Color() const override { return RGB(255, 255, 0); }
    virtual int  CostumeId() const override { return COS_HAT; }
    virtual const wchar_t* Name() const override { return L"В шляпе: скидка 20% в магазине"; }
    virtual int  Discount() const override { return 20; }
};

/*-----------------------  Класс ЧЕЛОВЕК С РЮКЗАКОМ --------------------*/
class HumanWithBackpack : public Human {
protected:
    virtual void DrawAccessory(COLORREF c) const override;
public:
    HumanWithBackpack(int headX, int headY, int bodyEndX, int bodyEndY, int headRadius);
    virtual COLORREF Color() const override { return RGB(0, 255, 255); }
    virtual int  CostumeId() const override { return COS_BACKPACK; }
    virtual const wchar_t* Name() const override { return L"С рюкзаком: до 10 сетей"; }
    virtual int  NetCapacity() const override { return 10; }
};

//IDrawable (интерфейс)
//├── Location
//│   ├── Point → реализует IDrawable
//│   │   ├── Circle ── Net
//│   │   ├── Object (абстрактный) ── House, Bench, Shop, Hospital, AppleTree, Tree
//│   │   ├── Human ── HumanWithStick, HumanWithHat, HumanWithBackpack
//│   │   ├── Bird ── Sparrow, Crow
//│   │   └── Item ── Rock, Medkit
//│   └── Line ── Gun