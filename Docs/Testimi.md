# ARBS Studio – Testimi në Archicad

Testet automatike (CI) mbulojnë motorin Core. Ky është testimi që ARBS Studio e bën në Archicad për çdo version, para se ndryshimet të shënohen **Completed** në `ARBS_MASTER_CHANGELOG.md`.

Përdorni një kopje të një projekti real dhe, kur kërkohet, një projekt testues.

## v1.1.0 – emrat, trashësitë, formularët, tabela, profilet

| Nr. | Hapi | Rezultati i pritur | OK |
| --- | --- | --- | --- |
| 1 | Hapni paletën | Paleta hapet, Archicad-i nuk mbyllet | |
| 2 | 03 › Gjeneruesi: hapni MJ-001, EPS 15 cm, «Ruaj dhe vendose në Archicad» | Kompozita «MJ-001 Muri i jashtëm me termoizolim EPS» me 15 cm; U ndryshon | |
| 3 | Ndryshoni trashësinë në Archicad, pastaj «Merr trashësitë nga Archicad» | Vlera e re del në paletë | |
| 4 | Projekt i vjetër: «Përditëso kompozitat dhe materialet» | MJ-01 → MJ-001, «ARBS · …» → pa ARBS | |
| 5 | 01 › Formularët, Vendimi dhe deklaratat | Dokumentet hapen në Word | |
| 6 | 02 › Tabela e fletës me logo | Korniza dhe tabela poshtë djathtas në masterat A4–A0 | |
| 7 | 03 › Profilet komplekse | 8 profile te Profile Manager | |

## v1.0.0 – QA/QC, AI, eksporti

| Nr. | Hapi | Rezultati i pritur | OK |
| --- | --- | --- | --- |
| 1 | 12 › Validimi BIM / Gjeometria / Materialet / Dokumentacioni | Gjetjet me ashpërsinë, vendin dhe korrigjimin; vizatoni dy mure njëri mbi tjetrin për provë | |
| 2 | 12 › Raporti i gabimeve | HTML + CSV | |
| 3 | 16 › Konfigurimi i AI: çelësi, «Provo lidhjen» | «Lidhja funksionon»; çelësi shfaqet vetëm ••••1234 | |
| 4 | 14 › Analizo projektin; Lexo planet (me një plan të hapur) | Analiza në gjuhën e ndërfaqes; pamja dërgohet vetëm pas shtypjes | |
| 5 | 14 › Sugjero përmirësime: pranoni një propozim | Ruhet në projekt (historia e versioneve) | |
| 6 | 14 › Gjenero raporte: «Fut në përshkrimin arkitektonik» | Pas konfirmimit, teksti del në kap. 4 të përshkrimit teknik | |
| 7 | 15 › Eksporti PDF / DOCX | PDF dhe DOCX pranë HTML-ve; hapen në Acrobat/Word | |
| 8 | 15 › Eksporti automatik: PDF | Çdo gjenerim krijon edhe PDF | |
| 9 | Menyja: të gjithë artikujt 01–17 | Asnjë artikull «në zhvillim» | |

## v0.9.0 – dimensionimi dhe detajet

| Nr. | Hapi | Rezultati i pritur | OK |
| --- | --- | --- | --- |
| 1 | 09 › Dimensionet e hapësirave | Zonat me emra të njohur (dhoma e gjumit, kuzhina …) kundrejt sipërfaqes minimale | |
| 2 | 09 › Verifikimi i shkallëve | h, b, 2h + b dhe gjerësia për çdo shkallë të modelit | |
| 3 | 09 › Verifikimi i rampave: shtoni një rampë 6 m / 0,5 m | 8,33 % plotëson; ruani rampat | |
| 4 | 09 › Qasshmëria | Dyert dhe vendparkingjet (plotësoni «Numri i vendparkingjeve» te Projekti) | |
| 5 | 10 › Detajet e mureve / themeleve / kulmit / dritareve / urave termike | Vetëm detajet që modeli i ka, me shtresat reale të kompozitave | |
| 6 | 13 › Raporti i përputhshmërisë | Përfshin edhe dimensionimin dhe qasshmërinë | |

## v0.8.0 – standardet, përshkrimi, skemat, progresi

| Nr. | Hapi | Rezultati i pritur | OK |
| --- | --- | --- | --- |
| 1 | 02 › Standardet grafike | Tabela tani/ARBS; «Zbato» pas konfirmimit; Undo i kthen lapsat | |
| 2 | 02 › Favorites | Favorites «ARBS · …» në dosjen ARBS Studio për kompozitat e projektit | |
| 3 | 04 › Përshkrimi arkitektonik/konstruksionit: shkruani tekst, ruajeni, gjeneroni përshkrimin | Teksti juaj në kap. 4 dhe 5, tabelat mbeten | |
| 4 | 04 › Specifikimi i materialeve | Dokument me λ, ρ, μ, standardin; prodhuesit që shkruani ruhen | |
| 5 | 07 › Skema e materialeve / e finimeve | m², m³, t; finimet sipas hapësirave, të redaktueshme | |
| 6 | 08 › Ndjekja e progresit | Plan. % sipas datës; vonesat; raporti me shiritat | |
| 7 | 13 › Rregulloret / Standardet / Raporti i përputhshmërisë | Listat; raporti vetëm me kontrollet e llogaritura | |

## v0.7.0 – Teamwork, kompozitat, fizika, izolimi

| Nr. | Hapi | Rezultati i pritur | OK |
| --- | --- | --- | --- |
| 1 | 01 › Hap projektin... | Lista e projekteve të fundit; «Hap» pyet para se të mbyllë projektin aktiv | |
| 2 | 03 › Redakto kompozitën: kopjoni MJ-01, ndryshoni EPS në 140 mm, «Kontrollo» | U bie nën 0,25; Glaser dhe myku pa rrezik | |
| 3 | «Ruaj kompozitën e zyrës», pastaj «Krijo në Archicad» | Preview → konfirmo; kompozita MJ-11 del në Archicad | |
| 4 | 03 › Renditja e ndërtimit | Renditja kronologjike sipas kolonës «Rendi» | |
| 5 | 06 › Izolimi i murit / kulmit / dyshemesë / themelit | Trashësia për U<sub>max</sub>; kostot vetëm kur materiali ka pozicion në listën e çmimeve | |
| 6 | 05 › Urat termike dhe Analiza higrotermike | Tabela e mykut dhe e urave termike; ndryshoni gjatësitë, «Ruaj për elaboratin» | |
| 7 | Gjeneroni elaboratin e fizikës | Kapitujt 3 (myku) dhe 4 (urat termike) | |
| 8 | Projekt Teamwork: template ose kompozitat pa rezervim | Mesazh i qartë për të drejtën/rezervimin; asnjë ndryshim pa rezervim | |

## v0.6.0 – gjuhët

| Nr. | Hapi | Rezultati i pritur | OK |
| --- | --- | --- | --- |
| 1 | Instaloni setup-in v0.6.0, hapni projektin dhe paletën | Paleta dhe menyja në shqip (si më parë) | |
| 2 | Paleta › Cilësimet › Gjuha: **English (en-US)** | Paleta kalon menjëherë në anglisht; mesazhi «Language changed. The ARBS Studio menu has been updated.» | |
| 3 | Hapni menynë **ARBS Studio** | Artikujt në anglisht. Shënoni nëse titujt e grupeve (01. … 17.) mbeten në shqip: Archicad mund të mos e lejojë ndryshimin e tyre | |
| 4 | Kaloni nëpër të gjitha seksionet e paletës | Asnjë tekst shqip në ndërfaqe, përveç emrave nga modeli/katalogu (kompozitat, materialet, pozicionet e paramasës, fletët) | |
| 5 | Gjeneroni përshkrimin teknik ose paramasën | Dokumentet mbeten në shqip (për leje) | |
| 6 | Gjuha: **Deutsch (de-DE)**, rinisni Archicad-in | Menyja dhe paleta hapen në gjermanisht | |
| 7 | Gjuha: **Shqip (sq-AL)** | Gjithçka kthehet në shqip pa rinisje | |
| 8 | Shtresat, materialet, kompozitat ekzistuese | Asnjë riemërtim në Archicad | |

## v0.5.0

| Nr. | Hapi | Rezultati i pritur | OK |
| --- | --- | --- | --- |
| 1 | Mbyllni Archicad-in, instaloni setup-in v0.5.0 dhe hapni projektin | Archicad hapet pa paralajmërim për add-on-in; licenca mbetet aktive | |
| 2 | Hapni menynë **ARBS Studio** në shiritin e menyve | «Paleta ARBS Studio», 16 grupe me nënmeny 01–16 dhe «Rreth ARBS Studio»; pa kode `^` në tekst | |
| 3 | Kaloni nëpër secilën nënmeny | Artikujt e emërtuar sipas `Data/menu.json`; ndarësit në 05, 11 dhe 16 | |
| 4 | 05 › Rezistenca termike dhe U | Paleta hapet te Fizika dhe gjeneron elaboratin si më parë | |
| 5 | 11 › Paramasa dhe parallogaria me çmime | Krijohet Excel-i dhe Word-i si në v0.4.3 | |
| 6 | 14 › Lexo planet arkitektonike | Faqja «Në zhvillim · vjen në v1.0»; projekti nuk ndryshon | |
| 7 | Paleta › «Të gjitha 01–17» | 17 grupet; klikimi mbi një artikull bën të njëjtën gjë si menyja | |
| 8 | 02 › Template arkitektonike › Krijo template-in | Shfaqet dialogu i konfirmimit me numrin e shtresave të reja dhe ekzistuese, kombinimet që përditësohen dhe «Fshihen: 0» | |
| 9 | Në dialog: Anulo | Asgjë nuk krijohet (Undo në Archicad nuk ka hap të ri) | |
| 10 | Përsëritni dhe zgjidhni Krijo | Template-i krijohet; numrat përputhen me dialogun; një Undo e zhbën | |
| 11 | 03 › Gjeneruesi i kompozitave › Krijo në Archicad | Dialogu tregon materialet dhe kompozitat e reja dhe ekzistuese; pas konfirmimit krijohen pa dyfishim | |
| 12 | Ndryshoni emrin e projektit te Projekti › Ruaj projektin, pastaj 15 › Historia e versioneve | Shfaqet një version me arsyen «Të dhënat e projektit» dhe fushën `emri` | |
| 13 | Rikthe versionin | Dialog konfirmimi; pas tij emri i vjetër kthehet në palete dhe në Project Info; në histori shfaqet «Rikthim i versionit …» | |
| 14 | 01 › Projekt i ri | Dialog konfirmimi; fushat pastrohen; versioni i mëparshëm është në histori | |
| 15 | 16 › Cilësimet | Gjuha: Shqip (English/Deutsch të çaktivizuara, v0.6); tema e errët ndizet dhe fiket | |
| 16 | Ruani projektin, mbylleni dhe hapeni përsëri | Të dhënat e ARBS dhe historia ruhen në .pln | |
| 17 | Testi në Teamwork (nëse e përdorni) | Raportoni çdo mesazh gabimi; Teamwork trajtohet në v0.7 | |

Dërgoni rezultatet, ose vetëm hapat që dështuan, me pamje ekrani dhe log-un (butoni «Log» në paletë).
