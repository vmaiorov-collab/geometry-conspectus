#pragma once
#include "base.hpp"
//@p3
template <class T> struct Point3 {
    T x{}, y{}, z{};
    Point3 operator+(Point3 o) const { return {x + o.x, y + o.y, z + o.z}; }
    Point3 operator-(Point3 o) const { return {x - o.x, y - o.y, z - o.z}; }
    Point3 operator*(T k) const { return {x * k, y * k, z * k}; }
    Point3 operator/(T k) const { return {x / k, y / k, z / k}; }
};
using p3 = Point3<ll>;
using d3 = Point3<ld>;
template <class T> T dot(Point3<T> a, Point3<T> b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
template <class T> Point3<T> cross(Point3<T> a, Point3<T> b) {
    return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x};
}
template <class T> T norm2(Point3<T> a) { return dot(a, a); }
template <class T> ld len(Point3<T> a) { return sqrtl((ld)norm2(a)); }
// 6 ориентированных объёмов тетраэдра. > 0, если d со стороны нормали cross(b - a, c - a)
template <class T> T vol6(Point3<T> a, Point3<T> b, Point3<T> c, Point3<T> d) {
    return dot(cross(b - a, c - a), d - a);
}
//@end
//@plane
// Плоскость n * x = k
struct Plane {
    d3 n;
    ld k;
    Plane(d3 a, d3 b, d3 c) : n(cross(b - a, c - a)), k(dot(n, a)) {}
    Plane(d3 n, ld k) : n(n), k(k) {}
    ld side(d3 p) const { return dot(n, p) - k; }
    ld dist(d3 p) const { return fabsl(side(p)) / len(n); }
    d3 proj(d3 p) const { return p - n * (side(p) / norm2(n)); }
    // прямая через p и q; вызывать, если она не параллельна плоскости
    d3 inter(d3 p, d3 q) const { return p + (q - p) * (-side(p) / dot(n, q - p)); }
};
// Прямая пересечения двух непараллельных плоскостей: {точка, направление}
pair<d3, d3> planeInter(Plane a, Plane b) {
    d3 d = cross(a.n, b.n);
    return {cross(b.n * a.k - a.n * b.k, d) / norm2(d), d};
}
//@end
//@lines3
ld distLine3(d3 p, d3 a, d3 b) { return len(cross(b - a, p - a)) / len(b - a); }
// Расстояние между прямыми a + t*u и b + s*v
ld distLines3(d3 a, d3 u, d3 b, d3 v) {
    d3 n = cross(u, v);
    if (len(n) < EPS) return distLine3(b, a, a + u);    // параллельны
    return fabsl(dot(n, b - a)) / len(n);
}
//@end
//@rotate3
// Поворот p на угол phi вокруг оси через начало координат (формула Родрига)
d3 rotate(d3 p, d3 axis, ld phi) {
    d3 u = axis / len(axis);
    ld c = cosl(phi), s = sinl(phi);
    return p * c + cross(u, p) * s + u * (dot(u, p) * (1 - c));
}
//@end
//@sphere
// Кратчайший путь по сфере радиуса r; широта и долгота в радианах
d3 onSphere(ld r, ld lat, ld lon) {
    return {r * cosl(lat) * cosl(lon), r * cosl(lat) * sinl(lon), r * sinl(lat)};
}
ld greatCircle(ld r, d3 a, d3 b) {                      // a, b на сфере с центром в нуле
    return r * atan2l(len(cross(a, b)), dot(a, b));
}
// Точки прямой ab на сфере (o, r)
vector<d3> sphereLine(d3 o, ld r, d3 a, d3 b) {
    d3 v = b - a;
    d3 h = a + v * (dot(o - a, v) / norm2(v));
    ld d2 = r * r - norm2(h - o);
    if (sgn(d2) < 0) return {};
    if (sgn(d2) == 0) return {h};
    d3 w = v * (sqrtl(d2) / len(v));
    return {h - w, h + w};
}
//@end
//@hull3
// Выпуклая оболочка в пространстве, O(n^2). Никакие 4 точки не лежат в одной плоскости
vector<array<int, 3>> hull3(const vector<p3>& p) {
    int n = p.size();
    struct Face { int a, b, c; };
    vector<Face> f = {{0, 1, 2}, {0, 2, 1}};            // «двусторонний» треугольник
    vector<vector<char>> vis(n, vector<char>(n));       // видна ли грань с ребром i -> j
    for (int i = 3; i < n; i++) {
        vector<Face> keep, add;
        auto mark = [&](Face t, bool v) { vis[t.a][t.b] = vis[t.b][t.c] = vis[t.c][t.a] = v; };
        vector<Face> seen;
        for (Face t : f) {
            bool v = vol6(p[t.a], p[t.b], p[t.c], p[i]) > 0;
            mark(t, v);
            (v ? seen : keep).push_back(t);
        }
        for (Face t : seen)
            for (auto [u, v] : {pair{t.a, t.b}, pair{t.b, t.c}, pair{t.c, t.a}})
                if (!vis[v][u]) add.push_back({u, v, i});   // ребро горизонта
        f = keep;
        f.insert(f.end(), add.begin(), add.end());
    }
    vector<array<int, 3>> r;
    for (Face t : f) r.push_back({t.a, t.b, t.c});
    return r;
}
//@end
//@volume
// 6 объёмов многогранника, грани которого — треугольники с нормалями наружу
ll volume6(const vector<p3>& p, const vector<array<int, 3>>& f) {
    ll s = 0;
    for (auto [a, b, c] : f) s += dot(cross(p[a], p[b]), p[c]);
    return s;
}
//@end
