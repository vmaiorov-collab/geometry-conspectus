"""SVG-чертежи конспектов: вся геометрия считается, а не рисуется на глаз.

Палитра та же, что в vmaiorov-collab/conspectus (3Blue1Brown): сайт перекрашивает её под тему.
"""
import math
import re

BG, BLUE, GREEN, YELLOW, RED, ORANGE, VIOLET, TEXT, MUTED = (
    "#141a24", "#58c4dd", "#83c167", "#ffff00", "#fc6255", "#ff8c1a", "#c78bff", "#dfe7f1", "#9aa4b2")
F, STEPS = {}, {}


def fig(fn):
    F[fn.__name__] = fn
    return fn


def steps(fn):
    STEPS[fn.__name__] = fn
    return fn


def add(a, b): return (a[0] + b[0], a[1] + b[1])
def sub(a, b): return (a[0] - b[0], a[1] - b[1])
def mul(a, k): return (a[0] * k, a[1] * k)
def cross(a, b): return a[0] * b[1] - a[1] * b[0]
def dot(a, b): return a[0] * b[0] + a[1] * b[1]
def orient(a, b, c): return cross(sub(b, a), sub(c, a))
def rot90(a): return (-a[1], a[0])
def unit(a): return mul(a, 1 / math.hypot(*a))
def pol(c, r, deg): return (c[0] + r * math.cos(math.radians(deg)), c[1] + r * math.sin(math.radians(deg)))


def proj(p, a, b):
    v = sub(b, a)
    return add(a, mul(v, dot(sub(p, a), v) / dot(v, v)))


def meet(a, b, c, d):
    u, v = sub(b, a), sub(d, c)
    return add(a, mul(u, cross(sub(c, a), v) / cross(u, v)))


def circum(a, b, c):
    b, c = sub(b, a), sub(c, a)
    D, B, C = 2 * cross(b, c), dot(b, b), dot(c, c)
    return (a[0] + (c[1] * B - b[1] * C) / D, a[1] + (b[0] * C - c[0] * B) / D)


def hull(p):
    p = sorted(set(p))
    h = []
    for part in (p, p[::-1]):
        s = []
        for q in part:
            while len(s) > 1 and orient(s[-2], s[-1], q) <= 0:
                s.pop()
            s.append(q)
        h += s[:-1]
    return h


class S:
    """Холст: математические координаты (y вверх), начало в пикселе (ox, oy), масштаб k."""

    def __init__(self, w, h, label, ox=0, oy=None, k=1):
        self.w, self.h, self.label, self.o = w, h, label, []
        self.ox, self.oy, self.k = ox, h if oy is None else oy, k

    def at(self, ox, oy, k=None):
        self.ox, self.oy, self.k = ox, oy, k or self.k
        return self

    def m(self, p): return self.ox + self.k * p[0], self.oy - self.k * p[1]

    def raw(self, s):
        self.o.append(s)
        return self

    def seg(self, a, b, c=MUTED, w=2, dash=None):
        (x1, y1), (x2, y2) = self.m(a), self.m(b)
        d = f' stroke-dasharray="{dash}"' if dash else ""
        return self.raw(f'<line x1="{x1:.1f}" y1="{y1:.1f}" x2="{x2:.1f}" y2="{y2:.1f}" stroke="{c}" stroke-width="{w}" stroke-linecap="round"{d}/>')

    def line(self, a, b, c=MUTED, w=2, t0=-.3, t1=1.3, dash=None):
        v = sub(b, a)
        return self.seg(add(a, mul(v, t0)), add(a, mul(v, t1)), c, w, dash)

    def arrow(self, a, b, c=BLUE, w=2.6, dash=None):
        (x1, y1), (x2, y2) = self.m(a), self.m(b)
        t = math.atan2(y2 - y1, x2 - x1)
        bx, by = x2 - 11 * math.cos(t), y2 - 11 * math.sin(t)
        px, py = -5 * math.sin(t), 5 * math.cos(t)
        d = f' stroke-dasharray="{dash}"' if dash else ""
        self.raw(f'<line x1="{x1:.1f}" y1="{y1:.1f}" x2="{bx:.1f}" y2="{by:.1f}" stroke="{c}" stroke-width="{w}" stroke-linecap="round"{d}/>')
        return self.raw(f'<path d="M{x2:.1f},{y2:.1f} L{bx+px:.1f},{by+py:.1f} L{bx-px:.1f},{by-py:.1f}z" class="solid" fill="{c}"/>')

    def dot(self, p, name="", c=TEXT, dx=9, dy=-8, r=4.2, size=16, tc=None):
        x, y = self.m(p)
        self.raw(f'<circle cx="{x:.1f}" cy="{y:.1f}" r="{r}" class="solid" fill="{c}"/>')
        return self.px(x + dx, y + dy, name, tc or c, size, "start" if dx > 2 else "end" if dx < -2 else "middle") if name else self

    def poly(self, pts, c=BLUE, w=2.4, op=.16, dash=None, close=True, fill=None):
        d = "M" + " L".join("%.1f,%.1f" % self.m(p) for p in pts) + ("z" if close else "")
        da = f' stroke-dasharray="{dash}"' if dash else ""
        f = f'fill="{fill or c}" class="solid" fill-opacity="{op}"' if close and op else 'fill="none"'
        return self.raw(f'<path d="{d}" {f} stroke="{c}" stroke-width="{w}" stroke-linejoin="round" stroke-linecap="round"{da}/>')

    def circle(self, o, r, c=BLUE, w=2.4, op=.1, dash=None):
        x, y = self.m(o)
        da = f' stroke-dasharray="{dash}"' if dash else ""
        f = f'fill="{c}" class="solid" fill-opacity="{op}"' if op else 'fill="none"'
        return self.raw(f'<circle cx="{x:.1f}" cy="{y:.1f}" r="{r*self.k:.1f}" {f} stroke="{c}" stroke-width="{w}"{da}/>')

    def arc(self, o, r, a, b, c=YELLOW, w=2.4, sector=False, op=.2):
        """Дуга от угла a до b (градусы, против часовой)."""
        p, q = self.m(pol(o, r, a)), self.m(pol(o, r, b))
        big = int(b - a > 180)
        d = f"M{p[0]:.1f},{p[1]:.1f} A{r*self.k:.1f},{r*self.k:.1f} 0 {big} 0 {q[0]:.1f},{q[1]:.1f}"
        if sector:
            x, y = self.m(o)
            return self.raw(f'<path d="{d} L{x:.1f},{y:.1f}z" class="solid" fill="{c}" fill-opacity="{op}" stroke="none"/>')
        return self.raw(f'<path d="{d}" fill="none" stroke="{c}" stroke-width="{w}" stroke-linecap="round"/>')

    def px(self, x, y, s, c=TEXT, size=15, anchor="middle"):
        s = re.sub(r"_([0-9]+|[A-Za-z]+)", r'<tspan dy="4" font-size="72%">\1</tspan><tspan dy="-4">&#8203;</tspan>', str(s))
        return self.raw(f'<text x="{x:.1f}" y="{y:.1f}" fill="{c}" font-size="{size}" text-anchor="{anchor}">{s}</text>')

    def text(self, p, s, c=TEXT, size=15, dx=0, dy=0, anchor="middle"):
        x, y = self.m(p)
        return self.px(x + dx, y + dy, s, c, size, anchor)

    def right(self, p, a, b, s=9, c=MUTED):
        """Знак прямого угла в p между направлениями на a и b."""
        u, v = mul(unit(sub(a, p)), s / self.k), mul(unit(sub(b, p)), s / self.k)
        return self.poly([add(p, u), add(add(p, u), v), add(p, v)], c, 1.4, 0, close=False)

    def svg(self, groups=None):
        fit = ' class="fit"' if self.w <= 460 else ""
        body = "".join(self.o)
        if groups:
            body += "".join(f'<g class="st{" on" if i == len(groups) - 1 else ""}">{g}</g>' for i, g in enumerate(groups))
        return (f'<svg{fit} viewBox="0 0 {self.w} {self.h}" role="img" aria-label="{self.label}" xmlns="http://www.w3.org/2000/svg" '
                f'font-family="-apple-system,Segoe UI,Roboto,sans-serif"><rect width="{self.w}" height="{self.h}" rx="12" fill="{BG}"/>{body}</svg>')

    def frame(self):
        """Снять нарисованное с холста как отдельный кадр."""
        g, self.o = "".join(self.o), []
        return g


O = (0, 0)


# ---------- 1. Векторы ----------
@fig
def cross_area():
    s = S(760, 270, "Векторное произведение как ориентированная площадь", 60, 220, 40)
    a, b = (5, .8), (1.6, 3.6)
    s.poly([O, a, add(a, b), b], YELLOW, 1.4, .16, "5 5").arrow(O, a).arrow(O, b, GREEN)
    s.arc(O, 1.1, 9, 66).text(a, "a", BLUE, 18, 12, 14).text(b, "b", GREEN, 18, -12, -6)
    s.text((3.4, 2.1), "[a, b] &gt; 0", YELLOW, 17)
    s.at(470, 90)
    a, b = (5, .8), (2.2, -2.8)
    s.poly([O, a, add(a, b), b], RED, 1.4, .16, "5 5").arrow(O, a).arrow(O, b, GREEN)
    s.text(a, "a", BLUE, 18, 6, -10).text(b, "b", GREEN, 18, -16, 6).text((3.6, -1), "[a, b] &lt; 0", RED, 17)
    return s.svg(), "Модуль $[\\vec a,\\vec b]$ — площадь параллелограмма. Знак плюс: поворот от $\\vec a$ к $\\vec b$ по кратчайшему пути идёт против часовой стрелки."


@fig
def orientation():
    s = S(760, 200, "Три положения точки C относительно прямой AB", 0, 150, 30)
    for i, (c, t, col) in enumerate((((2.6, 3.2), "слева: &gt; 0", GREEN), ((3.2, -.9), "справа: &lt; 0", RED), ((6, 2), "на прямой: 0", YELLOW))):
        s.at(35 + 250 * i, 140)
        a, b = O, (4.5, 1.5)
        s.line(a, b, MUTED, 1.4, -.1, 1.5, "5 5").arrow(a, b).dot(a, "A", dy=20, dx=0).dot(b, "B", dy=20, dx=2).dot(c, "C", col)
        s.px(135 + 250 * i, 188, t, col)
    return s.svg(), "Знак $[\\overrightarrow{AB},\\overrightarrow{AC}]$ отвечает на вопрос «с какой стороны точка»."


@fig
def polar_half():
    s = S(440, 300, "Разбиение плоскости на две половины для сортировки по углу", 220, 155, 100)
    s.arc(O, 1.35, 0, 180, BLUE, sector=True).arc(O, 1.35, 180, 360, ORANGE, sector=True)
    s.seg((-1.8, 0), (1.8, 0)).seg((0, -1.4), (0, 1.4), MUTED, 1.2, "4 5")
    s.seg(O, (1.75, 0), BLUE, 4).seg(O, (-1.75, 0), ORANGE, 4)
    for i, d in enumerate((25, 80, 140, 205, 260, 330)):
        p = pol(O, 1.12, d)
        s.arrow(O, p, BLUE if d < 180 else ORANGE, 2).text(pol(O, 1.24, d), i + 1, TEXT, 14, 0, 5)
    s.px(330, 28, "half = 0: [0°, 180°)", BLUE, 14).px(110, 290, "half = 1: [180°, 360°)", ORANGE, 14)
    return s.svg(), "Внутри одной половины угол между векторами меньше $180^\\circ$, поэтому знак векторного произведения задаёт порядок корректно."


# ---------- 2. Прямые и отрезки ----------
@fig
def line_normal():
    s = S(440, 250, "Нормаль прямой и знак выражения ax+by+c", 60, 200, 40)
    p, q = (1, .7), (6, 2.7)
    n = mul(unit(rot90(sub(q, p))), 1.9)
    s.line(p, q, BLUE, 2.6, -.3, 1.45).dot(p, "P", dx=4, dy=22).dot(q, "Q", dx=4, dy=22)
    m = mul(add(p, q), .5)
    s.arrow(m, add(m, n), YELLOW).right(m, q, add(m, n)).text(add(m, n), "n = (a, b)", YELLOW, 16, 14, 2, "start")
    s.text((1.2, 3.6), "ax + by + c &gt; 0", GREEN).text((6, .4), "ax + by + c &lt; 0", RED)
    return s.svg(), "Нормаль — вектор $\\overrightarrow{PQ}$, повёрнутый на $90^\\circ$ влево, поэтому слева от $PQ$ выражение положительно."


@fig
def projection():
    s = S(440, 275, "Проекция и отражение точки относительно прямой", 40, 195, 40)
    a, b, p = (.6, .3), (8, 2.4), (3.4, 4)
    h = proj(p, a, b)
    m = sub(mul(h, 2), p)
    s.line(a, b, BLUE, 2.4, -.05, 1.1).seg(p, m, MUTED, 1.6, "5 5").arrow(a, p, GREEN, 2).arrow(a, h, YELLOW, 3)
    s.right(h, p, b).dot(a, "A", dx=-4, dy=22).dot(p, "P").dot(h, "H", YELLOW, 10, 22).dot(m, "P′", ORANGE, 10, 6).dot(b, "B", dy=20)
    return s.svg(), "$H$ — проекция, $P' = 2H - P$ — отражение."


@fig
def seg_cases():
    s = S(760, 190, "Случаи взаимного расположения отрезков", 0, 140, 1)
    data = [("пересекаются", (0, 0), (120, 80), (10, 85), (110, 5), GREEN),
            ("касание концом", (0, 10), (120, 70), (60, 40), (85, 100), GREEN),
            ("на прямой, общего нет", (0, 5), (45, 35), (75, 55), (120, 85), RED),
            ("прямые да, отрезки нет", (0, 5), (120, 25), (70, 45), (100, 100), RED)]
    for i, (t, a, b, c, d, col) in enumerate(data):
        s.at(35 + 188 * i, 135)
        s.seg(a, b, BLUE, 3).seg(c, d, ORANGE, 3)
        for p, q in ((a, BLUE), (b, BLUE), (c, ORANGE), (d, ORANGE)):
            s.dot(p, "", q, r=4)
        s.px(95 + 188 * i, 172, t, col, 14)
    return s.svg(), "Третий случай ломает проверку только по знакам: все четыре произведения равны нулю. Спасает проверка проекций."


@fig
def dist_zones():
    s = S(760, 230, "Три зоны при вычислении расстояния от точки до отрезка", 0, 180, 1)
    a, b = (250, 30), (510, 30)
    for x in (250, 510):
        s.seg((x, -30), (x, 160), MUTED, 1.4, "5 5")
    s.seg(a, b, BLUE, 4).dot(a, "A", BLUE, 0, 24).dot(b, "B", BLUE, 0, 24)
    for p, h, n in (((130, 110), a, "P_1"), ((370, 130), (370, 30), "P_2"), ((640, 90), b, "P_3")):
        s.seg(p, h, YELLOW, 2, "6 5").dot(p, n, YELLOW)
    s.px(130, 28, "ближе всего A", MUTED).px(380, 28, "перпендикуляр", MUTED).px(640, 28, "ближе всего B", MUTED)
    return s.svg(), "Зону определяют знаки двух скалярных произведений, деление нужно только в средней."


# ---------- 3. Многоугольники ----------
POLY = [(0, 1), (3, 0), (6, 1.4), (5, 4), (3.2, 2.2), (1, 4)]


@fig
def shoelace():
    s = S(760, 270, "Площадь через ориентированные треугольники", 70, 225, 45)
    s.poly(POLY, BLUE)
    for i, p in enumerate(POLY):
        s.dot(p, f"P_{i}", dx=(-10, 0, 10, 10, 0, -10)[i], dy=(6, 22, 6, -8, -10, -8)[i])
    q = (-.8, -.4)
    s.at(460, 225)
    q = (.2, -.6)
    for i in range(6):
        a, b = POLY[i], POLY[(i + 1) % 6]
        s.poly([q, a, b], GREEN if orient(q, a, b) > 0 else RED, 1, .2)
    s.poly(POLY, BLUE, 2.6, 0).dot(q, "O", YELLOW, -8, 14)
    s.px(640, 24, "зелёные: +, красные: −", MUTED, 14)
    return s.svg(), "Каждая сторона вместе с точкой $O$ даёт треугольник со знаком. Всё, что вне многоугольника, сокращается."


@fig
def ray_cast():
    s = S(760, 250, "Луч проходит через вершины: правило полуинтервала", 60, 210, 40)
    p = [(0, 0), (8, 0), (8, 2), (10, 4), (6.5, 4.4), (5.5, 2), (4, 4), (2.4, 3.2), (.5, 4)]
    q = (1.6, 2)
    s.poly(p, BLUE).seg(q, (13.5, 2), YELLOW, 2, "7 5").dot(q, "Q", YELLOW, -8, -6)
    s.dot((5.5, 2), "0 или 2", GREEN, 0, 24, 5.5, 14).dot((8, 2), "1", RED, 10, 22, 5.5, 15)
    s.px(660, 60, "локальный минимум:", MUTED, 14).px(660, 80, "оба ребра считаются", MUTED, 14)
    s.px(660, 175, "луч проходит сквозь границу:", MUTED, 14).px(660, 195, "ровно одно ребро", MUTED, 14)
    return s.svg(), "Ребро считается, если $y_{min}\\le y_Q&lt;y_{max}$. Тогда вершина на луче меняет чётность ровно тогда, когда граница действительно переходит через луч."


@fig
def pick_fig():
    s = S(440, 270, "Формула Пика: внутренние и граничные узлы", 50, 230, 40)
    p = [(0, 1), (3, 0), (8, 2), (5, 5), (3, 3), (1, 5)]
    s.poly(p, BLUE)
    I = B = 0
    for x in range(9):
        for y in range(6):
            q, on, w = (x, y), False, 0
            for i in range(6):
                a, b = p[i], p[(i + 1) % 6]
                if orient(a, b, q) == 0 and dot(sub(a, q), sub(b, q)) <= 0:
                    on = True
                if (a[1] > y) != (b[1] > y) and (orient(a, b, q) > 0) == (b[1] > a[1]):
                    w ^= 1
            B += on
            I += w and not on
            s.dot(q, "", YELLOW if on else GREEN if w else MUTED, r=4.5 if on or w else 2)
    A2 = sum(cross(p[i], p[(i + 1) % 6]) for i in range(6))
    assert A2 == 2 * I + B - 2
    return s.svg(), f"Внутри $I={I}$ узлов (зелёные), на границе $B={B}$ (жёлтые): $S = {I} + \\frac{{{B}}}{{2}} - 1 = {A2/2:g}$.".replace(".5$", "{,}5$")


@fig
def convex_fan():
    s = S(440, 310, "Бинарный поиск по вееру из вершины P0", 215, 155, 105)
    p = [pol(O, 1.2, a) for a in (215, 262, 310, 352, 35, 80, 125, 168)]
    s.poly(p, BLUE)
    for i in range(2, 7):
        s.seg(p[0], p[i], MUTED, 1.4, "5 5")
    s.poly([p[0], p[3], p[4]], YELLOW, 2, .22)
    q = (.62, .05)
    s.dot(q, "Q", RED)
    for i, v in enumerate(p):
        w = mul(unit(v), 1.36)
        s.dot(v, "").text(w, f"P_{i}", TEXT, 15, 0, 5)
    return s.svg(), "Бинпоиск по знаку $[\\overrightarrow{P_0P_m},\\overrightarrow{P_0Q}]$ находит сектор, последняя проверка — сторона напротив $P_0$."


# ---------- 4. Окружности ----------
@fig
def circle_line_fig():
    s = S(440, 270, "Пересечение прямой и окружности", 190, 150, 100)
    a, b = (-1.5, .25), (2, .95)
    h = proj(O, a, b)
    v = mul(unit(sub(b, a)), math.sqrt(1 - dot(h, h)))
    s.circle(O, 1).line(a, b, GREEN, 2.4, 0, 1).seg(O, h, YELLOW, 2.4).seg(O, add(h, v), MUTED, 2, "5 5").right(h, O, b)
    s.dot(O, "O", dx=-8, dy=18).dot(h, "H", YELLOW, -2, -12).dot(add(h, v), "X_2", RED, 6, -12).dot(sub(h, v), "X_1", RED, -8, -10)
    s.text(mul(add(O, add(h, v)), .5), "r", MUTED, 17, 10, 16).text(mul(h, .5), "d", YELLOW, 17, 12, 6)
    return s.svg(), "Прямоугольный треугольник $OHX_2$: $|HX_2| = \\sqrt{r^2 - d^2}$."


@fig
def circle_circle_fig():
    s = S(520, 280, "Пересечение двух окружностей", 170, 145, 60)
    r1, r2, d = 2, 1.7, 2.9
    x = (d * d + r1 * r1 - r2 * r2) / 2 / d
    h = math.sqrt(r1 * r1 - x * x)
    c = (d, 0)
    s.circle(O, r1).circle(c, r2, GREEN).seg(O, c).seg((x, -h), (x, h), YELLOW, 2.4)
    s.seg(O, (x, h), BLUE, 2, "5 5").seg(c, (x, h), GREEN, 2, "5 5").right((x, 0), c, (x, h))
    s.dot(O, "O_1", dx=-8, dy=18).dot(c, "O_2", dx=8, dy=18).dot((x, h), "", RED).dot((x, -h), "", RED)
    s.text((x / 2, 0), "x", TEXT, 17, 0, 18).text((x, h / 2), "h", YELLOW, 17, 12, 4).text((x / 2, h / 2), "r_1", BLUE, 16, -10, -8).text(((x + d) / 2, h / 2), "r_2", GREEN, 16, 14, -4)
    return s.svg(), "Общая хорда перпендикулярна линии центров. Из двух теорем Пифагора находим $x$, затем $h$."


@fig
def common_tangents_fig():
    s = S(760, 260, "Четыре общие касательные", 170, 130, 1)
    o1, r1, o2, r2 = O, 70, (340, 0), 45
    d = sub(o2, o1)
    for sg, col in ((1, BLUE), (-1, ORANGE)):
        dr = r1 - sg * r2
        q = math.sqrt(dot(d, d) - dr * dr)
        for t in (1, -1):
            n = mul(add(mul(d, dr), mul(rot90(d), t * q)), 1 / dot(d, d))
            u, v = mul(n, r1), add(o2, mul(n, sg * r2))
            s.line(u, v, col, 2, -.2, 1.2).dot(u, "", col, r=3.6).dot(v, "", col, r=3.6)
            if t == 1 and sg == 1:
                s.arrow(o1, u, YELLOW, 2.2).arrow(o2, v, YELLOW, 2.2).text(mul(u, .5), "n·r_1", YELLOW, 15, -24, 6).text(add(o2, mul(n, r2 / 2)), "n·r_2", YELLOW, 15, 62, 0)
    s.circle(o1, r1, GREEN).circle(o2, r2, GREEN).dot(o1, "O_1", dx=-4, dy=20).dot(o2, "O_2", dx=4, dy=20)
    s.px(660, 40, "внешние", BLUE).px(660, 62, "внутренние", ORANGE)
    return s.svg(), "Обе точки касания лежат на одной нормали $\\vec n$: для внутренних касательных второй радиус берётся со знаком минус."


@fig
def lens_fig():
    s = S(440, 250, "Линза состоит из двух сегментов", 150, 125, 58)
    r1, r2, d = 1.8, 1.4, 2.3
    x = (d * d + r1 * r1 - r2 * r2) / 2 / d
    a, b = math.degrees(math.acos(x / r1)), math.degrees(math.acos((d - x) / r2))
    s.circle(O, r1).circle((d, 0), r2, GREEN)
    def cap(o, r, u, v, c):
        p, q = s.m(pol(o, r, u)), s.m(pol(o, r, v))
        s.raw(f'<path d="M{p[0]:.1f},{p[1]:.1f} A{r*s.k:.1f},{r*s.k:.1f} 0 0 0 {q[0]:.1f},{q[1]:.1f}z" class="solid" fill="{c}" fill-opacity=".45" stroke="{c}" stroke-width="1.5"/>')
    cap(O, r1, -a, a, BLUE)
    cap((d, 0), r2, 180 - b, 180 + b, GREEN)
    s.seg(O, pol(O, r1, a), MUTED, 1.6, "5 5").seg(O, pol(O, r1, -a), MUTED, 1.6, "5 5").arc(O, .5, 0, a).text((.75, .22), "α", YELLOW, 16)
    s.dot(O, "O_1", dx=-8, dy=5).dot((d, 0), "O_2", dx=10, dy=5)
    return s.svg(), "Сегмент — это сектор $r^2\\alpha$ минус треугольник $\\frac12 r^2\\sin2\\alpha$."


# ---------- 5. Оболочка ----------
PTS = [(0, 2), (1, .4), (1.6, 3.4), (2.4, 1.6), (3.2, 4.4), (3.9, .2), (4.6, 2.6), (5.6, 4), (6.3, 1), (7.4, 2.8)]


@steps
def andrew_steps():
    s = S(760, 330, "Построение выпуклой оболочки по шагам", 110, 270, 55)
    fr = []

    def snap(st, msg, bad=None, q=None, done=None):
        if done:
            s.poly(done, GREEN, 2.6, 0, close=False)
        if len(st) > 1:
            s.poly(st, BLUE, 3, 0, close=False)
        if bad:
            s.seg(st[-1], q, RED, 2, "6 5")
        for p in PTS:
            s.dot(p, "", YELLOW if p == q else BLUE if p in st else MUTED, r=6 if p == q else 4.5)
        if bad:
            s.dot(st[-1], "", RED, r=6.5)
        fr.append((s.frame(), msg))

    done = None
    for name, order in (("Нижняя цепь", sorted(PTS)), ("Верхняя цепь", sorted(PTS)[::-1])):
        st = []
        for q in order:
            while len(st) > 1 and orient(st[-2], st[-1], q) <= 0:
                snap(st, f"{name}: поворот не левый, снимаем красную точку.", True, q, done)
                st.pop()
            st.append(q)
            snap(st, f"{name}: добавили точку, в стеке {len(st)}.", None, q, done)
        done = (done or []) + st
    s.poly(hull(PTS), GREEN, 3, .16)
    for p in PTS:
        s.dot(p, "", GREEN if p in hull(PTS) else MUTED, r=5)
    fr.append((s.frame(), f"Готово: {len(hull(PTS))} вершин, обход против часовой стрелки."))
    return s, fr


@fig
def tangents_fig():
    s = S(520, 290, "Видимая из точки Q цепь сторон", 330, 150, 100)
    p = [pol(O, 1.15, a) for a in (190, 235, 285, 330, 20, 65, 105, 150)]
    q = (-2.8, -.5)
    s.poly(p, BLUE)
    n = len(p)
    vis = [orient(p[i], p[(i + 1) % n], q) < 0 for i in range(n)]
    for i in range(n):
        if vis[i]:
            s.seg(p[i], p[(i + 1) % n], YELLOW, 5)
    L = next(i for i in range(n) if vis[i] and not vis[i - 1])
    R = next(i for i in range(n) if not vis[i] and vis[i - 1])
    for i, t in ((L, "L"), (R, "R")):
        s.line(q, p[i], GREEN, 2, 0, 1.25).dot(p[i], t, GREEN, 6, -12 if p[i][1] > 0 else 24, 5.5)
    s.dot(q, "Q", RED, -8, -6)
    return s.svg(), "Жёлтые стороны видны из $Q$: точка лежит справа от них. Концы видимой цепи $L$ и $R$ — точки касания."


@fig
def online_fig():
    s = S(520, 255, "Добавление точки в верхнюю оболочку", 50, 225, 60)
    h = [(0, .3), (1, 1.7), (2.4, 2.4), (4, 2.5), (5.6, 1.9), (7, .4)]
    q = (3.4, 3)
    s.poly(h, BLUE, 2.4, 0, close=False).poly([h[0], h[1], q, h[4], h[5]], GREEN, 3, 0, close=False)
    for p in h:
        s.dot(p, "", RED if p in h[2:4] else BLUE, r=5)
    s.dot(q, "новая", YELLOW, 0, -12, 5.5)
    return s.svg(), "Новая точка выталкивает соседей слева и справа, пока повороты не станут правильными. Каждая точка удаляется один раз."


# ---------- 6. Калиперы ----------
CAL = [(0, 1), (1.6, -.4), (4.2, -.6), (6, .9), (6.1, 2.6), (4.4, 4), (1.7, 3.8), (.2, 2.6)]


@steps
def calipers_steps():
    s = S(760, 340, "Вращающиеся калиперы", 210, 265, 50)
    fr, j, n, best = [], 1, len(CAL), 0
    for i in range(n):
        a, b = CAL[i], CAL[(i + 1) % n]
        while cross(sub(b, a), sub(CAL[(j + 1) % n], CAL[j])) > 0:
            j = (j + 1) % n
        v = unit(sub(b, a))
        c = CAL[j]
        d = max(math.dist(a, c), math.dist(b, c))
        best = max(best, d)
        s.poly(CAL, BLUE)
        s.seg(add(a, mul(v, -2)), add(b, mul(v, 2)), YELLOW, 2.4).seg(add(c, mul(v, -2.6)), add(c, mul(v, 2.6)), YELLOW, 2.4)
        s.seg(a, c, GREEN, 2, "6 5").seg(b, c, GREEN, 2, "6 5")
        mid = (3.1, 1.7)
        for p, t, col in ((a, "i", GREEN), (b, "i+1", GREEN), (c, "j", RED)):   # подписи снаружи фигуры
            s.dot(p, "", col, r=5.5).text(add(p, mul(unit(sub(p, mid)), .42)), t, col, 16, 0, 5)
        fr.append((s.frame(), f"Сторона {i} → {(i + 1) % n}: самая далёкая вершина j = {j}. Кандидат {d:.2f}, лучший ответ {best:.2f}."))
    return s, fr


@fig
def minkowski_fig():
    s = S(760, 280, "Сумма Минковского треугольника и четырёхугольника", 40, 220, 34)
    A, B = [(0, 0), (3, .6), (1, 2.6)], [(0, 0), (2, -.6), (3, 1.4), (.6, 2)]
    C = hull([add(a, b) for a in A for b in B])
    s.poly(A, BLUE).text((1.3, .9), "A", BLUE, 18).at(190, 220).poly(B, ORANGE).text((1.4, .6), "B", ORANGE, 18)
    s.at(430, 215, 40)
    ea = [sub(A[(i + 1) % 3], A[i]) for i in range(3)]
    s.poly(C, GREEN, 0, .14)
    for i in range(len(C)):
        u, v = C[i], C[(i + 1) % len(C)]
        col = BLUE if any(math.dist(sub(v, u), e) < 1e-9 for e in ea) else ORANGE
        s.seg(u, v, col, 3.6).dot(u, "", TEXT, r=3.6)
    s.text((2.8, 1.8), "A + B", GREEN, 19)
    return s.svg(), "Граница $A+B$ составлена из сторон $A$ (синие) и $B$ (оранжевые), отсортированных по углу."


@fig
def rect_calipers():
    s = S(520, 300, "Описанный прямоугольник на стороне оболочки", 110, 250, 48)
    p = CAL
    a, b = p[1], p[2]
    v = unit(sub(b, a))
    n = rot90(v)
    ts, hs = [dot(sub(q, a), v) for q in p], [dot(sub(q, a), n) for q in p]
    P = lambda t, h: add(a, add(mul(v, t), mul(n, h)))
    s.poly([P(min(ts), 0), P(max(ts), 0), P(max(ts), max(hs)), P(min(ts), max(hs))], YELLOW, 2.2, .08).poly(p, BLUE)
    s.seg(a, b, GREEN, 4.5)
    for arr, t in ((hs, "top"), (ts, "right")):
        q = p[arr.index(max(arr))]
        s.dot(q, t, RED, 8, -9, 5.5)
    s.dot(p[ts.index(min(ts))], "left", RED, -8, -6, 5.5)
    return s.svg(), "Сторона минимального прямоугольника лежит на стороне оболочки (зелёная), три указателя следят за крайними вершинами."


# ---------- 7. Сканирующая прямая ----------
@fig
def strip_fig():
    s = S(520, 290, "Полоса ширины d слева от текущей точки", 30, 260, 50)
    p = [(.4, 1), (1, 3.6), (1.9, 2), (2.9, 4.2), (4.6, .8), (5.1, 4.4), (5.6, 2.9), (6.2, 1.5)]
    q, d = (6.8, 2.4), 2.3
    s.poly([(q[0] - d, 0), (q[0], 0), (q[0], 4.9), (q[0] - d, 4.9)], MUTED, 1.2, .1)
    s.poly([(q[0] - d, q[1] - d), q[:1] + (q[1] - d,), q[:1] + (q[1] + d,), (q[0] - d, q[1] + d)], YELLOW, 2, .14)
    s.seg((q[0], 0), (q[0], 4.9), GREEN, 3)
    for v in p:
        s.dot(v, "", BLUE if v[0] > q[0] - d else MUTED, r=4.6)
    s.dot(q, "P_i", RED, 10, 5, 6).text((q[0] - d / 2, 0), "d", YELLOW, 17, 0, 18).text((8.6, 4.4), "ещё не", MUTED, 14).text((8.6, 4.05), "обработаны", MUTED, 14)
    return s.svg(), "Кандидаты лежат в прямоугольнике $d\\times2d$. Между уже обработанными точками расстояния не меньше $d$, поэтому их там $O(1)$."


@steps
def shamos_steps():
    s = S(760, 330, "Сканирующая прямая и порядок отрезков", 50, 290, 55)
    seg = {"a": ((.5, .8), (7.5, 1.4)), "b": ((1.4, 3.9), (9, 2.2)), "c": ((2.6, 2.6), (5, 2)), "d": ((4.2, 4.6), (10.6, 4.2)), "e": ((6, 1.9), (11, 4.8))}
    ev = sorted([(p[0], 0, k) for k, (p, q) in seg.items()] + [(q[0], 1, k) for k, (p, q) in seg.items()])
    st, fr = [], []
    y = lambda k, x: seg[k][0][1] + (seg[k][1][1] - seg[k][0][1]) * (x - seg[k][0][0]) / (seg[k][1][0] - seg[k][0][0])

    def hit(a, b):
        (p, q), (u, v) = seg[a], seg[b]
        return orient(p, q, u) * orient(p, q, v) <= 0 and orient(u, v, p) * orient(u, v, q) <= 0

    for x, t, k in ev:
        found = None
        if t == 0:
            st.append(k)
            st.sort(key=lambda i: y(i, x))
            i = st.index(k)
            pairs = [(st[j], st[j + 1]) for j in (i - 1, i) if 0 <= j < len(st) - 1]
            msg = f"Открываем {k}. Проверяем пары соседей: " + (", ".join("–".join(p) for p in pairs) or "нет") + "."
        else:
            i = st.index(k)
            pairs = [(st[i - 1], st[i + 1])] if 0 < i < len(st) - 1 else []
            st.remove(k)
            msg = f"Закрываем {k}. Новые соседи: " + (", ".join("–".join(p) for p in pairs) or "нет") + "."
        for p in pairs:
            if hit(*p):
                found = p
        for n, (p, q) in seg.items():
            on = n in st
            s.seg(p, q, RED if found and n in found else BLUE if on else MUTED, 3.4 if on else 2)
            s.text(p, n, TEXT, 17, -11, 5)
        s.seg((x, -.1), (x, 5.1), GREEN, 2.4)
        for n in st:
            s.dot((x, y(n, x)), "", YELLOW, r=4)
        if found:
            s.dot(meet(*seg[found[0]], *seg[found[1]]), "", RED, r=6.5)
            msg += f" Пара {found[0]}–{found[1]} пересекается, ответ найден."
        fr.append((s.frame(), msg + " Порядок снизу вверх: " + (" &lt; ".join(st) or "пусто") + "."))
        if found:
            break
    return s, fr


@fig
def rects_fig():
    s = S(520, 270, "Объединение прямоугольников и накрытая длина", 30, 240, 42)
    for (x1, y1, x2, y2), c in (((0, 1, 4, 3.4), BLUE), ((2, 2.4, 7, 5), ORANGE), ((5.6, .4, 9.4, 3.2), GREEN)):
        s.poly([(x1, y1), (x2, y1), (x2, y2), (x1, y2)], c)
    for x in (0, 2, 4, 5.6, 7, 9.4):
        s.seg((x, 0), (x, 5.3), MUTED, 1.2, "4 5")
    s.seg((3, 1), (3, 5), YELLOW, 6).text((3, 5), "cov", YELLOW, 16, 0, -8).text((3, 0), "Δx", TEXT, 15, 0, 18)
    return s.svg(), "Между соседними событиями накрытая длина постоянна: площадь растёт на $\\text{cov}\\cdot\\Delta x$."


@fig
def angular_fig():
    s = S(440, 300, "Дуги центров кругов, накрывающих соседние точки", 210, 160, 85)
    s.circle(O, 1, MUTED, 2, 0)
    for v, c, k in (((1.3, .5), BLUE, 1), ((.3, 1.35), GREEN, .9), ((-1.2, -.6), ORANGE, 1)):
        d = math.hypot(*v)
        m, w = math.degrees(math.atan2(v[1], v[0])), math.degrees(math.acos(d / 2))
        rr = 1 if c != GREEN else 1.1
        s.arc(O, rr, m - w, m + w, c, 6).dot(v, "", c, r=5.5)
    s.dot(O, "P_i", TEXT, 0, 22).seg(O, pol(O, 1, 48), YELLOW, 2, "5 5").dot(pol(O, 1, 48), "центр", YELLOW, -12, 0, 5, 14)
    return s.svg(), "Центр круга радиуса $r$ едет по окружности вокруг $P_i$. Точка накрыта, пока центр на её дуге. Ответ — самое глубокое место."


# ---------- 8. Полуплоскости ----------
@fig
def halfplanes_fig():
    s = S(520, 300, "Пересечение полуплоскостей", 60, 255, 45)
    L = [((0, .6), (8, .2)), ((7.6, -.6), (8.2, 4.4)), ((8.4, 3), (4, 5)), ((5, 5.2), (.4, 3.2)), ((1, 4.6), (.8, -.4))]
    p = [meet(*L[i], *L[(i + 1) % 5]) for i in range(5)]
    s.poly(p, GREEN, 2, .22)
    for a, b in L:
        v = unit(sub(b, a))
        s.line(a, b, BLUE, 2.2, -.05, 1.08)
        m = mul(add(a, b), .5)
        s.arrow(m, add(m, mul(rot90(v), .55)), YELLOW, 2)
    s.line((2, 5.3), (-.2, 2.2), RED, 2, -.1, 1.2, "6 5").text((.45, 5), "лишняя", RED, 14)
    return s.svg(), "Полуплоскость лежит слева от направленной прямой. Красная прямая ничего не отсекает и выпадает из дека."


@fig
def envelope_fig():
    s = S(520, 290, "Верхняя огибающая прямых", 230, 190, 40)
    ls = [(-1.2, -1), (-.4, .4), (.3, .6), (1.1, -1.3), (.1, -.8)]
    f = lambda x: max(k * x + b for k, b in ls)
    s.seg((-5, 0), (6.8, 0), MUTED, 1.4).seg((0, -2.2), (0, 4.4), MUTED, 1.4)
    for k, b in ls:
        xs = [x / 20 for x in range(-100, 131) if -2.2 <= k * x / 20 + b <= 4.4]
        s.seg((xs[0], k * xs[0] + b), (xs[-1], k * xs[-1] + b), RED if (k, b) == ls[-1] else BLUE, 1.8, "6 5" if (k, b) == ls[-1] else None)
    s.poly([(x / 20, f(x / 20)) for x in range(-90, 104)], YELLOW, 4, 0, close=False)
    return s.svg(), "Жёлтая ломаная — $\\max_i(k_ix+b_i)$. Красная прямая нигде не максимальна."


@fig
def duality_fig():
    s = S(760, 270, "Двойственность: прямые и точки", 170, 175, 42)
    ls = [(-1, 1, BLUE), (.25, .8, GREEN), (1, -.6, ORANGE)]
    s.seg((-3.4, 0), (3.4, 0), MUTED, 1.4).seg((0, -2), (0, 3.6), MUTED, 1.4)
    for k, b, c in ls:
        s.seg((-2.4, -2.4 * k + b), (3, 3 * k + b), c, 2.4)
    s.px(85, 26, "прямые y = kx + b", MUTED, 14).px(570, 26, "точки (k, b)", MUTED, 14)
    s.at(570, 175, 75)
    s.seg((-1.9, 0), (1.9, 0), MUTED, 1.4).seg((0, -1.2), (0, 1.7), MUTED, 1.4)
    s.poly([p[:2] for p in ls], YELLOW, 2.4, 0, close=False)
    for k, b, c in ls:
        s.dot((k, b), "", c, r=6)
    s.arrow((.2, .2), (.8, .8), RED, 2.2).text((.8, .8), "(x, 1)", RED, 15, 26, 0)
    return s.svg(), "$kx+b = (k,b)\\cdot(x,1)$, поэтому максимум по прямым — крайняя точка верхней оболочки в направлении $(x,1)$."


# ---------- 9. Окружности-2 ----------
@fig
def mec_fig():
    s = S(440, 290, "Минимальная накрывающая окружность держится на трёх точках", 220, 145, 105)
    t = [pol(O, 1.15, a) for a in (100, 215, 330)]
    s.circle(O, 1.15, GREEN).poly(t, YELLOW, 1.6, .08, "5 5")
    for p in ((.1, .2), (-.5, .4), (.6, -.1), (.3, .7), (-.3, -.5), (.2, -.6), (-.75, -.1)):
        s.dot(p, "", MUTED)
    for p in t:
        s.dot(p, "", RED, r=6)
    s.dot(O, "O", GREEN, 8, 16)
    return s.svg(), "Ответ определяют две или три точки на границе, остальные можно выбросить."


@fig
def circle_poly_fig():
    s = S(520, 330, "Пересечение круга с треугольником OAB", 165, 190, 48)
    a, b, r = (3.2, -.7), (-.5, 3.3), 2.6
    v = sub(b, a)
    A, B, C = dot(v, v), dot(a, v), dot(a, a) - r * r
    q = math.sqrt(B * B - A * C)
    u, w = add(a, mul(v, (-B - q) / A)), add(a, mul(v, (-B + q) / A))
    ang = lambda p: math.degrees(math.atan2(p[1], p[0]))
    s.circle(O, r, BLUE, 2.4, .06).arc(O, r, ang(a), ang(u), ORANGE, sector=True, op=.35).arc(O, r, ang(w), ang(b), ORANGE, sector=True, op=.35)
    s.poly([O, u, w], GREEN, 1.6, .3).poly([O, a, b], TEXT, 2, 0)
    s.dot(O, "O", dx=-8, dy=16).dot(a, "A", dx=8, dy=18).dot(b, "B", dx=-8).dot(u, "U", RED, 10, 4).dot(w, "W", RED, 8, -8)
    s.px(430, 60, "секторы", ORANGE).px(430, 84, "треугольник", GREEN)
    return s.svg(), "Для каждой стороны: сектор, треугольник, сектор. Если сторона не заходит в круг, остаётся один сектор $OAB$."


@fig
def union_fig():
    s = S(440, 280, "Открытые дуги на границе объединения кругов", 160, 150, 60)
    c = [((0, 0), 1.7), ((2.2, .5), 1.4), ((.9, -1), 1.1)]
    for i, (o, r) in enumerate(c):
        s.circle(o, r, MUTED, 1.4, .12)
        run = None
        for k in range(0, 721):
            p = pol(o, r, k)
            free = all(j == i or math.dist(p, q) >= R for j, (q, R) in enumerate(c))
            if free and run is None and k > 0:
                run = k
            if not free and run is not None:
                if run < 361 and run > 1:
                    s.arc(o, r, run, k - 1, (BLUE, GREEN, ORANGE)[i], 5)
                run = None
        s.dot(o, "", MUTED, r=3)
    return s.svg(), "Площадь объединения — сумма $\\frac12\\oint(x\\,dy-y\\,dx)$ по открытым дугам."


@fig
def inversion_fig():
    s = S(520, 270, "Инверсия переводит прямую в окружность через центр", 170, 135, 80)
    x = 1.45
    s.circle(O, 1, BLUE).seg((x, -1.5), (x, 1.5), GREEN, 2.6).circle((.5 / x, 0), .5 / x, YELLOW, 2.6, .12)
    for y in (.95, -.6):
        p = (x, y)
        q = mul(p, 1 / dot(p, p))
        s.seg(O, p, MUTED, 1.6, "5 5").dot(p, "P" if y > 0 else "Q", GREEN).dot(q, "P′" if y > 0 else "Q′", YELLOW, -4, -11 if y > 0 else 20)
    s.dot(O, "O", dx=-9, dy=5)
    return s.svg(), "$|OP|\\cdot|OP'| = r^2$. Прямая $PQ$ не проходит через $O$, её образ — окружность через $O$."


# ---------- 10. Триангуляции ----------
@fig
def ears_fig():
    s = S(760, 270, "Отрезание уха и получившаяся триангуляция", 60, 225, 45)
    p = POLY
    s.poly(p, BLUE).poly([p[1], p[2], p[3]], YELLOW, 2, .3, "6 5")
    s.text((4.75, 1.8), "ухо", YELLOW, 16).dot(p[4], "вогнутая", RED, -8, 24, 5, 14)
    s.at(440, 225)
    q, col = list(p), [YELLOW, GREEN, ORANGE, VIOLET]
    k = 0
    while len(q) >= 3:
        for i in range(len(q)):
            a, b, c = q[i - 1], q[i], q[(i + 1) % len(q)]
            if orient(a, b, c) > 0 and not any(v not in (a, b, c) and min(orient(a, b, v), orient(b, c, v), orient(c, a, v)) >= 0 for v in q):
                s.poly([a, b, c], col[k % 4], 1.6, .25)
                q.pop(i)
                k += 1
                break
    s.poly(p, BLUE, 2.6, 0)
    return s.svg(), "Ухо — выпуклая вершина, в треугольнике которой нет других вершин. После $n-2$ отрезаний остаются треугольники."


@fig
def flip_fig():
    s = S(760, 300, "Флип ребра по критерию пустой окружности", 170, 150, 55)
    a, b, c, d = (-1.9, 0), (.1, -1.15), (2, .1), (.2, 1.2)
    for ox, e, col, t in ((180, (a, c), RED, "внутри окружности есть вершина"), (570, (b, d), GREEN, "окружности пусты")):
        s.at(ox, 190)
        s.poly([a, b, c, d], BLUE).seg(*e, col, 3.4)
        tr = ((a, b, c), (a, c, d)) if col == RED else ((a, b, d), (b, c, d))
        for q in (tr[:1] if col == RED else tr):
            o = circum(*q)
            s.circle(o, math.dist(o, q[0]), col, 1.6, .05, "6 5")
        for p in (a, b, c, d):
            s.dot(p, "", RED if col == RED and p == d else TEXT, r=5)
        s.px(ox, 286, t, col, 14)
    return s.svg(), "Четвёртая вершина попала в описанную окружность, значит диагональ надо перекинуть."


DEL = [(0, 1), (1.4, 3.6), (2.2, 1.9), (3.4, .1), (4, 3), (5.3, 4.5), (5.8, 1.7), (7.4, .4), (7.8, 3.3), (1.1, -.6)]


def _tri():
    n, r = len(DEL), []
    for i in range(n):
        for j in range(i + 1, n):
            for k in range(j + 1, n):
                a, b, c = DEL[i], DEL[j], DEL[k]
                if orient(a, b, c) < 0:
                    b, c = c, b
                o = circum(a, b, c)
                if all(math.dist(o, p) > math.dist(o, a) - 1e-9 for p in DEL):
                    r.append((i, j, k))
    return r


@fig
def voronoi_fig():
    s = S(760, 330, "Триангуляция Делоне и диаграмма Вороного", 170, 270, 50)
    T = _tri()
    edge = {}
    for t in T:
        for e in ((t[0], t[1]), (t[1], t[2]), (t[0], t[2])):
            edge.setdefault(e, []).append(t)
    for (i, j), ts in edge.items():
        s.seg(DEL[i], DEL[j], BLUE, 1.8)
        c = [circum(*(DEL[k] for k in t)) for t in ts]
        if len(c) == 1:
            k = next(k for k in ts[0] if k not in (i, j))
            v = unit(rot90(sub(DEL[j], DEL[i])))
            if dot(v, sub(DEL[k], DEL[i])) > 0:
                v = mul(v, -1)
            c.append(add(c[0], mul(v, 9)))
        s.seg(c[0], c[1], ORANGE, 2.6)
    for p in DEL:
        s.dot(p, "", YELLOW, r=5)
    return s.svg(), "Синим — Делоне, оранжевым — Вороной. Вершины Вороного — центры описанных окружностей треугольников Делоне."


@fig
def faces_fig():
    s = S(520, 270, "Переход к следующему полуребру грани", 210, 150, 90)
    s.arc(O, .45, 20, 160, YELLOW, 2.4)
    for a, c, t in ((160, BLUE, "h"), (20, GREEN, "next(h)"), (250, MUTED, ""), (300, MUTED, "")):
        p = pol(O, 1.35, a)
        if t == "h":
            s.arrow(p, mul(O, 1), c, 3)
        elif t:
            s.arrow(O, p, c, 3)
        else:
            s.seg(O, p, c, 2)
        if t:
            s.text(p, t, c, 17, 34 if a < 90 else -14, 2)
    s.dot(O, "v", TEXT, -2, 24, 5).text((0, .75), "грань слева", YELLOW, 15)
    return s.svg(), "Пришли в $v$ по полуребру $h$. Следующее на той же грани — соседнее по часовой стрелке с обратным к $h$."


# ---------- 11. 3D ----------
def iso(p):
    x, y, z = p
    return (x * .87 - y * .6, z * .95 - x * .28 - y * .38)


@fig
def vol_fig():
    s = S(520, 305, "Смешанное произведение как объём", 200, 180, 55)
    a, b, c = (3, 0, .2), (.4, 3, 0), (.7, .6, 2.4)
    Z = (0, 0, 0)
    ad = lambda *v: tuple(map(sum, zip(*v)))
    E = [(Z, a), (Z, b), (a, ad(a, b)), (b, ad(a, b))]
    for u, v in E:
        s.seg(iso(u), iso(v), MUTED, 1.4, "5 5").seg(iso(ad(u, c)), iso(ad(v, c)), MUTED, 1.4, "5 5")
    for v in (Z, a, b, ad(a, b)):
        s.seg(iso(v), iso(ad(v, c)), MUTED, 1.4, "5 5")
    s.poly([iso(Z), iso(a), iso(b)], YELLOW, 1, .2).poly([iso(a), iso(b), iso(c)], GREEN, 1.4, .12)
    s.arrow(O, iso(a)).arrow(O, iso(b), GREEN).arrow(O, iso(c), ORANGE)
    s.text(iso(a), "b − a", BLUE, 16, 24, 8).text(iso(b), "c − a", GREEN, 16, -22, 14).text(iso(c), "d − a", ORANGE, 16, 4, -12)
    return s.svg(), "Объём параллелепипеда $[\\vec u\\times\\vec v]\\cdot\\vec w$ в шесть раз больше объёма тетраэдра."


@fig
def horizon_fig():
    s = S(520, 290, "Горизонт: граница видимых граней", 190, 175, 62)
    v = {"A": (0, 1.9), "B": (-1.7, .3), "C": (-.4, -1.2), "D": (1.5, -.6), "E": (1.4, .9), "M": (.35, .35)}
    q = (3.9, 1.3)
    faces = [("A", "B", "M"), ("B", "C", "M"), ("C", "D", "M"), ("D", "E", "M"), ("E", "A", "M")]
    seen = {("D", "E", "M"), ("E", "A", "M")}
    for f in faces:
        s.poly([v[k] for k in f], YELLOW if f in seen else BLUE, 1.6, .28 if f in seen else .12)
    for a, b in (("D", "M"), ("M", "A"), ("A", "E"), ("E", "D")):
        s.seg(v[a], v[b], RED, 4)
    for k in ("A", "M", "D", "E"):
        s.seg(q, v[k], GREEN, 1.6, "6 5")
    s.dot(q, "P", GREEN, 10, 4, 6)
    s.px(410, 250, "горизонт", RED).px(410, 40, "видимые грани", YELLOW)
    return s.svg(), "Видимые грани удаляются, каждое ребро горизонта соединяется с новой точкой $P$. Здесь показана ближняя сторона многогранника."


@fig
def sphere_fig():
    s = S(440, 280, "Кратчайший путь по сфере — дуга большого круга", 220, 140, 110)
    s.circle(O, 1.1, BLUE, 2.4, .08)
    x, y = s.m(O)
    s.raw(f'<ellipse cx="{x}" cy="{y}" rx="{1.1*110:.0f}" ry="34" fill="none" stroke="{MUTED}" stroke-width="1.4" stroke-dasharray="5 5"/>')
    a, b = (-.75, .3), (.7, .45)
    (x1, y1), (x2, y2) = s.m(a), s.m(b)
    s.raw(f'<path d="M{x1:.1f},{y1:.1f} Q{x:.1f},{y-128:.1f} {x2:.1f},{y2:.1f}" fill="none" stroke="{YELLOW}" stroke-width="3.4"/>')
    s.seg(O, a, GREEN, 2).seg(O, b, GREEN, 2).seg(a, b, RED, 2, "6 5").arc(O, .25, 33, 158, GREEN, 2)
    s.dot(a, "A", TEXT, -8, -6).dot(b, "B").dot(O, "O", TEXT, 0, 20).text((0, .07), "φ", GREEN, 15).text((.05, .82), "rφ", YELLOW, 17, 0, -4)
    return s.svg(), "Путь по поверхности равен $r\\varphi$, хорда (красная) короче: $2r\\sin\\frac{\\varphi}{2}$."


# ---------- 12. Численные методы ----------
@fig
def ternary_fig():
    s = S(520, 260, "Шаг тернарного поиска", 40, 225, 50)
    f = lambda x: .22 * (x - 5.6) ** 2 + .5
    s.seg((0, 0), (9, 0), MUTED, 1.6)
    s.poly([(x / 10, f(x / 10)) for x in range(18, 91)], BLUE, 3, 0, close=False)
    for x, t, c in ((1.8, "l", TEXT), (4.2, "a", ORANGE), (6.6, "b", GREEN), (9, "r", TEXT)):
        s.seg((x, 0), (x, f(x)), c, 1.6, "5 5").dot((x, f(x)), "", c).text((x, 0), t, c, 17, 0, 20)
    s.poly([(1.8, 0), (4.2, 0), (4.2, 4.2), (1.8, 4.2)], RED, 0, .14).text((3, .5), "отбрасываем", RED, 13)
    return s.svg(), "$f(a) &gt; f(b)$, значит минимум не может лежать левее $a$."


@fig
def eps_fig():
    s = S(760, 200, "Ошибка округления около почти параллельных прямых", 40, 150, 60)
    s.line((0, .3), (6, .75), BLUE, 2.6, 0, 1).line((0, .75), (6, .55), GREEN, 2.6, 0, 1)
    x = meet((0, .3), (6, .75), (0, .75), (6, .55))
    s.poly([(x[0] - .8, x[1] - .1), (x[0], x[1] - .18), (x[0] + .8, x[1] + .05), (x[0], x[1] + .18)], RED, 1.2, .3)
    s.text((3, 0), "малый угол: большая область ошибки", RED, 14, 0, 22)
    s.at(480, 150)
    s.line((0, .2), (3.6, 1.8), BLUE, 2.6, 0, 1).line((.4, 1.9), (3.2, 0), GREEN, 2.6, 0, 1)
    x = meet((0, .2), (3.6, 1.8), (.4, 1.9), (3.2, 0))
    s.circle(x, .1, RED, 1.4, .4).text((1.9, 0), "нормальный угол", GREEN, 14, 0, 22)
    return s.svg(), "Одна и та же погрешность прямых даёт разную погрешность точки: в формуле делим на синус угла."


# ---------- 0. Тригонометрия ----------
@fig
def right_triangle():
    s = S(440, 240, "Прямоугольный треугольник: синус и косинус острого угла", 60, 190, 50)
    a, b, c = (0, 0), (6, 0), (6, 3)
    s.poly([a, b, c], BLUE).right(b, a, c).arc(a, 1.2, 0, math.degrees(math.atan2(3, 6)), YELLOW)
    s.text((1.55, .28), "φ", YELLOW, 18, 0, 4).text((3, 0), "прилежащий: c·cos φ", GREEN, 15, 0, 22).text((3, 1.5), "c", TEXT, 18, -8, -8)
    s.text((6, 1.5), "c·sin φ", RED, 15, 32, 5)
    return s.svg(), "Гипотенуза $c$ и угол $\\varphi$ сразу дают оба катета. Это самое частое применение синуса и косинуса."


@steps
def unit_circle():
    s = S(760, 330, "Единичная окружность и график синуса", 150, 165, 115)
    fr, x0, kx = [], 2.0, 3.0 / 360
    for d in range(0, 361, 15):
        p = pol(O, 1, d)
        s.circle(O, 1, MUTED, 2, 0).seg((-1.2, 0), (1.2, 0), MUTED, 1.4).seg((0, -1.25), (0, 1.25), MUTED, 1.4)
        s.seg((x0, 0), (x0 + 3.1, 0), MUTED, 1.4).seg((x0, -1.2), (x0, 1.2), MUTED, 1.4)
        for t in (90, 180, 270, 360):
            s.text((x0 + t * kx, 0), f"{t}°", MUTED, 12, 0, 17)
        if d:
            s.arc(O, .28, 0, min(d, 359.9), YELLOW, 2.4)
            s.poly([(x0 + t * kx, math.sin(math.radians(t))) for t in range(0, d + 1, 3)], RED, 3, 0, close=False)
        s.seg(O, p, TEXT, 2.4).seg(O, (p[0], 0), GREEN, 5).seg((p[0], 0), p, RED, 4)
        q = (x0 + d * kx, p[1])
        s.seg(p, q, MUTED, 1.2, "4 5").seg((q[0], 0), q, RED, 4).dot(p, "", YELLOW, r=6).dot(q, "", YELLOW, r=5)
        fr.append((s.frame(), f"φ = {d}°: cos φ = {p[0]+0:.3f} (зелёный), sin φ = {p[1]+0:.3f} (красный).".replace("-0.000", "0.000").replace("-", "−")))
    return s, fr


@fig
def addition_fig():
    s = S(440, 280, "Поворот точки на угол бета", 70, 235, 190)
    a, b = 28, 40
    p, q = pol(O, 1, a), pol(O, 1, a + b)
    s.arc(O, 1, 0, 90, MUTED, 1.6).seg(O, (1.15, 0), MUTED, 1.4).seg(O, (0, 1.1), MUTED, 1.4)
    s.arrow(O, p, BLUE).arrow(O, q, YELLOW).arc(O, .3, 0, a, BLUE).arc(O, .36, a, a + b, ORANGE)
    s.text(pol(O, .4, a / 2), "α", BLUE, 17, 0, 5).text(pol(O, .46, a + b / 2), "β", ORANGE, 17, 0, 5)
    s.dot(p, "(cos α, sin α)", BLUE, 8, -4, 4, 14).dot(q, "(cos(α+β), sin(α+β))", YELLOW, 8, -8, 4, 14)
    return s.svg(), "Жёлтая точка получена из синей поворотом на $\\beta$. Координаты после поворота дают формулы сложения."


@fig
def triangle_laws():
    s = S(440, 280, "Обозначения в треугольнике и описанная окружность", 215, 145, 112)
    A, B, C = pol(O, 1, 205), pol(O, 1, 335), pol(O, 1, 75)
    s.circle(O, 1, MUTED, 1.6, 0).poly([A, B, C], BLUE).seg(O, B, ORANGE, 2, "5 5").dot(O, "O", ORANGE, -4, -9, 3.5, 14)
    s.text(mul(add(O, B), .5), "R", ORANGE, 16, 2, -7)
    for p, q, r, t in ((B, C, A, "a"), (C, A, B, "b"), (A, B, C, "c")):
        m = mul(add(p, q), .5)
        s.text(add(m, mul(unit(sub(m, r)), .1)), t, GREEN, 18, 0, 5)
    for p, t in ((A, "A"), (B, "B"), (C, "C")):
        s.dot(p, "").text(mul(p, 1.12), t, TEXT, 17, 0, 5)
    return s.svg(), "Сторона $a$ лежит против угла $A$, $b$ против $B$, $c$ против $C$. $R$ — радиус описанной окружности."


@fig
def ssa_fig():
    s = S(520, 250, "Два треугольника по двум сторонам и углу не между ними", 50, 200, 50)
    A, b, al, a = O, 5, 35, 3.3
    C = pol(A, b, al)
    m, d = b * math.cos(math.radians(al)), math.sqrt(a * a - C[1] ** 2)
    s.seg(A, (8.6, 0), MUTED, 2).seg(A, C, BLUE, 3).seg(C, (m, 0), MUTED, 1.6, "5 5")
    for x, t in ((m - d, "B_1"), (m + d, "B_2")):
        s.seg(C, (x, 0), GREEN, 3).dot((x, 0), t, GREEN, 0, 22)
    s.arc(A, .9, 0, al, YELLOW).text((1.25, .35), "A", YELLOW, 16, 0, 5).dot(A, "").dot(C, "C", dy=-10, dx=0)
    s.text(mul(C, .5), "b", BLUE, 17, -8, -8).text((m + d / 2, C[1] / 2), "a", GREEN, 17, 12, -4).text((m - d / 2, C[1] / 2), "a", GREEN, 17, -12, -4).text((m, C[1] / 2), "h", MUTED, 15, 9, 14)
    return s.svg(), "Окружность радиуса $a$ с центром $C$ пересекает луч дважды, если $h\\lt a\\lt b$."


@fig
def arc_diff():
    s = S(520, 270, "Кратчайший поворот между углами", 130, 130, 85)
    for ox, a, b, t in ((130, 350, 370, "350° → 10°: +20°"), (385, 40, 280, "40° → 280°: −120°")):
        s.at(ox, 120)
        s.circle(O, 1, MUTED, 1.6, 0).arrow(O, pol(O, 1, a), BLUE).arrow(O, pol(O, 1, b), GREEN)
        s.arc(O, .6, *((a, b) if b - a < 180 else (b, a + 360)), YELLOW, 4)
        s.text(pol(O, 1.17, a), "a", BLUE, 17, 0, 5).text(pol(O, 1.17, b), "b", GREEN, 17, 0, 5)
        s.px(ox, 256, t, YELLOW, 15)
    return s.svg(), "Простая разность $b-a$ дала бы $-340^\\circ$ и $240^\\circ$. Нужен остаток, ближайший к нулю."


@fig
def ring_fig():
    s = S(440, 300, "Кольцо касающихся окружностей", 220, 150, 62)
    n = 8
    k = math.sin(math.pi / n)
    r = k / (1 - k)
    s.circle(O, 1, BLUE)
    for i in range(n):
        s.circle(pol(O, 1 + r, 360 * i / n + 22.5), r, GREEN, 2)
    p, q = pol(O, 1 + r, 22.5), pol(O, 1 + r, -22.5)
    s.poly([O, p, q], YELLOW, 2, .2).seg(O, (p[0], 0), MUTED, 1.6, "5 5").dot(O, "O", dx=-9, dy=5)
    s.text((p[0], p[1] / 2), "r", RED, 17, 10, 5).text(mul(p, .4), "R + r", YELLOW, 15, -16, -14)
    return s.svg(), "Половина угла между соседними центрами равна $\\pi/n$, против неё лежит катет $r$."
