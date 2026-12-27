#pragma once
#include "std.hpp"
//@point
using namespace std;
using ll = long long;
using ld = long double;
using i128 = __int128;

const ld EPS = 1e-9L;
const ld PI = acosl(-1.0L);

// Знак числа: для целых точный, для вещественных с допуском EPS
template <class T> int sgn(T x) {
    if constexpr (is_floating_point_v<T>) return x > EPS ? 1 : (x < -EPS ? -1 : 0);
    else return (x > 0) - (x < 0);
}

template <class T> struct Point {
    T x{}, y{};
    Point operator+(Point o) const { return {x + o.x, y + o.y}; }
    Point operator-(Point o) const { return {x - o.x, y - o.y}; }
    Point operator*(T k) const { return {x * k, y * k}; }
    Point operator/(T k) const { return {x / k, y / k}; }
    bool operator==(Point o) const { return sgn(x - o.x) == 0 && sgn(y - o.y) == 0; }
    bool operator<(Point o) const { return x != o.x ? x < o.x : y < o.y; }
};
using pt = Point<ll>;   // целые координаты: всё точно
using pd = Point<ld>;   // вещественные: только когда без них никак

template <class T> T dot(Point<T> a, Point<T> b) { return a.x * b.x + a.y * b.y; }
template <class T> T cross(Point<T> a, Point<T> b) { return a.x * b.y - a.y * b.x; }
// [ab, ac]: > 0, если c слева от направленной прямой a -> b
template <class T> T cross(Point<T> a, Point<T> b, Point<T> c) { return cross(b - a, c - a); }
template <class T> T norm2(Point<T> a) { return dot(a, a); }          // квадрат длины
template <class T> ld len(Point<T> a) { return hypotl(a.x, a.y); }    // длина
pd toD(pt p) { return {(ld)p.x, (ld)p.y}; }
//@end
//@angle
// Ориентированный угол от a к b, в (-pi, pi]
template <class T> ld angle(Point<T> a, Point<T> b) {
    return atan2l((ld)cross(a, b), (ld)dot(a, b));
}
// Поворот на 90° против часовой стрелки: без синусов и в целых числах
template <class T> Point<T> rot90(Point<T> a) { return {-a.y, a.x}; }
// Поворот на произвольный угол phi против часовой стрелки
pd rotate(pd a, ld phi) {
    ld c = cosl(phi), s = sinl(phi);
    return {a.x * c - a.y * s, a.x * s + a.y * c};
}
//@end
//@polar
// Полуплоскость: 0 для углов [0, pi), 1 для углов [pi, 2pi)
template <class T> int half(Point<T> a) { return (a.y > 0 || (a.y == 0 && a.x > 0)) ? 0 : 1; }
// Сравнение по полярному углу из [0, 2pi). Нулевой вектор передавать нельзя
template <class T> bool byAngle(Point<T> a, Point<T> b) {
    int ha = half(a), hb = half(b);
    if (ha != hb) return ha < hb;
    return cross(a, b) > 0;
}
//@end
