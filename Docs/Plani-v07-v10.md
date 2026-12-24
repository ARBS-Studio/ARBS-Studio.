# ARBS Studio – plani i zbatimit v0.7 → v1.0

Udhëzimi i ARBS Studio (24.12.2026): «nisi dhe përfundoji të gjitha fazat, pastaj e shohim nëse ka diçka që duhet hequr».
Vendimet e marra pa pyetje (mund të ndryshohen në rishikim):
- **Çelësi AI:** çdo zyrë fut çelësin e vet të Claude API; ruhet vetëm në preferencat lokale të Archicad-it, kurrë në projekt ose në repo; në ekran shfaqet i maskuar. Paleta e thërret API-n drejtpërdrejt; dërgohet vetëm përmbledhja e modelit, pa emra/adresa kur «Privatësia» është e ndezur.
- **Çmimet:** asnjë çmim i shpikur. Kostot e izolimit merren nga lista e çmimeve (`prices.json` + çmimet e zyrës); kur mungon çmimi, shfaqet «–».
- **Kriteret e kontrollit** (dimensionet, shkallët, rampat, qasshmëria) janë vlera të redaktueshme të zyrës me burimin e shënuar; raporti nuk pretendon përputhje ligjore pa burim.
- **Dokumentet për leje** mbeten në shqip.

Çdo version: Core + komanda AC + paleta + përkthimet (en-US, de-DE) + testet + changelog + CI + setup.

## v0.7 – fazat 05–07
- [x] Teamwork: kontrolli i të drejtave dhe rezervimi para çdo ndryshimi; gjendja në paletë
- [x] 01.2 Projektet e ARBS (lista e projekteve të fundit, hapja)
- [x] 03.3 Redaktori i kompozitave (shtresat, trashësia, materiali, U live) + kompozitat e zyrës
- [x] 03.4 Renditja e ndërtimit (radha kronologjike e shtresave)
- [x] 05.3 Urat termike ψ (EN ISO 14683, gjatësitë nga modeli)
- [x] 05.4 Analiza higrotermike (fRsi, θsi, rreziku i mykut, EN ISO 13788)
- [x] 06.1–06.5 Kalkulatori i izolimit dhe krahasimi EPS/XPS/lesh mineral

## v0.8 – fazat 08–10
- [ ] 02.3 Standardet grafike (Pen Set ARBS)
- [ ] 02.4 Favorites me kompozitat ARBS
- [ ] 04.3–04.4 Seksionet e redaktueshme të përshkrimit (arkitektonik, konstruksioni)
- [ ] 04.5 Specifikimi i materialeve
- [ ] 07.4 Skema e materialeve, 07.5 Skema e finimeve
- [ ] 08.4 Ndjekja e progresit (planifikuar / realizuar)
- [ ] 13.1–13.5 Ligjet, standardet dhe raporti i përputhshmërisë (vetëm me dëshmi)

## v0.9 – fazat 11–12
- [ ] 09.1–09.4 Dimensionet, shkallët, rampat, qasshmëria
- [ ] 10.1–10.5 Biblioteka e detajeve (nga kompozitat e modelit)

## v1.0 – fazat 13–15
- [ ] 12.1–12.5 QA/QC dhe raporti i gabimeve
- [ ] 14.1–14.6 Asistenti AI, 16.3 Konfigurimi i AI
- [ ] 15.3 PDF i drejtpërdrejtë, 15.4 DOCX i vërtetë
- [ ] Skills të ARBS Studio, dokumentimi, versioni 1.0
