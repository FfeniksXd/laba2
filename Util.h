/******************************************************************************|
 *                             Курс ПО                                         *
 *******************************************************************************
 * File name     : Util.h                                                      *
 * Language      : CPP                                                         *
 * Programmers   : Машков Никита Артемович                                     *
 * Comment       : Вспомогательные функции: случайные числа, расстояния.       *
 ******************************************************************************/

#pragma once
#include "Config.h"
#include <random>
#include <cmath>

namespace Util
{
    inline std::mt19937& Rng()
    {
        static std::mt19937 rng(std::random_device{}());
        return rng;
    }

    inline int RandInt(int lo, int hi)
    {
        return std::uniform_int_distribution<int>(lo, hi)(Rng());
    }

    inline double RandReal(double lo, double hi)
    {
        return std::uniform_real_distribution<double>(lo, hi)(Rng());
    }

    inline double Dist(double x1, double y1, double x2, double y2)
    {
        return std::hypot(x2 - x1, y2 - y1);
    }

    inline bool RectsOverlap(const RECT& a, const RECT& b)
    {
        return !(a.left >= b.right || a.right <= b.left ||
                 a.top >= b.bottom || a.bottom <= b.top);
    }
}
