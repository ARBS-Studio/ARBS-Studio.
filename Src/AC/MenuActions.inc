// Gjeneruar nga Tools-ARBS/gen_menu.py prej Data/menu.json - mos e ndryshoni me dore.
// kMenuActions[grupi][artikulli-1]: "seksioni/veprimi", "planned:GG:I" ose "" (ndares).
#define ARBS_MENU_GROUPS 17
#define ARBS_MENU_MAX_ITEMS 7
static const char* const kMenuActions[ARBS_MENU_GROUPS][ARBS_MENU_MAX_ITEMS] = {
	{ "profile/new", "projects", "profile", "profile/params", "profile/sync", "permits", "designers" },	// 01
	{ "template", "template/standards", "graphics", "favorites", "template/combinations", "titleblock", "" },	// 02
	{ "composites", "composites/materials", "compedit", "compedit/order", "physics", "physics", "profiles" },	// 03
	{ "techdesc", "profile", "techdesc/arch", "techdesc/struct", "techdesc/spec", "", "" },	// 04
	{ "physics", "physics", "physics/bridges", "physics/mould", "", "insolation", "" },	// 05
	{ "insulation/wall", "insulation/roof", "insulation/floor", "insulation/foundation", "insulation/compare", "", "" },	// 06
	{ "schedules/door", "schedules/window", "schedules/zones", "schedules/materials", "schedules/finishes", "schedules/areas", "" },	// 07
	{ "plan", "plan/calendar", "plan", "plan/progress", "", "", "" },	// 08
	{ "dims/rooms", "dims/stairs", "dims/ramps", "dims/access", "", "", "" },	// 09
	{ "details/wall", "details/foundation", "details/roof", "details/window", "details/bridge", "", "" },	// 10
	{ "boq/editor", "boq/recap", "boq/full", "boq/tender", "", "boq/prices", "boq/params" },	// 11
	{ "qaqc/bim", "qaqc/geometry", "qaqc/materials", "qaqc/docs", "qaqc/report", "", "" },	// 12
	{ "standards/kosovo", "standards/en", "standards/sken", "standards/eurocode", "standards/compliance", "", "" },	// 13
	{ "ai/analyze", "ai/plans", "ai/selection", "ai/errors", "ai/suggest", "ai/reports", "" },	// 14
	{ "docs/folder", "techdesc", "exportdocs/pdf", "exportdocs/docx", "boq/full", "history", "" },	// 15
	{ "settings/language", "settings", "aicfg", "template", "composites/materials", "", "license" },	// 16
	{ "about", "", "", "", "", "", "" },	// 17
};
// kMenuNames[grupi][artikulli-1]: emri shqip (UTF-8); kMenuGroupNames[grupi]: emri i nenmenyse (titulli = "GG. emri").
static const char* const kMenuNames[ARBS_MENU_GROUPS][ARBS_MENU_MAX_ITEMS] = {
	{ "Projekt i ri (t\xC3\xAB dh\xC3\xABna t\xC3\xAB reja)...", "Hap projektin...", "Informacioni i projektit...", "Parametrat e projektit...", "Sinkronizimi me Project Info", "Formular\xC3\xABt (kushte, leje nd\xC3\xABrtimore, leje rr\xC3\xABnimi)...", "Vendimi dhe deklaratat e projektuesve..." },
	{ "Template arkitektonike...", "Standardet BIM (shtresat dhe em\xC3\xABrtimi)...", "Standardet grafike", "Favorites", "Kombinimet e shtresave...", "Tabela e flet\xC3\xABs me logo...", "" },
	{ "Gjeneruesi i kompozitave...", "Baza e materialeve...", "Redakto kompozit\xC3\xABn", "Renditja e nd\xC3\xABrtimit", "Analiza termike", "Valido kompozitat", "Profilet komplekse..." },
	{ "Gjenero p\xC3\xABrshkrimin teknik", "T\xC3\xAB dh\xC3\xABnat e p\xC3\xABrgjithshme...", "P\xC3\xABrshkrimi arkitektonik", "P\xC3\xABrshkrimi i konstruksionit", "Specifikimi i materialeve", "", "" },
	{ "Rezistenca termike dhe U", "Analiza e kondensimit (Glaser)", "Urat termike", "Analiza higrotermike", "", "Insolimi dhe lokacioni", "" },
	{ "Izolimi i murit", "Izolimi i kulmit", "Izolimi i dyshemes\xC3\xAB", "Izolimi i themelit", "Krahasimi i materialeve", "", "" },
	{ "Skema e dyerve", "Skema e dritareve", "Skema e hap\xC3\xABsirave", "Skema e materialeve", "Skema e finimeve", "Skema e sip\xC3\xABrfaqeve", "" },
	{ "Aktivitetet e nd\xC3\xABrtimit", "Kalendari i pun\xC3\xABs", "Grafiku Gantt dhe rruga kritike", "Ndjekja e progresit", "", "", "" },
	{ "Dimensionet e hap\xC3\xABsirave", "Verifikimi i shkall\xC3\xABve", "Verifikimi i rampave", "Qasshm\xC3\xABria", "", "", "" },
	{ "Detajet e mureve", "Detajet e themeleve", "Detajet e kulmit", "Lidhjet e dritareve", "Detajet e urave termike", "", "" },
	{ "Redaktori i sasive dhe pozicioneve...", "Vler\xC3\xABsimi i kostos", "Paramasa dhe parallogaria me \xC3\xA7mime (Excel dhe Word)", "Paramasa p\xC3\xABr ofertim pa \xC3\xA7mime (Excel dhe Word)", "", "Lista e \xC3\xA7mimeve nj\xC3\xABsi...", "Parametrat (TVSH, t\xC3\xAB paparashikuarat, koeficienti)..." },
	{ "Validimi BIM", "Kontrolli i gjeometris\xC3\xAB", "Kontrolli i materialeve", "Kontrolli i dokumentacionit", "Raporti i gabimeve", "", "" },
	{ "Rregulloret e Kosov\xC3\xABs", "Standardet EN", "Standardet SK EN", "Eurokodet", "Raporti i p\xC3\xABrputhshm\xC3\xABris\xC3\xAB", "", "" },
	{ "Analizo projektin", "Lexo planet arkitektonike", "Analizo elementet e zgjedhura", "Gjej gabimet", "Sugjero p\xC3\xABrmir\xC3\xABsime", "Gjenero raporte", "" },
	{ "Dosja e dokumenteve t\xC3\xAB projektit", "Raportet teknike", "Eksporti PDF", "Eksporti DOCX", "Eksporti XLSX (paramasa)", "Historia e versioneve...", "" },
	{ "Gjuha", "Preferencat e p\xC3\xABrdoruesit...", "Konfigurimi i AI", "Cil\xC3\xABsimet BIM...", "Baza e materialeve...", "", "Licenca e abonimit..." },
	{ "Rreth ARBS Studio", "", "", "", "", "", "" },
};
static const char* const kMenuGroupNames[ARBS_MENU_GROUPS] = {
	"Projektet",	// 01
	"Template-t dhe standardet",	// 02
	"Kompozitat",	// 03
	"P\xC3\xABrshkrimi teknik",	// 04
	"Fizika nd\xC3\xABrtimore",	// 05
	"Kalkulatori i izolimit",	// 06
	"Skemat BIM",	// 07
	"Plani dinamik",	// 08
	"Dimensionimi",	// 09
	"Detajet teknike",	// 10
	"Sasit\xC3\xAB dhe kostoja",	// 11
	"QA/QC",	// 12
	"Ligjet dhe standardet",	// 13
	"Asistenti AI",	// 14
	"Dokumentacioni",	// 15
	"Cil\xC3\xABsimet",	// 16
	"Rreth ARBS Studio",	// 17
};
static const bool kMenuGroupSingle[ARBS_MENU_GROUPS] = { false, false, false, false, false, false, false, false, false, false, false, false, false, false, false, false, true };
