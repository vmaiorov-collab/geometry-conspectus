#pragma once
#include "lines.hpp"
//@closest
// Квадрат расстояния между ближайшими точками, n >= 2, O(n log n)
ll closestPair2(vector<pt> p) {
    sort(p.begin(), p.end());
    set<pair<ll, ll>> s;                               // точки полосы, ключ (y, x)
    ll d = norm2(p[1] - p[0]);
    for (size_t i = 0, l = 0; i < p.size(); i++) {
        if (d == 0) return 0;
        ll r = (ll)ceill(sqrtl((ld)d)) + 1;            // с запасом на округление
        while (p[i].x - p[l].x > r) s.erase({p[l].y, p[l].x}), l++;
        for (auto it = s.lower_bound({p[i].y - r, LLONG_MIN}); it != s.end() && it->first <= p[i].y + r; ++it)
            d = min(d, norm2(pt{it->second, it->first} - p[i]));
        s.insert({p[i].y, p[i].x});
    }
    return d;
}
//@end
//@shamos
// Номера какой-нибудь пары пересекающихся отрезков или {-1, -1}. O(n log n)
struct Seg {
    pt l, r;                                           // l < r (сравнение по x, затем по y)
    int id;
    bool operator<(const Seg& o) const {               // кто ниже на общей вертикали
        if (l.x <= o.l.x) {
            if (ll s = cross(l, r, o.l)) return s > 0;
        } else {
            if (ll s = cross(o.l, o.r, l)) return s < 0;
        }
        return l.y != o.l.y ? l.y < o.l.y : id < o.id;
    }
};
pair<int, int> anyIntersection(const vector<pair<pt, pt>>& in) {
    int n = in.size();
    vector<Seg> a(n);
    vector<array<ll, 3>> ev;                           // {x, 0 — открыть / 1 — закрыть, id}
    for (int i = 0; i < n; i++) {
        a[i] = {min(in[i].first, in[i].second), max(in[i].first, in[i].second), i};
        ev.push_back({a[i].l.x, 0, i});
        ev.push_back({a[i].r.x, 1, i});
    }
    sort(ev.begin(), ev.end());                        // при равном x сначала открываем
    set<Seg> s;
    vector<set<Seg>::iterator> where(n);
    auto bad = [&](auto i, auto j) { return segCross(i->l, i->r, j->l, j->r); };
    for (auto [x, type, id] : ev) {
        if (type == 0) {
            auto it = s.insert(a[id]).first;
            where[id] = it;
            if (it != s.begin() && bad(prev(it), it)) return {prev(it)->id, id};
            if (next(it) != s.end() && bad(it, next(it))) return {id, next(it)->id};
        } else {
            auto it = where[id];
            if (it != s.begin() && next(it) != s.end() && bad(prev(it), next(it)))
                return {prev(it)->id, next(it)->id};
            s.erase(it);
        }
    }
    return {-1, -1};
}
//@end
//@rects
// Площадь объединения прямоугольников [x1, x2) x [y1, y2), O(n log n)
struct Rect { ll x1, y1, x2, y2; };
ll unionArea(const vector<Rect>& a) {
    vector<ll> ys;
    vector<array<ll, 4>> ev;                           // {x, +1/-1, y1, y2}
    for (auto [x1, y1, x2, y2] : a) {
        ys.push_back(y1), ys.push_back(y2);
        ev.push_back({x1, 1, y1, y2}), ev.push_back({x2, -1, y1, y2});
    }
    sort(ys.begin(), ys.end());
    ys.erase(unique(ys.begin(), ys.end()), ys.end());
    sort(ev.begin(), ev.end());
    int n = ys.size();
    vector<int> cnt(4 * n);                            // сколько раз отрезок накрыт целиком
    vector<ll> cov(4 * n);                             // накрытая длина внутри отрезка
    function<void(int, int, int, ll, ll, int)> upd = [&](int v, int l, int r, ll y1, ll y2, int d) {
        if (y2 <= ys[l] || ys[r] <= y1) return;
        if (y1 <= ys[l] && ys[r] <= y2) cnt[v] += d;
        else {
            int m = (l + r) / 2;
            upd(2 * v, l, m, y1, y2, d), upd(2 * v + 1, m, r, y1, y2, d);
        }
        cov[v] = cnt[v] ? ys[r] - ys[l] : r - l == 1 ? 0 : cov[2 * v] + cov[2 * v + 1];
    };
    ll area = 0;
    for (size_t i = 0; i < ev.size(); i++) {
        if (i) area += cov[1] * (ev[i][0] - ev[i - 1][0]);
        upd(1, 0, n - 1, ev[i][2], ev[i][3], ev[i][1]);
    }
    return area;
}
//@end
//@angular
// Сколько точек максимум накрывает круг радиуса r (граница включена), O(n^2 log n)
int maxInCircle(const vector<pd>& p, ld r) {
    int best = 1;
    for (size_t i = 0; i < p.size(); i++) {
        vector<pair<ld, int>> ev;                      // угол центра на окружности вокруг p[i]
        int cur = 1;
        for (size_t j = 0; j < p.size(); j++) {
            if (i == j) continue;
            pd v = p[j] - p[i];
            ld d = len(v);
            if (sgn(d) == 0) { cur++; continue; }      // совпавшая точка накрыта всегда
            if (d > 2 * r + EPS) continue;
            ld mid = atan2l(v.y, v.x), w = acosl(min((ld)1, d / (2 * r))) + EPS;
            ld a = mid - w, b = mid + w;
            if (a < -PI) a += 2 * PI;
            if (b > PI) b -= 2 * PI;
            if (a > b) cur++;                          // дуга проходит через угол pi
            ev.push_back({a, -1}), ev.push_back({b, 1});
        }
        sort(ev.begin(), ev.end());                    // при равенстве сначала открываем (-1)
        best = max(best, cur);
        for (auto [ang, type] : ev) cur -= type, best = max(best, cur);
    }
    return best;
}
//@end
