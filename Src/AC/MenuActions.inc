// Gjeneruar nga Tools-ARBS/gen_menu.py prej Data/menu.json - mos e ndryshoni me dore.
// kMenuActions[grupi][artikulli-1]: "seksioni/veprimi", "planned:GG:I" ose "" (ndares).
#define ARBS_MENU_GROUPS 17
#define ARBS_MENU_MAX_ITEMS 7
static const char* const kMenuActions[ARBS_MENU_GROUPS][ARBS_MENU_MAX_ITEMS] = {
	{ "profile/new", "planned:01:2", "profile", "profile/params", "profile/sync", "", "" },	// 01
	{ "template", "template/standards", "planned:02:3", "planned:02:4", "template/combinations", "", "" },	// 02
	{ "composites", "composites/materials", "planned:03:3", "planned:03:4", "physics", "physics", "" },	// 03
	{ "techdesc", "profile", "planned:04:3", "planned:04:4", "planned:04:5", "", "" },	// 04
	{ "physics", "physics", "planned:05:3", "planned:05:4", "", "insolation", "" },	// 05
	{ "planned:06:1", "planned:06:2", "planned:06:3", "planned:06:4", "planned:06:5", "", "" },	// 06
	{ "schedules", "schedules", "schedules", "planned:07:4", "planned:07:5", "schedules", "" },	// 07
	{ "plan", "plan/calendar", "plan", "planned:08:4", "", "", "" },	// 08
	{ "planned:09:1", "planned:09:2", "planned:09:3", "planned:09:4", "", "", "" },	// 09
	{ "planned:10:1", "planned:10:2", "planned:10:3", "planned:10:4", "planned:10:5", "", "" },	// 10
	{ "boq/editor", "boq/recap", "boq/full", "boq/tender", "", "boq/prices", "boq/params" },	// 11
	{ "planned:12:1", "planned:12:2", "planned:12:3", "planned:12:4", "planned:12:5", "", "" },	// 12
	{ "planned:13:1", "planned:13:2", "planned:13:3", "planned:13:4", "planned:13:5", "", "" },	// 13
	{ "planned:14:1", "planned:14:2", "planned:14:3", "planned:14:4", "planned:14:5", "planned:14:6", "" },	// 14
	{ "docs/folder", "techdesc", "planned:15:3", "planned:15:4", "boq/full", "history", "" },	// 15
	{ "settings/language", "settings", "planned:16:3", "template", "composites/materials", "", "license" },	// 16
	{ "about", "", "", "", "", "", "" },	// 17
};
