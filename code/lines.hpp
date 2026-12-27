#pragma once
#include "base.hpp"
//@line
// Прямая a*x + b*y + c = 0; (a, b) — нормаль, смотрит влево от направления p -> q
struct Line {
    ll a, b, c;
    Line(pt p, pt q) : a(p.y - q.y), b(q.x - p.x), c(-(a * p.x + b * p.y)) {}
    ll eval(pt p) const { return a * p.x + b * p.y + c; }   // то же, что cross(p, q, точка)
    // Канонический вид: одинаковые прямые дают одинаковые тройки
    void normalize() {
        ll g = gcd(gcd(llabs(a), llabs(b)), llabs(c));
        if (a < 0 || (a == 0 && b < 0)) g = -g;
        a /= g, b /= g, c /= g;
    }
};
//@end
//@lineinter
// Пересечение прямых ab и cd; nullopt, если параллельны или совпадают
optional<pd> lineInter(pd a, pd b, pd c, pd d) {
    pd u = b - a, v = d - c;
    ld k = cross(u, v);
    if (sgn(k) == 0) return nullopt;
    return a + u * (cross(c - a, v) / k);
}
//@end
//@proj
pd proj(pd p, pd a, pd b) {                 // основание перпендикуляра из p на прямую ab
    pd v = b - a;
    return a + v * (dot(p - a, v) / norm2(v));
}
pd reflect(pd p, pd a, pd b) { return proj(p, a, b) * 2 - p; }  // симметрия относительно ab
//@end
//@dist
template <class T> ld distLine(Point<T> p, Point<T> a, Point<T> b) {
    return fabsl((ld)cross(a, b, p)) / len(b - a);
}
template <class T> ld distSeg(Point<T> p, Point<T> a, Point<T> b) {
    if (dot(b - a, p - a) <= 0) return len(p - a);   // проекция левее a (или a == b)
    if (dot(a - b, p - b) <= 0) return len(p - b);   // проекция правее b
    return distLine(p, a, b);
}
//@end
//@segcross
template <class T> bool onSegment(Point<T> p, Point<T> a, Point<T> b) {
    return sgn(cross(a, b, p)) == 0 && sgn(dot(a - p, b - p)) <= 0;
}
bool overlap(ll a, ll b, ll c, ll d) {               // пересекаются ли проекции
    if (a > b) swap(a, b);
    if (c > d) swap(c, d);
    return max(a, c) <= min(b, d);
}
// Есть ли общая точка у отрезков ab и cd (концы включены, отрезок может быть точкой)
bool segCross(pt a, pt b, pt c, pt d) {
    return overlap(a.x, b.x, c.x, d.x) && overlap(a.y, b.y, c.y, d.y)
        && sgn(cross(a, b, c)) * sgn(cross(a, b, d)) <= 0
        && sgn(cross(c, d, a)) * sgn(cross(c, d, b)) <= 0;
}
//@end
//@seginter
// Пересечение отрезков: пусто, одна точка или два конца общего отрезка
vector<pd> segInter(pt a, pt b, pt c, pt d) {
    if (!segCross(a, b, c, d)) return {};
    ll k = cross(b - a, d - c);
    if (k != 0) {
        ld t = (ld)cross(c - a, d - c) / k;          // до этой строки всё точно
        return {toD(a) + toD(b - a) * t};
    }
    if (b < a) swap(a, b);                           // все четыре точки на одной прямой
    if (d < c) swap(c, d);
    pt l = max(a, c), r = min(b, d);
    if (l == r) return {toD(l)};
    return {toD(l), toD(r)};
}
ld distSegSeg(pt a, pt b, pt c, pt d) {
    if (segCross(a, b, c, d)) return 0;
    return min({distSeg(a, c, d), distSeg(b, c, d), distSeg(c, a, b), distSeg(d, a, b)});
}
//@end
