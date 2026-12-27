#pragma once
#include "base.hpp"
//@degrees
ld toRad(ld deg) { return deg * PI / 180; }
ld toDeg(ld rad) { return rad * 180 / PI; }
//@end
//@normalize
// Приводит угол к [0, 2pi)
ld normAngle(ld x) {
    x = fmodl(x, 2 * PI);
    if (x < 0) x += 2 * PI;
    return x >= 2 * PI ? 0 : x;             // крошечный минус мог округлиться до 2pi
}
// Кратчайший поворот от a к b со знаком: [-pi, pi], плюс — против часовой
ld angleDiff(ld a, ld b) { return remainderl(b - a, 2 * PI); }
// Лежит ли направление x на дуге от a до b против часовой стрелки (концы включены)
bool inArc(ld x, ld a, ld b) {
    ld t = normAngle(x - a), w = normAngle(b - a);
    if (w > 2 * PI - EPS) w = 0;            // a и b совпали с точностью до округления
    return t <= w + EPS || t >= 2 * PI - EPS;
}
//@end
//@triangle
// Угол против стороны a в треугольнике со сторонами a, b, c
ld angleBySides(ld a, ld b, ld c) {
    ld s = (a + b + c) * (b + c - a) * (a + c - b) * (a + b - c);       // 16 S^2
    return atan2l(sqrtl(max((ld)0, s)), b * b + c * c - a * a);
}
// Третья сторона по двум сторонам и углу между ними
ld thirdSide(ld b, ld c, ld A) {
    ld t = sinl(A / 2);
    return sqrtl((b - c) * (b - c) + 4 * b * c * t * t);
}
// Известны стороны a, b и угол A против a. Возможные длины третьей стороны: 0, 1 или 2
vector<ld> sideSSA(ld a, ld b, ld A) {
    ld h = b * sinl(A), d2 = (a - h) * (a + h);
    if (fabsl(d2) < 1e-15L * b * b) d2 = 0;  // касание: один ответ, а не два близких
    if (d2 < 0) return {};
    ld m = b * cosl(A), d = sqrtl(d2);
    vector<ld> r;
    if (m - d > EPS && d > 0) r.push_back(m - d);
    if (m + d > EPS) r.push_back(m + d);
    return r;
}
//@end
//@solve
// Все x из [0, 2pi), для которых a*cos(x) + b*sin(x) = c; (a, b) != (0, 0)
vector<ld> solveTrig(ld a, ld b, ld c) {
    ld R = hypotl(a, b), phi = atan2l(b, a);
    if (fabsl(c) > R + EPS) return {};
    if (fabsl(c) > R - EPS) return {normAngle(c > 0 ? phi : phi + PI)};    // максимум или минимум
    ld t = acosl(c / R);
    return {normAngle(phi - t), normAngle(phi + t)};
}
//@end
//@ngon
// Правильный n-угольник: центр o, радиус описанной окружности R, первая вершина под углом a0
vector<pd> regularPolygon(int n, pd o, ld R, ld a0 = 0) {
    vector<pd> p(n);
    for (int i = 0; i < n; i++) {
        ld a = a0 + 2 * PI * i / n;         // угол считаем заново, а не прибавляем шаг
        p[i] = o + pd{R * cosl(a), R * sinl(a)};
    }
    return p;
}
//@end
