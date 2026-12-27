#!/usr/bin/env python3
"""Собирает сайт: content/*.html + code/*.hpp + tools/figures.py -> notes/*.html и index.html.

    python3 tools/build.py

В content/ можно писать:
    §name§               рисунок из tools/figures.py (пошаговый, если он помечен @steps)
    {{code:файл#метка}}  кусок code/файл.hpp между //@метка и //@end — ровно тот код, что проходит тесты
    [[файл#раздел|текст]] ссылка на раздел другого конспекта
"""
import html
import json
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / "tools"))
from figures import F, STEPS  # noqa: E402

SITE = "Геометрия в олимпиадном программировании"
REPO = "https://github.com/vmaiorov-collab/geometry-conspectus"
HEAD = (ROOT / "template/head.html").read_text()
TAIL = (ROOT / "template/tail.html").read_text()
LEVELS = {"1": ("База", "--ic-green"), "2": ("Середина", "--ic-blue"), "3": ("Продвинутое", "--ic-purple")}

SOLID = "".join(f'html[data-theme] svg .solid[fill="{c}"]{{fill:var(--f-{n})}}' for c, n in (
    ("#58c4dd", "blue"), ("#83c167", "green"), ("#ffff00", "yellow"), ("#fc6255", "red"),
    ("#ff8c1a", "orange"), ("#c78bff", "purple"), ("#9aa4b2", "muted"), ("#dfe7f1", "text")))

EXTRA = """<style id="geometry">
html[data-theme] .wrap th{text-transform:none;letter-spacing:0}
.wrap table{border-collapse:collapse;width:100%;margin:1em 0;font-size:.92rem;display:block;overflow-x:auto}
.wrap th,.wrap td{border:1px solid var(--line);padding:6px 10px;text-align:left}
.wrap figure.viz{margin:1.4em 0}
.wrap figure.viz>svg{display:block;width:100%;height:auto}
html[data-theme] .wrap figure.viz .katex svg{display:block;position:absolute;width:100%;height:inherit;min-width:0;max-width:none;margin:0;padding:0;background:none;border:0;border-radius:0;box-shadow:none}
html[data-theme] .wrap figure.viz>svg.fit{min-width:0;max-width:520px;margin:0 auto}
.wrap .katex-display{overflow-x:auto;overflow-y:hidden;padding:4px 0}
.st{display:none}.st.on{display:inline}
.stepper .ctl{display:flex;align-items:center;gap:10px;margin:10px 0 4px}
.stepper .ctl input{flex:1;min-width:0;accent-color:var(--accent)}
.stepper .ctl button{font:600 1rem/1 var(--sans,sans-serif);padding:9px 14px;border:1px solid var(--line);border-radius:6px;background:none;color:var(--ink);cursor:pointer}
.stepper .ctl button:hover{background:var(--tag)}
.stepper .ctl span{font-size:.85rem;color:var(--muted);min-width:52px;text-align:right}
.stepper figcaption{min-height:3.2em}
@media print{.stepper .ctl{display:none}}
</style>
"""

SCRIPT = """<script id="stepper">
(function(){
  [].forEach.call(document.querySelectorAll(".stepper"), function(f){
    var st = f.querySelectorAll(".st"), r = f.querySelector("input"), n = f.querySelector(".ctl span"),
        cap = f.querySelector("figcaption"), msg = JSON.parse(f.getAttribute("data-msg"));
    function show(){ var k = +r.value; [].forEach.call(st, function(g, i){ g.classList.toggle("on", i === k); });
      n.textContent = (k + 1) + " / " + st.length; cap.textContent = msg[k]; }
    var b = f.querySelectorAll("button");
    b[0].onclick = function(){ r.value = Math.max(0, +r.value - 1); show(); };
    b[1].onclick = function(){ r.value = Math.min(st.length - 1, +r.value + 1); show(); };
    r.oninput = show; r.value = 0; show();
  });
})();
</script>
"""

TOK = re.compile(r'(?P<c>//[^\n]*)|(?P<p>^#[^\n]*)|(?P<s>"(?:\\.|[^"\\])*")|(?P<n>\b\d[\w.]*(?:[eE]-\d+L?)?)|(?P<w>[A-Za-z_]\w*)', re.M)
KW = set("return if else for while do break continue struct class template typename using namespace const constexpr static operator auto true false explicit new delete switch case default this".split())
TY = set("int ll ld i128 long short char bool void double float unsigned size_t vector map set pair array deque optional function string mt19937 mt19937_64 pt pd p3 d3 Point Point3 Line Plane Seg Rect Circle HalfPlane Delaunay OnlineHull Envelope".split())


def highlight(src):
    out, i = [], 0
    for m in TOK.finditer(src):
        out.append(html.escape(src[i:m.start()], quote=False))
        k, t = m.lastgroup, m.group()
        if k == "w":
            k = "k" if t in KW else "t" if t in TY else "f" if src[m.end():m.end() + 1] == "(" else ""
        e = html.escape(t, quote=False)
        out.append(f'<span class="{k}">{e}</span>' if k else e)
        i = m.end()
    return "".join(out) + html.escape(src[i:], quote=False)


def code_block(src):
    return ('<div class="code"><div class="code-head"><span>C++</span><button class="copy" type="button">копировать</button></div>'
            f'<pre class="hl"><code>{highlight(src.strip(chr(10)))}</code></pre></div>')


USED = set()


def snippet(m):
    USED.add((m[1], m[2]))
    s = (ROOT / f"code/{m[1]}.hpp").read_text()
    r = re.search(rf"^//@{m[2]}\n(.*?)^//@end", s, re.S | re.M)
    if not r:
        sys.exit(f"нет куска {m[1]}#{m[2]}")
    return code_block(r[1])


def figure(m):
    n = m[1]
    USED.add(n)
    if n in STEPS:
        s, fr = STEPS[n]()
        msg = [html.unescape(t) for _, t in fr]
        return (f'<figure class="viz stepper" data-msg="{html.escape(json.dumps(msg, ensure_ascii=False), quote=True)}">'
                f'{s.svg([g for g, _ in fr])}<div class="ctl"><button type="button" aria-label="Шаг назад">←</button>'
                f'<input type="range" min="0" max="{len(fr) - 1}" value="{len(fr) - 1}" aria-label="Шаг"><button type="button" aria-label="Шаг вперёд">→</button>'
                f'<span></span></div><figcaption>{fr[-1][1]}</figcaption></figure>')
    svg, cap = F[n]()
    return f'<figure class="viz">{svg}<figcaption>{cap}</figcaption></figure>'


PROBLEMS = json.loads((ROOT / "tools/problems.json").read_text())


def problems(m):
    """{{problems}} строки вида «cf 166B: идея» {{/problems}} -> таблица; названия берутся из problems.json."""
    rows = []
    for l in m[1].strip().split("\n"):
        key, hint = l.split(": ", 1)
        site, n = key.split()
        name = PROBLEMS[site][n]
        if site == "cf":
            c, i = re.match(r"(\d+)(\w+)", n).groups()
            url, src = f"https://codeforces.com/problemset/problem/{c}/{i}", f"CF {n}, {name[1]}"
        elif site == "cses":
            url, src = f"https://cses.fi/problemset/task/{n}", "CSES"
        else:
            url, src = f"https://judge.yosupo.jp/problem/{n}", "Library Checker"
        rows.append(f'<tr><td><a href="{url}" target="_blank" rel="noopener">{html.escape(name[0])}</a></td><td>{src}</td><td>{hint}</td></tr>')
    return "<table><tr><th>Задача</th><th>Где, рейтинг</th><th>Идея</th></tr>" + "".join(rows) + "</table>"


def read(path):
    s = path.read_text()
    m = re.match(r"<!--(.*?)-->\s*", s, re.S)
    meta = dict(l.split(": ", 1) for l in m.group(1).strip().split("\n"))
    meta["body"], meta["file"] = s[m.end():], path.name
    return meta


def num(L):
    """Номер темы — из имени файла: 00 — тригонометрия, дальше 1, 2, …"""
    return int(L["file"][:2])


def plain(s):
    return html.unescape(re.sub(r"<[^>]+>|\$", "", s)).strip()


def expand(body, ids):
    def link(m):
        f, a = m[1], m[2]
        target = next((k for k in ids if k.startswith(f)), None)
        if not target or (a and a not in ids[target]):
            sys.exit(f"битая ссылка [[{m[0]}]]")
        return f'<a href="{target}{"#" + a if a else ""}">{m[3]}</a>'

    body = re.sub(r"\{\{code:(\w+)#(\w+)\}\}", snippet, body)
    body = re.sub(r"\{\{problems\}\}(.*?)\{\{/problems\}\}", problems, body, flags=re.S)
    body = re.sub(r"\[\[(\d\d)(?:#([\w-]+))?\|(.*?)\]\]", link, body)
    return re.sub(r"§(\w+)§", figure, body)


def lesson(i, L, lessons, ids):
    body = expand(L["body"], ids)
    toc = "".join(f'<li><a href="#{a}">{re.sub(r"^[0-9]+[.] ", "", t)}</a></li>'
                  for a, t in re.findall(r'<h2 id="([^"]+)">(.*?)</h2>', body))
    chips = "".join(f'<span class="chip">{c.strip()}</span>' for c in [LEVELS[L["level"]][0], *L["chips"].split(";")])
    pager = ""
    if i > 0:
        p = lessons[i - 1]
        pager += f'<a class="prev" href="{p["file"]}"><small>← тема {num(p)}</small><b>{p["title"]}</b></a>'
    if i + 1 < len(lessons):
        n = lessons[i + 1]
        pager += f'<a class="next" href="{n["file"]}"><small>тема {num(n)} →</small><b>{n["title"]}</b></a>'
    title = f'{num(L)}. {L["title"]}'
    return f"""<!DOCTYPE html>
<html lang="ru">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width, initial-scale=1.0">
<link rel="icon" type="image/png" href="../favicon.png">
<title>{title} — {SITE}</title>
<meta name="description" content="{html.escape(plain(L["sub"]), quote=True)}">
{HEAD}
{EXTRA}<style>{SOLID}</style>
</head>
<body>
<div class="wrap">
<div class="top"><a class="sitelink" href="../index.html">← Все темы</a><a class="back dl" href="{L["file"]}" download="{L["file"]}" title="Один HTML-файл, откроется без интернета">⬇ Скачать конспект</a><button type="button" id="theme-toggle" class="theme-toggle" aria-label="Переключить тему">тёмная тема</button></div>

<header class="hero">
  <h1>{title}</h1>
  <div class="sub">{L["sub"]}</div>
  <div class="meta">{chips}</div>
</header>

<nav class="toc">
  <h2>Содержание</h2>
  <ol>{toc}</ol>
</nav>
{body}

<footer>
  Весь код с пометкой C++ и кнопкой «копировать» взят из папки <a href="{REPO}/tree/main/code">code/</a>; функции библиотеки сверены с простыми решениями в <a href="{REPO}/blob/main/tests/stress.cpp">стресс-тестах</a>.
</footer>
<nav class="pager" aria-label="Соседние темы">{pager}</nav>
</div>
<button class="toplink" id="topBtn">↑ наверх</button>
{TAIL}
{SCRIPT}</body>
</html>
"""


def index(lessons):
    groups = []
    for lv, (name, color) in LEVELS.items():
        cards = []
        for L in lessons:
            if L["level"] != lv:
                continue
            items = "".join(f"<li>{c.strip()}</li>" for c in L["cards"].split("|"))
            cards.append(f'<a class="pcard" href="notes/{L["file"]}"><div class="ph"><span class="badge" style="background:var({color})">{num(L)}</span>'
                         f'<h3>{L["title"]}</h3></div><ul class="tl">{items}</ul><div class="pf"><span>рисунков: {L["body"].count("§") // 2}</span><em>→</em></div></a>')
        groups.append(f'<h2 class="big">{name}</h2>\n<nav class="pgrid">{"".join(cards)}</nav>')
    desc = "Конспекты по вычислительной геометрии для олимпиадного программирования: от тригонометрии и векторов до триангуляции Делоне и 3D. Формулы, доказательства, рисунки, проверенный код на C++."
    return f"""<!DOCTYPE html>
<html lang="ru">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width, initial-scale=1.0">
<title>{SITE}: конспекты</title>
<meta name="description" content="{desc}">
<meta property="og:title" content="{SITE}">
<meta property="og:description" content="{desc}">
<link rel="icon" type="image/png" href="favicon.png">
<script>(function(){{try{{var t=localStorage.getItem("conspectusTheme");document.documentElement.setAttribute("data-theme",t||(matchMedia("(prefers-color-scheme: dark)").matches?"dark":"light"))}}catch(e){{document.documentElement.setAttribute("data-theme","light")}}}})();</script>
<link rel="preconnect" href="https://fonts.googleapis.com">
<link rel="preconnect" href="https://fonts.gstatic.com" crossorigin>
<link href="https://fonts.googleapis.com/css2?family=Onest:wght@400..800&display=swap" rel="stylesheet">
<link rel="stylesheet" href="assets/site.css">
</head>
<body>
<div class="page">
<header class="nav"><div style="display:flex;align-items:center;gap:4px"><a class="brand" href="index.html">геометрия<i>.</i></a><nav class="links"><a href="https://vmaiorov-collab.github.io/conspectus/">Конспекты лекций</a></nav></div><div class="navr"><button type="button" id="theme-toggle" class="theme-toggle" aria-label="Переключить тему">тёмная тема</button></div></header>

<section class="hero2">
  <div class="hl"><div class="hmain">
    <span class="chip">Олимпиадное программирование</span>
    <h1>Геометрия <span class="hi">с нуля</span></h1>
    <p>{len(lessons)} конспектов: от синуса и косинуса до триангуляции Делоне. С доказательствами, рисунками и кодом на C++, который прошёл стресс-тесты.</p>
  </div></div>
</section>

<div id="pick">
{"".join(groups)}
</div>
<footer class="foot"><a href="{REPO}">исходники на GitHub</a><a href="{REPO}/tree/main/code">библиотека на C++</a></footer>
</div>
<script>
(function(){{var root=document.documentElement,btn=document.getElementById("theme-toggle");
function label(){{btn.textContent=root.getAttribute("data-theme")==="dark"?"светлая тема":"тёмная тема"}}label();
btn.addEventListener("click",function(){{var next=root.getAttribute("data-theme")==="dark"?"light":"dark";root.setAttribute("data-theme",next);label();try{{localStorage.setItem("conspectusTheme",next)}}catch(e){{}}}});}})();
</script>
</body>
</html>
"""


def main():
    lessons = [read(p) for p in sorted((ROOT / "content").glob("*.html"))]
    ids = {L["file"]: set(re.findall(r'\bid="([^"]+)"', L["body"])) for L in lessons}
    (ROOT / "notes").mkdir(exist_ok=True)
    for i, L in enumerate(lessons):
        out = lesson(i, L, lessons, ids)
        (ROOT / "notes" / L["file"]).write_text(out)
        print(f'{L["file"]}: {len(out) // 1024} КБ')
    (ROOT / "index.html").write_text(index(lessons))
    code = {(p.stem, r) for p in (ROOT / "code").glob("*.hpp") for r in re.findall(r"^//@(?!end)(\w+)", p.read_text(), re.M)}
    print("не использованы:", sorted((set(F) | set(STEPS)) - USED), sorted(code - USED))


if __name__ == "__main__":
    main()
