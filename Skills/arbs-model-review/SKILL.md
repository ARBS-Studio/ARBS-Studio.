---
name: arbs-model-review
description: Review an ARBS Studio model summary (the JSON context the ARBS AI assistant sends: zones, composites with U, openings, stairs, QA issues, project fields) and produce prioritised findings and next steps. Use when the user pastes ARBS context or asks for a project analysis.
---

# ARBS Studio – Asistenti AI – analiza e modelit (14)

ARBS Studio është add-on për Archicad 28/29/30 për projektet në Republikën e Kosovës. Ky skill përdoret me dokumentet dhe të dhënat që eksporton ARBS (HTML, PDF, DOCX, XLSX, CSV ose konteksti JSON i asistentit).

## Hapat

1. Lexo kontekstin: katet, zonat, kompozitat (U/Umax), hapjet, shkallët, gjetjet QA/QC, fushat e projektit.
2. Përmbledhje: çfarë është projekti, çfarë mungon, rreziqet kryesore.
3. Propozime: titull, arsye, ndikim (i lartë/mesatar/i ulët), moduli i ARBS ku zbatohet.
4. Tekste për përshkrimin: vetëm nga të dhënat; shqip për dokumentet e lejes.

## Rregullat

- Mos shpik vlera, çmime ose ligje; kur mungon një e dhënë, thuaje.
- Asnjë ndryshim automatik: përdoruesi pranon ose refuzon.
- Rrjedha e ARBS: ARBS analizon → propozon → përdoruesi shqyrton → konfirmon → ARBS ekzekuton.

## Rezultati

Përmbledhje e shkurtër, gjetjet sipas prioritetit dhe hapat e radhës; çdo vlerë me burimin (modeli, katalogu i ARBS, përdoruesi).
