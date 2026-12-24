# ARBS Studio 1.1 – Udhëzuesi i përdorimit

ARBS Studio është add-on për Archicad 28, 29 dhe 30 për projektimin sipas legjislacionit të Republikës së Kosovës. Hapet nga menyja **ARBS Studio** (17 grupe) ose nga paleta.

**Parimi i punës:** ARBS analizon → propozon → ju shqyrtoni → konfirmoni → ARBS ekzekuton. Çdo ndryshim në projekt (shtresa, kompozita, lapsa, Favorites, lokacioni, Project Info) tregohet më parë dhe kërkon konfirmim; zhbëhet me Undo. Të dhënat e ARBS kanë historinë e versioneve (15 › Historia e versioneve).

## Fillimi
1. Instaloni setup-in, hapni Archicad-in dhe aktivizoni licencën (16 › Licenca e abonimit).
2. 16 › Gjuha: shqip, English (en-US) ose Deutsch (de-DE).
3. 01 › Informacioni i projektit: profili i zyrës dhe të dhënat e projektit (kategoria, destinimi sipas ligjit, faza).
4. 02 › Template arkitektonike: shtresat, kombinimet, View Map dhe Layout Book për fazën.
5. 03 › Gjeneruesi i kompozitave: kompozitat ARBS (p.sh. «MJ-001 Muri i jashtëm me termoizolim EPS»). Hapni një kompozitë për të ndryshuar trashësinë e shtresave. Kompozitat e zyrës: 03 › Redakto kompozitën.

## Modulet sipas menysë
| Grupi | Çfarë bën |
| --- | --- |
| 01 Projektet | Projekt i ri, lista e projekteve, të dhënat, parametrat, sinkronizimi me Project Info, formularët e lejeve, vendimi dhe deklaratat |
| 02 Template-t dhe standardet | Template, standardet BIM, standardi grafik (lapsat ISO 128), Favorites, kombinimet, tabela e fletës me logo |
| 03 Kompozitat | Gjeneruesi, materialet, redaktori, renditja e ndërtimit, analiza termike, validimi, profilet komplekse |
| 04 Përshkrimi teknik | Gjenerimi, të dhënat, seksionet e redaktueshme (arkitektonik, konstruksioni), specifikimi i materialeve |
| 05 Fizika ndërtimore | U dhe U<sub>max</sub>, Glaser, urat termike, myku, insolimi |
| 06 Kalkulatori i izolimit | Mure, kulme, dysheme, themele, krahasimi EPS/XPS/lesh mineral |
| 07 Skemat BIM | Dyer, dritare, hapësira, materiale, finime, sipërfaqe |
| 08 Plani dinamik | Aktivitetet, kalendari i Kosovës, Gantt dhe rruga kritike, progresi |
| 09 Dimensionimi | Hapësirat, shkallët, rampat, qasshmëria |
| 10 Detajet teknike | Detajet e mureve, themeleve, kulmit, dritareve dhe urave termike |
| 11 Sasitë dhe kostoja | Redaktori, paramasa dhe parallogaria (Excel me formula), ofertimi, çmimet, parametrat |
| 12 QA/QC | Validimi BIM, gjeometria, materialet, dokumentacioni, raporti i gabimeve |
| 13 Ligjet dhe standardet | Rregulloret e Kosovës, EN, SK EN, Eurokodet, raporti i përputhshmërisë |
| 14 Asistenti AI | Analiza e projektit, leximi i pamjes aktive, zgjedhja, gabimet, propozimet, tekstet |
| 15 Dokumentacioni | Dosja, raportet, PDF, DOCX, XLSX, historia e versioneve |
| 16 Cilësimet | Gjuha, preferencat, konfigurimi i AI, cilësimet BIM, materialet, licenca |
| 17 Rreth ARBS Studio | Versioni dhe kontakti |

## Vetëm çfarë ka modeli
Fizika, përshkrimi teknik, plani dinamik, detajet dhe skemat përdorin vetëm kompozitat dhe elementet që janë në model. Kompozitat pa kod ARBS shënohen te QA/QC.

## Asistenti AI
1. 16 › Konfigurimi i AI: vendosni çelësin e Claude API të zyrës (ruhet vetëm në preferencat e këtij kompjuteri), modelin dhe privatësinë.
2. 14 › Analizo projektin / Lexo planet / Gjej gabimet / Sugjero përmirësime / Gjenero raporte.
3. Propozimet pranohen ose refuzohen; tekstet futen në përshkrim vetëm pas konfirmimit.
Dërgohet vetëm përmbledhja e modelit (pa të dhëna personale kur privatësia është e ndezur) dhe vetëm kur shtypni «Dërgo te Claude».

## Eksporti
Çdo dokument del në HTML (dhe Word/Excel/CSV sipas llojit). 15 › Eksporti PDF / DOCX konverton dokumentet e gjeneruara të projektit; te «Eksporti automatik» mund t'i krijoni me çdo gjenerim.

## Teamwork
Para ndryshimeve ARBS kontrollon të drejtat e rolit dhe rezervon grupet e nevojshme (shtresat, kompozitat, materialet, Favorites, lapsat, Project Info, lokacioni). Kur mungon e drejta ose grupi është i rezervuar nga një tjetër, ARBS nuk ndryshon asgjë dhe e tregon arsyen.

## Kufizimet e njohura
- Vlerat ψ të urave termike dhe kriteret e dimensionimit janë orientuese/të zyrës; verifikohen me standardet dhe normat në fuqi.
- Statusi ligjor i akteve verifikohet në Gazetën Zyrtare.
- Detajet janë skematike, pa shkallë.
- Figurat SVG nuk futen në DOCX (shihen në PDF dhe HTML).
- Asistenti AI kërkon lidhje interneti dhe llogari Claude API të zyrës.

Kontakti: ARBS Studio · service@arbsstudio.com · Mob: +38345591070
