# ARBS Studio – Arkitektura teknike

Përmbledhje e strukturës së kodit. Auditimi i plotë dhe roadmap-i i Master Spec 3.0 ndodhen në dokumentin «ARBS Studio – Auditimi teknik dhe plani i zhvillimit».

## Shtresat

| Shtresa | Dosja | Roli |
| --- | --- | --- |
| Ndërfaqja | `Src/UI/arbs_palette.html` | Paleta HTML/JS brenda `DG::Palette` + `DG::Browser`; flet me C++ vetëm përmes `ARBS.Call(json)` |
| Archicad (AC) | `Src/AC` | Komandat JSON, leximi i modelit, krijimi i atributeve dhe i Navigator-it, ruajtja në ModulData/Preferences, licenca |
| Motori (Core) | `Src/Core` | C++17 standard pa Archicad: fizika, insolimi, kalendari, plani dinamik, paramasa, raportet, Excel, licenca, versionet; testohet në Linux |
| Të dhënat | `Data/*.json` | Të ngulitura në binar me `cmake/EmbedFiles.cmake` |

## Rregullat

- **Llogaritjet** bëhen vetëm në Core, me kod deterministik dhe të testuar.
- **Ndryshimet në model** kalojnë nëpër `TemplateSetup::RunCommand` (Undo i Archicad-it). Komandat që ndryshojnë atribute ose Navigator-in kërkojnë `preview` dhe pastaj `confirmed` nga paleta.
- **Të dhënat e ARBS në projekt** (`ARBS_Project`, `ARBS_Plan`) ruhen përmes `ProjectStore`. Para çdo ruajtjeje, gjendja e mëparshme futet në `ARBS_History` (`Src/Core/Revision`).
- **Menyja** gjenerohet nga `Data/menu.json` me `python3 Tools-ARBS/gen_menu.py`. Ky hap shkruan `RINT/AddOn.grc` dhe `Src/AC/MenuActions.inc`. Mos i ndryshoni ato me dorë.
- **Burimet C++** janë ASCII, me sekuenca escape për ë/ç (`python3 Tools-ARBS/ascii_sources.py Src`).
- **Gjuhët (v0.6):** burimi është shqipja. Fjalorët `Data/i18n_en-GB.json` dhe `Data/i18n_de-DE.json` kanë si çelës tekstin shqip; lista e çelësave është në `Data/i18n_keys.json`, terminologjia në `Data/i18n_glossary.json`. Paleta i përkthen tekstet kur futen në faqe (`L10N` në `arbs_palette.html`: numrat bëhen `{0}`, `{*}` = pjesë e lirë). Menyja e Archicad-it përkthehet me `ACAPI_MenuItem_SetMenuItemText` (`ApplyMenuLanguage` në `Src/AddOnMain.cpp`), sipas `gjuha` në profilin e zyrës. Dokumentet për leje mbeten në shqip. Kontrolli: `python3 Tools-ARBS/check_i18n.py` (në CI), mbulimi i paletës: `node Tools-ARBS/i18n_crawl.js <lang> uicat.json`, rishikimi gjuhësor: skill-et `Skills/arbs-translation-en-gb` dhe `Skills/arbs-translation-de-de`.
- **Testet:** `cmake -S Tests -B build && cmake --build build && build/arbs_tests Data`.
