// Стресс-тесты: каждая функция из code/ сравнивается с простым решением «в лоб».
//   c++ -std=c++17 -O2 -Wall tests/stress.cpp -o stress && ./stress
#include "../code/base.hpp"
#include "../code/lines.hpp"
#include "../code/polygon.hpp"
#include "../code/circles.hpp"
#include "../code/hull.hpp"
#include "../code/calipers.hpp"
#include "../code/sweep.hpp"
#include "../code/halfplane.hpp"
#include "../code/circles2.hpp"
#include "../code/delaunay.hpp"
#include "../code/geo3d.hpp"
#include "../code/numeric.hpp"
#include "../code/trig.hpp"

mt19937_64 rng(20261227);
ll R(ll l, ll r) { return uniform_int_distribution<ll>(l, r)(rng); }
ld U(ld l, ld r) { return uniform_real_distribution<double>(l, r)(rng); }
pt rp(ll c) { return {R(-c, c), R(-c, c)}; }
pd rd(ld c) { return {U(-c, c), U(-c, c)}; }
#define CHECK(x) do { if (!(x)) { printf("FAIL %s:%d: %s\n", __func__, __LINE__, #x); exit(1); } checks++; } while (0)
long long checks = 0;
bool near(ld a, ld b, ld e = 1e-7L) { return fabsl(a - b) <= e * max({(ld)1, fabsl(a), fabsl(b)}); }

vector<pt> rndHull(int n, ll c) {
    while (true) {
        vector<pt> p(n);
        for (auto& x : p) x = rp(c);
        p = hull(p);
        if (p.size() >= 3) return p;
    }
}
// случайный простой многоугольник: перестановка с «распутыванием» 2-opt
vector<pt> rndSimple(int n, ll c) {
    while (true) {
        set<pt> s;
        while ((int)s.size() < n) s.insert(rp(c));
        vector<pt> p(s.begin(), s.end());
        shuffle(p.begin(), p.end(), rng);
        bool ok = false;
        for (int it = 0; it < 400 && !ok; it++) {
            ok = true;
            for (int i = 0; i < n && ok; i++) for (int j = i + 1; j < n && ok; j++) {
                pt a = p[i], b = p[(i + 1) % n], u = p[j], v = p[(j + 1) % n];
                bool bad;
                if (j == i + 1) bad = onSegment(v, a, b) || onSegment(a, u, v);
                else if ((j + 1) % n == i) bad = onSegment(b, u, v) || onSegment(u, a, b);
                else bad = segCross(a, b, u, v);
                if (bad) { reverse(p.begin() + i + 1, p.begin() + j + 1); ok = false; }
            }
        }
        if (!ok) continue;
        if (area2(p) < 0) reverse(p.begin(), p.end());
        if (area2(p) > 0) return p;
    }
}

void testBase() {
    for (int it = 0; it < 20000; it++) {
        pt a = rp(5), b = rp(5);
        if (norm2(a) && norm2(b)) {
            auto ang = [](pt v) { ld t = atan2l(v.y, v.x); return t < -1e-15L ? t + 2 * PI : t; };
            ld x = ang(a), y = ang(b);
            if (fabsl(x - y) > 1e-12L) CHECK(byAngle(a, b) == (x < y)); else CHECK(!byAngle(a, b) && !byAngle(b, a));
            pd r = rotate(toD(a), angle(a, b));
            CHECK(near(cross(r, toD(b)), 0) && dot(r, toD(b)) > 0 && near(len(r), len(a)));
        }
        CHECK(dot(a, rot90(a)) == 0 && cross(a, rot90(a)) == norm2(a));
    }
    // предел переполнения: координаты до 1e9
    const ll C = 1000000000;
    for (int it = 0; it < 20000; it++) {
        pt a{R(0, 1) ? C : -C, R(0, 1) ? C : -C}, b{R(0, 1) ? C : -C, R(0, 1) ? C : -C}, c = rp(C);
        i128 e = (i128)(b.x - a.x) * (c.y - a.y) - (i128)(b.y - a.y) * (c.x - a.x);
        CHECK((i128)cross(a, b, c) == e);
    }
}

void testLines() {
    for (int it = 0; it < 200000; it++) {
        pt a = rp(4), b = rp(4), c = rp(4), d = rp(4);
        // точное решение «в лоб»: параметры через дроби
        bool hit = false;
        ll k = cross(b - a, d - c);
        if (k) {
            ll t = cross(c - a, d - c), s = cross(c - a, b - a);
            if (k < 0) t = -t, s = -s;
            ll K = llabs(k);
            hit = 0 <= t && t <= K && 0 <= s && s <= K;
        } else hit = onSegment(a, c, d) || onSegment(b, c, d) || onSegment(c, a, b) || onSegment(d, a, b);
        CHECK(segCross(a, b, c, d) == hit);
        auto r = segInter(a, b, c, d);
        CHECK(r.empty() == !hit);
        for (pd q : r) CHECK(distSeg(q, toD(a), toD(b)) < 1e-9L && distSeg(q, toD(c), toD(d)) < 1e-9L);
        if (r.size() == 2) CHECK(k == 0 && len(r[0] - r[1]) > 0.5L);
        ld best = 1e9L;                                   // расстояние: перебор точек отрезка
        for (int i = 0; i <= 40; i++) {
            pd q = toD(a) + toD(b - a) * (i / 40.0L);
            best = min(best, distSeg(q, toD(c), toD(d)));
        }
        ld ds = distSegSeg(a, b, c, d);
        CHECK(ds <= best + 1e-9L && best <= ds + len(b - a) / 40 + 1e-9L);
        if (!(a == b)) {
            Line L(a, b);
            CHECK(L.eval(c) == cross(a, b, c));
            Line M(b, a + (a - b));
            L.normalize(), M.normalize();
            CHECK(L.a == M.a && L.b == M.b && L.c == M.c);
            pd h = proj(toD(c), toD(a), toD(b)), m = reflect(toD(c), toD(a), toD(b));
            CHECK(near(len(h - toD(c)), distLine(c, a, b)) && near(cross(toD(a), toD(b), h), 0));
            CHECK(near(len(m - toD(a)), len(c - a)) && near(len(m - toD(b)), len(c - b)));
            if (!(c == d)) {
                auto x = lineInter(toD(a), toD(b), toD(c), toD(d));
                CHECK((bool)x == (k != 0));
                if (x) CHECK(near(cross(toD(a), toD(b), *x), 0) && near(cross(toD(c), toD(d), *x), 0));
            }
        }
    }
}

void testPolygon() {
    for (int it = 0; it < 3000; it++) {
        int n = R(3, 9);
        ll c = R(3, 8);
        auto p = rndSimple(n, c);
        ll in = 0, on = 0;
        for (ll x = -c; x <= c; x++) for (ll y = -c; y <= c; y++) {
            pt q{x, y};
            // число оборотов через сумму углов
            bool border = false;
            ld w = 0;
            for (int i = 0; i < n; i++) {
                border |= onSegment(q, p[i], p[(i + 1) % n]);
                w += angle(p[i] - q, p[(i + 1) % n] - q);
            }
            int e = border ? 0 : fabsl(w) > 1 ? 1 : -1;
            CHECK(inPolygon(p, q) == e);
            in += e == 1, on += e == 0;
        }
        CHECK((lattice(p) == pair<ll, ll>{on, in}));
        auto tr = triangulate(p);
        ll s = 0;
        pd cen{0, 0};
        for (auto& t : tr) {
            ll z = cross(t[0], t[1], t[2]);
            CHECK(z > 0);
            s += z;
            cen = cen + toD(t[0] + t[1] + t[2]) * ((ld)z / 3);
        }
        CHECK(s == area2(p));
        CHECK(centroid(p) == cen / (ld)s);
    }
    for (int it = 0; it < 5000; it++) {
        ll c = R(2, 8);
        auto p = rndHull(R(3, 12), c);
        rotate(p.begin(), p.begin() + R(0, p.size() - 1), p.end());
        CHECK(isConvex(p));
        for (ll x = -c - 1; x <= c + 1; x++) for (ll y = -c - 1; y <= c + 1; y++)
            CHECK(inConvex(p, {x, y}) == inPolygon(p, {x, y}));
        vector<pd> q;
        for (pt v : p) q.push_back(toD(v));
        pd a = rd(c), b = rd(c);
        auto A = [](const vector<pd>& v) { ld s = 0; for (size_t i = 0; i < v.size(); i++) s += cross(v[i], v[(i + 1) % v.size()]); return s; };
        auto l = cutPolygon(q, a, b), r = cutPolygon(q, b, a);
        CHECK(near(A(l) + A(r), A(q)));
        for (pd v : l) CHECK(cross(a, b, v) > -1e-9L);
    }
    CHECK(!isConvex({{0, 0}, {4, 0}, {1, 1}, {0, 4}}));
}

void testCircles() {
    for (int it = 0; it < 50000; it++) {
        pd o = rd(5), a = rd(5), b = rd(5), c = rd(5);
        ld r = U(0.5L, 5), s = U(0.5L, 5);
        ld d = distLine(o, a, b);
        auto x = circleLine(o, r, a, b);
        if (fabsl(d - r) > 1e-6L) CHECK(x.size() == (d < r ? 2u : 0u));
        for (pd q : x) CHECK(near(len(q - o), r) && near(cross(a, b, q) / len(b - a), 0));
        if (x.size() == 2) CHECK(dot(b - a, x[1] - x[0]) > 0);
        ld D = len(o - c);
        auto y = circleCircle(o, r, c, s);
        if (fabsl(D - r - s) > 1e-6L && fabsl(D - fabsl(r - s)) > 1e-6L)
            CHECK(y.size() == (D < r + s && D > fabsl(r - s) ? 2u : 0u));
        for (pd q : y) CHECK(near(len(q - o), r) && near(len(q - c), s));
        if (len(a - o) > r + 1e-3L)
            for (pd q : tangentPoints(a, o, r)) CHECK(near(len(q - o), r) && near(dot(q - o, a - q), 0, 1e-6L));
        auto t = commonTangents(o, r, c, s);
        if (fabsl(D - r - s) > 1e-3L && fabsl(D - fabsl(r - s)) > 1e-3L) {
            size_t e = D > r + s ? 4 : D > fabsl(r - s) ? 2 : 0;
            CHECK(t.size() == e);
            for (auto [u, v] : t) {
                CHECK(near(len(u - o), r) && near(len(v - c), s));
                CHECK(near(dot(v - u, u - o), 0, 1e-6L) && near(dot(v - u, v - c), 0, 1e-6L));
            }
        }
        if (fabsl(cross(a, b, c)) > 1e-2L) {
            pd q = circumcenter(a, b, c), i = incenter(a, b, c);
            CHECK(near(len(q - a), len(q - b), 1e-6L) && near(len(q - a), len(q - c), 1e-6L));
            CHECK(near(distLine(i, a, b), distLine(i, b, c), 1e-6L) && near(distLine(i, a, b), distLine(i, a, c), 1e-6L));
        }
    }
    CHECK(commonTangents({0, 0}, 1, {3, 0}, 2).size() == 3 && commonTangents({0, 0}, 3, {1, 0}, 2).size() == 1);
    for (int it = 0; it < 300; it++) {
        pd a = rd(2), b = rd(2);
        ld r = U(0.5L, 3), s = U(0.5L, 3);
        ld num = 0;                                       // сумма вертикальных сечений
        const int N = 40000;
        for (int i = 0; i < N; i++) {
            ld x = a.x - r + (i + 0.5L) * 2 * r / N;
            ld p = r * r - (x - a.x) * (x - a.x), q = s * s - (x - b.x) * (x - b.x);
            if (p <= 0 || q <= 0) continue;
            num += max((ld)0, min(a.y + sqrtl(p), b.y + sqrtl(q)) - max(a.y - sqrtl(p), b.y - sqrtl(q))) * 2 * r / N;
        }
        CHECK(near(lensArea(a, r, b, s), num, 1e-4L));
        CHECK(near(circlesUnion({{a, r}, {b, s}}), PI * (r * r + s * s) - lensArea(a, r, b, s)));
    }
}

void testHull() {
    for (int it = 0; it < 20000; it++) {
        int n = R(1, 12);
        ll c = R(1, 7);
        vector<pt> p(n);
        for (auto& x : p) x = rp(c);
        auto h = hull(p);
        int m = h.size();
        // «в лоб»: вершина оболочки не лежит ни в каком треугольнике / отрезке остальных
        set<pt> uniq(p.begin(), p.end()), verts;
        for (pt q : uniq) {
            bool inner = false;
            for (pt a : uniq) for (pt b : uniq) {
                if (a == q || b == q) continue;
                if (onSegment(q, a, b)) inner = true;
                for (pt d : uniq) if (!(d == q) && cross(a, b, d) > 0 && cross(a, b, q) >= 0 && cross(b, d, q) >= 0 && cross(d, a, q) >= 0) inner = true;
            }
            if (!inner) verts.insert(q);
        }
        CHECK(verts == set<pt>(h.begin(), h.end()) && (int)verts.size() == m);
        if (m >= 3) for (int i = 0; i < m; i++) CHECK(cross(h[i], h[(i + 1) % m], h[(i + 2) % m]) > 0);
        OnlineHull o;
        for (pt q : p) o.add(q);
        if (m >= 3) for (int k = 0; k < 20; k++) { pt q = rp(c + 1); CHECK(o.contains(q) == (inConvex(h, q) >= 0)); }
        if (m >= 3) for (int k = 0; k < 20; k++) {
            pt d = rp(6);
            if (norm2(d)) {
                ll best = LLONG_MIN;
                for (pt v : h) best = max(best, dot(v, d));
                CHECK(dot(h[extreme(h, d)], d) == best);
            }
            pt q = rp(c + 3);
            if (inConvex(h, q) == -1) {
                auto vis = [&](int i) { return cross(h[i], h[(i + 1) % m], q) < 0; };
                int L = -1, Rr = -1;
                for (int i = 0; i < m; i++) {
                    if (vis(i) && !vis((i + m - 1) % m)) L = i;
                    if (!vis(i) && vis((i + m - 1) % m)) Rr = i;
                }
                CHECK((tangents(h, q) == pair{L, Rr}));
            }
        }
    }
}

void testCalipers() {
    for (int it = 0; it < 20000; it++) {
        ll c = R(1, 30);
        auto a = rndHull(R(3, 25), c), b = rndHull(R(3, 25), c);
        ll d = 0;
        for (pt x : a) for (pt y : a) d = max(d, norm2(x - y));
        CHECK(diameter2(a) == d);
        ld w = 1e18L, rect = 1e18L;
        int n = a.size();
        for (int i = 0; i < n; i++) {
            pt u = a[i], v = a[(i + 1) % n];
            ld far = 0, lo = 1e18L, hi = -1e18L;
            for (pt x : a) {
                far = max(far, distLine(x, u, v));
                ld t = dot(x - u, v - u) / len(v - u);
                lo = min(lo, t), hi = max(hi, t);
            }
            w = min(w, far), rect = min(rect, far * (hi - lo));
        }
        CHECK(near(width(a), w) && near(minAreaRect(a), rect));
        vector<pt> all;
        for (pt x : a) for (pt y : b) all.push_back(x + y);
        auto e = hull(all), m = minkowski(a, b);
        CHECK(set<pt>(e.begin(), e.end()) == set<pt>(m.begin(), m.end()) && e.size() == m.size());
        vector<pt> s{rp(c), rp(c)};
        if (!(s[0] == s[1])) {                      // отрезок тоже годится
            all.clear();
            for (pt x : a) for (pt y : s) all.push_back(x + y);
            e = hull(all), m = minkowski(a, s);
            CHECK(set<pt>(e.begin(), e.end()) == set<pt>(m.begin(), m.end()) && e.size() == m.size());
        }
        pt sh = rp(3 * c);
        for (pt& x : b) x = x + sh;
        ld best = 1e18L;
        for (size_t i = 0; i < a.size(); i++) for (size_t j = 0; j < b.size(); j++)
            best = min(best, distSegSeg(a[i], a[(i + 1) % a.size()], b[j], b[(j + 1) % b.size()]));
        if (inConvex(a, b[0]) >= 0 || inConvex(b, a[0]) >= 0) best = 0;
        CHECK(near(polyDist(a, b), best));
    }
}

void testSweep() {
    for (int it = 0; it < 20000; it++) {
        int n = R(2, 30);
        ll c = it % 2 ? R(2, 20) : 1000000000;
        vector<pt> p(n);
        for (auto& x : p) x = rp(c);
        i128 b = (i128)8e18L;
        for (int i = 0; i < n; i++) for (int j = 0; j < i; j++) b = min(b, (i128)norm2(p[i] - p[j]));
        CHECK((i128)closestPair2(p) == b);
    }
    int yes = 0;
    for (int it = 0; it < 60000; it++) {
        int n = R(2, 9);
        ll c = R(3, 25), l = R(1, 5);
        vector<pair<pt, pt>> s(n);
        for (auto& [a, b] : s) a = rp(c), b = a + rp(l);
        bool e = false;
        for (int i = 0; i < n; i++) for (int j = 0; j < i; j++) e |= segCross(s[i].first, s[i].second, s[j].first, s[j].second);
        auto [i, j] = anyIntersection(s);
        CHECK((i >= 0) == e);
        if (e) CHECK(i != j && segCross(s[i].first, s[i].second, s[j].first, s[j].second));
        yes += e;
    }
    CHECK(yes > 10000 && yes < 50000);
    for (int it = 0; it < 5000; it++) {
        vector<Rect> a(R(1, 8));
        static bool g[20][20];
        fill(&g[0][0], &g[0][0] + 400, false);
        for (auto& r : a) {
            r = {R(0, 18), R(0, 18), 0, 0};
            r.x2 = R(r.x1 + 1, 19), r.y2 = R(r.y1 + 1, 19);
            for (ll x = r.x1; x < r.x2; x++) for (ll y = r.y1; y < r.y2; y++) g[x][y] = true;
        }
        CHECK(unionArea(a) == count(&g[0][0], &g[0][0] + 400, true));
    }
    for (int it = 0; it < 5000; it++) {
        vector<pd> p(R(1, 9));
        for (auto& x : p) x = it % 2 ? toD(rp(4)) : rd(4);
        ld r = it % 2 ? (ld)R(1, 4) : U(0.5L, 4);
        int best = 1;
        auto cnt = [&](pd o) { int k = 0; for (pd q : p) k += len(q - o) <= r + 1e-7L; return k; };
        for (pd a : p) {
            best = max(best, cnt(a));
            for (pd b : p) for (pd o : circleCircle(a, r, b, r)) best = max(best, cnt(o));
        }
        CHECK(maxInCircle(p, r) == best);
    }
}

void testHalfplanes() {
    auto A = [](const vector<pd>& v) { ld s = 0; for (size_t i = 0; i < v.size(); i++) s += cross(v[i], v[(i + 1) % v.size()]); return s / 2; };
    int empty = 0;
    for (int it = 0; it < 60000; it++) {
        int n = R(1, 10);
        ld B = 20;
        bool grid = it % 2;
        vector<HalfPlane> h;
        vector<pair<pd, ld>> lp;
        vector<pd> e{{-B, -B}, {B, -B}, {B, B}, {-B, B}};
        for (int i = 0; i < n; i++) {
            pd a = grid ? toD(rp(5)) : rd(10), b = grid ? toD(rp(5)) : rd(10);
            if (len(b - a) < 0.1L) { i--; continue; }
            if (R(0, 2) && cross(a, b, pd{0.3L, 0.2L}) < 0) swap(a, b);     // чаще делаем непустым
            h.push_back({a, b});
            e = cutPolygon(e, a, b);
            pd nrm = rot90(b - a) * -1;                                     // слева: nrm*x <= nrm*a
            lp.push_back({nrm, dot(nrm, a)});
        }
        auto r = halfPlanes(h, B);
        ld x = A(e), y = A(r);
        empty += x < 1e-6L;
        CHECK(near(x, y, 1e-6L));
        if (x > 1e-3L) {
            pd c = rd(1);
            auto q = linearProgram(lp, c, B);
            CHECK((bool)q);
            ld best = -1e18L;
            for (pd v : e) best = max(best, dot(c, v));
            CHECK(near(dot(c, *q), best, 1e-6L));
        }
    }
    CHECK(empty > 1000);
    for (int it = 0; it < 5000; it++) {
        vector<pair<ll, ll>> l(R(1, 12));
        for (auto& [k, b] : l) k = R(-10, 10), b = R(-50, 50);
        sort(l.begin(), l.end());
        Envelope E;
        for (auto [k, b] : l) E.add(k, b);
        for (ll x = -30; x <= 30; x++) {
            ll best = LLONG_MIN;
            for (auto [k, b] : l) best = max(best, k * x + b);
            CHECK(E.query(x) == best);
        }
    }
}

void testCircles2() {
    for (int it = 0; it < 5000; it++) {
        vector<pd> p(R(1, 10));
        for (auto& x : p) x = it % 2 ? toD(rp(4)) : rd(4);
        auto [o, r] = minCircle(p);
        for (pd q : p) CHECK(len(q - o) <= r + 1e-9L);
        ld best = p.size() == 1 ? 0 : 1e18L;
        auto tr = [&](pd c, ld s) { for (pd q : p) if (len(q - c) > s + 1e-9L) return; best = min(best, s); };
        for (pd a : p) for (pd b : p) {
            tr((a + b) / 2, len(a - b) / 2);
            for (pd c : p) if (fabsl(cross(a, b, c)) > 1e-9L) { pd z = circumcenter(a, b, c); tr(z, len(z - a)); }
        }
        CHECK(near(r, best));
    }
    // численное интегрирование по вертикальным сечениям
    for (int it = 0; it < 150; it++) {
        vector<Circle> c(R(1, 6));
        for (auto& x : c) x = {it % 2 ? toD(rp(3)) : rd(3), it % 2 ? (ld)R(1, 3) : U(0.3L, 2)};
        const int N = 60000;
        ld s = 0, L = -7, H = 14.0L / N;
        for (int i = 0; i < N; i++) {
            ld x = L + (i + 0.5L) * H;
            vector<pair<ld, ld>> v;
            for (auto& z : c) { ld q = z.r * z.r - (x - z.o.x) * (x - z.o.x); if (q > 0) v.push_back({z.o.y - sqrtl(q), z.o.y + sqrtl(q)}); }
            sort(v.begin(), v.end());
            ld last = -1e9L;
            for (auto [a, b] : v) { if (b > last) s += (b - max(a, last)) * H, last = b; }
        }
        CHECK(near(circlesUnion(c), s, 1e-4L));
        auto p = rndSimple(R(3, 8), 5);
        vector<pd> q;
        for (pt v : p) q.push_back(toD(v));
        pd o = it % 2 ? toD(rp(4)) : rd(4);
        ld r = U(0.5L, 6);
        s = 0;
        const int M = 40000;
        for (int i = 0; i < M; i++) {
            ld x = o.x - r + (i + 0.5L) * 2 * r / M, w = sqrtl(max((ld)0, r * r - (x - o.x) * (x - o.x)));
            vector<ld> ys;
            for (size_t k = 0; k < q.size(); k++) {
                pd a = q[k], b = q[(k + 1) % q.size()];
                if ((a.x <= x) != (b.x <= x)) ys.push_back(a.y + (b.y - a.y) * (x - a.x) / (b.x - a.x));
            }
            sort(ys.begin(), ys.end());
            for (size_t k = 0; k + 1 < ys.size(); k += 2)
                s += max((ld)0, min(ys[k + 1], o.y + w) - max(ys[k], o.y - w)) * 2 * r / M;
        }
        CHECK(near(circlePolygon(o, r, q), s, 1e-3L));
        pd a = rd(5);
        CHECK(near(len(invert(a, o, r) - o) * len(a - o), r * r) && invert(invert(a, o, r), o, r) == a);
    }
}

void testDelaunay() {
    for (int it = 0; it < 20000; it++) {
        int n = R(3, 25);
        ll c = it % 3 == 0 ? 3 : it % 3 == 1 ? 15 : 500000000;
        vector<pt> p(n);
        for (auto& x : p) x = rp(c);
        Delaunay D(p);
        auto& q = D.p;
        n = q.size();
        if (n < 2) continue;
        auto h = hull(q);
        auto t = D.triangles();
        auto e = D.edges();
        if (h.size() >= 3) {
            ll B = 0;                                       // точек на границе оболочки
            for (pt x : q) B += inConvex(h, x) == 0;
            CHECK((ll)t.size() == 2 * n - 2 - B && (ll)e.size() == 3 * n - 3 - B);
            i128 s = 0;
            for (auto [a, b, z] : t) {
                s += cross(q[a], q[b], q[z]);
                for (pt x : q) CHECK(!inCircle(q[a], q[b], q[z], x));
            }
            CHECK(s == (i128)area2(h));
        } else CHECK((int)e.size() == n - 1);
        auto T = emst(D);
        CHECK((int)T.size() == n - 1);
        vector<ll> w, v;
        for (auto [a, b] : T) w.push_back(norm2(q[a] - q[b]));
        vector<ll> d(n, LLONG_MAX);
        vector<char> used(n);
        d[0] = 0;
        for (int i = 0; i < n; i++) {
            int b = -1;
            for (int j = 0; j < n; j++) if (!used[j] && (b < 0 || d[j] < d[b])) b = j;
            used[b] = 1;
            if (i) v.push_back(d[b]);
            for (int j = 0; j < n; j++) if (!used[j]) d[j] = min(d[j], norm2(q[b] - q[j]));
        }
        sort(w.begin(), w.end()), sort(v.begin(), v.end());
        CHECK(w == v);
        // грани планарного графа: берём случайное подмножество рёбер Делоне
        vector<pair<int, int>> g;
        for (auto x : e) if (R(0, 3)) g.push_back(x);
        auto f = planarFaces(q, g);
        vector<int> par(n);
        iota(par.begin(), par.end(), 0);
        function<int(int)> root = [&](int x) { return par[x] == x ? x : par[x] = root(par[x]); };
        for (auto [a, b] : g) par[root(a)] = root(b);
        set<int> comp, vs;
        for (auto [a, b] : g) comp.insert(root(a)), vs.insert(a), vs.insert(b);
        // формула Эйлера по компонентам: V - E + F = 2 в каждой
        CHECK((int)vs.size() - (int)g.size() + (int)f.size() == 2 * (int)comp.size());
        i128 total = 0;
        int outer = 0;
        for (auto& x : f) {
            i128 s = 0;
            for (size_t i = 0; i < x.size(); i++) s += (i128)q[x[i]].x * q[x[(i + 1) % x.size()]].y - (i128)q[x[i]].y * q[x[(i + 1) % x.size()]].x;
            total += s, outer += s <= 0;
        }
        CHECK(total == 0 && outer == (int)comp.size());
    }
    vector<pt> big(200000);
    for (auto& x : big) x = rp(500000000);
    auto t0 = chrono::steady_clock::now();
    Delaunay D(big);
    printf("  Делоне, 200000 точек: %.2f с, треугольников %zu\n",
           chrono::duration<double>(chrono::steady_clock::now() - t0).count(), D.triangles().size());
}

void test3D() {
    auto r3 = [](ll c) { return p3{R(-c, c), R(-c, c), R(-c, c)}; };
    auto f3 = [](ld c) { return d3{U(-c, c), U(-c, c), U(-c, c)}; };
    for (int it = 0; it < 1500; it++) {
        int n = R(4, 11);
        vector<p3> p(n);
        bool ok = false;
        while (!ok) {
            for (auto& x : p) x = r3(500000);
            ok = true;
            for (int a = 0; a < n; a++) for (int b = 0; b < a; b++) for (int c = 0; c < b; c++) for (int d = 0; d < c; d++)
                ok &= vol6(p[a], p[b], p[c], p[d]) != 0;
        }
        auto f = hull3(p);
        set<array<int, 3>> mine, brute;
        for (auto t : f) { rotate(t.begin(), min_element(t.begin(), t.end()), t.end()); mine.insert(t); }
        for (int a = 0; a < n; a++) for (int b = 0; b < n; b++) for (int c = 0; c < n; c++) {
            if (a == b || b == c || a == c || a > b || a > c) continue;
            bool face = true;
            for (int d = 0; d < n; d++) if (d != a && d != b && d != c) face &= vol6(p[a], p[b], p[c], p[d]) < 0;
            if (face) brute.insert({a, b, c});
        }
        CHECK(mine == brute && mine.size() == f.size());
        p3 o = p[f[0][0]];
        ll v = 0;
        for (auto [a, b, c] : f) v += llabs(vol6(p[a], p[b], p[c], o));
        CHECK(v == volume6(p, f) && v > 0);
    }
    for (int it = 0; it < 20000; it++) {
        d3 a = f3(3), b = f3(3), c = f3(3), p = f3(3), q = f3(3);
        Plane P(a, b, c), Q(b, p, q);
        if (len(P.n) < 0.1L || len(Q.n) < 0.1L || len(cross(P.n, Q.n)) < 0.1L) continue;
        CHECK(near(P.side(a), 0) && near(P.side(c), 0));
        CHECK(near(P.side(P.proj(p)), 0) && near(len(P.proj(p) - p), P.dist(p)));
        if (fabsl(dot(P.n, q - p)) > 0.1L) { d3 x = P.inter(p, q); CHECK(near(P.side(x), 0, 1e-6L) && near(distLine3(x, p, q), 0, 1e-6L)); }
        auto [o, v] = planeInter(P, Q);
        for (ld t : {-1.0L, 0.0L, 2.0L}) CHECK(near(P.side(o + v * t), 0, 1e-6L) && near(Q.side(o + v * t), 0, 1e-6L));
        // расстояние между прямыми: вложенная минимизация
        d3 u = b - a, w = q - p;
        if (len(cross(u, w)) > 1) {
            ld m = golden(-60, 60, [&](ld t) { return distLine3(a + u * t, p, q); }, 80);
            ld e = distLine3(a + u * m, p, q), g = distLines3(a, u, p, w);
            CHECK(g <= e + 1e-7L);
            if (fabsl(m) < 59) CHECK(near(g, e, 1e-6L));
        }
        ld phi = U(-3, 3);
        d3 z = rotate(p, a, phi);
        CHECK(near(len(z), len(p)) && near(dot(z, a), dot(p, a)));
        d3 back = rotate(z, a, -phi);
        CHECK(near(len(back - p), 0));
        ld la = U(-1.5L, 1.5L), lo = U(-3, 3), lb = U(-1.5L, 1.5L), l2 = U(-3, 3);
        ld gc = greatCircle(2, onSphere(2, la, lo), onSphere(2, lb, l2));
        CHECK(near(gc, 2 * acosl(max((ld)-1, min((ld)1, sinl(la) * sinl(lb) + cosl(la) * cosl(lb) * cosl(lo - l2)))), 1e-6L));
        for (d3 x : sphereLine(c, 2, a, b)) CHECK(near(len(x - c), 2) && near(distLine3(x, a, b), 0));
    }
    d3 k = rotate({1, 0, 0}, {0, 0, 1}, PI / 2);
    CHECK(near(k.x, 0) && near(k.y, 1));
}

void testNumeric() {
    for (int it = 0; it < 2000; it++) {
        ld a = U(-9, 9), k = U(0.1L, 5);
        auto f = [&](ld x) { return k * (x - a) * (x - a) + 1; };
        CHECK(near(ternary(-10, 10, f), a, 1e-5L) && near(golden(-10, 10, f), a, 1e-5L));
        CHECK(near(simpson([](ld x) { return sinl(x); }, 0, a), 1 - cosl(a), 1e-7L));
    }
    for (int it = 0; it < 300; it++) {
        vector<pd> p(R(1, 12));
        for (auto& x : p) x = rd(100);
        auto f = [&](pd q) { ld s = 0; for (pd a : p) s += len(a - q); return s; };
        ld x = ternary(-100, 100, [&](ld x) { ld y = ternary(-100, 100, [&](ld y) { return f({x, y}); }); return f({x, y}); });
        ld y = ternary(-100, 100, [&](ld y) { return f({x, y}); });
        CHECK(near(f(geometricMedian(p)), f({x, y}), 1e-7L));
        if (it < 5) CHECK(near(f(anneal(p[0], f, 100, 1e-6L, 0.2L)), f({x, y}), 1e-4L));
    }
}

void testTrig() {
    for (int it = 0; it < 100000; it++) {
        ld x = U(-50, 50), a = U(-50, 50), b = U(-50, 50);
        ld n = normAngle(x), d = angleDiff(a, b);
        CHECK(0 <= n && n < 2 * PI && near(sinl(n), sinl(x)) && near(cosl(n), cosl(x)));
        CHECK(fabsl(d) <= PI + 1e-12L && near(sinl(a + d), sinl(b)) && near(cosl(a + d), cosl(b)));
        CHECK(near(toDeg(toRad(x)), x));
        // дуга: целочисленная модель на круге из 360 градусов
        int p = R(-720, 720), q = R(-720, 720), r = R(-720, 720);
        auto m = [](int v) { return (v % 360 + 360) % 360; };
        CHECK(inArc(toRad(r), toRad(p), toRad(q)) == (m(r - p) <= m(q - p)));
        // треугольник по координатам
        pd A = rd(5), B = rd(5), C = rd(5);
        if (fabsl(cross(A, B, C)) < 0.05L) continue;
        ld sa = len(B - C), sb = len(C - A), sc = len(A - B), alpha = fabsl(angle(B - A, C - A));
        CHECK(near(angleBySides(sa, sb, sc), alpha) && near(thirdSide(sb, sc, alpha), sa));
        auto v = sideSSA(sa, sb, alpha);
        bool found = false;
        for (ld c : v) {
            found |= near(c, sc, 1e-6L);
            CHECK(c > 0 && near(thirdSide(sb, c, alpha), sa, 1e-6L));
        }
        CHECK(found);
        ld u = U(-3, 3), w = U(-3, 3), c = U(-5, 5);
        if (hypotl(u, w) < 0.1L || fabsl(fabsl(c) - hypotl(u, w)) < 1e-4L) continue;
        auto z = solveTrig(u, w, c);
        CHECK(z.size() == (fabsl(c) < hypotl(u, w) ? 2u : 0u));
        for (ld t : z) CHECK(0 <= t && t < 2 * PI && near(u * cosl(t) + w * sinl(t), c));
    }
    CHECK(sideSSA(5, 6, toRad(30)).size() == 2 && sideSSA(3, 6, toRad(30)).size() == 1);
    CHECK(sideSSA(2, 6, toRad(30)).empty() && sideSSA(7, 6, toRad(30)).size() == 1);
    CHECK(solveTrig(1, 0, 1).size() == 1 && solveTrig(3, 4, 5).size() == 1 && solveTrig(3, 4, -5).size() == 1);
    for (int it = 0; it < 20000; it++) {          // касание: ровно один ответ
        ld b = U(0.5, 5), A = U(0.1, 1.4), u = U(0.5, 3), w = U(-3, 3), s = R(0, 1) ? 1 : -1;
        auto v = sideSSA(b * sinl(A), b, A), z = solveTrig(u, w, s * hypotl(u, w));
        CHECK(v.size() == 1 && near(v[0], b * cosl(A)));
        CHECK(z.size() == 1 && near(u * cosl(z[0]) + w * sinl(z[0]), s * hypotl(u, w)));
    }
    CHECK(normAngle(-1e-30L) == 0 && inArc(-1e-12L, 0, 1));
    for (int n = 3; n < 60; n++) {
        auto p = regularPolygon(n, rd(5), 3, U(0, 6));
        ld s = 0;
        for (int i = 0; i < n; i++) {
            s += cross(p[i], p[(i + 1) % n]) / 2;
            CHECK(near(len(p[(i + 1) % n] - p[i]), 6 * sinl(PI / n)));
        }
        CHECK(near(s, n * 9 * sinl(2 * PI / n) / 2));
    }
    // разборы из конспекта: перебор поворотов против формулы
    for (int n = 2; n < 40; n++) {
        auto p = regularPolygon(2 * n, {0, 0}, 1 / (2 * sinl(PI / (2 * n))));
        ld best = 1e9L;
        const int K = 2000;
        for (int k = 0; k <= K; k++) {
            ld t = PI / n * k / K, w = 0, h = 0;
            for (pd q : p) { pd z = rotate(q, t); w = max(w, z.x), h = max(h, z.y); }
            best = min(best, 2 * max(w, h));
        }
        CHECK(near(best, n % 2 ? 1 / (2 * sinl(PI / (4 * n))) : 1 / tanl(PI / (2 * n)), 1e-6L));
    }
}

// Без аргументов — все группы подряд; с номером (0..12) — одна группа
int main(int argc, char** argv) {
    pair<const char*, void (*)()> all[] = {
        {"точки и векторы", testBase}, {"прямые и отрезки", testLines}, {"многоугольники", testPolygon},
        {"окружности", testCircles}, {"выпуклая оболочка", testHull}, {"калиперы и Минковский", testCalipers},
        {"сканирующая прямая", testSweep}, {"полуплоскости", testHalfplanes}, {"окружности-2", testCircles2},
        {"триангуляция и Делоне", testDelaunay}, {"3D", test3D}, {"численные методы", testNumeric},
        {"тригонометрия", testTrig}};
    for (int i = 0; i < 13; i++) {
        if (argc > 1 && atoi(argv[1]) != i) continue;
        ll was = checks;
        all[i].second();
        printf("OK  %s: %lld проверок\n", all[i].first, checks - was);
        fflush(stdout);
    }
}
