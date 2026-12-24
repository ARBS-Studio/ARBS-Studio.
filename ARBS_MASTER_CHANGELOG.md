# ARBS Studio – Master Changelog

Regjistri i ndryshimeve sipas **Master Development Specification 3.0, Pjesa 9**. Çdo ndryshim ka ID, modulin, skedarët, versionin para dhe pas, testet dhe statusin e miratimit.

**Statuset:** Planned · In Progress · Testing · Awaiting Approval · Completed · Rejected.
Një ndryshim bëhet **Completed** vetëm pasi ARBS Studio e konfirmon në Archicad. Testet automatike dhe build-i në CI e çojnë deri në **Awaiting Approval**.

**Rikthimi (rollback):** çdo version ka tag-un `vX.Y.Z` dhe setup-in në GitHub Releases. Kthimi në versionin e mëparshëm bëhet me instalimin e setup-it të tij. Të dhënat e ARBS në projekt kanë historinë e vet të versioneve (CHG-0502). Baseline-i para Master Spec 3.0 është `v0.4.3` (commit `771ec64`).

## Versionet

| Versioni | Data | Fazat | Statusi |
| --- | --- | --- | --- |
| v1.1.0 | 2026-12-24 | shtesa sipas kërkesës | Awaiting Approval |
| v1.0.1 | 2026-12-24 | rregullim | Awaiting Approval |
| v1.0.0 | 2026-12-24 | 13–15 | Awaiting Approval |
| v0.9.0 | 2026-12-24 | 11–12 | Awaiting Approval |
| v0.8.0 | 2026-12-24 | 08–10 | Awaiting Approval |
| v0.7.0 | 2026-12-24 | 05–07 | Awaiting Approval |
| v0.6.1 | 2026-12-24 | 04 (anglishtja amerikane) | Awaiting Approval |
| v0.6.0 | 2026-12-24 | 04 | de-DE: Approved; en-GB → en-US në v0.6.1 |
| v0.5.1 | 2026-12-24 | 01–03 (rregullim) | Awaiting Approval |
| v0.5.0 | 2026-12-24 | 01–03 | Awaiting Approval |
| v0.4.3 | 2026-12-05 | – (baseline) | Completed |

## v1.1.0 – Emrat, trashësitë me dorë, formularët, tabela e fletës, profilet

| ID | Moduli | Përshkrimi | Skedarët | Para → pas | Testet | Statusi |
| --- | --- | --- | --- | --- | --- | --- |
| CHG-1101 | Emrat (03) | Materialet dhe Favorites pa «ARBS ·»; kompozitat me kod tre-shifror dhe emër përshkrues: «MJ-001 Muri i jashtëm me termoizolim EPS», «MB-001 Muri i brendshëm …» (MN-01…03 → MB-002…004). Emrat e vjetër njihen ende dhe riemërtohen me «Përditëso». Materialet e përdoruesit me emër të njëjtë nuk preken | `Data/composites.json`, `Src/AC/CompositeBuilder.*`, `Src/Core/Catalog.*` | MJ-01 → MJ-001 | `TestV11` | Awaiting Approval |
| CHG-1102 | Trashësia me dorë (03.1) | Çdo shtresë ndryshohet në paletë; vlerat ruhen në projekt («trashesite») dhe vlejnë për fizikën, paramasën dhe përshkrimin; lexim i trashësive nga Archicad; kthim te standardi | `Src/AC/CommandsV11.inc`, paleta | – → 1.1.0 | `TestV11`, Playwright | Awaiting Approval |
| CHG-1103 | Formularët (01.6) | Kushte ndërtimore, leje ndërtimore Kat. I dhe II sipas fushave të Shtojcave 1–3 të UA (MMPH) Nr. 06/2017; leje rrënimi si kërkesë e lirë (pa formular zyrtar). DOCX + HTML | `Data/permits.json`, `Src/Core/Permits.*` | – → 1.1.0 | `TestV11`, `arbs_samples` | Awaiting Approval |
| CHG-1104 | Vendimi dhe deklaratat (01.7) | Projektuesit sipas fushave, vendimi dhe deklarata për secilin. DOCX + HTML | `Src/Core/Permits.*` | – → 1.1.0 | `TestV11` | Awaiting Approval |
| CHG-1105 | Tabela e fletës (02.6) | Korniza dhe tabela në masterat A4–A0 me autotext nga Project Info dhe logon e zyrës | `Src/AC/TitleBlock.cpp` | – → 1.1.0 | vetëm build; prova në Archicad mungon | Awaiting Approval |
| CHG-1106 | Profilet (03.7) | 8 profile komplekse (themele, atika, mure, trotuar, kornizë, tra T) | `Data/profiles.json`, `Src/AC/ProfileBuilder.cpp` | – → 1.1.0 | vetëm build; prova në Archicad mungon | Awaiting Approval |
| CHG-1107 | Rregullim | Kopja e katalogut tregonte te materialet e katalogut burim (rrezik rrëzimi me kompozita të zyrës) | `Src/Core/Catalog.*` | – | `TestV11` | Awaiting Approval |

## v1.0.1 – Rregullimi i rrëzimit në nisje dhe i nënmenyve

| ID | Moduli | Përshkrimi | Skedarët | Para → pas | Testet | Statusi |
| --- | --- | --- | --- | --- | --- | --- |
| CHG-1011 | Nisja e paletës | **Archicad-i rrëzohej sapo hapej paleta (v0.7–v1.0.0).** `Teamwork::Status` fshinte treguesit e `API_ProjectInfo`, të cilët i fshin përsëri destruktori i strukturës (fshirje e dyfishtë). Tani treguesit bëhen `nullptr` pas fshirjes; e njëjta mbrojtje te lista e projekteve, hapja e projektit dhe eksporti i pamjes për AI | `Src/AC/Teamwork.cpp`, `Src/AC/CommandsV07.inc`, `Src/AC/CommandsV10.inc` | init: rrëzim → OK | Archicad 29 (log: `START init` pa `END`) | Awaiting Approval |
| CHG-1012 | Menyja 01.5 | «Sinkronizimi me Project Info» shkruante menjëherë në Project Info; tani kërkon konfirmim | paleta | – | prova e 85 nënmenyve | Awaiting Approval |
| CHG-1013 | Menyja 07 | «Skema e dyerve», «… e dritareve», «… e hapësirave», «… e sipërfaqeve» gjeneronin të gjitha skemat njëherësh; tani secila gjeneron vetëm skemën e vet | `Data/menu.json`, paleta | 5 skema → 1 | prova e 85 nënmenyve | Awaiting Approval |
| CHG-1014 | Menyja 06, 10, 13 | Izolimi, detajet dhe standardet hapeshin dy herë (dy kërkesa në Archicad për një klikim) | paleta | 2 → 1 kërkesë | prova e 85 nënmenyve | Awaiting Approval |

## v1.0.0 – Fazat 13–15: QA/QC, AI, Skills, PDF/DOCX, versioni 1.0

| ID | Moduli | Përshkrimi | Skedarët | Para → pas | Testet | Statusi |
| --- | --- | --- | --- | --- | --- | --- |
| CHG-1001 | QA/QC (12.1–12.5) | Validimi BIM (zonat pa emër/numër, numra të përsëritur sipas katit dhe bllokut, zona pa sipërfaqe, kompozita pa kod ARBS, elemente pa pozicion), gjeometria (mure dhe hapje të dyfishta, mure shumë të shkurtra, dimensione të pazakonta), materialet (U > U<sub>max</sub>, myku, mungesa e mbështjellësit), dokumentacioni i fazës (fushat që mungojnë, dokumentet e ARBS të pagjeneruara); raporti me ashpërsinë, vendin dhe korrigjimin (HTML + CSV) | `Src/Core/QaQc.*`, `Src/AC/ModelReader.cpp` (muret), `Src/AC/CommandsV10.inc`, paleta | – → 1.0.0 | `TestV10` | Awaiting Approval |
| CHG-1002 | Asistenti AI (14.1–14.6, 16.3) | Claude analizon përmbledhjen e modelit, lexon pamjen aktive (PNG), analizon zgjedhjen, shpjegon gabimet e QA/QC, propozon përmirësime (prano/refuzo, ruhen në projekt) dhe shkruan tekste për përshkrimin (futen pas konfirmimit). Çelësi i zyrës ruhet vetëm në preferencat lokale, i maskuar; privatësia heq të dhënat personale; asnjë ndryshim automatik | `Src/AC/CommandsV10.inc` (`aiContext`, `viewImage`), paleta | – → 1.0.0 | Playwright me API të simuluar | Awaiting Approval |
| CHG-1003 | Eksporti (15.3, 15.4) | PDF dhe DOCX të vërteta nga HTML-ja e ARBS pa programe të jashtme (tituj, paragrafë, tabela me kokë që përsëritet, lista, SVG në PDF me Helvetica + Symbol); eksporti automatik me çdo gjenerim; regjistri i dokumenteve të projektit | `Src/Core/Export.*`, `Src/Core/Xlsx.*` (`ZipStore`), `Src/AC/ArbsUtils.cpp`, `Src/AC/CommandsV10.inc`, paleta | – → 1.0.0 | `arbs_samples` (18 PDF/DOCX, `qpdf --check`, python-docx) | Awaiting Approval |
| CHG-1004 | Skills | 17 Claude Skills të ARBS Studio (projekti, template, kompozitat, përshkrimi, fizika, izolimi, skemat, plani, dimensionimi, detajet, paramasa, QA/QC, ligjet, analiza e modelit, dokumentacioni, përkthimi en-US dhe de-DE) | `Skills/*` | 2 → 17 | – | Awaiting Approval |
| CHG-1005 | Menyja | Të 85 artikujt e menysë janë aktivë (0 «në zhvillim») | `Data/menu.json` | 71 → 85 | `TestMenu` | Awaiting Approval |
| CHG-1006 | Dokumentimi | Udhëzuesi i përdorimit, README, plani v0.7–v1.0, testimi në Archicad | `Docs/Udhezuesi.md`, `README.md`, `Docs/Plani-v07-v10.md`, `Docs/Testimi.md` | – → 1.0.0 | – | Awaiting Approval |

## v0.9.0 – Fazat 11–12: dimensionimi, detajet

| ID | Moduli | Përshkrimi | Skedarët | Para → pas | Testet | Statusi |
| --- | --- | --- | --- | --- | --- | --- |
| CHG-0901 | Dimensionimi (09.1–09.3) | Sipërfaqet minimale të hapësirave sipas emrit të zonës; shkallët nga modeli (h, b, 2h + b, gjerësia; kolektive/individuale sipas destinimit); rampat (pjerrësia, gjatësia pa pushimore; këmbësorë/automjete) të shënuara në projekt. Kriteret e zyrës me burimin, të redaktueshme | `Data/checks.json`, `Src/Core/Checks.*`, `Src/AC/ModelReader.cpp` (shkallët), `Src/AC/CommandsV09.inc`, paleta | – → 0.9.0 | `TestV09` | Awaiting Approval |
| CHG-0902 | Qasshmëria (09.4) | Dera e hyrjes, dyert e brendshme (gjerësia nominale), vendparkingjet për persona me aftësi të kufizuara (pjesa e zyrës, min. 1) | `Src/Core/Checks.*` | – → 0.9.0 | `TestV09` | Awaiting Approval |
| CHG-0903 | Raporti i përputhshmërisë | Shton kontrollet e dimensionimit dhe qasshmërisë me burimin e kriterit | `Src/AC/CommandsV09.inc` | 0.8.0 → 0.9.0 | `TestV09` | Awaiting Approval |
| CHG-0904 | Detajet (10.1–10.5) | Biblioteka e detajeve: 9 lidhje (mur–pllakë, kënd, mur–tokë–themel, mur bodrumi, atikë, strehë, shpallet dhe pragu i dritares, ballkon) të vizatuara SVG nga kompozitat ARBS të modelit me legjendën e shtresave dhe ψ; vetëm detajet që modeli i ka | `Data/details.json`, `Src/Core/Details.*`, paleta | – → 0.9.0 | `TestV09` | Awaiting Approval |
| CHG-0905 | Gjuhët | 42 tekste të reja | `Data/i18n_*.json` | – | `check_i18n.py` | Awaiting Approval |

## v0.8.0 – Fazat 08–10: standardet, përshkrimi, skemat, plani

| ID | Moduli | Përshkrimi | Skedarët | Para → pas | Testet | Statusi |
| --- | --- | --- | --- | --- | --- | --- |
| CHG-0801 | Template (02.3) | Standardi grafik: trashësitë e lapsave 1–8 sipas ISO 128 në tabelën aktive, preview tani/ARBS, zbatim pas konfirmimit (Undo); Teamwork: Pen Tables | `Data/graphic_standard.json`, `Src/AC/CommandsV08.inc`, paleta | – → 0.8.0 | CI | Awaiting Approval |
| CHG-0802 | Template (02.4) | Favorites për muret, pllakat dhe kulmet me kompozitat ARBS që ekzistojnë në projekt (dosja «ARBS Studio»), pa mbishkrim | `Src/AC/CommandsV08.inc`, paleta | – → 0.8.0 | CI | Awaiting Approval |
| CHG-0803 | Përshkrimi (04.3, 04.4) | Seksionet e redaktueshme: përshkrimi arkitektonik (kap. 4) dhe i konstruksionit (kap. 5) zëvendësojnë tekstin e shabllonit, tabelat mbeten | `Src/Core/Reports.cpp`, paleta | – → 0.8.0 | `TestV08` | Awaiting Approval |
| CHG-0804 | Përshkrimi (04.5) | Specifikimi i materialeve të modelit me λ, ρ, μ, standardin e produktit dhe prodhuesin që e shkruan zyra | `Src/Core/ReportsV08.cpp`, paleta | – → 0.8.0 | `TestV08` | Awaiting Approval |
| CHG-0805 | Skemat (07.4, 07.5) | Skema e materialeve (m², m³, t nga kompozitat dhe elementet bazike) dhe skema e finimeve sipas hapësirave (rregulla të zyrës sipas emrit, të redaktueshme; muret nga sipërfaqja e zonës) | `Data/finishes.json`, `Src/Core/ReportsV08.cpp`, `Src/AC/ModelReader.cpp` (perimetri, muret, lartësia e zonës) | – → 0.8.0 | `TestV08` | Awaiting Approval |
| CHG-0806 | Plani (08.4) | Ndjekja e progresit: % e realizuar, datat reale, planifikuar kundrejt realizuar (peshuar me kohëzgjatjen), vonesat në ditë pune, raporti me shiritat e progresit | `Src/Core/ReportsV08.cpp`, `Src/AC/CommandsV08.inc`, paleta | – → 0.8.0 | `TestV08` | Awaiting Approval |
| CHG-0807 | Ligjet dhe standardet (13.1–13.5) | Lista e akteve dhe standardeve që ARBS i referon, me përdorimin; statusi ligjor verifikohet nga projektuesi. Raporti i përputhshmërisë vetëm me kontrollet e llogaritura (U, Glaser, myku; v0.9 shton dimensionet) | `Data/standards.json`, `Src/Core/ReportsV08.cpp` | – → 0.8.0 | `TestV08` | Awaiting Approval |
| CHG-0808 | Gjuhët | 101 tekste të reja | `Data/i18n_*.json` | – | `check_i18n.py` | Awaiting Approval |

## v0.7.0 – Fazat 05–07: Teamwork, modeli, kompozitat, fizika, izolimi

| ID | Moduli | Përshkrimi | Skedarët | Para → pas | Testet | Statusi |
| --- | --- | --- | --- | --- | --- | --- |
| CHG-0701 | Teamwork | Para template-it, kompozitave, lokacionit dhe Project Info: kontrolli i të drejtave të rolit dhe rezervimi i grupeve (Layers, Composites, Building Materials, GeoLocation, ProjectInfo); mesazh i qartë kur mungon e drejta ose grupi është i rezervuar; gjendja Teamwork në kokën e paletës | `Src/AC/Teamwork.*`, `Src/AC/Commands.cpp`, paleta | 0.6.1 → 0.7.0 | CI (kompilimi AC 28/29/30); testi në Teamwork te `Docs/Testimi.md` | Awaiting Approval |
| CHG-0702 | Projektet (01.2) | Lista e projekteve të fundit me ARBS Studio (profili i zyrës), hapja pas konfirmimit | `Src/AC/CommandsV07.inc`, paleta | – → 0.7.0 | Playwright (mock) | Awaiting Approval |
| CHG-0703 | Kompozitat (03.3, 03.4) | Redaktori i kompozitave të zyrës: shtresat, trashësitë, materialet, bërthama/finimi/ventilimi, renditja e ndërtimit; kontrolli U, Glaser dhe myku para ruajtjes; ruhen në profilin e zyrës dhe përdoren në të gjitha modulet; krijimi në Archicad me preview → konfirmo | `Src/Core/Catalog.*` (`MergeComposites`, `order`), `Src/AC/ArbsUtils.cpp`, `Src/AC/CommandsV07.inc`, paleta | – → 0.7.0 | `TestV07` | Awaiting Approval |
| CHG-0704 | Fizika (05.3) | Urat termike lineare sipas metodës së thjeshtuar të EN ISO 14683: 11 lidhje me ψ orientuese, gjatësitë nga modeli (hapjet, strehët) dhe projekti, H<sub>TB</sub> dhe ΔU<sub>TB</sub>; kapitull i ri në elaboratin e fizikës | `Data/thermal_bridges.json`, `Src/Core/Insulation.*`, `Src/Core/Reports.cpp` | – → 0.7.0 | `TestV07` | Awaiting Approval |
| CHG-0705 | Fizika (05.4) | Rreziku i mykut në sipërfaqe (EN ISO 13788): f<sub>Rsi</sub>, f<sub>Rsi,min</sub> (φ<sub>si</sub> ≤ 80 %), θ<sub>si</sub>; kapitull i ri në elaborat | `Src/Core/Insulation.*`, `Src/Core/Reports.cpp` | – → 0.7.0 | `TestV07` | Awaiting Approval |
| CHG-0706 | Izolimi (06.1–06.5) | Kalkulatori i izolimit për mure, kulme, dysheme, themele: trashësia për U të kërkuar (hapi 1/2 cm), U, vëllimi nga modeli dhe kostoja vetëm nga lista e çmimeve (çmimet e zyrës kanë përparësi; pa pozicion = «–»); krahasimi EPS/EPS-grafit/XPS/lesh mineral | `Src/Core/Insulation.*`, `Src/AC/CommandsV07.inc`, paleta | – → 0.7.0 | `TestV07` | Awaiting Approval |
| CHG-0707 | Gjuhët | 99 tekste të reja në en-US dhe de-DE | `Data/i18n_*.json` | – | `check_i18n.py`, kalimi Playwright | Awaiting Approval |

## v0.6.1 – Anglishtja amerikane

| ID | Moduli | Përshkrimi | Skedarët | Para → pas | Testet | Statusi |
| --- | --- | --- | --- | --- | --- | --- |
| CHG-0604 | Gjuhët | Anglishtja kalon nga britanike (en-GB) në amerikane (en-US), sipas kërkesës së ARBS Studio: drejtshkrimi (license, story, analyze, color), termat (quantity takeoff, bid schedule, lot, property line, apartment), Archicad USA (Favorites); numrat 1,234.56 dhe datat MM/DD/YYYY në paletë. Profilet me en-GB kalojnë vetë në en-US. Kontrolli automatik tani kap drejtshkrimin britanik; skill-i `arbs-translation-en-us` zëvendëson `arbs-translation-en-gb` | `Data/i18n_en-US.json`, `Data/i18n_glossary.json`, `Tools-ARBS/check_i18n.py`, `Skills/arbs-translation-en-us`, `Src/UI/arbs_palette.html`, `Src/AddOnMain.cpp`, `Src/AC/Commands.cpp`, `Src/Core/Catalog.cpp` | 0.6.0 → 0.6.1 | `TestI18n`; 672 tekste, 0 gabime | Awaiting Approval |

Gjermanishtja (de-DE) u miratua nga ARBS Studio më 24.12.2026.

## v0.6.0 – Faza 04: gjuhët

| ID | Moduli | Përshkrimi | Skedarët | Para → pas | Testet | Statusi |
| --- | --- | --- | --- | --- | --- | --- |
| CHG-0601 | Gjuhët | Ndërfaqja e paletës në shqip (sq-AL, parazgjedhje), anglisht (en-GB) dhe gjermanisht (de-DE); ndërrimi pa rinisje te Cilësimet › Gjuha; gjuha ruhet në profilin e zyrës | `Src/UI/arbs_palette.html`, `Data/i18n_*.json`, `Src/Core/Catalog.*`, `Src/AC/Commands.cpp` | 0.5.1 → 0.6.0 | `TestI18n`; Playwright në 3 gjuhë (0 tekste pa përkthim) | Awaiting Approval |
| CHG-0602 | Integrimi me Archicad | Menyja ARBS Studio në gjuhën e përdoruesit (`ACAPI_MenuItem_SetMenuItemText`), në nisje dhe kur ndryshohet gjuha | `Src/AddOnMain.cpp`, `Src/AC/MenuLanguage.hpp`, `Tools-ARBS/gen_menu.py`, `Src/AC/MenuActions.inc` | 0.5.1 → 0.6.0 | `TestI18n` (çdo artikull i menysë ka përkthim) | Awaiting Approval |
| CHG-0603 | Kontrolli i përkthimit | Kontrolli automatik (mbulimi, vendmbajtësit, HTML, shqip e mbetur, drejtshkrimi britanik, forma «Sie», terminologjia e detyrueshme) në CI; mbledhja e teksteve nga paleta; skill-et e rishikimit en-GB dhe de-DE | `Tools-ARBS/check_i18n.py`, `Tools-ARBS/i18n_crawl.js`, `Tools-ARBS/i18n_extract.py`, `Data/i18n_glossary.json`, `Skills/*`, `.github/workflows/build.yml` | – → 0.6.0 | 672 tekste × 2 gjuhë, 0 gabime | Awaiting Approval |

Dokumentet për leje (përshkrimi teknik, paramasa, elaboratet) dhe të dhënat e katalogut (kompozitat, materialet, pozicionet e paramasës, emrat e fletëve dhe të shtresave) mbeten në shqip në v0.6.

## v0.5.1 – Vetëm çfarë ka modeli

| ID | Moduli | Përshkrimi | Skedarët | Para → pas | Testet | Statusi |
| --- | --- | --- | --- | --- | --- | --- |
| CHG-0506 | Fizika ndërtimore | Elaborati përfshin vetëm kompozitat ARBS të mbështjellësit që janë përdorur në model (jo më të gjithë katalogun kur modeli s'ka kompozita; jo ndarjet e brendshme MN-). Pa kompozita në model elaborati nuk gjenerohet dhe jepet arsyeja | `Src/Core/Reports.*`, `Src/AC/Commands.cpp`, paleta | 0.5.0 → 0.5.1 | `TestModelBased` | Awaiting Approval |
| CHG-0507 | Përshkrimi teknik | Kompozitat dhe tabela U vetëm nga modeli; kapitulli i dyerve/dritareve vetëm kur modeli ka hapje | `Src/Core/Reports.cpp` | 0.5.0 → 0.5.1 | `TestModelBased` | Awaiting Approval |
| CHG-0508 | Plani dinamik | Pozicionet sipas modelit: kulmi i pjerrët vetëm me kulm të pjerrët (KP-, element kulmi), mbulesa/llamarinat vetëm me kulm, shkallët vetëm me shkallë, dritaret dhe dyert e brendshme vetëm me hapje, fasada vetëm me mure të jashtme; emri sipas modelit (ETICS / e ventiluar, kulm i rrafshët / i gjelbër). Për blloqet sipas modelit të secilit bllok. Pozicionet e hequra me arsyen shfaqen në paletë dhe në plan. Pa model asgjë nuk hiqet | `Src/Core/DynamicPlan.*`, `Data/plan_template.json`, `Src/AC/ModelReader.cpp`, `Src/AC/Commands.cpp`, `Src/Core/Reports.cpp`, paleta | 0.5.0 → 0.5.1 | `TestModelBased` (36 kontrolle) | Awaiting Approval |

## v0.5.0 – Fazat 01–03

| ID | Moduli | Përshkrimi | Skedarët | Para → pas | Testet | Statusi |
| --- | --- | --- | --- | --- | --- | --- |
| CHG-0501 | Dokumentimi | Changelog-u, arkitektura dhe lista e testimit në Archicad | `ARBS_MASTER_CHANGELOG.md`, `Docs/Arkitektura.md`, `Docs/Testimi.md` | – → 0.5.0 | – | Awaiting Approval |
| CHG-0502 | Të dhënat / Revizionet | Historia e versioneve të të dhënave të ARBS (projekti, paramasa, plani dinamik) në ModulData `ARBS_History`, 30 versione për lloj, rikthim që mund të zhbëhet, arsyeja dhe autori për çdo ruajtje | `Src/Core/Revision.*`, `Src/AC/ProjectStore.*`, `Src/AC/Commands.cpp` | 0.4.3 → 0.5.0 | 12 kontrolle (`TestRevision`) | Awaiting Approval |
| CHG-0503 | Integrimi me Archicad | Menyja ARBS Studio me 17 grupe dhe nënmeny sipas Pjesës 3.2; burimet gjenerohen nga `Data/menu.json` | `Data/menu.json`, `Tools-ARBS/gen_menu.py`, `RINT/AddOn.grc`, `Src/AC/MenuActions.inc`, `Src/AddOnMain.cpp`, `Src/ResourceIds.hpp` | 11 artikuj → 1 + 17 grupe (85 artikuj) | 256 kontrolle (`TestMenu`) | Awaiting Approval |
| CHG-0504 | Paleta | Katalogu «Të gjitha 01–17», faqet e moduleve në zhvillim, Historia e versioneve, Cilësimet, Rreth ARBS Studio; veprimet e artikujve të menysë | `Src/UI/arbs_palette.html` | 0.4.3 → 0.5.0 | Test me Playwright (mock) | Awaiting Approval |
| CHG-0505 | Kontrolli i ndryshimeve | Preview → Konfirmo para template-it dhe kompozitave; C++ refuzon ekzekutimin pa `confirmed` | `Src/AC/TemplateSetup.*`, `Src/AC/CompositeBuilder.*`, `Src/AC/Commands.cpp`, paleta | 0.4.3 → 0.5.0 | Test me Playwright (mock) | Awaiting Approval |

**Të shtyra me arsye:**
- Ndarja e `Commands.cpp` sipas moduleve shtyhet për v0.6. Pa Archicad në mjedisin e zhvillimit, ndarja rrit rrezikun e gabimeve pa sjellë funksion të ri.
- Build-i për macOS dhe nënshkrimi dixhital mbeten të hapura, pa vendim nga ARBS Studio.

## Baseline

| ID | Përshkrimi | Statusi |
| --- | --- | --- |
| BASE-0001 | Auditimi teknik i v0.4.3: 15.300 rreshta, 400 kontrolle automatike pa dështime | Completed |
