#!/usr/bin/env python3
"""ARBS Studio - shton tekste te reja ne fjaloret e gjuheve.

Perdorimi: python3 Tools-ARBS/i18n_add.py tekstet.tsv
Cdo rresht: shqip<TAB>en-US<TAB>de-DE  (rreshtat bosh dhe ata qe nisin me # anashkalohen).
Teksti shqip shtohet ne Data/i18n_keys.json; perkthimet ne Data/i18n_en-US.json dhe Data/i18n_de-DE.json.
Nje celes ekzistues mbishkruhet (per korrigjime).
"""
import json
import os
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))


def path(n):
    return os.path.join(ROOT, "Data", n)


def save(n, d):
    with open(path(n), "w", encoding="utf-8") as f:
        json.dump(d, f, ensure_ascii=False, indent=1)
        f.write("\n")


def main():
    rows = []
    for fn in sys.argv[1:]:
        for ln in open(fn, encoding="utf-8"):
            ln = ln.rstrip("\n")
            if not ln.strip() or ln.startswith("#"):
                continue
            p = ln.split("\t")
            if len(p) != 3:
                sys.exit("rresht i gabuar (duhen 3 kolona): " + ln)
            rows.append(p)
    keys = json.load(open(path("i18n_keys.json"), encoding="utf-8"))
    dicts = {l: json.load(open(path("i18n_%s.json" % l), encoding="utf-8")) for l in ("en-US", "de-DE")}
    ks = set(keys["keys"])
    for sq, en, de in rows:
        ks.add(sq)
        dicts["en-US"]["strings"][sq] = en
        dicts["de-DE"]["strings"][sq] = de
    keys["keys"] = sorted(ks, key=str.lower)
    keys["count"] = len(keys["keys"])
    save("i18n_keys.json", keys)
    for l, d in dicts.items():
        d["strings"] = {k: d["strings"][k] for k in sorted(d["strings"], key=str.lower)}
        save("i18n_%s.json" % l, d)
    print("u shtuan/perditesuan %d tekste; gjithsej %d" % (len(rows), keys["count"]))


if __name__ == "__main__":
    main()
