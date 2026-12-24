#!/usr/bin/env python3
"""ARBS Studio - kontrolli automatik i perkthimeve (en-GB, de-DE).

Kontrollon Data/i18n_<lang>.json kundrejt Data/i18n_keys.json (tekstet shqip te nderfaqes) dhe
Data/i18n_glossary.json (terminologjia e detyrueshme). Perdoret nga CI dhe nga skill-et
Skills/arbs-translation-en-gb dhe Skills/arbs-translation-de-de.

Perdorimi:  python3 Tools-ARBS/check_i18n.py [--lang en-GB] [--report raport.md] [--strict]
Kodi i daljes: 0 = pa gabime, 1 = ka gabime (paralajmerimet nuk e ndalin, pervec me --strict).
"""
import argparse
import json
import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
LANGS = ["en-GB", "de-DE"]
PH = re.compile(r"\{(?:\d+|\*)\}")
TAG = re.compile(r"</?[a-zA-Z][^>]*>")
ALB_CHARS = re.compile(r"[ëçËÇ]")
ALB_WORDS = re.compile(r"(?<![\w-])(dhe|të|për|në|nga|është|janë|nuk|një|sipas|së)(?![\w-])", re.I)

# drejtshkrimi britanik (en-GB): format amerikan -> britanik
US_UK = {
    r"\bcolou?r": None, r"\bcolor": "colour", r"\bcenter": "centre", r"\bmeter\b": "metre", r"\bmeters\b": "metres",
    r"\banalyze": "analyse", r"\borganiz": "organis", r"\boptimiz": "optimis", r"\bcatalog\b": "catalogue",
    r"\bbehavior": "behaviour", r"\blicense\b(?!d)": "licence (emer)", r"\bcanceled": "cancelled", r"\bmodeling": "modelling",
    r"\bfavor": "favour", r"\bstory\b": "storey", r"\bstories\b": "storeys", r"\bgray": "grey", r"\bfiber": "fibre",
    r"\bliter": "litre", r"\bprogram\b(?! file)": "programme", r"\bvisualiz": "visualis", r"\bauthoriz": "authoris",
    r"\bsummariz": "summaris", r"\bcategoriz": "categoris", r"\binitializ": "initialis", r"\bsynchroniz": "synchronis",
}
EN_IN_DE = re.compile(r"(?<![\w-])(the|and|with|from|for|of|is|are|not|please|click)(?![\w-])", re.I)
DE_INFORMAL = re.compile(r"(?<![\w-])(du|dich|dir|dein|deine|deinen|deinem|deiner|euch|euer)(?![\w-])")


def load_json(name):
    path = os.path.join(ROOT, "Data", name)
    with open(path, encoding="utf-8") as f:
        return json.loads(re.sub(r"^\s*//.*$", "", f.read(), flags=re.M))


def end_punct(s):
    s = s.rstrip()
    for p in ("…", "...", ":", "?", "!", "."):
        if s.endswith(p):
            return "…" if p in ("…", "...") else p
    return ""


QUOTED = re.compile(r"«[^»]*»")


def check(lang, keys, glossary, strict):
    errors, warns = [], []
    d = load_json("i18n_%s.json" % lang)["strings"]
    keep = set(glossary.get("keep", []))
    for k in keys:
        t = d.get(k)
        if t is None or not str(t).strip():
            errors.append(("mungon", k, ""))
            continue
        if sorted(PH.findall(k)) != sorted(PH.findall(t)):
            errors.append(("vendmbajtesit {n}/{*} ndryshojne", k, t))
        if sorted(TAG.findall(k)) != sorted(TAG.findall(t)):
            errors.append(("etiketat HTML ndryshojne", k, t))
        if t == k and k not in keep and (ALB_CHARS.search(k) or ALB_WORDS.search(k)):
            errors.append(("i papërkthyer (i njejte me shqipen)", k, t))
        elif t != k:
            # emrat ne «» (zona, kategori, pozicione te Archicad-it) mbeten ne shqip
            residue = QUOTED.sub("", re.sub(r"\{[^}]*\}", "", t))
            for name in glossary.get("albanianNames", []):
                residue = residue.replace(name, "")
            if ALB_CHARS.search(residue):
                errors.append(("shkronja shqipe ne perkthim", k, t))
            elif ALB_WORDS.search(residue):
                errors.append(("fjale shqipe ne perkthim", k, t))
        ep_s, ep_t = end_punct(k), end_punct(t)
        if ep_s != ep_t and not (ep_s == "" and ep_t == "."):
            warns.append(("pikesimi ne fund ndryshon (%r -> %r)" % (ep_s, ep_t), k, t))
        if len(k) <= 24 and len(t) > max(30, len(k) * 1.8):
            warns.append(("teksti i shkurter u zgjat shume (butona/meny)", k, t))
        if lang == "en-GB":
            for pat, uk in US_UK.items():
                if uk and re.search(pat, t, re.I):
                    errors.append(("drejtshkrim amerikan -> %s" % uk, k, t))
        if lang == "de-DE":
            if EN_IN_DE.search(re.sub(r"\b(Layout Book|View Map|Project Info|Teamwork|BIMx|Archicad|ARBS Studio)\b", "", t)):
                warns.append(("fjale angleze ne gjermanisht", k, t))
            if DE_INFORMAL.search(t):
                errors.append(("forma jozyrtare 'du' (perdoret 'Sie')", k, t))
    # terminologjia
    for term in glossary.get("terms", []):
        src = re.compile(term["sq"], re.I)
        want = term.get(lang)
        if not want:
            continue
        alts = want if isinstance(want, list) else [want]
        for k in keys:
            t = d.get(k)
            if not t or not src.search(QUOTED.sub("", k)):
                continue
            if not any(re.search(a, t, re.I) for a in alts):
                (errors if term.get("required") else warns).append(("termi '%s' duhet te jete: %s" % (term["sq"], " / ".join(alts)), k, t))
    stale = [k for k in d if k not in set(keys)]
    for k in stale:
        warns.append(("celes i vjeter (nuk perdoret me)", k, d[k]))
    return errors, warns, len(keys), sum(1 for k in keys if d.get(k))


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--lang", action="append")
    ap.add_argument("--report")
    ap.add_argument("--strict", action="store_true")
    a = ap.parse_args()
    keys = load_json("i18n_keys.json")["keys"]
    glossary = load_json("i18n_glossary.json")
    total_err = 0
    lines = ["# Kontrolli i perkthimeve ARBS Studio", ""]
    for lang in a.lang or LANGS:
        errors, warns, n, done = check(lang, keys, glossary, a.strict)
        total_err += len(errors) + (len(warns) if a.strict else 0)
        print("%s: %d/%d te perkthyera, %d gabime, %d paralajmerime" % (lang, done, n, len(errors), len(warns)))
        lines += ["## %s" % lang, "", "- Mbulimi: %d/%d" % (done, n), "- Gabime: %d" % len(errors), "- Paralajmerime: %d" % len(warns), ""]
        for kind, items in (("Gabim", errors), ("Paralajmerim", warns)):
            for what, k, t in items:
                lines.append("- **%s** · %s · `%s` → `%s`" % (kind, what, k, t))
                if kind == "Gabim" and len(errors) < 60:
                    print("  GABIM %s: %s -> %s" % (what, k[:70], t[:70]))
        lines.append("")
    if a.report:
        with open(a.report, "w", encoding="utf-8") as f:
            f.write("\n".join(lines) + "\n")
    sys.exit(1 if total_err else 0)


if __name__ == "__main__":
    main()
