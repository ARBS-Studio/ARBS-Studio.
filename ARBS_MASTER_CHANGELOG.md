# ARBS Studio – Master Changelog

Regjistri i ndryshimeve sipas **Master Development Specification 3.0, Pjesa 9**. Çdo ndryshim ka ID, modulin, skedarët, versionin para dhe pas, testet dhe statusin e miratimit.

**Statuset:** Planned · In Progress · Testing · Awaiting Approval · Completed · Rejected.
Një ndryshim bëhet **Completed** vetëm pasi ARBS Studio e konfirmon në Archicad. Testet automatike dhe build-i në CI e çojnë deri në **Awaiting Approval**.

**Rikthimi (rollback):** çdo version ka tag-un `vX.Y.Z` dhe setup-in në GitHub Releases. Kthimi në versionin e mëparshëm bëhet me instalimin e setup-it të tij. Të dhënat e ARBS në projekt kanë historinë e vet të versioneve (CHG-0502). Baseline-i para Master Spec 3.0 është `v0.4.3` (commit `771ec64`).

## Versionet

| Versioni | Data | Fazat | Statusi |
| --- | --- | --- | --- |
| v0.5.0 | 2026-12-24 | 01–03 | Awaiting Approval |
| v0.4.3 | 2026-12-05 | – (baseline) | Completed |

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
