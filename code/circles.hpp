#pragma once
#include "lines.hpp"
//@circleline
// Общие точки прямой ab и окружности (o, r): 0, 1 или 2, в порядке от a к b
vector<pd> circleLine(pd o, ld r, pd a, pd b) {
    pd h = proj(o, a, b);                       // середина хорды
    ld d2 = r * r - norm2(h - o);               // квадрат половины хорды
    if (sgn(d2) < 0) return {};
    if (sgn(d2) == 0) return {h};
    pd v = (b - a) * (sqrtl(d2) / len(b - a));
    return {h - v, h + v};
}
//@end
//@circlecircle
// Общие точки двух окружностей с разными центрами
vector<pd> circleCircle(pd o1, ld r1, pd o2, ld r2) {
    pd v = o2 - o1;
    ld d = len(v);
    if (sgn(d) == 0) return {};                 // концентрические: отдельный случай
    ld x = (d * d + r1 * r1 - r2 * r2) / (2 * d);   // от o1 до общей хорды
    ld h2 = r1 * r1 - x * x;                        // квадрат половины хорды
    pd h = o1 + v * (x / d);
    if (sgn(h2) < 0) return {};
    if (sgn(h2) == 0) return {h};
    pd w = rot90(v) * (sqrtl(h2) / d);
    return {h - w, h + w};
}
//@end
//@tangent
// Точки касания касательных из p к окружности (o, r); p строго снаружи
array<pd, 2> tangentPoints(pd p, pd o, ld r) {
    pd v = p - o;
    ld d2 = norm2(v);
    pd h = o + v * (r * r / d2);
    pd w = rot90(v) * (r * sqrtl(d2 - r * r) / d2);
    return {h - w, h + w};
}
//@end
//@commontangent
// Общие касательные двух окружностей: пары точек касания {на первой, на второй}
vector<array<pd, 2>> commonTangents(pd o1, ld r1, pd o2, ld r2) {
    vector<array<pd, 2>> res;
    pd d = o2 - o1;
    ld d2 = norm2(d);
    if (sgn(d2) == 0) return res;
    for (int s : {1, -1}) {                     // 1 — внешние касательные, -1 — внутренние
        ld dr = r1 - s * r2, h2 = d2 - dr * dr;
        if (sgn(h2) < 0) continue;
        h2 = max(h2, (ld)0);
        for (int t : {1, -1}) {
            pd n = (d * dr + rot90(d) * (t * sqrtl(h2))) / d2;   // единичная нормаль
            res.push_back({o1 + n * r1, o2 + n * (s * r2)});
            if (sgn(h2) == 0) break;            // окружности касаются: касательная одна
        }
    }
    return res;
}
//@end
//@circum
pd circumcenter(pd a, pd b, pd c) {             // центр описанной окружности
    b = b - a, c = c - a;
    ld D = 2 * cross(b, c), B = norm2(b), C = norm2(c);
    return a + pd{(c.y * B - b.y * C) / D, (b.x * C - c.x * B) / D};
}
pd incenter(pd a, pd b, pd c) {                 // центр вписанной окружности
    ld A = len(b - c), B = len(c - a), C = len(a - b);
    return (a * A + b * B + c * C) / (A + B + C);
}
//@end
//@lens
// Площадь пересечения двух кругов
ld lensArea(pd o1, ld r1, pd o2, ld r2) {
    ld d = len(o2 - o1);
    if (d >= r1 + r2) return 0;
    if (d <= fabsl(r1 - r2)) return PI * min(r1, r2) * min(r1, r2);
    auto segment = [&](ld r, ld x) {            // сегмент круга r, отсечённый хордой на расстоянии x
        ld a = acosl(max((ld)-1, min((ld)1, x / r)));
        return r * r * (a - sinl(2 * a) / 2);
    };
    ld x = (d * d + r1 * r1 - r2 * r2) / (2 * d);
    return segment(r1, x) + segment(r2, d - x);
}
//@end
