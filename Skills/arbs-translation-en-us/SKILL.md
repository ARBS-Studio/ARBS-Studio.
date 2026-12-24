---
name: arbs-translation-en-us
description: Review and fix the American English (en-US) translation of the ARBS Studio Archicad add-on (palette, menu, messages) against the Albanian source, the ARBS glossary and Archicad USA terminology. Use when ARBS strings are added or changed, before a release, or when asked to check the English UI.
---

# ARBS Studio – kontrolli i përkthimit en-US

Burimi është shqipja (sq-AL). Çdo tekst i ndërfaqes është çelës në `Data/i18n_keys.json`; përkthimi është në `Data/i18n_en-US.json` (`strings`: shqip → anglisht). Terminologjia e detyrueshme është në `Data/i18n_glossary.json`.

## Hapat

1. **Përditëso çelësat.** `python3 Tools-ARBS/i18n_extract.py` (tekstet statike, krahaso `i18n_static_keys.json` me listën), pastaj, kur ka Playwright, `<build>/arbs_tests Data --ui-catalog uicat.json` dhe `node Tools-ARBS/i18n_crawl.js en-US uicat.json` (kalon nëpër të gjitha seksionet e paletës dhe nxjerr tekstet që mungojnë). Shto çelësat e rinj në `Data/i18n_keys.json`.
2. **Kontrolli automatik.** `python3 Tools-ARBS/check_i18n.py --lang en-US --report i18n_en-US.md`. Gabimet duhet të jenë 0 para çdo release-i (CI e ndal build-in).
3. **Rishikimi gjuhësor** i çdo teksti të ri ose të ndryshuar, sipas rregullave më poshtë. Mos u mjafto me kontrollin automatik: ai nuk e kupton kuptimin.
4. **Rregullo** vetëm `Data/i18n_en-US.json`; mos e ndrysho tekstin shqip pa e njoftuar pronarin e projektit.
5. **Raporti:** numri i teksteve të kontrolluara, gabimet e gjetura dhe të rregulluara (para → pas), pyetjet e hapura për terminologjinë.

## Rregullat për en-US

- **Drejtshkrimi amerikan:** color, center, meter, analyze, organize, recognize, synchronize, catalog, program, *license* (emër dhe folje), story/stories (kat), modeling, canceled, mold, neighbor, gray. Kontrolli automatik i kap format britanike (-ise, -our, -tre, licence, storey).
- **Termat e Archicad-it** si në Archicad USA: Layer, Layer Combination, Composite, Building Material, Zone, Layout Book, View Map, Project Info, Favorites, Graphic Override, Pen Set, Teamwork.
- **Termat e ndërtimit (US):** paramasa = *quantity takeoff*; paramasa për ofertim pa çmime = *bid schedule*; parallogaria = *cost estimate*; përshkrimi teknik = *technical description*; fizika ndërtimore = *building physics*; plani dinamik = *construction schedule* (Gantt); BTS = *GFA* (gross floor area); kati = *story / floor*; bodrumi = *basement*; parcela = *lot / parcel*; kufiri i parcelës = *property line*; leja ndërtimore = *building permit*; komuna = *municipality*; banesa = *apartment*; TVSH = *VAT* (tatimi i Kosovës, jo *sales tax*); të paparashikuarat = *contingency*.
- **Kujdes me përdhesën:** në SHBA *first floor* = përdhesa. Përdor *ground floor* vetëm kur nuk ka paqartësi, ose shto "(first floor)".
- **Formatet:** numrat 1,234.56; datat në paletë MM/DD/YYYY (i bën paleta vetë); njësitë mbeten metrike (m, m², cm, €), sepse projektet janë në Kosovë.
- **Ligjet dhe institucionet e Kosovës** mbeten me emrin zyrtar dhe numrin (Ligji Nr. 04/L-110 → *Law No. 04/L-110*; UA MMPH → *AI MMPH* (Administrative Instruction; shkurtesa e ministrisë MMPH mbetet si në origjinal)).
- **Ndërfaqja:** fjali të shkurtra dhe të qarta; butonat me folje në urdhërore (*Save project*, *Generate*); menytë që hapin dialog mbajnë "…"; pa pikë në fund të butonave dhe titujve.
- **Vendmbajtësit** `{0}`, `{1}`, `{*}` dhe etiketat HTML mbeten të gjitha, në renditjen që kërkon anglishtja.
- **Mos përkthe:** ARBS Studio, Archicad, kodet ARBS (MJ-001, KR-003), shkurtesat e fazave (PK, PI, PKR, PZ), emrat e shtresave dhe të fletëve që krijohen në Archicad (ato mbeten në shqip në projekt), emrat e zonave në «» (p.sh. «Blloku B1»), adresat dhe numrat e telefonit.
- **Fragmentet:** disa çelësa janë pjesë fjalish që ndahen nga `<b>` ose nga një vlerë. Lexo çelësat fqinjë në `Data/i18n_keys.json` dhe përkthe që fjalia e plotë të lexohet natyrshëm.

## Gabimet tipike që duhen kapur

- Përkthim fjalë për fjalë që ndryshon kuptimin teknik (p.sh. "shtresa" = *layer* në Archicad, por *skin* te kompozitat).
- Drejtshkrim britanik i mbetur (licence, storey, analyse, colour, programme) ose terma britanikë (flat, car park, plot, bill of quantities, "at the weekend").
- Emra ligjesh të përkthyer pa numrin zyrtar.
- Vlera ose njësi të humbura (m², €, %, °).
