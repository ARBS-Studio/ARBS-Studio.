#!/usr/bin/env python3
"""ARBS Studio - gjeneron menyne e Archicad-it nga Data/menu.json.

Perdorimi:  python3 Tools-ARBS/gen_menu.py
  - zevendeson pjesen e menyse ne RINT/AddOn.grc (mes shenjave ARBS-MENU-BEGIN/END)
  - shkruan Src/AC/MenuActions.inc (tabela grupi x artikulli -> veprimi)
Burimet: 32500 = "Paleta ARBS Studio", 32501.. = grupet 01..17 (nje STR# per grup).
Prompt-et: 32520.. me te njejten renditje.
"""
import json
import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
FLAGS = "^ES^EE^EI^ED^EW^E3^EL"
MENU_BASE, PROMPT_BASE = 32500, 32520


def load():
    with open(os.path.join(ROOT, "Data", "menu.json"), encoding="utf-8") as f:
        text = re.sub(r"^\s*//.*$", "", f.read(), flags=re.M)
    return json.loads(text)


def esc(s):
    if '"' in s:
        sys.exit("menu.json: thonjezat \" nuk lejohen ne tekstet e menyse: " + s)
    return s


def grc(menu):
    out = ["/* ARBS-MENU-BEGIN: gjeneruar nga Tools-ARBS/gen_menu.py prej Data/menu.json - mos e ndryshoni me dore */", ""]
    out += ["'STR#' %d \"ARBS Studio menu 0\" {" % MENU_BASE,
            '/* [   ] */\t\t"ARBS Studio"',
            '/* [  1] */\t\t"Paleta ARBS Studio%s^10001"' % FLAGS, "}", ""]
    prompts = ["'STR#' %d \"ARBS Studio prompt 0\" {" % PROMPT_BASE,
               '/* [   ] */\t\t"ARBS Studio"',
               '/* [  1] */\t\t"Hap ose mbyll paletën ARBS Studio"', "}", ""]
    for gi, g in enumerate(menu["groups"]):
        rid, pid = MENU_BASE + 1 + gi, PROMPT_BASE + 1 + gi
        title = "%s. %s" % (g["code"], g["name"])
        single = g.get("single", False)
        out.append("'STR#' %d \"ARBS Studio menu %s\" {" % (rid, g["code"]))
        out.append('/* [   ] */\t\t"ARBS Studio"')
        prompts.append("'STR#' %d \"ARBS Studio prompt %s\" {" % (pid, g["code"]))
        prompts.append('/* [   ] */\t\t"ARBS Studio"')
        if not single:
            out.append('/* [   ] */\t\t"%s"' % esc(title))
            prompts.append('/* [   ] */\t\t"%s"' % esc(title))
        for ii, it in enumerate(g["items"]):
            ind = "\t\t" if single else "\t\t\t"
            if it["name"] == "-":
                out.append('/* [%3d] */%s"-"' % (ii + 1, ind))
                prompts.append('/* [%3d] */%s""' % (ii + 1, ind))
                continue
            out.append('/* [%3d] */%s"%s%s"' % (ii + 1, ind, esc(it["name"]), FLAGS))
            prompts.append('/* [%3d] */%s"%s"' % (ii + 1, ind, esc(it.get("prompt", it["name"]))))
        out.append("}")
        out.append("")
        prompts.append("}")
        prompts.append("")
    return "\n".join(out + prompts) + "/* ARBS-MENU-END */"


def actions(menu):
    n = max(len(g["items"]) for g in menu["groups"])
    lines = ["// Gjeneruar nga Tools-ARBS/gen_menu.py prej Data/menu.json - mos e ndryshoni me dore.",
             "// kMenuActions[grupi][artikulli-1]: \"seksioni/veprimi\", \"planned:GG:I\" ose \"\" (ndares).",
             "#define ARBS_MENU_GROUPS %d" % len(menu["groups"]),
             "#define ARBS_MENU_MAX_ITEMS %d" % n,
             "static const char* const kMenuActions[ARBS_MENU_GROUPS][ARBS_MENU_MAX_ITEMS] = {"]
    for g in menu["groups"]:
        cells = []
        for ii, it in enumerate(g["items"]):
            a = it.get("action", "")
            if it["name"] == "-":
                a = ""
            elif a == "planned":
                a = "planned:%s:%d" % (g["code"], ii + 1)
            cells.append('"%s"' % a)
        cells += ['""'] * (n - len(cells))
        lines.append("\t{ %s },\t// %s" % (", ".join(cells), g["code"]))
    lines.append("};")
    # tekstet shqip (celesat e perkthimit) per ACAPI_MenuItem_SetMenuItemText
    lines.append("// kMenuNames[grupi][artikulli-1]: emri shqip (UTF-8); kMenuGroupNames[grupi]: emri i nenmenyse (titulli = \"GG. emri\").")
    lines.append("static const char* const kMenuNames[ARBS_MENU_GROUPS][ARBS_MENU_MAX_ITEMS] = {")
    for g in menu["groups"]:
        cells = [cstr("" if it["name"] == "-" else it["name"]) for it in g["items"]]
        cells += ['""'] * (n - len(cells))
        lines.append("\t{ %s }," % ", ".join(cells))
    lines.append("};")
    lines.append("static const char* const kMenuGroupNames[ARBS_MENU_GROUPS] = {")
    for g in menu["groups"]:
        lines.append("\t%s,\t// %s" % (cstr(g["name"]), g["code"]))
    lines.append("};")
    lines.append("static const bool kMenuGroupSingle[ARBS_MENU_GROUPS] = { %s };" % ", ".join("true" if g.get("single") else "false" for g in menu["groups"]))
    return "\n".join(lines) + "\n"


def cstr(s):
    """Varg C++ vetem ASCII: bajtet jo-ASCII si \\xNN, i ndare ("" "") kur pason shifer heksadecimale."""
    out, prev_hex = [], False
    for b in s.encode("utf-8"):
        c = chr(b)
        if b >= 0x80:
            out.append("\\x%02X" % b)
            prev_hex = True
            continue
        if prev_hex and c in "0123456789abcdefABCDEF":
            out.append('" "')
        prev_hex = False
        out.append("\\" + c if c in '"\\' else c)
    return '"' + "".join(out) + '"'


def main():
    menu = load()
    path = os.path.join(ROOT, "RINT", "AddOn.grc")
    with open(path, encoding="utf-8-sig") as f:
        s = f.read()
    block = grc(menu)
    if "ARBS-MENU-BEGIN" in s:
        s = re.sub(r"/\* ARBS-MENU-BEGIN.*?ARBS-MENU-END \*/", lambda m: block, s, flags=re.S)
    else:
        a = s.index("/* Menyja \"ARBS Studio\"")
        b = s.index("/* --- Paleta")
        s = s[:a] + block + "\n\n" + s[b:]
    with open(path, "w", encoding="utf-8-sig") as f:
        f.write(s)
    with open(os.path.join(ROOT, "Src", "AC", "MenuActions.inc"), "w", encoding="ascii") as f:
        f.write(actions(menu))
    print("menyja: %d grupe" % len(menu["groups"]))


if __name__ == "__main__":
    main()
