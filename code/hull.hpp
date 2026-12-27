#pragma once
#include "polygon.hpp"
//@andrew
// Выпуклая оболочка против часовой стрелки, без точек на сторонах, O(n log n)
vector<pt> hull(vector<pt> p) {
    sort(p.begin(), p.end());
    p.erase(unique(p.begin(), p.end()), p.end());
    int n = p.size(), k = 0;
    if (n < 3) return p;
    vector<pt> h(2 * n);
    auto push = [&](pt q, int keep) {
        while (k >= keep && cross(h[k - 2], h[k - 1], q) <= 0) k--;
        h[k++] = q;
    };
    for (int i = 0; i < n; i++) push(p[i], 2);                    // нижняя цепь
    for (int i = n - 2, t = k + 1; i >= 0; i--) push(p[i], t);    // верхняя цепь
    h.resize(k - 1);                                              // первая точка повторилась
    return h;
}
//@end
//@extreme
// Номер вершины с максимальным dot(p[i], d). p — результат hull(), O(log n)
int extreme(const vector<pt>& p, pt d) {
    int n = p.size();
    // стороны от самой левой точки идут по углу в (-90°, 270°]
    auto part = [](pt v) { return (v.x > 0 || (v.x == 0 && v.y > 0)) ? 0 : 1; };
    auto less = [&](pt a, pt b) {
        return part(a) != part(b) ? part(a) < part(b) : cross(a, b) > 0;
    };
    pt w = rot90(d);
    int l = 0, r = n;                       // первая сторона с углом >= angle(d) + 90°
    while (l < r) {
        int m = (l + r) / 2;
        if (less(p[(m + 1) % n] - p[m], w)) l = m + 1; else r = m;
    }
    return l % n;
}
//@end
//@tangents
// Касательные из q к hull() при n >= 3; q строго снаружи. O(log n)
// Возвращает {L, R}: видимые из q стороны — это цепь p[L] -> ... -> p[R]
pair<int, int> tangents(const vector<pt>& p, pt q) {
    int n = p.size();
    auto vis = [&](int i) { return cross(p[i % n], p[(i + 1) % n], q) < 0; };
    int a, b;                               // a — видимая сторона, b — невидимая
    if (vis(0)) a = 0;
    else if (vis(n - 1)) a = n - 1;
    else {                                  // q в угле при p0: веер, как в inConvex
        int l = 1, r = n - 1;
        while (r - l > 1) {
            int m = (l + r) / 2;
            if (cross(p[0], p[m], q) >= 0) l = m; else r = m;
        }
        a = l;
    }
    b = extreme(p, p[0] - q);               // у самой дальней вершины есть невидимая сторона
    if (vis(b)) b = (b + n - 1) % n;
    // граница на циклической дуге от from до to: vis(from) != vis(to)
    auto edge = [&](int from, int to) {
        bool v = vis(from);
        int l = 0, r = (to - from + n) % n;
        while (r - l > 1) {
            int m = (l + r) / 2;
            if (vis(from + m) == v) l = m; else r = m;
        }
        return (from + r) % n;              // первая сторона с другим значением
    };
    return {edge(b, a), edge(a, b)};
}
//@end
//@online
// Оболочка с добавлением точек: O(log n) амортизированно на операцию
struct OnlineHull {
    map<ll, ll> up, lo;                     // верхняя цепь; в lo лежат точки с -y
    static pt P(map<ll, ll>::const_iterator i) { return {i->first, i->second}; }
    static bool under(const map<ll, ll>& h, pt p) {        // p не выше цепи?
        auto r = h.lower_bound(p.x);
        if (r == h.end()) return false;
        if (r->first == p.x) return p.y <= r->second;
        if (r == h.begin()) return false;
        return cross(P(prev(r)), P(r), p) <= 0;
    }
    static void add(map<ll, ll>& h, pt p) {
        if (under(h, p)) return;
        h[p.x] = p.y;
        auto it = h.find(p.x);
        while (it != h.begin() && prev(it) != h.begin()) {
            auto a = prev(it), b = prev(a);
            if (cross(P(b), P(a), p) < 0) break;
            h.erase(a);
        }
        while (next(it) != h.end() && next(next(it)) != h.end()) {
            auto a = next(it), b = next(a);
            if (cross(p, P(a), P(b)) < 0) break;
            h.erase(a);
        }
    }
    void add(pt p) { add(up, p), add(lo, {p.x, -p.y}); }
    bool contains(pt p) const { return under(up, p) && under(lo, {p.x, -p.y}); }
};
//@end
