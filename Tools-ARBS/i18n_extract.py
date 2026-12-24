#!/usr/bin/env python3
"""ARBS Studio - nxjerr tekstet shqip te nderfaqes (celesat e perkthimit).

Burimet: Src/UI/arbs_palette.html (HTML + vargjet JS), Data/menu.json (emrat, prompt-et),
mesazhet Fail("...") ne Src/AC/*.cpp. Shkruan i18n_static_keys.json ne dosjen aktuale; krahasojeni me
Data/i18n_keys.json (lista e kuruar) per tekste te reja qe paleta nuk i shfaq ne kalimin automatik.
Perdorimi: python3 Tools-ARBS/i18n_extract.py [--print]
"""
import html
import json
import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
ALB = re.compile(r"[ëçËÇ]")


def norm(t):
    return re.sub(r"\s+", " ", t).strip()


def segments(text):
    """Teksti i dukshem i nje fragmenti HTML: ndarja sipas etiketave dhe entiteteve."""
    out = []
    for seg in re.split(r"<[^>]*>|<[^>]*$|^[^<]*>", text):
        seg = norm(html.unescape(seg))
        if seg:
            out.append(seg)
    # atributet placeholder/title
    for m in re.finditer(r'(?:placeholder|title)="([^"]+)"', text):
        out.append(norm(html.unescape(m.group(1))))
    return out


def is_text(s):
    if not re.search(r"[A-Za-zëçËÇ]", s):
        return False
    if ALB.search(s):
        return True
    if re.fullmatch(r"[#.\[\]=a-z0-9_:/\-*>+~^$()'\"]+", s):
        return False   # id, klasa, selektore, komanda
    if re.fullmatch(r"[a-z][A-Za-z0-9]*", s):
        return False   # identifikues JS
    if re.search(r"[{};]|=>|\bfunction\b|\.\w+\(", s):
        return False
    if " " in s or re.match(r"[A-ZÇË]", s):
        return True
    return False


def js_literals(src):
    out = []
    for m in re.finditer(r"'((?:[^'\\\n]|\\.)*)'|\"((?:[^\"\\\n]|\\.)*)\"", src):
        lit = m.group(1) if m.group(1) is not None else m.group(2)
        lit = lit.replace("\\'", "'").replace('\\"', '"').replace("\\n", " ")
        out.append(lit)
    return out


def palette_keys():
    s = open(os.path.join(ROOT, "Src", "UI", "arbs_palette.html"), encoding="utf-8").read()
    keys = []
    body = s[s.index("<body"):s.index("<script")]
    keys += segments(body)
    script = s[s.index("<script"):]
    for lit in js_literals(script):
        keys += segments(lit)
    return keys


def menu_keys():
    with open(os.path.join(ROOT, "Data", "menu.json"), encoding="utf-8") as f:
        m = json.loads(re.sub(r"^\s*//.*$", "", f.read(), flags=re.M))
    keys = ["Paleta ARBS Studio", "Hap ose mbyll paletën ARBS Studio"]
    for g in m["groups"]:
        keys.append(g["name"])
        for k in ("title", "description"):
            if g.get(k):
                keys.append(g[k])
        for it in g["items"]:
            if it["name"] != "-":
                keys.append(it["name"])
                if it.get("prompt"):
                    keys.append(it["prompt"])
    return keys


def cpp_unescape(lit):
    b = bytearray()
    i = 0
    while i < len(lit):
        c = lit[i]
        if c == "\\" and i + 1 < len(lit):
            n = lit[i + 1]
            if n == "x":
                j = i + 2
                h = ""
                while j < len(lit) and len(h) < 2 and lit[j] in "0123456789abcdefABCDEF":
                    h += lit[j]
                    j += 1
                b.append(int(h, 16))
                i = j
                continue
            b += {"n": b"\n", "t": b"\t", '"': b'"', "\\": b"\\"}.get(n, n.encode())
            i += 2
            continue
        b += c.encode()
        i += 1
    return b.decode("utf-8", "replace")


def cpp_keys():
    keys = []
    d = os.path.join(ROOT, "Src", "AC")
    for name in sorted(os.listdir(d)):
        if not name.endswith(".cpp"):
            continue
        s = open(os.path.join(d, name), encoding="utf-8").read()
        for m in re.finditer(r"Fail \(((?:\s*\"(?:[^\"\\]|\\.)*\"\s*)+)", s):
            lits = re.findall(r"\"((?:[^\"\\]|\\.)*)\"", m.group(1))
            text = norm(cpp_unescape("".join(lits)))
            if is_text(text):
                keys.append(text.rstrip(": "))
    return keys


def main():
    keys = []
    for k in palette_keys() + menu_keys() + cpp_keys():
        k = norm(k)
        if k and is_text(k) and k not in keys:
            keys.append(k)
    path = "i18n_static_keys.json"
    with open(path, "w", encoding="utf-8") as f:
        json.dump({"source": "sq-AL", "count": len(keys), "keys": keys}, f, ensure_ascii=False, indent=1)
        f.write("\n")
    if "--print" in sys.argv:
        for k in keys:
            print(k)
    print("celesa: %d" % len(keys), file=sys.stderr)


if __name__ == "__main__":
    main()
