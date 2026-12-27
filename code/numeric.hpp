#pragma once
#include "base.hpp"
//@ternary
// Минимум выпуклой функции на [l, r]
template <class F> ld ternary(ld l, ld r, F f, int iters = 100) {
    while (iters--) {
        ld a = l + (r - l) / 3, b = r - (r - l) / 3;
        if (f(a) < f(b)) r = b; else l = a;
    }
    return (l + r) / 2;
}
// Золотое сечение: одно вычисление f на шаг вместо двух
template <class F> ld golden(ld l, ld r, F f, int iters = 100) {
    const ld g = (sqrtl(5.0L) - 1) / 2;
    ld a = r - g * (r - l), b = l + g * (r - l), fa = f(a), fb = f(b);
    while (iters--) {
        if (fa < fb) { r = b, b = a, fb = fa; a = r - g * (r - l), fa = f(a); }
        else         { l = a, a = b, fa = fb; b = l + g * (r - l), fb = f(b); }
    }
    return (l + r) / 2;
}
//@end
//@simpson
// Интеграл f по [l, r] методом Симпсона с адаптивным шагом
template <class F> ld simpson(F f, ld l, ld r, ld eps = 1e-10L, int depth = 30) {
    auto S = [&](ld a, ld b) { return (b - a) / 6 * (f(a) + 4 * f((a + b) / 2) + f(b)); };
    function<ld(ld, ld, ld, ld, int)> go = [&](ld a, ld b, ld whole, ld e, int d) -> ld {
        ld m = (a + b) / 2, L = S(a, m), R = S(m, b);
        if (d == 0 || fabsl(L + R - whole) < 15 * e) return L + R + (L + R - whole) / 15;
        return go(a, m, L, e / 2, d - 1) + go(m, b, R, e / 2, d - 1);
    };
    return go(l, r, S(l, r), eps, depth);
}
//@end
//@descent
// Геометрическая медиана: точка с минимальной суммой расстояний. Спуск с уменьшением шага
pd geometricMedian(const vector<pd>& p) {
    auto f = [&](pd q) { ld s = 0; for (pd a : p) s += len(a - q); return s; };
    pd q = p[0];
    ld cur = f(q), phi = 0;
    for (ld step = 1e4L; step > 1e-9L;) {
        bool moved = false;
        phi += 1;                                       // каждый раз новые направления: см. текст
        for (int k = 0; k < 8 && !moved; k++) {
            pd t = q + pd{cosl(phi + k * PI / 4), sinl(phi + k * PI / 4)} * step;
            ld v = f(t);
            if (v < cur) cur = v, q = t, moved = true;
        }
        if (!moved) step *= 0.8L;
    }
    return q;
}
//@end
//@anneal
// Каркас имитации отжига: f минимизируется, limit — секунды
template <class F> pd anneal(pd start, F f, ld T0, ld T1, ld limit) {
    mt19937_64 rng(712367);
    uniform_real_distribution<double> U(0, 1);
    auto begin = chrono::steady_clock::now();
    pd cur = start, best = start;
    ld fc = f(cur), fb = fc;
    while (true) {
        ld t = chrono::duration<double>(chrono::steady_clock::now() - begin).count() / limit;
        if (t >= 1) break;
        ld T = T0 * powl(T1 / T0, t);                   // и температура, и размер шага
        ld phi = 2 * PI * U(rng), r = T * U(rng);
        pd nxt = cur + pd{r * cosl(phi), r * sinl(phi)};
        ld fn = f(nxt);
        if (fn < fc || U(rng) < expl((fc - fn) / T)) cur = nxt, fc = fn;
        if (fc < fb) best = cur, fb = fc;
    }
    return best;
}
//@end
