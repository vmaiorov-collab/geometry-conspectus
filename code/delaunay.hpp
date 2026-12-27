#pragma once
#include "polygon.hpp"
//@ears
// Триангуляция простого многоугольника (обход против часовой), O(n^2) на практике, O(n^3) в худшем
vector<array<pt, 3>> triangulate(vector<pt> p) {
    vector<array<pt, 3>> res;
    auto inside = [](pt a, pt b, pt c, pt q) {          // q в замкнутом треугольнике abc
        return cross(a, b, q) >= 0 && cross(b, c, q) >= 0 && cross(c, a, q) >= 0;
    };
    while (p.size() > 3) {
        int n = p.size();
        for (int i = 0; i < n; i++) {
            pt a = p[(i + n - 1) % n], b = p[i], c = p[(i + 1) % n];
            ll s = cross(a, b, c);
            if (s < 0) continue;                        // вогнутая вершина
            bool ear = true;
            if (s > 0) for (pt q : p)
                if (!(q == a) && !(q == b) && !(q == c) && inside(a, b, c, q)) { ear = false; break; }
            if (!ear) continue;
            if (s > 0) res.push_back({a, b, c});        // при s == 0 вершина просто лишняя
            p.erase(p.begin() + i);
            break;
        }
    }
    if (cross(p[0], p[1], p[2]) > 0) res.push_back({p[0], p[1], p[2]});
    return res;
}
//@end
//@incircle
// d строго внутри описанной окружности треугольника abc (обход против часовой)?
bool inCircle(pt a, pt b, pt c, pt d) {
    a = a - d, b = b - d, c = c - d;
    i128 s = (i128)norm2(a) * cross(b, c) + (i128)norm2(b) * cross(c, a) + (i128)norm2(c) * cross(a, b);
    return s > 0;
}
//@end
//@delaunay
// Триангуляция Делоне: разделяй и властвуй (Гибас — Столфи), O(n log n).
// Ребро — четвёрка номеров e, e+1, e+2, e+3: само ребро, двойственное, обратное, двойственное обратному.
struct Delaunay {
    vector<pt> p;                                       // различные точки, отсортированы
    vector<int> nx, org;                                // nx[e] — следующее ребро против часовой вокруг org[e]
    vector<char> dead;
    static int rot(int e) { return (e & ~3) | ((e + 1) & 3); }
    static int rev(int e) { return e ^ 2; }
    int dst(int e) const { return org[rev(e)]; }
    int cw(int e) const { return rot(nx[rot(e)]); }                         // предыдущее вокруг org
    int lnext(int e) const { return rot(nx[rot(rev(e))]); }                 // следующее вдоль левой грани

    int makeEdge(int a, int b) {
        int e = nx.size();
        nx.insert(nx.end(), {e, e + 3, e + 2, e + 1});
        org.insert(org.end(), {a, -1, b, -1});
        dead.insert(dead.end(), 4, 0);
        return e;
    }
    void splice(int a, int b) {                         // склеить или разрезать кольца рёбер
        swap(nx[rot(nx[a])], nx[rot(nx[b])]);
        swap(nx[a], nx[b]);
    }
    int connect(int a, int b) {                         // ребро из dst(a) в org(b), слева та же грань
        int e = makeEdge(dst(a), org[b]);
        splice(e, lnext(a));
        splice(rev(e), b);
        return e;
    }
    void erase(int e) {
        splice(e, cw(e));
        splice(rev(e), cw(rev(e)));
        dead[e] = dead[rev(e)] = 1;
    }
    bool left(int v, int e) const { return cross(p[org[e]], p[dst(e)], p[v]) > 0; }
    bool right(int v, int e) const { return cross(p[org[e]], p[dst(e)], p[v]) < 0; }
    bool circ(int a, int b, int c, int d) const { return inCircle(p[a], p[b], p[c], p[d]); }

    // Возвращает рёбра оболочки: из самой левой точки (против часовой) и из самой правой (по часовой)
    pair<int, int> build(int l, int r) {
        if (r - l == 1) { int a = makeEdge(l, r); return {a, rev(a)}; }
        if (r - l == 2) {
            int a = makeEdge(l, l + 1), b = makeEdge(l + 1, r);
            splice(rev(a), b);
            ll s = cross(p[l], p[l + 1], p[r]);
            if (s == 0) return {a, rev(b)};
            int c = connect(b, a);
            return s > 0 ? pair{a, rev(b)} : pair{rev(c), c};
        }
        int m = (l + r) / 2;
        auto [lo, li] = build(l, m);
        auto [ri, ro] = build(m + 1, r);
        while (true) {                                  // нижняя общая касательная
            if (left(org[ri], li)) li = lnext(li);
            else if (right(org[li], ri)) ri = nx[rev(ri)];
            else break;
        }
        int base = connect(rev(ri), li);
        if (org[li] == org[lo]) lo = rev(base);
        if (org[ri] == org[ro]) ro = base;
        auto ok = [&](int e) { return right(dst(e), base); };
        while (true) {                                  // сшиваем снизу вверх
            int a = nx[rev(base)], b = cw(base);
            if (ok(a)) while (circ(dst(base), org[base], dst(a), dst(nx[a]))) {
                int t = nx[a]; erase(a); a = t;
            }
            if (ok(b)) while (circ(dst(base), org[base], dst(b), dst(cw(b)))) {
                int t = cw(b); erase(b); b = t;
            }
            if (!ok(a) && !ok(b)) break;
            if (!ok(a) || (ok(b) && circ(dst(a), org[a], org[b], dst(b)))) base = connect(b, rev(base));
            else base = connect(rev(base), rev(a));
        }
        return {lo, ro};
    }
    explicit Delaunay(vector<pt> q) : p(std::move(q)) {
        sort(p.begin(), p.end());
        p.erase(unique(p.begin(), p.end()), p.end());
        if (p.size() > 1) build(0, p.size() - 1);
    }
    vector<pair<int, int>> edges() const {              // пары номеров точек в массиве p
        vector<pair<int, int>> r;
        for (size_t e = 0; e < nx.size(); e += 4) if (!dead[e]) r.push_back({org[e], dst(e)});
        return r;
    }
    vector<array<int, 3>> triangles() const {           // обход против часовой
        vector<array<int, 3>> r;
        for (size_t e = 0; e < nx.size(); e += 2) if (!dead[e]) {
            int f = lnext(e), g = lnext(f), a = org[e], b = org[f], c = org[g];
            if (lnext(g) == (int)e && a < b && a < c && cross(p[a], p[b], p[c]) > 0) r.push_back({a, b, c});
        }
        return r;
    }
};
//@end
//@emst
// Евклидово минимальное остовное дерево: Краскал по рёбрам Делоне, O(n log n)
vector<pair<int, int>> emst(const Delaunay& D) {
    auto e = D.edges();
    auto w = [&](pair<int, int> x) { return norm2(D.p[x.first] - D.p[x.second]); };
    sort(e.begin(), e.end(), [&](auto a, auto b) { return w(a) < w(b); });
    vector<int> par(D.p.size());
    iota(par.begin(), par.end(), 0);
    function<int(int)> root = [&](int v) { return par[v] == v ? v : par[v] = root(par[v]); };
    vector<pair<int, int>> t;
    for (auto [a, b] : e) if (root(a) != root(b)) par[root(a)] = root(b), t.push_back({a, b});
    return t;
}
//@end
//@faces
// Грани планарного графа, нарисованного отрезками без пересечений. O(m log m)
// Внутренние грани обходятся против часовой, внешняя — по часовой (площадь <= 0)
vector<vector<int>> planarFaces(const vector<pt>& p, const vector<pair<int, int>>& e) {
    int m = e.size();
    vector<int> from(2 * m), nxt(2 * m), used(2 * m);   // полурёбра 2i: a -> b, 2i+1: b -> a
    vector<vector<int>> g(p.size());
    for (int i = 0; i < m; i++) {
        auto [a, b] = e[i];
        from[2 * i] = a, from[2 * i + 1] = b;
        g[a].push_back(2 * i), g[b].push_back(2 * i + 1);
    }
    for (size_t v = 0; v < p.size(); v++) {
        auto dir = [&](int h) { return p[from[h ^ 1]] - p[v]; };
        sort(g[v].begin(), g[v].end(), [&](int a, int b) { return byAngle(dir(a), dir(b)); });
        int k = g[v].size();
        // пришли в v по h^1, уходим по ближайшему к h ребру по часовой стрелке
        for (int i = 0; i < k; i++) nxt[g[v][i] ^ 1] = g[v][(i + k - 1) % k];
    }
    vector<vector<int>> faces;
    for (int s = 0; s < 2 * m; s++) if (!used[s]) {
        faces.push_back({});
        for (int h = s; !used[h]; h = nxt[h]) used[h] = 1, faces.back().push_back(from[h]);
    }
    return faces;
}
//@end
