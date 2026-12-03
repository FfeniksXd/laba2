/******************************************************************************|
 *                             Курс ПО                                         *
 *******************************************************************************
 * File name     : Config.h                                                    *
 * Language      : CPP                                                         *
 * Programmers   : Машков Никита Артемович                                     *
 * Comment       : Общие константы и подключение windows.h. Мир имеет           *
 *                 фиксированный размер 1600x900 и растягивается на окно.      *
 ******************************************************************************/

#pragma once

#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef UNICODE
#define UNICODE
#endif
#ifndef _UNICODE
#define _UNICODE
#endif

#include <windows.h>
#include <cmath>
#include <string>

#define KEY_DOWN(vk_code) ((GetAsyncKeyState(vk_code) & 0x8000) ? 1 : 0)

namespace Cfg
{
    const int WorldW = 1600;
    const int WorldH = 900;
    const int TickMs = 16;            // шаг логики (~60 тиков в секунду)

    // размеры человечка
    const int HeadR     = 7;
    const int BodyLen   = 26;
    const int ArmLen    = 14;
    const int LegLen    = 16;
    const int LegSpread = 9;

    const int PlayerSpeed = 4;
    const int MaxHp       = 100;
    const int StartApples = 8;
    const int StartNets   = 5;
    const int MaxBirds    = 6;        // одновременно на экране
    const int NetPackSize = 5;        // сколько сетей даёт одна покупка
    const int NetPackCost = 10;
}

namespace Col
{
    const COLORREF Ground = RGB(28, 58, 34);
    const COLORREF Path   = RGB(70, 62, 44);
    const COLORREF White  = RGB(255, 255, 255);
    const COLORREF Black  = RGB(0, 0, 0);
    const COLORREF Red    = RGB(230, 60, 60);
    const COLORREF Green  = RGB(80, 220, 100);
    const COLORREF Yellow = RGB(255, 230, 80);
    const COLORREF Gray   = RGB(170, 170, 170);
    const COLORREF Hurt   = RGB(220, 40, 40);     // цвет пострадавшей части тела
    const COLORREF Wet    = RGB(70, 140, 255);    // цвет мокрых ног
}