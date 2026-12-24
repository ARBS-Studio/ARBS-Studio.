---
name: arbs-translation-en-gb
description: Review and fix the British English (en-GB) translation of the ARBS Studio Archicad add-on (palette, menu, messages) against the Albanian source, the ARBS glossary and Archicad UK terminology. Use when ARBS strings are added or changed, before a release, or when asked to check the English UI.
---

# ARBS Studio – kontrolli i përkthimit en-GB

Burimi është shqipja (sq-AL). Çdo tekst i ndërfaqes është çelës në `Data/i18n_keys.json`; përkthimi është në `Data/i18n_en-GB.json` (`strings`: shqip → anglisht). Terminologjia e detyrueshme është në `Data/i18n_glossary.json`.

## Hapat

1. **Përditëso çelësat.** `python3 Tools-ARBS/i18n_extract.py` (tekstet statike, krahaso `i18n_static_keys.json` me listën), pastaj, kur ka Playwright, `<build>/arbs_tests Data --ui-catalog uicat.json` dhe `node Tools-ARBS/i18n_crawl.js en-GB uicat.json` (kalon nëpër të gjitha seksionet e paletës dhe nxjerr tekstet që mungojnë). Shto çelësat e rinj në `Data/i18n_keys.json`.
2. **Kontrolli automatik.** `python3 Tools-ARBS/check_i18n.py --lang en-GB --report i18n_en-GB.md`. Gabimet duhet të jenë 0 para çdo release-i (CI e ndal build-in).
3. **Rishikimi gjuhësor** i çdo teksti të ri ose të ndryshuar, sipas rregullave më poshtë. Mos u mjafto me kontrollin automatik: ai nuk e kupton kuptimin.
4. **Rregullo** vetëm `Data/i18n_en-GB.json`; mos e ndrysho tekstin shqip pa e njoftuar pronarin e projektit.
5. **Raporti:** numri i teksteve të kontrolluara, gabimet e gjetura dhe të rregulluara (para → pas), pyetjet e hapura për terminologjinë.

## Rregullat për en-GB

- **Drejtshkrimi britanik:** colour, centre, metre, analyse, organise, catalogue, programme (afat kohor), *licence* (emër) / *license* (folje), storey/storeys (kat), modelling, cancelled.
- **Termat e Archicad-it** si në Archicad UK: Layer, Layer Combination, Composite, Building Material, Zone, Layout Book, View Map, Project Info, Favourites, Graphic Override, Pen Set, Teamwork.
- **Termat e ndërtimit (UK):** paramasa = *bill of quantities (BoQ)*; parallogaria = *cost estimate*; përshkrimi teknik = *technical description*; fizika ndërtimore = *building physics*; plani dinamik = *construction schedule* (Gantt); BTS = *GFA* (gross floor area); kati përdhesë = *ground floor*; bodrumi = *basement*; leja ndërtimore = *building permit*; komuna = *municipality*; banesa = *flat*; TVSH = *VAT*; të paparashikuarat = *contingency*.
- **Ligjet dhe institucionet e Kosovës** mbeten me emrin zyrtar dhe numrin (Ligji Nr. 04/L-110 → *Law No. 04/L-110*; UA MMPH → *AI MMPH* (Administrative Instruction; shkurtesa e ministrisë MMPH mbetet si në origjinal)).
- **Ndërfaqja:** fjali të shkurtra dhe të qarta; butonat me folje në urdhërore (*Save project*, *Generate*); menytë që hapin dialog mbajnë "…"; pa pikë në fund të butonave dhe titujve.
- **Vendmbajtësit** `{0}`, `{1}`, `{*}` dhe etiketat HTML mbeten të gjitha, në renditjen që kërkon anglishtja.
- **Mos përkthe:** ARBS Studio, Archicad, kodet ARBS (MJ-01, KR-03), shkurtesat e fazave (PK, PI, PKR, PZ), emrat e shtresave dhe të fletëve që krijohen në Archicad (ato mbeten në shqip në projekt), emrat e zonave në «» (p.sh. «Blloku B1»), adresat dhe numrat e telefonit.
- **Fragmentet:** disa çelësa janë pjesë fjalish që ndahen nga `<b>` ose nga një vlerë. Lexo çelësat fqinjë në `Data/i18n_keys.json` dhe përkthe që fjalia e plotë të lexohet natyrshëm.

## Gabimet tipike që duhen kapur

- Përkthim fjalë për fjalë që ndryshon kuptimin teknik (p.sh. "shtresa" = *layer* në Archicad, por *skin* te kompozitat).
- "Kat" i përkthyer si *floor* kur bëhet fjalë për numërim katesh (*storeys*).
- Emra ligjesh të përkthyer pa numrin zyrtar.
- Vlera ose njësi të humbura (m², €, %, °).
