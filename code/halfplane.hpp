#pragma once
#include "polygon.hpp"
//@hpi
struct HalfPlane {                          // точки слева от прямой p + t * v
    pd p, v;
    ld ang;
    HalfPlane(pd a, pd b) : p(a), v((b - a) / len(b - a)), ang(atan2l(v.y, v.x)) {}
    bool out(pd q) const { return cross(v, q - p) < -EPS; }
};
pd inter(const HalfPlane& a, const HalfPlane& b) {
    return a.p + a.v * (cross(b.p - a.p, b.v) / cross(a.v, b.v));
}
// Пересечение полуплоскостей внутри квадрата |x|, |y| <= INF, O(n log n)
vector<pd> halfPlanes(vector<HalfPlane> h, ld INF = 1e6L) {
    pd box[4] = {{-INF, -INF}, {INF, -INF}, {INF, INF}, {-INF, INF}};
    for (int i = 0; i < 4; i++) h.push_back({box[i], box[(i + 1) % 4]});
    sort(h.begin(), h.end(), [](auto& a, auto& b) { return a.ang < b.ang; });
    deque<HalfPlane> d;
    for (auto& x : h) {
        while (d.size() > 1 && x.out(inter(d[d.size() - 2], d.back()))) d.pop_back();
        while (d.size() > 1 && x.out(inter(d[0], d[1]))) d.pop_front();
        if (!d.empty()) {
            ld k = cross(d.back().v, x.v);
            if (fabsl(k) < EPS && dot(d.back().v, x.v) > 0) {       // одинаковое направление
                if (x.out(d.back().p)) d.back() = x;                // оставляем более строгую
                continue;
            }
            if (k < EPS) return {};         // поворот на 180° и больше: пересечение пусто
        }
        d.push_back(x);
    }
    while (d.size() > 2 && d[0].out(inter(d[d.size() - 2], d.back()))) d.pop_back();
    while (d.size() > 2 && d.back().out(inter(d[0], d[1]))) d.pop_front();
    if (d.size() < 3) return {};
    vector<pd> r;
    for (size_t i = 0; i < d.size(); i++) r.push_back(inter(d[i], d[(i + 1) % d.size()]));
    return r;
}
//@end
//@lp
// Максимум dot(c, x) по полуплоскостям n[i] * x <= b[i] и |x|, |y| <= INF. Ожидаемое O(n)
optional<pd> linearProgram(vector<pair<pd, ld>> h, pd c, ld INF = 1e6L) {
    mt19937 rng(712367);
    shuffle(h.begin(), h.end(), rng);
    h.insert(h.begin(), {{{1, 0}, INF}, {{-1, 0}, INF}, {{0, 1}, INF}, {{0, -1}, INF}});
    pd best{c.x >= 0 ? INF : -INF, c.y >= 0 ? INF : -INF};
    for (size_t i = 4; i < h.size(); i++) {
        auto [n, b] = h[i];
        if (dot(n, best) <= b + EPS) continue;          // старый оптимум подходит
        // иначе новый оптимум лежит на прямой n * x = b: одномерная задача
        pd p = n * (b / norm2(n)), v = rot90(n) / len(n);
        ld lo = -1e30L, hi = 1e30L;
        for (size_t j = 0; j < i; j++) {
            ld k = dot(h[j].first, v), rest = h[j].second - dot(h[j].first, p);
            if (fabsl(k) < EPS) { if (rest < -EPS) return nullopt; }
            else if (k > 0) hi = min(hi, rest / k);
            else lo = max(lo, rest / k);
        }
        if (lo > hi + EPS) return nullopt;
        best = p + v * (dot(c, v) > 0 ? hi : lo);
    }
    return best;
}
//@end
//@cht
// Верхняя огибающая прямых y = k*x + b; прямые добавляются по возрастанию k
struct Envelope {
    vector<pt> h;                                       // прямая хранится как точка (k, b)
    void add(ll k, ll b) {
        if (!h.empty() && h.back().x == k) {
            if (h.back().y >= b) return;
            h.pop_back();
        }
        pt p{k, b};
        while (h.size() > 1 && cross(h[h.size() - 2], h.back(), p) >= 0) h.pop_back();
        h.push_back(p);
    }
    ll query(ll x) const {                              // max(k*x + b), O(log n)
        auto f = [&](int i) { return h[i].x * x + h[i].y; };
        int l = 0, r = h.size() - 1;
        while (l < r) {
            int m = (l + r) / 2;
            if (f(m) < f(m + 1)) l = m + 1; else r = m;
        }
        return f(l);
    }
};
//@end
