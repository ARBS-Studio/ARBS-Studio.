---
name: arbs-translation-de-de
description: Review and fix the German (de-DE) translation of the ARBS Studio Archicad add-on (palette, menu, messages) against the Albanian source, the ARBS glossary and German Archicad and construction terminology (DIN 276, VOB, HOAI). Use when ARBS strings are added or changed, before a release, or when asked to check the German UI.
---

# ARBS Studio – kontrolli i përkthimit de-DE

Burimi është shqipja (sq-AL). Çdo tekst i ndërfaqes është çelës në `Data/i18n_keys.json`; përkthimi është në `Data/i18n_de-DE.json` (`strings`: shqip → gjermanisht). Terminologjia e detyrueshme është në `Data/i18n_glossary.json`.

## Hapat

1. **Përditëso çelësat.** `python3 Tools-ARBS/i18n_extract.py`, pastaj, kur ka Playwright, `<build>/arbs_tests Data --ui-catalog uicat.json` dhe `node Tools-ARBS/i18n_crawl.js de-DE uicat.json`. Shto çelësat e rinj në `Data/i18n_keys.json`.
2. **Kontrolli automatik.** `python3 Tools-ARBS/check_i18n.py --lang de-DE --report i18n_de-DE.md`. Gabimet duhet të jenë 0 para çdo release-i (CI e ndal build-in).
3. **Rishikimi gjuhësor** i çdo teksti të ri ose të ndryshuar, sipas rregullave më poshtë.
4. **Rregullo** vetëm `Data/i18n_de-DE.json`; mos e ndrysho tekstin shqip pa e njoftuar pronarin e projektit.
5. **Raporti:** numri i teksteve të kontrolluara, gabimet e gjetura dhe të rregulluara (para → pas), pyetjet e hapura.

## Rregullat për de-DE

- **Forma e mirësjelljes:** gjithmonë *Sie* (kurrë *du*). Emrat me shkronjë të madhe. Shkronjat ä ö ü ß, jo ae/oe/ue/ss.
- **Termat e Archicad-it (versioni gjerman):** Ebene, Ebenenkombination, Mehrschichtiger Aufbau / mehrschichtige Bauteile (Composite), Baustoff (Building Material), Zone, Planbuch (Layout Book), Ausschnittmappe (View Map), Projektmappe, Projektinfo, Favoriten, Grafische Überschreibung, Stiftsatz, Teamwork.
- **Termat e ndërtimit (DE):** paramasa = *Mengenermittlung*; paramasa për ofertim pa çmime = *Leistungsverzeichnis (LV)*; parallogaria = *Kostenberechnung* (DIN 276); përshkrimi teknik = *Baubeschreibung*; fizika ndërtimore = *Bauphysik*; koeficienti U = *U-Wert*; plani dinamik = *Bauzeitenplan*; insolimi = *Besonnung*; BTS = *BGF* (Brutto-Grundfläche); kati = *Geschoss*; përdhesa = *Erdgeschoss (EG)*; bodrumi = *Untergeschoss (UG)*; kulmi = *Dach*; leja ndërtimore = *Baugenehmigung*; komuna = *Gemeinde*; banesa = *Wohnung*; blloku = *Block*; TVSH = *MwSt.*; të paparashikuarat = *Unvorhergesehenes*.
- **Ligjet dhe institucionet e Kosovës** mbeten me emrin zyrtar dhe numrin (*Gesetz Nr. 04/L-110*; UA MMPH → *VA MMPH* = Verwaltungsanweisung, shkurtesa e ministrisë mbetet MMPH).
- **Gjatësia:** gjermanishtja zgjatet 30–40 %. Për butona dhe meny përdor fjalë të përbëra të shkurtra (*Speichern*, *Erzeugen*, *Neu berechnen*); kontrolli automatik paralajmëron kur teksti zgjatet shumë.
- **Ndërfaqja:** butonat me infinitiv (*Projekt speichern*); menytë që hapin dialog mbajnë "…"; pa pikë në fund të titujve.
- **Vendmbajtësit** `{0}`, `{1}`, `{*}` dhe etiketat HTML mbeten të gjitha.
- **Mos përkthe:** ARBS Studio, Archicad, kodet ARBS, shkurtesat e fazave (PK, PI, PKR, PZ), emrat e shtresave dhe të fletëve që krijohen në Archicad, emrat e zonave në «» (p.sh. «Blloku B1»), adresat.
- **Fragmentet:** lexo çelësat fqinjë që fjalia e plotë të ketë rendin e saktë të fjalëve (folja në fund të fjalisë së varur).

## Gabimet tipike që duhen kapur

- Anglisht e mbetur (*Layout*, *Update*, *Preview*) ku Archicad gjerman ka term vetanak (*Vorschau*, *Aktualisieren*).
- "Paramasa" e përkthyer si *Massenauszug* në një vend dhe *Mengenermittlung* në një tjetër: një term në gjithë ndërfaqen.
- *du*-forma, ose përzierje e *Sie* dhe urdhërores pa përemër.
- Vlera ose njësi të humbura (m², €, %, °).
