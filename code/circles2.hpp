#pragma once
#include "circles.hpp"
//@mec
// Минимальный круг, накрывающий все точки, ожидаемое O(n)
pair<pd, ld> minCircle(vector<pd> p) {
    mt19937 rng(712367);
    shuffle(p.begin(), p.end(), rng);
    pd o = p[0];
    ld r = 0;
    auto out = [&](pd q) { return len(q - o) > r * (1 + 1e-12L) + 1e-12L; };
    for (size_t i = 0; i < p.size(); i++) if (out(p[i])) {
        o = p[i], r = 0;                                    // p[i] точно на границе
        for (size_t j = 0; j < i; j++) if (out(p[j])) {
            o = (p[i] + p[j]) / 2, r = len(p[i] - o);       // p[i] и p[j] на границе
            for (size_t k = 0; k < j; k++) if (out(p[k])) {
                o = circumcenter(p[i], p[j], p[k]);         // три точки на границе
                r = len(p[i] - o);
            }
        }
    }
    return {o, r};
}
//@end
//@circlepoly
// Площадь пересечения круга (c, r) с простым многоугольником (обход против часовой), O(n)
ld circlePolygon(pd c, ld r, const vector<pd>& p) {
    auto sector = [&](pd a, pd b) { return r * r * angle(a, b) / 2; };
    auto part = [&](pd a, pd b) {                   // круг в начале координат и треугольник (0, a, b)
        pd v = b - a;
        ld A = norm2(v);
        if (A < 1e-24L) return (ld)0;
        ld B = dot(a, v) / A, C = (norm2(a) - r * r) / A;   // t^2 + 2Bt + C = 0
        ld D = B * B - C;
        if (D <= 0) return sector(a, b);
        ld s = max((ld)0, -B - sqrtl(D)), t = min((ld)1, -B + sqrtl(D));
        if (s >= t) return sector(a, b);            // отрезок не заходит в круг
        pd u = a + v * s, w = a + v * t;
        return sector(a, u) + cross(u, w) / 2 + sector(w, b);
    };
    ld res = 0;
    for (size_t i = 0; i < p.size(); i++) res += part(p[i] - c, p[(i + 1) % p.size()] - c);
    return res;
}
//@end
//@unioncircles
// Площадь объединения кругов по формуле Грина, O(n^2 log n)
struct Circle { pd o; ld r; };
ld circlesUnion(vector<Circle> c) {
    // убираем круги, целиком лежащие в других (из одинаковых остаётся один)
    vector<Circle> a;
    sort(c.begin(), c.end(), [](auto& x, auto& y) { return x.r > y.r; });
    for (auto& x : c) {
        bool inside = false;
        for (auto& y : a) inside |= len(x.o - y.o) <= y.r - x.r + EPS;
        if (!inside) a.push_back(x);
    }
    ld area = 0;
    for (auto& x : a) {
        vector<pair<ld, ld>> cov;                   // дуги, накрытые другими кругами
        for (auto& y : a) {
            pd v = y.o - x.o;
            ld d = len(v);
            if (&x == &y || d >= x.r + y.r) continue;
            ld mid = atan2l(v.y, v.x);
            ld w = acosl(max((ld)-1, min((ld)1, (d * d + x.r * x.r - y.r * y.r) / (2 * d * x.r))));
            ld l = mid - w, r = mid + w;
            if (l < -PI) cov.push_back({l + 2 * PI, PI}), l = -PI;
            if (r > PI) cov.push_back({-PI, r - 2 * PI}), r = PI;
            cov.push_back({l, r});
        }
        cov.push_back({PI, PI});
        sort(cov.begin(), cov.end());
        ld last = -PI;
        for (auto [l, r] : cov) {
            if (l > last)                           // открытая дуга [last, l]: ½∮(x dy - y dx)
                area += x.r * (x.r * (l - last) + x.o.x * (sinl(l) - sinl(last))
                               - x.o.y * (cosl(l) - cosl(last))) / 2;
            last = max(last, r);
        }
    }
    return area;
}
//@end
//@inversion
pd invert(pd p, pd o, ld r) {                       // инверсия относительно окружности (o, r)
    pd v = p - o;
    return o + v * (r * r / norm2(v));
}
//@end
