/******************************************************************************|
 *                             Курс ПО                                         *
 *******************************************************************************
 * File name     : Sky.h                                                       *
 * Language      : CPP                                                         *
 * Programmers   : Машков Никита Артемович                                     *
 * Comment       : Время суток и погода. Время идёт по кругу (день - вечер -   *
 *                 ночь - утро), погода меняется случайно (ясно, дождь,        *
 *                 туман). Освещение и туман применяются ко всем цветам кадра  *
 *                 в Gfx, а на игру влияют: ночью окна горят и вороны злее,    *
 *                 в дождь больше луж, в тумане птицы хуже видят яблоню.       *
 ******************************************************************************/

#pragma once
#include "Config.h"
#include <vector>

enum class Weather { Clear, Rain, Fog };

class Sky
{
private:
    struct Drop { double x, y, speed; };

    std::vector<Drop> drops;
    int dayTick;               // положение в суточном цикле
    Weather weather;
    int weatherTimer;          // через сколько тиков погода сменится
    double rainLevel;          // 0..1, меняется плавно
    double fogLevel;           // 0..0.45, меняется плавно

    double TimeBrightness() const;

public:
    Sky();
    void Reset();
    void Update();
    void DrawRain() const;

    double Brightness() const;                 // 1 - день, около 0.4 - ночь
    double Fog() const { return fogLevel; }
    bool   Night() const { return TimeBrightness() < 0.6; }
    bool   Raining() const { return rainLevel > 0.5; }
    const wchar_t* TimeName() const;
    const wchar_t* WeatherName() const;
};