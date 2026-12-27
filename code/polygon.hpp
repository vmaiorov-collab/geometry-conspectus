#pragma once
#include "lines.hpp"
//@area
// Удвоенная ориентированная площадь: > 0, если обход против часовой стрелки
ll area2(const vector<pt>& p) {
    ll s = 0;
    for (size_t i = 0; i < p.size(); i++) s += cross(p[i], p[(i + 1) % p.size()]);
    return s;
}
//@end
//@centroid
pd centroid(const vector<pt>& p) {                    // центр масс однородной пластины
    pd c{0, 0};
    for (size_t i = 0; i < p.size(); i++) {
        pt a = p[i], b = p[(i + 1) % p.size()];
        c = c + toD(a + b) * (ld)cross(a, b);
    }
    return c / (3.0L * area2(p));
}
//@end
//@pick
// Число целых точек {на границе, строго внутри} простого многоугольника
pair<ll, ll> lattice(const vector<pt>& p) {
    ll b = 0;
    for (size_t i = 0; i < p.size(); i++) {
        pt v = p[(i + 1) % p.size()] - p[i];
        b += gcd(llabs(v.x), llabs(v.y));
    }
    return {b, (llabs(area2(p)) - b + 2) / 2};        // 2S = 2I + B - 2
}
//@end
//@convex
// Простой многоугольник выпуклый, если все повороты в одну сторону
bool isConvex(const vector<pt>& p) {
    int n = p.size(), s = 0;
    for (int i = 0; i < n; i++) {
        int t = sgn(cross(p[i], p[(i + 1) % n], p[(i + 2) % n]));
        if (t == 0) continue;                         // развёрнутые углы разрешены
        if (s == 0) s = t;
        if (s != t) return false;
    }
    return true;
}
//@end
//@inpoly
// 1 — внутри, 0 — на границе, -1 — снаружи. Любой простой многоугольник, O(n)
int inPolygon(const vector<pt>& p, pt q) {
    bool in = false;
    for (size_t i = 0; i < p.size(); i++) {
        pt a = p[i], b = p[(i + 1) % p.size()];
        if (onSegment(q, a, b)) return 0;
        if (a.y > b.y) swap(a, b);
        // ребро накрывает полуинтервал [a.y, b.y) и проходит правее q
        if (a.y <= q.y && q.y < b.y && cross(a, b, q) > 0) in = !in;
    }
    return in ? 1 : -1;
}
//@end
//@inconvex
// То же для строго выпуклого многоугольника с обходом против часовой, n >= 3, O(log n)
int inConvex(const vector<pt>& p, pt q) {
    int n = p.size();
    if (cross(p[0], p[1], q) < 0 || cross(p[0], p[n - 1], q) > 0) return -1;
    int l = 1, r = n - 1;                             // q в угле между p0->p[l] и p0->p[r]
    while (r - l > 1) {
        int m = (l + r) / 2;
        if (cross(p[0], p[m], q) >= 0) l = m; else r = m;
    }
    ll s = cross(p[l], p[l + 1], q);
    if (s < 0) return -1;
    if (s == 0 || onSegment(q, p[0], p[1]) || onSegment(q, p[0], p[n - 1])) return 0;
    return 1;
}
//@end
//@cut
// Часть выпуклого многоугольника слева от прямой a -> b
vector<pd> cutPolygon(const vector<pd>& p, pd a, pd b) {
    vector<pd> r;
    for (size_t i = 0; i < p.size(); i++) {
        pd u = p[i], v = p[(i + 1) % p.size()];
        ld su = cross(a, b, u), sv = cross(a, b, v);
        if (su >= 0) r.push_back(u);
        if ((su > 0 && sv < 0) || (su < 0 && sv > 0))
            r.push_back(u + (v - u) * (su / (su - sv)));
    }
    return r;
}
//@end
