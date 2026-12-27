#pragma once
#include "hull.hpp"
//@diameter
// Квадрат расстояния между самыми далёкими вершинами. h — результат hull(), O(n)
ll diameter2(const vector<pt>& h) {
    int n = h.size();
    if (n == 1) return 0;
    if (n == 2) return norm2(h[1] - h[0]);
    ll best = 0;
    for (int i = 0, j = 1; i < n; i++) {
        int k = (i + 1) % n;
        // пока следующая вершина дальше от стороны h[i]h[k], двигаем j
        while (cross(h[k] - h[i], h[(j + 1) % n] - h[j]) > 0) j = (j + 1) % n;
        best = max({best, norm2(h[i] - h[j]), norm2(h[k] - h[j])});
    }
    return best;
}
//@end
//@width
// Ширина: минимальное расстояние между параллельными опорными прямыми, n >= 3
ld width(const vector<pt>& h) {
    int n = h.size();
    ld best = 1e30L;
    for (int i = 0, j = 1; i < n; i++) {
        int k = (i + 1) % n;
        while (cross(h[k] - h[i], h[(j + 1) % n] - h[j]) > 0) j = (j + 1) % n;
        best = min(best, distLine(h[j], h[i], h[k]));
    }
    return best;
}
//@end
//@minrect
// Минимальная площадь описанного прямоугольника, n >= 3
ld minAreaRect(const vector<pt>& h) {
    int n = h.size();
    ld best = 1e30L;
    int top = 1, right = 1, left = 1;
    for (int i = 0; i < n; i++) {
        pt e = h[(i + 1) % n] - h[i];
        auto step = [&](int j) { return h[(j + 1) % n] - h[j]; };
        while (dot(e, step(right)) > 0) right = (right + 1) % n;      // самая правая вдоль e
        if (i == 0) top = right;
        while (cross(e, step(top)) > 0) top = (top + 1) % n;          // самая высокая над e
        if (i == 0) left = top;
        while (dot(e, step(left)) < 0) left = (left + 1) % n;         // самая левая вдоль e
        ld hgt = cross(e, h[top] - h[i]);
        ld wid = dot(e, h[right] - h[left]);
        best = min(best, hgt * wid / norm2(e));
    }
    return best;
}
//@end
//@minkowski
// Сумма Минковского выпуклых многоугольников (обход против часовой), O(n + m)
vector<pt> minkowski(vector<pt> a, vector<pt> b) {
    auto prepare = [](vector<pt>& p) {      // начать с самой нижней, из них самой левой
        rotate(p.begin(), min_element(p.begin(), p.end(), [](pt u, pt v) {
            return u.y != v.y ? u.y < v.y : u.x < v.x;
        }), p.end());
    };
    prepare(a), prepare(b);
    int n = a.size(), m = b.size();
    vector<pt> c;
    for (int i = 0, j = 0; i < n || j < m;) {
        c.push_back(a[i % n] + b[j % m]);
        ll s = i == n ? -1 : j == m ? 1
             : cross(a[(i + 1) % n] - a[i], b[(j + 1) % m] - b[j]);
        if (s >= 0) i++;                    // сторона a идёт раньше по углу
        if (s <= 0) j++;                    // при равных углах берём обе сразу
    }
    return c;
}
//@end
//@polydist
// Расстояние между выпуклыми многоугольниками (n, m >= 3), 0 при пересечении
ld polyDist(const vector<pt>& a, vector<pt> b) {
    for (pt& p : b) p = p * -1;
    vector<pt> c = minkowski(a, b);         // множество всех разностей a - b
    pt O{0, 0};
    if (inConvex(c, O) >= 0) return 0;
    ld best = 1e30L;
    for (size_t i = 0; i < c.size(); i++) best = min(best, distSeg(O, c[i], c[(i + 1) % c.size()]));
    return best;
}
//@end
