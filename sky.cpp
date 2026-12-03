/******************************************************************************|
 *                             Курс ПО                                         *
 *******************************************************************************
 * File name     : Sky.cpp                                                     *
 * Language      : CPP                                                         *
 * Programmers   : Машков Никита Артемович                                     *
 * Comment       : Реализация смены времени суток и погоды.                    *
 ******************************************************************************/

#include "sky.h"
#include "Gfx.h"
#include "Util.h"

namespace
{
    // длительности частей суток в тиках (весь цикл - 2 минуты)
    const int DayLen   = 3600;
    const int DuskLen  = 600;
    const int NightLen = 2400;
    const int DawnLen  = 600;
    const int CycleLen = DayLen + DuskLen + NightLen + DawnLen;

    const double NightBright = 0.4;
    const int    DropCount   = 160;
}

Sky::Sky()
{
    Reset();
}

void Sky::Reset()
{
    dayTick = 600;                       // игра начинается днём
    weather = Weather::Clear;
    weatherTimer = Util::RandInt(1200, 2400);
    rainLevel = 0;
    fogLevel = 0;

    drops.clear();
    for (int i = 0; i < DropCount; i++)
    {
        Drop d;
        d.x = Util::RandReal(0, Cfg::WorldW);
        d.y = Util::RandReal(0, Cfg::WorldH);
        d.speed = Util::RandReal(14, 20);
        drops.push_back(d);
    }
}

// Яркость по времени суток: днём 1, вечером плавно темнеет, ночью 0.4, утром светлеет
double Sky::TimeBrightness() const
{
    int t = dayTick;
    if (t < DayLen) return 1.0;
    t -= DayLen;
    if (t < DuskLen) return 1.0 - (1.0 - NightBright) * t / DuskLen;
    t -= DuskLen;
    if (t < NightLen) return NightBright;
    t -= NightLen;
    return NightBright + (1.0 - NightBright) * t / DawnLen;
}

double Sky::Brightness() const
{
    return TimeBrightness() * (1.0 - 0.2 * rainLevel);   // в дождь чуть темнее
}

void Sky::Update()
{
    dayTick = (dayTick + 1) % CycleLen;

    // время от времени погода меняется на другую
    if (--weatherTimer <= 0)
    {
        weatherTimer = Util::RandInt(1200, 2400);
        Weather w;
        do
        {
            int r = Util::RandInt(0, 99);
            w = (r < 40) ? Weather::Clear : (r < 70 ? Weather::Rain : Weather::Fog);
        } while (w == weather);
        weather = w;
    }

    // дождь и туман набирают силу постепенно
    rainLevel += ((weather == Weather::Rain ? 1.0 : 0.0) - rainLevel) * 0.01;
    fogLevel  += ((weather == Weather::Fog ? 0.45 : 0.0) - fogLevel) * 0.01;

    if (rainLevel > 0.02)
    {
        for (size_t i = 0; i < drops.size(); i++)
        {
            drops[i].y += drops[i].speed;
            drops[i].x -= 3;
            if (drops[i].y > Cfg::WorldH)
            {
                drops[i].y = -10;
                drops[i].x = Util::RandReal(0, Cfg::WorldW + 50);
            }
        }
    }
}

void Sky::DrawRain() const
{
    if (rainLevel < 0.05) return;
    size_t n = (size_t)(drops.size() * rainLevel);       // капель тем больше, чем сильнее дождь
    for (size_t i = 0; i < n; i++)
        Gfx::Seg((int)drops[i].x, (int)drops[i].y, (int)drops[i].x - 3, (int)drops[i].y + 10,
                 RGB(160, 190, 235), 1);
}

const wchar_t* Sky::TimeName() const
{
    if (dayTick < DayLen) return L"День";
    if (dayTick < DayLen + DuskLen) return L"Вечер";
    if (dayTick < DayLen + DuskLen + NightLen) return L"Ночь";
    return L"Утро";
}

const wchar_t* Sky::WeatherName() const
{
    switch (weather)
    {
    case Weather::Rain: return L"Дождь";
    case Weather::Fog:  return L"Туман";
    default:            return L"Ясно";
    }
}