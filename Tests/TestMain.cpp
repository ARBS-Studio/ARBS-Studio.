// =============================================================================
// ARBS Studio - testet e berthames (kompilohen ne Linux/Windows/macOS pa Archicad)
// =============================================================================
#include "Core/BillOfQuantities.hpp"
#include "Core/BuildingPhysics.hpp"
#include "Core/Catalog.hpp"
#include "Core/Date.hpp"
#include "Core/DynamicPlan.hpp"
#include "Core/Json.hpp"
#include "Core/KosovoCalendar.hpp"
#include "Core/Checks.hpp"
#include "Core/Details.hpp"
#include "Core/Insulation.hpp"
#include "Core/QaQc.hpp"
#include "Core/Export.hpp"
#include "Core/Permits.hpp"
#include "Core/License.hpp"
#include "Core/Revision.hpp"
#include "Core/Reports.hpp"
#include "Core/Solar.hpp"
#include "Core/Structure.hpp"

#include "ComplexModel.hpp"
#include "LicenseVectors.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <map>
#include <set>
#include <string>

using namespace ARBS;

static int failures = 0;
static int checks = 0;

#define CHECK(cond) do { ++checks; if (!(cond)) { ++failures; std::printf ("  DESHTOI: %s  (%s:%d)\n", #cond, __FILE__, __LINE__); } } while (0)
#define CHECK_NEAR(a, b, tol) do { ++checks; double _a = (a), _b = (b); if (std::fabs (_a - _b) > (tol)) { ++failures; std::printf ("  DESHTOI: %s = %.4f, pritej %.4f  (%s:%d)\n", #a, _a, _b, __FILE__, __LINE__); } } while (0)

static void TestJson ()
{
	std::printf ("Json\n");
	Json::Value v = Json::Value::Parse (u8"{\"a\": [1, 2.5, \"\u00ebsht\u00eb\"], \"b\": {\"c\": true}, // koment\n \"d\": null}");
	CHECK (v["a"].Size () == 3);
	CHECK_NEAR (v["a"][1].AsNumber (), 2.5, 1e-12);
	CHECK (v["a"][2].AsString () == u8"\u00ebsht\u00eb");
	CHECK (v["b"]["c"].AsBool ());
	CHECK (v["d"].IsNull ());
	Json::Value copy = v;
	copy["b"].Set ("c", false);
	CHECK (v["b"]["c"].AsBool ());		// kopje e thelle
	CHECK (Json::Value::Parse (v.Dump ()).Dump () == v.Dump ());
	CHECK (Json::Value::Parse ("\"\\u00eb\"").AsString () == u8"\u00eb");
	bool threw = false;
	try { Json::Value::Parse ("{\"a\":}"); } catch (const Json::ParseError&) { threw = true; }
	CHECK (threw);
}

static void TestDates ()
{
	std::printf ("Data dhe Pashket\n");
	CHECK (Date (2026, 10, 17).Weekday () == 5);	// e shtune
	CHECK (Date (1970, 1, 1).ToDays () == 0);
	CHECK (Date::FromDays (Date (2024, 2, 29).ToDays ()) == Date (2024, 2, 29));
	CHECK (CatholicEaster (2025) == Date (2025, 4, 20));
	CHECK (OrthodoxEaster (2025) == Date (2025, 4, 20));
	CHECK (CatholicEaster (2026) == Date (2026, 4, 5));
	CHECK (OrthodoxEaster (2026) == Date (2026, 4, 12));
	CHECK (CatholicEaster (2027) == Date (2027, 3, 28));
	CHECK (OrthodoxEaster (2027) == Date (2027, 5, 2));
	Date p;
	CHECK (Date::Parse ("17.10.2026", p) && p == Date (2026, 10, 17));
	CHECK (Date (2026, 10, 17).ToAlbLong () == u8"17 tetor 2026");
}

static void TestCalendar (const Catalog& cat)
{
	std::printf ("Kalendari i Kosoves\n");
	KosovoCalendar cal;
	cal.LoadRules (cat.Holidays ());
	std::string name;
	// 2026: 9 maj (e shtune) -> e hene 11 maj
	CHECK (!cal.IsHoliday (Date (2026, 5, 9)));
	CHECK (cal.IsHoliday (Date (2026, 5, 11), &name));
	CHECK (name.find ("Evrop") != std::string::npos);
	// 2024: 7 janar (e diel) -> 8 janar ; 17 shkurt (e shtune) -> 19 shkurt
	CHECK (cal.IsHoliday (Date (2024, 1, 8)));
	CHECK (cal.IsHoliday (Date (2024, 2, 19)));
	// 2023: 1 janar (e diel), 2 janar (e hene) -> 3 janar
	CHECK (cal.IsHoliday (Date (2023, 1, 3)));
	// Pashket e hena 2026
	CHECK (cal.IsHoliday (Date (2026, 4, 6)));
	CHECK (cal.IsHoliday (Date (2026, 4, 13)));
	// Bajramet 2026
	CHECK (cal.IsHoliday (Date (2026, 3, 20)));
	CHECK (cal.IsHoliday (Date (2026, 5, 27)));
	// 2025: Fitr 30 mars (e diel) -> 31 mars
	CHECK (cal.IsHoliday (Date (2025, 3, 31)));
	// 2027: 1 maj (e shtune) -> 3 maj eshte Pashket Ortodokse -> 4 maj
	CHECK (cal.IsHoliday (Date (2027, 5, 3)));
	CHECK (cal.IsHoliday (Date (2027, 5, 4)));
	// dite pune
	CHECK (cal.IsWorkingDay (Date (2026, 10, 19)));
	CHECK (!cal.IsWorkingDay (Date (2026, 10, 17)));
	// 10 dite pune nga 2026-05-04 (e hene): 4-8, 12-15 (11 feste), 18 => 18 maj
	CHECK (cal.FinishDate (Date (2026, 5, 4), 10) == Date (2026, 5, 18));
	const int holidays2026 = static_cast<int> (cal.HolidaysOfYear (2026).size ());
	CHECK (holidays2026 == 12);
	// dite pune ne vitin 2026: 261 dite te javes - festat ne dite te javes
	CHECK (cal.CountWorkingDays (Date (2026, 1, 1), Date (2026, 12, 31)) == 261 - 12);
}

static void TestPlan (const Catalog& cat)
{
	std::printf ("Plani dinamik\n");
	PlanParameters p;
	p.start = Date (2026, 11, 2);
	p.grossArea = 420.0;
	p.floorsAbove = 3;
	p.floorsBelow = 1;
	KosovoCalendar cal;
	cal.LoadRules (cat.Holidays ());
	DynamicPlan::ConfigureCalendar (cal, p);
	std::vector<PlanTask> tasks = DynamicPlan::FromTemplate (cat.PlanTemplate (), p);
	CHECK (tasks.size () > 20);
	std::string err = DynamicPlan::Schedule (tasks, cal, p.start);
	CHECK (err.empty ());
	if (!err.empty ()) std::printf ("  %s\n", err.c_str ());
	bool anyCritical = false;
	for (const PlanTask& t : tasks) {
		if (t.critical) anyCritical = true;
		CHECK (t.es <= t.ef);
		if (t.duration > 0) {
			CHECK (cal.IsWorkingDay (t.es, t.weatherSensitive));
			CHECK (cal.IsWorkingDay (t.ef, t.weatherSensitive));
		}
		if (t.weatherSensitive && t.duration > 0) {
			CHECK (!(t.es.m == 1 || (t.es.m == 12 && t.es.d >= 15)));
		}
	}
	CHECK (anyCritical);
	CHECK (p.start < DynamicPlan::ProjectFinish (tasks));

	// pa bodrum: detyrat e bodrumit hiqen dhe varesite trashegohen
	PlanParameters p2 = p;
	p2.floorsBelow = 0;
	std::vector<PlanTask> t2 = DynamicPlan::FromTemplate (cat.PlanTemplate (), p2);
	CHECK (t2.size () < tasks.size ());
	CHECK (DynamicPlan::Schedule (t2, cal, p2.start).empty ());

	// cikel
	std::vector<PlanTask> cyc (2);
	cyc[0].id = "A"; cyc[0].links.push_back ({ "B", "FS", 0 });
	cyc[1].id = "B"; cyc[1].links.push_back ({ "A", "FS", 0 });
	CHECK (!DynamicPlan::Schedule (cyc, cal, p.start).empty ());
}

static void TestPhysics (const Catalog& cat)
{
	std::printf ("Fizika e nderteses\n");
	// muri: llac 2cm (0.87), bllok 25cm (0.40), EPS 10cm (0.038), llac armues 0.5cm(0.8) + dekorativ 0.5 (0.7)
	CHECK_NEAR (BuildingPhysics::SaturationPressure (20.0), 2337.0, 3.0);
	CHECK_NEAR (BuildingPhysics::SaturationPressure (-10.0), 260.0, 2.0);

	int compliant = 0, total = 0;
	for (const Composite& c : cat.Composites ()) {
		const UResult u = BuildingPhysics::ComputeU (c, cat.UMax (c.umaxKey));
		const GlaserResult g = BuildingPhysics::Glaser (c, cat.GlaserClimateFor ("prishtine"));
		++total;
		if (u.compliant) ++compliant;
		std::printf ("  %-6s U=%.3f  Umax=%.2f  %s  %s  m=%.0f kg/m2  kond=%.3f\n", c.code.c_str (), u.u, u.umax,
					 u.compliant ? "OK " : "JO ", g.condensation ? (g.ok ? "kond(ok)" : "KOND!") : "-", u.arealMass, g.condensedKgM2);
		CHECK (u.u > 0.05 && u.u < 6.0);
		CHECK (c.TotalThickness () > 0.0);
		CHECK (g.ok);
	}
	CHECK (compliant == total);
}

static void TestSolar (const Catalog& cat)
{
	std::printf ("Dielli\n");
	Site s = cat.SiteFor ("prishtine");
	SunDay jun = Solar::Day (s, Date (2026, 6, 21));
	CHECK_NEAR (jun.noonAltitude, 90.0 - s.latitude + 23.44, 0.6);
	CHECK_NEAR (jun.solarNoon, 12.62, 0.06);
	CHECK_NEAR (jun.dayLength, 15.15, 0.2);
	CHECK (jun.dst);
	SunDay dec = Solar::Day (s, Date (2026, 12, 21));
	CHECK_NEAR (dec.noonAltitude, 90.0 - s.latitude - 23.44, 0.6);
	CHECK (!dec.dst);
	CHECK_NEAR (dec.dayLength, 9.2, 0.25);
	const SunPosition noon = Solar::Position (s, Date (2026, 6, 21), jun.solarNoon);
	CHECK_NEAR (noon.azimuth, 180.0, 1.0);
	const double south = Solar::FacadeSunHours (s, Date (2026, 3, 21), 180.0);
	const double north = Solar::FacadeSunHours (s, Date (2026, 12, 21), 0.0);
	CHECK (south > 9.0 && south < 12.5);
	CHECK (north < 0.1);
	std::printf ("  21.06 lindja %s perendimi %s  21.12 lindja %s perendimi %s\n",
				 Solar::FormatHour (jun.sunrise).c_str (), Solar::FormatHour (jun.sunset).c_str (),
				 Solar::FormatHour (dec.sunrise).c_str (), Solar::FormatHour (dec.sunset).c_str ());
}

static void TestBoq (const Catalog& cat)
{
	std::printf ("Paramasa dhe parallogaria\n");
	CHECK (cat.Prices ()["items"].Size () > 60);
	CHECK (BillOfQuantities::Money (1234567.891) == "1.234.567,89");
	CHECK (BillOfQuantities::Money (0.5) == "0,50");
	CHECK (BillOfQuantities::Money (999.999) == "1.000,00");
	Json::Value model = Json::Value::Parse (R"({
		"stories": [ {"index": 0, "name": "P", "level": 0} ],
		"zones": [ {"story": 0, "name": "Dhoma", "area": 80.0}, {"story": 0, "name": "Banjo", "area": 5.0} ],
		"openings": [ {"kind": "window", "width": 1.2, "height": 1.5, "story": 0}, {"kind": "door", "type": "Derë hyrëse", "width": 1.0, "height": 2.1, "story": 0},
					  {"kind": "door", "type": "Door", "width": 0.9, "height": 2.1, "story": 0} ],
		"objects": [ {"type": "WC"}, {"type": "Lavaman"}, {"type": "Divan"} ],
		"composites": [ {"code": "MJ-001", "area": 100.0}, {"code": "TH-001", "area": 90.0}, {"code": "XX-99", "area": 3.0} ],
		"elements": { "E:column:v": 2.0 } })");
	Json::Value project = Json::Value::Parse (R"({"bts": 100})");
	std::vector<std::string> notes;
	std::map<std::string, std::set<std::string>> src;
	auto q = BillOfQuantities::ModelQuantities (cat, model, project, &src, &notes);
	CHECK_NEAR (q["L:EPS-F:MJ:a"], 100.0, 1e-9);
	CHECK_NEAR (q["L:EPS-F:MJ:v"], 10.0, 1e-9);			// 100 m2 x 10 cm
	CHECK_NEAR (q["L:BET-AR:TH:v"], 36.0, 1e-9);		// 90 m2 x 40 cm
	CHECK_NEAR (q["L:LLA-GC:*:a"], 100.0, 1e-9);
	CHECK_NEAR (q["Z:wet:a"], 5.0, 1e-9);
	CHECK_NEAR (q["O:window:a"], 1.8, 1e-9);
	CHECK_NEAR (q["O:door:ext:n"], 1.0, 1e-9);
	CHECK_NEAR (q["O:door:int:n"], 1.0, 1e-9);
	CHECK_NEAR (q["I:sanitary:n"], 2.0, 1e-9);
	CHECK_NEAR (q["GJ"], 90.0, 1e-9);
	CHECK_NEAR (q["EXC:v"], 90.0 * 1.15, 1e-6);
	CHECK (src["L:EPS-F:MJ:a"].count ("MJ-001") == 1);
	CHECK (notes.size () == 1);							// XX-99 mungon ne katalog

	BoqOptions opt;
	opt.overrides.Set ("3.07", 2.0);
	BoqResult r = BillOfQuantities::Compute (cat, model, project, opt);
	const BoqLine* eps = nullptr; const BoqLine* rebar = nullptr; const BoqLine* found = nullptr;
	for (const BoqGroup& g : r.groups) for (const BoqLine& l : g.lines) {
		if (l.code == "10.01") eps = &l;
		if (l.code == "3.07") rebar = &l;
		if (l.code == "3.02") found = &l;
	}
	CHECK (eps != nullptr && found != nullptr && rebar != nullptr);
	if (eps) { CHECK_NEAR (eps->thicknessCm, 10.0, 1e-9); CHECK_NEAR (eps->price, 26.0 + 1.2 * 10.0, 1e-9); CHECK_NEAR (eps->value, 3800.0, 1e-6); }
	if (found) CHECK_NEAR (found->qty, 36.0, 1e-9);
	if (rebar) { CHECK_NEAR (rebar->qty, 36.0 * 90 + 2.0 * 160, 1e-9); CHECK (rebar->overridden); CHECK_NEAR (rebar->price, 2.0, 1e-12); }
	double sum = 0.0;
	for (const BoqGroup& g : r.groups) { double gs = 0.0; for (const BoqLine& l : g.lines) gs += l.value; CHECK_NEAR (g.total, gs, 0.01); sum += g.total; }
	CHECK_NEAR (r.works, sum, 0.01);
	CHECK_NEAR (r.net, r.works * 1.05, 0.02);
	CHECK_NEAR (r.total, r.net * 1.18, 0.02);
	CHECK_NEAR (r.perM2, r.net / 100.0, 0.01);
	auto outs = Reports::QuantitiesAndCost (cat, project, Json::Value::MakeObject (), model, opt);
	CHECK (outs.size () == 5);
	CHECK (outs[0].fileName.find (".xlsx") != std::string::npos && outs[0].content.compare (0, 2, "PK") == 0);
	CHECK (outs[0].content.find ("REKAPITULIMI") != std::string::npos);
	CHECK (outs[0].content.find ("<f>ROUND(D") != std::string::npos);		// formula te gjalla
	CHECK (outs[1].content.find ("Rekapitulimi") != std::string::npos);
	CHECK (outs[3].content.find ("3.800,00") == std::string::npos);	// paramasa per ofertim pa cmime
	CHECK (outs[1].content.find ("3.800,00") != std::string::npos);
	CHECK (outs[4].fileName.find ("ofertim.xlsx") != std::string::npos);
	std::printf ("  punimet %s EUR, gjithsej me TVSH %s EUR\n", BillOfQuantities::Money (r.works).c_str (), BillOfQuantities::Money (r.total).c_str ());
}

static void TestStructure (const Catalog& cat)
{
	std::printf ("Struktura: blloqet, hyrjet, njesite\n");
	const std::vector<Pt> sq = { { 0, 0 }, { 10, 0 }, { 10, 10 }, { 0, 10 } };
	CHECK (Geo::PointInPolygon (sq, 5, 5));
	CHECK (!Geo::PointInPolygon (sq, 15, 5));
	CHECK_NEAR (Geo::Area (sq), 100.0, 1e-9);
	CHECK (Structure::ZoneRole (u8"Hyrja", "") == "room");			// hyrja e nje banese mbetet dhome
	CHECK (Structure::ZoneRole ("Hyrja H1", "") == "entrance");
	CHECK (Structure::ZoneRole ("Blloku B1", "") == "block");
	CHECK (Structure::ZoneRole ("Banesa", "") == "unit");
	CHECK (Structure::ZoneRole ("X", u8"ARBS Nj\u00ebsia") == "unit");
	CHECK (Structure::ZoneRole (u8"Dhoma e gjumit", "") == "room");
	CHECK (Structure::IsBedroom (u8"Dhoma e f\u00ebmij\u00ebve"));
	CHECK (!Structure::IsBedroom ("Dhoma e ndenjes"));
	CHECK (Structure::OuterKind (u8"Lozh\u00eb") == "lozhe");
	const std::vector<int> fl = Structure::ParseFloors ("1-3, 5");
	CHECK (fl.size () == 4 && fl[0] == 1 && fl[3] == 5);
	const std::vector<int> fp = Structure::ParseFloors ("P,1");
	CHECK (fp.size () == 2 && fp[0] == 0);

	const Json::Value model = Json::Value::Parse (kComplexModel);
	Json::Value project = Json::Value::Parse (R"({"nr": "2026-030", "faza_kodi": "PKR", "koef_ballkon": 0.5})");
	const StructureOptions so = Structure::OptionsFromProject (project);
	CHECK (so.sharedBasement && so.coefficientsSet);
	const auto parts = Structure::SplitModel (model, so);
	CHECK (parts.size () == 3);
	if (parts.size () == 3) {
		CHECK (parts[0].first == "B1" && parts[1].first == "B2" && parts[2].first == "PB");
		CHECK (parts[2].second["zones"].Size () == 1);	// garazha
		CHECK (parts[0].second["openings"].Size () == 15);
	}
	const Json::Value units = Structure::Units (model, so)["units"];
	CHECK (units.Size () == 10);
	int flats = 0;
	for (const Json::Value& u : units.AsArray ()) {
		if (u.GetString ("kind") != "banesa") continue;
		++flats;
		CHECK (u.GetString ("structure") == "2+1");
		CHECK_NEAR (u.GetNumber ("net"), 65.0 + 3.0, 1e-9);
		CHECK_NEAR (u.GetNumber ("commonShare"), 36.0 * 68.0 / (180.0 + 4 * 68.0), 0.01);
	}
	CHECK (flats == 8);

	Json::Value manual = Json::Value::Parse (u8R"({"types": [{"code": "A", "kind": "banesa", "name": "Banesa tip A",
		"rooms": [{"name": "Q\u00ebndrimi ditor", "area": 24}, {"name": "Kuzhina", "area": 9}, {"name": "Dhoma e gjumit", "area": 14}, {"name": "Banjo", "area": 5}, {"name": "Tualet", "area": 2}, {"name": "Depo", "area": 2}, {"name": "Ballkon", "area": 6}]}],
		"placements": [{"type": "A", "block": "B1", "entrance": "H1", "floors": "1-7", "perFloor": 4}], "common": {"B1": 140}})");
	const Json::Value mu = Structure::Units (Json::Value::Parse ("{}"), so, manual);
	CHECK (mu.GetString ("source") == "manual");
	CHECK (mu["units"].Size () == 28);
	if (mu["units"].Size () == 28) {
		CHECK (mu["units"][27].GetString ("number") == "B1-H1-28");
		CHECK (mu["units"][0].GetString ("structure") == "1+1");
		CHECK_NEAR (mu["units"][0].GetNumber ("net"), 56.0 + 3.0, 1e-9);
		CHECK_NEAR (mu["units"][0].GetNumber ("commonShare"), 5.0, 1e-6);
	}

	// paramasa sipas blloqeve
	BoqOptions opt;
	const auto bp = BillOfQuantities::ComputeParts (cat, model, project, opt);
	CHECK (bp.size () == 3);
	double sum = 0.0;
	for (const auto& p : bp) sum += p.second.total;
	const Json::Value pj = BillOfQuantities::PartsToJson (bp, model);
	CHECK (pj.GetBool ("multi"));
	CHECK_NEAR (pj["total"].GetNumber ("total"), sum, 0.05);
	if (bp.size () == 3) {
		CHECK (bp[0].second.quantities.at ("EXC:v") == 0.0);		// germimi eshte te pjesa e perbashket
		CHECK (bp[2].second.quantities.at ("EXC:v") > 0.0);
	}
	const auto outs = Reports::QuantitiesAndCost (cat, project, Json::Value::MakeObject (), model, opt);
	CHECK (outs.size () == 8);
	CHECK (outs[0].content.find ("name=\"Rekapitulimi\"") != std::string::npos);
	CHECK (outs[0].content.find ("'!F") != std::string::npos);			// referenca ne fletet e blloqeve
	CHECK (outs[1].content.find ("Rekapitulimi i projektit sipas blloqeve") != std::string::npos);
	CHECK (outs[1].content.find ("Kostoja sipas nj") != std::string::npos);
	const auto us = Reports::UnitSchedule (project, Json::Value::MakeObject (), model);
	CHECK (us.size () == 3 && us[0].content.find ("B1-H1-4") != std::string::npos);
	CHECK (!Reports::BlocksChapter (project, model).empty ());

	// plani dinamik sipas blloqeve
	PlanParameters p;
	p.start = Date (2027, 3, 1);
	p.grossArea = 1000.0;
	p.floorsAbove = 3;
	p.floorsBelow = 1;
	KosovoCalendar cal;
	cal.LoadRules (cat.Holidays ());
	DynamicPlan::ConfigureCalendar (cal, p);
	std::vector<PlanBlock> blocks = { { "B1", "Blloku B1", 900.0, 3, 0 }, { "B2", "Blloku B2", 900.0, 3, 0 } };
	std::vector<PlanTask> tasks = DynamicPlan::FromTemplateMulti (cat.PlanTemplate (), p, blocks, true, 20);
	CHECK (DynamicPlan::Schedule (tasks, cal, p.start).empty ());
	const PlanTask* k1 = nullptr; const PlanTask* k2 = nullptr; const PlanTask* fin = nullptr; const PlanTask* f1 = nullptr; const PlanTask* f2 = nullptr;
	int germ = 0;
	for (const PlanTask& t : tasks) {
		if (t.id == "B1:konstr") k1 = &t;
		if (t.id == "B2:konstr") k2 = &t;
		if (t.id == "pastrimi") fin = &t;
		if (t.id == "B1:dyert_b") f1 = &t;
		if (t.id == "B2:dyert_b") f2 = &t;
		if (t.id.find ("germimi") != std::string::npos) ++germ;
	}
	CHECK (k1 && k2 && fin && f1 && f2);
	CHECK (germ == 1);		// germimi i perbashket nje here
	if (k1 && k2) CHECK (cal.CountWorkingDays (k1->es, k2->es) >= 20);
	if (fin && f1 && f2) CHECK (f1->ef < fin->es && f2->ef < fin->es);
	const auto plan = Reports::DynamicPlanReport (project, Json::Value::MakeObject (), tasks, cal, p);
	CHECK (plan[0].content.find ("Rekapitulimi sipas blloqeve") != std::string::npos);
	std::printf ("  pjeset %zu, njesite %u, paramasa gjithsej %s EUR, plani %s - %s\n", bp.size (), static_cast<unsigned> (units.Size ()),
				 BillOfQuantities::Money (sum).c_str (), tasks.front ().es.ToAlb ().c_str (), DynamicPlan::ProjectFinish (tasks).ToAlb ().c_str ());
}

static std::string Hex (const std::string& h)
{
	std::string o;
	for (size_t i = 0; i + 1 < h.size (); i += 2) o.push_back (static_cast<char> (std::stoi (h.substr (i, 2), nullptr, 16)));
	return o;
}

static void TestRevision ()
{
	std::printf ("Versionet\n");
	Json::Value h = Json::Value::MakeObject ();
	const Json::Value empty = Json::Value::MakeObject ();
	const Json::Value a = Json::Value::Parse (R"({"emri":"Shtepi","nr":"2026-014","paramasa":{"items":{}}})");
	const Json::Value b = Json::Value::Parse (R"({"emri":"Shtepi B","nr":"2026-014","paramasa":{"items":{}},"bts":120})");
	// ruajtja e pare (pa gjendje te meparshme) nuk krijon version
	h = Revision::Push (h, "project", empty, a, "ruajtja e pare", "A. Arkitekti", "2026-12-24 10:00");
	CHECK (Revision::List (h).Size () == 0);
	// e njejta gjendje: pa version
	h = Revision::Push (h, "project", a, a, "pa ndryshim", "A. Arkitekti", "2026-12-24 10:01");
	CHECK (Revision::List (h).Size () == 0);
	h = Revision::Push (h, "project", a, b, "Profili", "A. Arkitekti", "2026-12-24 10:02");
	const Json::Value list = Revision::List (h);
	CHECK (list.Size () == 1);
	CHECK (list[static_cast<size_t> (0)].GetInt ("id") == 1 && list[0].GetString ("reason") == "Profili");
	CHECK (list[0]["keys"].Size () == 2);		// bts (i shtuar) dhe emri (i ndryshuar)
	CHECK (list[static_cast<size_t> (0)].Has ("data") == false);
	const Json::Value* e = Revision::Find (h, 1);
	CHECK (e != nullptr && (*e)["data"].GetString ("emri") == "Shtepi");
	CHECK (Revision::Find (h, 99) == nullptr);
	// kufiri: 30 versione per lloj, me i riu i pari; llojet e tjera nuk preken
	h = Revision::Push (h, "plan", a, b, "Plani", "", "2026-12-24 10:03");
	for (int i = 0; i < 40; ++i) {
		Json::Value x = a; x.Set ("i", i);
		Json::Value y = a; y.Set ("i", i + 1);
		h = Revision::Push (h, "project", x, y, "hapi", "", "2026-12-24 11:00");
	}
	CHECK (Revision::List (h, "project").Size () == Revision::kLimitPerKind);
	CHECK (Revision::List (h, "plan").Size () == 1);
	const Json::Value pl = Revision::List (h, "project");
	CHECK (pl[static_cast<size_t> (0)].GetInt ("id") > pl[static_cast<size_t> (1)].GetInt ("id"));
	CHECK (Revision::ChangedKeys (a, a).empty ());
}

static bool HasTask (const std::vector<PlanTask>& ts, const std::string& id, std::string* name = nullptr)
{
	for (const PlanTask& t : ts) if (t.id == id) { if (name) *name = t.name; return true; }
	return false;
}

static void TestModelBased (const Catalog& cat)
{
	std::printf ("Vetem cfare ka modeli (fizika, pershkrimi, plani)\n");
	// modeli: mure MJ-001 (ETICS), pllake DY-002 (jo e mbeshtjellesit? ka umax), kulm i rrafshet KR-001, pa shkalle, pa kulm te pjerret
	Json::Value model = Json::Value::Parse (R"({
		"composites": [ { "code": "MJ-001", "name": "MJ-001 Mur", "area": 120.0 },
		                { "code": "KR-001", "name": "KR-001 Kulm", "area": 80.0 },
		                { "code": "MB-002", "name": "MB-002 Ndares", "area": 40.0 } ],
		"elements": { "E:slab:conc:v": 12.0 },
		"openings": [ { "kind": "window" } ],
		"zones": [] })");
	ModelFeatures f = ModelFeatures::FromModel (model);
	CHECK (f.known);
	CHECK (f.Has ("facade") && f.Has ("facade:etics") && !f.Has ("facade:vent"));
	CHECK (f.Has ("roof:flat") && !f.Has ("roof:pitched"));
	CHECK (!f.Has ("stairs") && f.Has ("windows") && !f.Has ("doors"));

	// fizika: vetem kompozitat e mbeshtjellesit qe jane ne model (MB-002 jo, asgje nga katalogu)
	const std::vector<std::string> phys = Reports::PhysicsComposites (cat, model, {});
	CHECK (phys.size () == 2);
	CHECK (std::find (phys.begin (), phys.end (), "MJ-001") != phys.end ());
	CHECK (std::find (phys.begin (), phys.end (), "MB-002") == phys.end ());
	// kod i zgjedhur qe nuk eshte ne model -> nuk merret
	CHECK (Reports::PhysicsComposites (cat, model, { "MJ-005" }).empty ());
	CHECK (Reports::PhysicsComposites (cat, model, { "KR-001" }).size () == 1);
	// pa kompozita ne model -> asgje (jo i gjithe katalogu) dhe elaborati nuk krijohet
	Json::Value empty = Json::Value::MakeObject ();
	CHECK (Reports::PhysicsComposites (cat, empty, {}).empty ());
	CHECK (Reports::BuildingPhysics (cat, Json::Value::MakeObject (), Json::Value::MakeObject (), empty, {}).empty ());
	const auto ph = Reports::BuildingPhysics (cat, Json::Value::MakeObject (), Json::Value::MakeObject (), model, {});
	CHECK (!ph.empty ());
	if (!ph.empty ()) {
		CHECK (ph[0].content.find ("MJ-001") != std::string::npos);
		CHECK (ph[0].content.find ("MJ-005") == std::string::npos);
		CHECK (ph[0].content.find ("KP-001") == std::string::npos);
	}
	// pershkrimi teknik: vetem kompozitat e modelit
	const ReportOutput td = Reports::TechnicalDescription (cat, Json::Value::MakeObject (), Json::Value::MakeObject (), model);
	CHECK (td.content.find ("MJ-001") != std::string::npos);
	CHECK (td.content.find ("MJ-002") == std::string::npos);
	CHECK (td.content.find ("KP-002") == std::string::npos);
	Json::Value noOpen = model;
	noOpen.Set ("openings", Json::Value::MakeArray ());
	const ReportOutput td2 = Reports::TechnicalDescription (cat, Json::Value::MakeObject (), Json::Value::MakeObject (), noOpen);
	CHECK (td2.content.find ("PVC/alumin") == std::string::npos);

	// plani: pa kulm te pjerret, pa shkalle, pa dyer te brendshme; fasada ETICS; kulmi i rrafshet
	PlanParameters p;
	p.start = Date (2027, 3, 1);
	p.floorsAbove = 2;
	p.model = f;
	std::vector<PlanTask> ts = DynamicPlan::FromTemplate (cat.PlanTemplate (), p);
	std::string nm;
	CHECK (!HasTask (ts, "kulmi"));
	CHECK (!HasTask (ts, "shkallet"));
	CHECK (!HasTask (ts, "dyert_b"));
	CHECK (HasTask (ts, "fasada", &nm) && nm == u8"Fasada termike (ETICS)");
	CHECK (HasTask (ts, "mbulesa", &nm) && nm.find (u8"rrafsh\u00ebt") != std::string::npos);
	CHECK (HasTask (ts, "dritaret"));
	// varesite e detyrave te hequra trashegohen (mbulesa -> konstr)
	for (const PlanTask& t : ts) if (t.id == "mbulesa") { CHECK (t.links.size () == 1 && t.links[0].predecessor == "konstr"); }
	KosovoCalendar cal;
	cal.LoadRules (cat.Holidays ());
	DynamicPlan::ConfigureCalendar (cal, p);
	CHECK (DynamicPlan::Schedule (ts, cal, p.start).empty ());
	const std::vector<PlanExclusion> ex = DynamicPlan::Excluded (cat.PlanTemplate (), p);
	bool exRoof = false, exStairs = false;
	for (const PlanExclusion& e : ex) { if (e.id == "kulmi") exRoof = !e.reason.empty (); if (e.id == "shkallet") exStairs = true; }
	CHECK (exRoof && exStairs);
	p.excluded = ex;
	const auto rep = Reports::DynamicPlanReport (Json::Value::MakeObject (), Json::Value::MakeObject (), ts, cal, p);
	CHECK (!rep.empty () && rep[0].content.find ("nuk ekzistojn") != std::string::npos);

	// fasade e ventiluar + kulm i pjerret + shkalle
	Json::Value m2 = Json::Value::Parse (R"({ "composites": [ { "code": "MJ-005", "area": 50 }, { "code": "KP-001", "area": 90 } ],
		"elements": { "E:stair:n": 2, "E:slab:conc:roof:a": 100 }, "openings": [ { "kind": "door" } ] })");
	PlanParameters p2 = p;
	p2.model = ModelFeatures::FromModel (m2);
	CHECK (p2.model.Has ("roof:pitched") && !p2.model.Has ("roof:flat"));
	std::vector<PlanTask> t2 = DynamicPlan::FromTemplate (cat.PlanTemplate (), p2);
	CHECK (HasTask (t2, "kulmi") && HasTask (t2, "shkallet") && HasTask (t2, "dyert_b"));
	CHECK (HasTask (t2, "fasada", &nm) && nm == "Fasada e ventiluar");

	// pa model (nuk eshte lexuar): asgje nuk hiqet
	PlanParameters p3 = p;
	p3.model = ModelFeatures ();
	std::vector<PlanTask> t3 = DynamicPlan::FromTemplate (cat.PlanTemplate (), p3);
	CHECK (HasTask (t3, "kulmi") && HasTask (t3, "shkallet") && HasTask (t3, "fasada", &nm));
	CHECK (nm == u8"Fasada termike (ETICS) / fasada e ventiluar");
	CHECK (DynamicPlan::Excluded (cat.PlanTemplate (), p3).empty ());

	// kompozite jo-ARBS ne kulm: kulmi mbetet
	Json::Value m4 = Json::Value::Parse (R"({ "unknownComposites": [ { "name": "Kulmi im", "area": 60, "usage": "roof" } ], "elements": { "E:wall:mas:a": 100 } })");
	ModelFeatures f4 = ModelFeatures::FromModel (m4);
	CHECK (f4.Has ("roof:pitched") && f4.Has ("facade") && !f4.Has ("openings"));
}

static void TestI18n (const Catalog& cat)
{
	std::printf ("Gjuhet (en-US, de-DE)\n");
	CHECK (cat.I18n ()["en-US"].IsObject ());
	CHECK (cat.I18n ()["de-DE"].IsObject ());
	CHECK (cat.Translate ("sq-AL", "Paramasa") == "Paramasa");
	CHECK (cat.Translate ("en-US", "Rreth ARBS Studio") == "About ARBS Studio");
	CHECK (cat.Translate ("de-DE", "Rreth ARBS Studio") == u8"\u00dcber ARBS Studio");
	CHECK (cat.Translate ("fr-FR", "Paramasa") == "Paramasa");
	CHECK (cat.Translate ("en-US", "Tekst qe nuk ekziston") == "Tekst qe nuk ekziston");
	// cdo artikull i menyse ka perkthim ne te dy gjuhet (menyja e Archicad-it perkthehet me SetMenuItemText)
	int missing = 0;
	for (const char* lang : { "en-US", "de-DE" }) {
		if (cat.Translate (lang, "Paleta ARBS Studio") == "Paleta ARBS Studio") ++missing;
		for (const Json::Value& g : cat.Menu ()["groups"].AsArray ()) {
			if (!cat.I18n ()[lang][g.GetString ("name")].IsString ()) { ++missing; std::printf ("  pa perkthim (%s): %s\n", lang, g.GetString ("name").c_str ()); }
			for (const Json::Value& it : g["items"].AsArray ()) {
				const std::string n = it.GetString ("name");
				if (n == "-" || n == "QA/QC") continue;
				if (!cat.I18n ()[lang][n].IsString ()) { ++missing; std::printf ("  pa perkthim (%s): %s\n", lang, n.c_str ()); }
			}
		}
	}
	CHECK (missing == 0);
}

static void TestV07 (const Catalog& catIn)
{
	std::printf ("v0.7: izolimi, myku, urat termike, kompozitat e zyres\n");
	Catalog cat = catIn;
	const Composite* mj = cat.FindComposite ("MJ-001");
	CHECK (mj != nullptr);
	if (mj == nullptr) return;
	CHECK (Insulation::InsulationLayer (*mj) == 2);
	const Json::Value prices = cat.Prices ();
	const InsulationResult r = Insulation::Calculate (cat, *mj, 0.25, 100.0, { "EPS-F", "EPS-G", "XPS", "MW-F" }, 2.0, prices, Json::Value::MakeObject ());
	CHECK (r.options.size () == 4);
	for (const InsulationOption& o : r.options) {
		CHECK (o.u <= 0.25 + 1e-9);
		CHECK (std::fmod (o.thickness * 100.0 + 1e-6, 2.0) < 1e-3);	// hapi 2 cm
		// me 2 cm me pak nuk arrihet U
		CHECK (1.0 / (r.rOthers + (o.thickness - 0.02) / o.lambda) > 0.25);
	}
	CHECK (r.options[1].thickness < r.options[0].thickness);	// grafiti (0.031) me i holle se EPS-F (0.038)
	CHECK (r.options[0].hasPrice && r.options[0].priceCode == "10.01");
	CHECK_NEAR (r.options[0].priceM2, 26.0 + 1.2 * r.options[0].thickness * 100.0, 1e-6);
	CHECK (!r.options[1].hasPrice);	// EPS-G nuk ka pozicion ne liste: pa cmim te shpikur
	// cmimi i zyres zevendeson cmimin baze
	Json::Value office = Json::Value::MakeObject ();
	office.Set ("10.01", 30.0);
	const InsulationResult r2 = Insulation::Calculate (cat, *mj, 0.25, 100.0, { "EPS-F" }, 1.0, prices, office);
	CHECK_NEAR (r2.options[0].priceM2, 30.0 + 1.2 * r2.options[0].thickness * 100.0, 1e-6);
	CHECK_NEAR (r2.options[0].volume, 100.0 * r2.options[0].thickness, 1e-9);

	// myku: muri i izoluar ka fRsi te larte; pllaka pa izolim (TH-002) me te ulet
	const MouldResult m1 = Insulation::Mould (*mj, 20.0, 0.5, -10.0);
	CHECK (m1.ok && m1.fRsi > 0.9);
	CHECK (m1.fRsiMin > 0.5 && m1.fRsiMin < 0.8);
	CHECK_NEAR (m1.thetaSi, -10.0 + m1.fRsi * 30.0, 1e-9);
	// theta_si,min: ps(theta) = 0,5*ps(20)/0,8
	CHECK_NEAR (BuildingPhysics::SaturationPressure (m1.thetaSiMin), 0.5 * BuildingPhysics::SaturationPressure (20.0) / 0.8, 0.5);
	const Composite* th = cat.FindComposite ("TH-002");
	if (th) { const MouldResult m2 = Insulation::Mould (*th, 20.0, 0.5, -10.0); CHECK (m2.fRsi < m1.fRsi); }

	// urat termike
	CHECK (cat.ThermalBridges ()["junctions"].Size () >= 8);
	Json::Value model = Json::Value::Parse (R"({ "openings": [ { "width": 1.2, "height": 1.5 }, { "width": 1.0, "height": 2.1 } ], "elements": { "E:roof:eaves:l": 40 } })");
	const Json::Value len = Insulation::DefaultLengths (cat.ThermalBridges (), model, 100.0, 9.0, 3, false);
	CHECK_NEAR (len.GetNumber ("W"), 2.0 * (1.2 + 1.5) + 2.0 * (1.0 + 2.1), 0.05);
	CHECK_NEAR (len.GetNumber ("GF"), 40.0, 1e-9);
	CHECK_NEAR (len.GetNumber ("IF"), 80.0, 1e-9);
	CHECK_NEAR (len.GetNumber ("RP"), 40.0, 1e-9);
	CHECK_NEAR (len.GetNumber ("C"), 36.0, 1e-9);
	Json::Value psi = Json::Value::MakeObject ();
	psi.Set ("W", 0.10);
	const Json::Value tb = Insulation::ThermalBridges (cat.ThermalBridges (), len, psi, 400.0);
	double h = 0.0;
	for (const Json::Value& row : tb["rows"].AsArray ()) h += row.GetNumber ("psi") * row.GetNumber ("length");
	CHECK_NEAR (tb.GetNumber ("hTB"), h, 1e-9);
	CHECK_NEAR (tb.GetNumber ("deltaU"), h / 400.0, 1e-9);
	CHECK_NEAR (h, 0.05 * 80 + 0.10 * len.GetNumber ("W") + 0.30 * 40 + 0.10 * 40 - 0.05 * 36, 1e-6);

	// elaborati i fizikes: myku dhe urat termike
	{
		Json::Value pm = Json::Value::Parse (R"({ "composites": [ { "code": "MJ-001", "area": 200 }, { "code": "KR-001", "area": 100 } ], "openings": [ { "kind": "window", "width": 1.2, "height": 1.4 } ], "stories": [ { "index": 0 }, { "index": 1 } ] })");
		Json::Value pp = Json::Value::Parse (R"({ "gjurma": 100, "lartesia": 7 })");
		const auto ph = Reports::BuildingPhysics (cat, pp, Json::Value::MakeObject (), pm, {});
		CHECK (!ph.empty () && ph[0].content.find ("EN ISO 13788") != std::string::npos && ph[0].content.find ("EN ISO 14683") != std::string::npos);
		CHECK (!ph.empty () && ph[0].content.find ("Pa rrezik") != std::string::npos);
	}

	// kompozitat e zyres: kod i ri dhe shtresa me renditje ndertimi
	Json::Value extra = Json::Value::Parse (R"([ { "code": "MJ-011", "name": "MJ-011 Mur i zyres", "usage": "wall", "umax": "mur_jashtem",
		"layers": [ { "m": "LLA-DEK", "d": 5, "finish": true, "order": 3 }, { "m": "EPS-G", "d": 140, "order": 2 }, { "m": "BLL-QER25", "d": 250, "core": true, "order": 1 } ] } ])");
	std::string err;
	CHECK (cat.MergeComposites (extra, &err));
	const Composite* z = cat.FindComposite ("MJ-011");
	CHECK (z != nullptr && z->layers.size () == 3 && z->layers[0].order == 3);
	CHECK (cat.FindComposite ("MJ-001") != nullptr);
	Json::Value bad = Json::Value::Parse (R"([ { "code": "MJ-012", "name": "x", "layers": [ { "m": "NUK-EKZISTON", "d": 10 } ] } ])");
	CHECK (!cat.MergeComposites (bad, &err));
	CHECK (cat.FindComposite ("MJ-012") == nullptr && cat.FindComposite ("MJ-011") != nullptr);
}

static void TestV08 (const Catalog& cat)
{
	std::printf ("v0.8: materialet, finimet, progresi, standardet, perputhshmeria\n");
	Json::Value model = Json::Value::Parse (R"({ "composites": [ { "code": "MJ-001", "area": 100 } ], "elements": { "E:column:v": 3.5, "E:slab:conc:v": 20, "E:slab:conc:ground:v": 8 },
		"zones": [ { "story": 0, "number": "1.01", "name": "Banjo", "area": 5, "perimeter": 9, "height": 2.6 }, { "story": 0, "number": "1.02", "name": "KUZHINA", "area": 10, "wallsSurf": 30 },
		           { "story": 1, "number": "2.01", "name": "Dhoma e gjumit", "area": 14 } ], "stories": [ { "index": 0, "name": "Përdhesa" }, { "index": 1, "name": "Kati 1" } ] })");
	const Json::Value mt = Reports::MaterialTotals (cat, model);
	bool eps = false, conc = false;
	for (const Json::Value& r : mt.AsArray ()) {
		if (r.GetString ("id") == "EPS-F") { eps = true; CHECK_NEAR (r.GetNumber ("volume"), 10.0, 1e-9); CHECK_NEAR (r.GetNumber ("area"), 100.0, 1e-9); CHECK (r.GetString ("standard") == "EN 13163"); }
		if (r.GetString ("id") == "E:conc") { conc = true; CHECK_NEAR (r.GetNumber ("volume"), 23.5, 1e-9); }	// pa dyfishimin e pllakes ne toke
	}
	CHECK (eps && conc);
	CHECK (Reports::FinishFor (cat, "Banjo 2", Json::Value::MakeObject ()).GetString ("floor").find ("R10") != std::string::npos);
	CHECK (Reports::FinishFor (cat, "KUZHINA", Json::Value::MakeObject ()).GetString ("floor").find ("gres") != std::string::npos);
	CHECK (Reports::FinishFor (cat, "Xyz", Json::Value::MakeObject ()).GetString ("floor") == cat.Finishes ()["default"].GetString ("floor"));
	Json::Value ov = Json::Value::Parse (R"({ "Banjo": { "floor": "Mozaik", "wall": "Pllaka", "ceiling": "Lyerje" } })");
	CHECK (Reports::FinishFor (cat, "Banjo", ov).GetString ("floor") == "Mozaik");
	const auto fs = Reports::FinishesSchedule (cat, Json::Value::MakeObject (), Json::Value::MakeObject (), model);
	CHECK (fs.size () == 2 && fs[0].content.find ("23,40") != std::string::npos);	// muret e banjos: 9 x 2,6
	CHECK (Reports::MaterialsSchedule (cat, Json::Value::MakeObject (), Json::Value::MakeObject (), model).size () == 2);
	CHECK (Reports::MaterialsSpecification (cat, Json::Value::MakeObject (), Json::Value::MakeObject (), model)[0].content.find ("EN 13163") != std::string::npos);

	// progresi
	PlanParameters p;
	p.start = Date (2027, 3, 1);
	KosovoCalendar cal;
	cal.LoadRules (cat.Holidays ());
	DynamicPlan::ConfigureCalendar (cal, p);
	std::vector<PlanTask> ts = DynamicPlan::FromTemplate (cat.PlanTemplate (), p);
	CHECK (DynamicPlan::Schedule (ts, cal, p.start).empty ());
	Json::Value prog = Json::Value::MakeObject ();
	Json::Value done = Json::Value::Parse (R"({ "pct": 100, "start": "2027-03-01", "finish": "2027-03-20" })");
	prog.Set (ts[0].id, done);
	const Json::Value sum = Reports::ProgressSummary (ts, prog, Date (2027, 4, 15), cal);
	CHECK (sum.GetNumber ("planned") > 0.0 && sum.GetNumber ("planned") < 100.0);
	CHECK (sum.GetNumber ("actual") > 0.0 && sum.GetNumber ("actual") < sum.GetNumber ("planned"));
	CHECK (sum.GetInt ("late") >= 1);
	CHECK (sum["rows"][static_cast<size_t> (0)].GetNumber ("planned") == 100.0);
	CHECK (Reports::ProgressSummary (ts, prog, Date (2026, 1, 1), cal).GetNumber ("planned") == 0.0);
	CHECK (Reports::ProgressReport (Json::Value::MakeObject (), Json::Value::MakeObject (), ts, prog, Date (2027, 4, 15), cal).size () == 2);

	// seksionet e redaktueshme te pershkrimit teknik
	{
		Json::Value pr = Json::Value::Parse (R"({ "pershkrimi_arkitektonik": "Objekti ka hyrje nga veriu.\nDhomat orientohen nga jugu.", "pershkrimi_konstruksionit": "Skelet b/a me themele shirit." })");
		const ReportOutput td = Reports::TechnicalDescription (cat, pr, Json::Value::MakeObject (), model);
		CHECK (td.content.find ("Objekti ka hyrje nga veriu.") != std::string::npos && td.content.find ("Dhomat orientohen nga jugu.") != std::string::npos);
		CHECK (td.content.find ("Skelet b/a me themele shirit.") != std::string::npos);
		CHECK (td.content.find ("C25/30") == std::string::npos);	// teksti i shabllonit te kap. 5 zevendesohet
	}

	// standardet dhe perputhshmeria
	const auto sl = Reports::StandardsList (cat, Json::Value::MakeObject (), Json::Value::MakeObject (), "");
	CHECK (sl[0].content.find ("EN ISO 13788") != std::string::npos && sl[0].content.find ("Ligji Nr. 04/L-110") != std::string::npos);
	CHECK (Reports::StandardsList (cat, Json::Value::MakeObject (), Json::Value::MakeObject (), "eurocode")[0].content.find ("Ligji") == std::string::npos);
	Json::Value extra = Json::Value::Parse (R"([ { "area": "Qasshmëria", "req": "Dera 1.02 ≥ 90 cm", "source": "kriter i zyrës", "value": "80 cm", "result": "ko" } ])");
	const auto cr = Reports::ComplianceReport (cat, Json::Value::MakeObject (), Json::Value::MakeObject (), model, extra);
	CHECK (cr[0].content.find ("Plotëson") != std::string::npos && cr[0].content.find ("Nuk plotëson") != std::string::npos && cr[0].content.find ("EN ISO 13788") != std::string::npos);
}

static void TestV09 (const Catalog& cat)
{
	std::printf ("v0.9: dimensionimi, qasshmeria, detajet\n");
	const Json::Value& cr = cat.Checks ();
	Json::Value model = Json::Value::Parse (R"({
		"zones": [ { "story": 0, "number": "1", "name": "Qëndrimi ditor", "area": 18.2 }, { "story": 0, "number": "2", "name": "Dhoma e gjumit", "area": 10.5 }, { "story": 0, "number": "3", "name": "Korridor", "area": 4 } ],
		"stairs": [ { "id": "SH-1", "story": 0, "riser": 0.175, "tread": 0.28, "width": 1.10 }, { "id": "SH-2", "story": 1, "riser": 0.20, "tread": 0.24, "width": 0.90 } ],
		"openings": [ { "kind": "door", "id": "D1", "story": 0, "width": 1.0 }, { "kind": "door", "id": "D2", "story": 1, "width": 0.7 }, { "kind": "window", "width": 1.2 } ],
		"composites": [ { "code": "MJ-001", "area": 300 }, { "code": "MJ-005", "area": 20 }, { "code": "DY-002", "area": 200 }, { "code": "DY-001", "area": 100 }, { "code": "KR-001", "area": 100 } ] })");
	const Json::Value rooms = Checks::Rooms (cr, model);
	CHECK (rooms.Size () == 2);	// korridori nuk ka kriter
	CHECK (rooms[static_cast<size_t> (0)].GetBool ("ok") && !rooms[static_cast<size_t> (1)].GetBool ("ok"));
	const Json::Value st = Checks::Stairs (cr, model, false);
	CHECK (st.Size () == 8);
	int bad = 0;
	for (const Json::Value& r : st.AsArray ()) if (!r.GetBool ("ok")) ++bad;
	CHECK (bad == 3);	// SH-2: h 20 > 18, b 24 < 26, gjeresia 0,90 < 1,00 (2h+b = 64 ne rregull)
	Json::Value ramps = Json::Value::Parse (R"([ { "name": "R1", "length": 6.0, "height": 0.5 }, { "name": "R2", "length": 12.0, "height": 0.6 }, { "name": "Garazhi", "kind": "vehicle", "length": 20, "height": 3.2 } ])");
	const Json::Value rr = Checks::Ramps (cr, ramps);
	CHECK (rr.Size () == 5);
	CHECK (rr[static_cast<size_t> (0)].GetBool ("ok") && rr[static_cast<size_t> (1)].GetBool ("ok"));	// 8,33 % dhe 6 m
	CHECK (rr[static_cast<size_t> (2)].GetBool ("ok") && !rr[static_cast<size_t> (3)].GetBool ("ok"));	// 5 %, por 12 m pa pushimore
	CHECK (!rr[static_cast<size_t> (4)].GetBool ("ok"));	// 16 % > 15 %
	Json::Value project = Json::Value::Parse (R"({ "parkingu": "30", "parkingu_pak": 1, "destinimi_kodi": "BK" })");
	const Json::Value ac = Checks::Accessibility (cr, model, project);
	CHECK (ac.Size () == 3);
	CHECK (ac[static_cast<size_t> (0)].GetBool ("ok"));		// hyrja 1,00 m
	CHECK (!ac[static_cast<size_t> (1)].GetBool ("ok"));	// D2 0,70 m
	CHECK (!ac[static_cast<size_t> (2)].GetBool ("ok"));	// 30 x 5 % = 2 > 1
	CHECK (Checks::IsCollective (project) && !Checks::IsCollective (Json::Value::Parse (R"({ "destinimi_kodi": "BI" })")));
	const Json::Value cmp = Checks::ComplianceRows (cr, model, project);
	CHECK (cmp.Size () == rooms.Size () + Checks::Stairs (cr, model, true).Size () + 0 + ac.Size ());
	CHECK (Checks::Report (cat, project, Json::Value::MakeObject (), model, "")[0].content.find ("Blondel") != std::string::npos);

	// detajet: vetem me kompozitat e modelit
	CHECK (Details::PickComposite (cat, model, "MJ")->code == "MJ-001");
	CHECK (Details::PickComposite (cat, model, "KP-001|KP-002") == nullptr);
	const Json::Value av = Details::Available (cat, model, "");
	std::set<std::string> ids;
	for (const Json::Value& d : av.AsArray ()) ids.insert (d.GetString ("id"));
	CHECK (ids.count ("D01") && ids.count ("D03") && ids.count ("D05") && ids.count ("D07"));
	CHECK (!ids.count ("D04") && !ids.count ("D06"));	// pa mur bodrumi dhe pa kulm te pjerret
	for (const Json::Value& d : av.AsArray ()) {
		const std::string svg = Details::Svg (cat, d, model);
		CHECK (svg.find ("<svg") == 0 && svg.find ("</svg>") != std::string::npos && svg.find ("<li>") != std::string::npos);
	}
	const auto lib = Details::Library (cat, Json::Value::MakeObject (), Json::Value::MakeObject (), model, "roof");
	CHECK (lib[0].content.find ("D05") != std::string::npos && lib[0].content.find ("D01") == std::string::npos);
	FILE* f = std::fopen ("details_sample.html", "wb");
	if (f) { const auto all = Details::Library (cat, Json::Value::MakeObject (), Json::Value::MakeObject (), model, ""); std::fwrite (all[0].content.data (), 1, all[0].content.size (), f); std::fclose (f); }
}

static void TestV10 (const Catalog& cat)
{
	std::printf ("v1.0: QA/QC\n");
	Json::Value model = Json::Value::Parse (R"({ "stories": [ { "index": 0, "name": "Përdhesa" } ],
		"zones": [ { "story": 0, "number": "1", "name": "Dhoma", "area": 12, "x": 1, "y": 1 }, { "story": 0, "number": "1", "name": "", "area": 0.2, "x": 5, "y": 1 } ],
		"walls": [ { "id": "W1", "story": 0, "x1": 0, "y1": 0, "x2": 5, "y2": 0, "t": 0.3 }, { "id": "W2", "story": 0, "x1": 5, "y1": 0, "x2": 0, "y2": 0.005, "t": 0.3 }, { "id": "W3", "story": 0, "x1": 0, "y1": 0, "x2": 0.02, "y2": 0, "t": 0.3 } ],
		"openings": [ { "kind": "window", "id": "F1", "story": 0, "x": 2, "y": 0, "width": 1.2, "height": 1.4 }, { "kind": "window", "id": "F2", "story": 0, "x": 2.005, "y": 0, "width": 1.2, "height": 1.4 } ],
		"composites": [ { "code": "TH-002", "area": 80 } ], "unknownComposites": [ { "name": "Muri im", "area": 40 } ] })");
	Json::Value project = Json::Value::Parse (R"({ "emri": "Test", "faza_kodi": "PKR" })");
	Json::Value docs = Json::Value::Parse (R"({ "T01": "2026-12-24 10:00" })");
	const Json::Value is = QaQc::Run (cat, model, project, docs, "");
	int dupW = 0, dupO = 0, shortW = 0, noName = 0, dupNum = 0, tiny = 0, unknown = 0, envelope = 0, fields = 0, missingDoc = 0, t01 = 0;
	for (const Json::Value& i : is.AsArray ()) {
		const std::string m = i.GetString ("message");
		if (m.find ("Mure të dyfishta") != std::string::npos) ++dupW;
		if (m.find ("Hapje të dyfishta") != std::string::npos) ++dupO;
		if (m.find ("shumë i shkurtër") != std::string::npos) ++shortW;
		if (m.find ("nuk ka emër") != std::string::npos) ++noName;
		if (m.find ("përsëritet") != std::string::npos) ++dupNum;
		if (m.find ("pothuajse zero") != std::string::npos) ++tiny;
		if (m.find ("pa kod ARBS") != std::string::npos) ++unknown;
		if (m.find ("mbështjellësit") != std::string::npos) ++envelope;
		if (m.find ("Fusha e projektit") != std::string::npos) ++fields;
		if (m.find ("ende nuk është gjeneruar") != std::string::npos) ++missingDoc;
		if (i.GetString ("element") == "Përshkrimi teknik" && m.find ("ende nuk") != std::string::npos) ++t01;
	}
	CHECK (dupW == 1 && dupO == 1 && shortW == 1);
	CHECK (noName == 1 && dupNum == 1 && tiny == 1 && unknown == 1);
	CHECK (envelope == 1);	// TH-002 nuk ka Umax: modeli pa kompozita te mbeshtjellesit
	CHECK (fields == static_cast<int> (QaQc::RequiredFields ().size ()) - 2);	// emri dhe faza_kodi jane plotesuar
	CHECK (missingDoc >= 2 && t01 == 0);	// T01 eshte gjeneruar; fizika dhe paramasa jo
	CHECK (QaQc::Run (cat, model, project, docs, "geometry").Size () == 3);
	const auto rep = QaQc::Report (cat, project, Json::Value::MakeObject (), is);
	CHECK (rep.size () == 2 && rep[0].content.find ("Mure të dyfishta") != std::string::npos);

	std::printf ("v1.0: PDF dhe DOCX\n");
	const std::string html = "<h1>Titulli ë ç</h1><p>Teksti <b>i trashë</b> U ≤ 0,25 λ</p><table><tr><th>A</th><th>B</th></tr><tr><td>1</td><td>2</td></tr></table><ul><li>një</li></ul>";
	const std::string pdf = Export::HtmlToPdf (html);
	CHECK (pdf.compare (0, 5, "%PDF-") == 0);
	CHECK (pdf.find ("%%EOF") != std::string::npos && pdf.find ("%%EOF") + 8 >= pdf.size ());
	const std::string docx = Export::HtmlToDocx (html);
	CHECK (docx.size () > 200 && docx.compare (0, 2, "PK") == 0);
	CHECK (docx.find ("word/document.xml") != std::string::npos);
	const Export::Doc d = Export::Parse (html);
	CHECK (d.blocks.size () >= 4);
}

static void TestV11 (const Catalog& cat)
{
	std::printf ("v1.1: emrat, trashesite, formularet, deklaratat, profilet\n");
	CHECK (Catalog::NormalizeCode ("MJ-01") == "MJ-001" && Catalog::NormalizeCode ("MN-01") == "MB-002" && Catalog::NormalizeCode ("MB-001") == "MB-001");
	CHECK (Catalog::NormalizeCode ("Mur").empty () && Catalog::NormalizeCode ("MJ-1x").empty ());
	for (const Composite& c : cat.Composites ()) CHECK (c.name.find ("ARBS") == std::string::npos && Catalog::NormalizeCode (c.code) == c.code);
	CHECK (cat.FindComposite ("MJ-001")->name == "Muri i jashtëm me termoizolim EPS");
	// trashesia me dore: EPS 10 -> 15 cm ndryshon U; katalogu i kopjuar tregon te materialet e veta
	Catalog other;
	std::string err;
	{
		Catalog tmp = cat;
		CHECK (tmp.ApplyThickness (Json::Value::Parse (R"({ "MJ-001": [5, 5, 150, 250, 20], "KR-001": [1] })"), &err));
		CHECK (tmp.FindComposite ("KR-001")->layers.size () == 9);
		other = tmp;
	}
	const Composite* mj = other.FindComposite ("MJ-001");
	CHECK (std::fabs (mj->TotalThickness () - 0.430) < 1e-9 && mj->layers[2].material == other.FindMaterial ("EPS-F"));
	CHECK (BuildingPhysics::ComputeU (*mj, 0.35).u < BuildingPhysics::ComputeU (*cat.FindComposite ("MJ-001"), 0.35).u - 0.05);
	CHECK (!other.ApplyThickness (Json::Value::Parse (R"({ "MJ-001": [5, 5, 0, 250, 20] })"), &err) && !err.empty ());
	CHECK (std::fabs (other.FindComposite ("MJ-001")->TotalThickness () - 0.430) < 1e-9);
	// kompozita e zyres me kod dhe emer te vjeter
	Catalog off = cat;
	CHECK (off.MergeComposites (Json::Value::Parse (R"([ { "code": "MJ-11", "name": "MJ-11 Mur i zyrës", "usage": "wall", "umax": "mur_jashtem", "layers": [ { "m": "EPS-F", "d": 100 }, { "m": "BLL-QER25", "d": 250, "core": true } ] } ])"), &err));
	CHECK (off.FindComposite ("MJ-011") != nullptr && off.FindComposite ("MJ-011")->name == "Mur i zyrës");
	// formularet
	const Json::Value project = Json::Value::Parse (R"({ "emri": "Shtëpi", "nr": "12", "investitori": "Arta K.", "parcela": "123-4", "sip_parceles": 500, "gjurma": 150, "bts": 400, "formularet": { "kushte": { "tel": "044", "agjent": "Jo" } }, "projektuesit_roleve": { "konstruksion": { "emri": "Ilir B.", "titulli": "Ing.", "licenca": "77" } } })");
	const Json::Value office = Json::Value::Parse (R"({ "kompania": "Zyra", "arkitekti": "Era M.", "licenca": "55" })");
	const Json::Value model = Json::Value::Parse (R"({ "zones": [ { "area": 100 }, { "area": 50.5 } ] })");
	auto value = [] (const Json::Value& form, const std::string& key) {
		for (const Json::Value& s : form["sections"].AsArray ()) for (const Json::Value& f : s["fields"].AsArray ()) if (f.GetString ("key") == key) return f.GetString ("value");
		return std::string ("?");
	};
	const Json::Value k = Permits::Form (cat, "kushte", project, office, model);
	CHECK (k["sections"].Size () == 6 && value (k, "emri") == "Arta K." && value (k, "tel") == "044" && value (k, "ishpk") == "30,0" && value (k, "isn") == "0,80");
	const Json::Value l2 = Permits::Form (cat, "leje2", project, office, model);
	CHECK (l2["sections"].Size () == 9 && value (l2, "neto") == "150,50" && value (l2, "p_kon").find ("Ilir B.") != std::string::npos && value (l2, "p_ark").find ("Era M.") != std::string::npos);
	for (const char* id : { "kushte", "leje1", "leje2", "rrenim" }) {
		const auto r = Permits::FormReport (Permits::Form (cat, id, project, office, model), project, office);
		CHECK (r.size () == 2 && r[0].content.compare (0, 2, "PK") == 0 && r[1].content.find ("Arta K.") != std::string::npos);
	}
	CHECK (Permits::Form (cat, "x", project, office, model).IsObject () == false);
	const Json::Value ds = Permits::Designers (cat, project, office);
	CHECK (Permits::DesignerDocs (ds, "vendimi", project, office).size () == 2 && Permits::DesignerDocs (ds, "deklaratat", project, office).size () == 4);
	// profilet: materialet ekzistojne, konturet kane se paku 3 pika
	CHECK (cat.Profiles ()["profiles"].Size () == 8);
	for (const Json::Value& p : cat.Profiles ()["profiles"].AsArray ())
		for (const Json::Value& q : p["parts"].AsArray ()) CHECK (cat.FindMaterial (q.GetString ("m")) != nullptr && q["p"].Size () >= 3);
}

static void TestMenu (const Catalog& cat)
{
	std::printf ("Menyja\n");
	const Json::Value& groups = cat.Menu ()["groups"];
	CHECK (groups.Size () == 17);
	static const std::set<std::string> sections = { "profile", "template", "composites", "techdesc", "boq", "physics", "insolation",
		"schedules", "plan", "license", "history", "settings", "about", "docs", "planned", "projects", "compedit", "insulation", "graphics", "favorites", "standards", "dims", "details", "qaqc", "ai", "aicfg", "exportdocs", "permits", "designers", "titleblock", "profiles" };
	int planned = 0, live = 0;
	for (size_t g = 0; g < groups.Size (); ++g) {
		const Json::Value& grp = groups[g];
		char code[4];
		std::snprintf (code, sizeof (code), "%02d", static_cast<int> (g + 1));
		CHECK (grp.GetString ("code") == code);
		CHECK (grp["items"].Size () >= 1 && grp["items"].Size () <= 12);
		for (const Json::Value& it : grp["items"].AsArray ()) {
			const std::string name = it.GetString ("name");
			CHECK (!name.empty () && name.find ('"') == std::string::npos);
			if (name == "-") continue;
			const std::string a = it.GetString ("action");
			const std::string sec = a.substr (0, a.find ('/'));
			if (sections.count (sec) == 0) std::printf ("  veprim i panjohur: %s\n", a.c_str ());
			CHECK (sections.count (sec) == 1);
			if (a == "planned") { ++planned; CHECK (!it.GetString ("since").empty ()); }
			else ++live;
		}
	}
	CHECK (groups[static_cast<size_t> (16)].GetBool ("single"));
	CHECK (live == 89 && planned == 0);		// nderrohet kur nje modul i planifikuar implementohet
}

static void TestLicense ()
{
	std::printf ("Licenca\n");
	unsigned char out[64];
	License::Sha512 (reinterpret_cast<const unsigned char*> ("abc"), 3, out);
	CHECK (std::string (reinterpret_cast<char*> (out), 64) == Hex ("ddaf35a193617abacc417349ae20413112e6fa4e89a97ea20a9eeee64b55d39a2192992a274fc1a836ba3c23a3feebbd454d4423643ce80e2a9ac94fa54ca49f"));
	const std::string sm = Hex (kShaMsg);
	License::Sha512 (reinterpret_cast<const unsigned char*> (sm.data ()), sm.size (), out);
	CHECK (std::string (reinterpret_cast<char*> (out), 64) == Hex (kShaOut));
	// RFC 8032, testi 1 (mesazh bosh)
	{
		const std::string pk = Hex ("d75a980182b10ab7d54bfed3c964073a0ee172f3daa62325af021a68f707511a");
		const std::string sig = Hex ("e5564300c360ac729086e2cc806e828a84877f1eb8e5d974d873e065224901555fb8821590a33bacc61e39701cf9b46bd25bf5f0595bbe24655141438e7a100b");
		CHECK (License::Verify (reinterpret_cast<const unsigned char*> (sig.data ()), nullptr, 0, reinterpret_cast<const unsigned char*> (pk.data ())));
	}
	int okCount = 0;
	for (const auto& v : kEdVec) {
		const std::string pk = Hex (v[0]), m = Hex (v[1]), sig = Hex (v[2]);
		const bool ok = License::Verify (reinterpret_cast<const unsigned char*> (sig.data ()), reinterpret_cast<const unsigned char*> (m.data ()), m.size (), reinterpret_cast<const unsigned char*> (pk.data ()));
		CHECK (ok == (v[3][0] == '1'));
		okCount += ok ? 1 : 0;
	}
	CHECK (okCount == 12);

	const LicenseInfo li = License::Parse (kKeyOk);
	CHECK (li.signatureOk);
	CHECK (li.id == "ARBS-TEST-0001" && li.name == "Zyra Test \xC3\x8B" && li.to == Date (2027, 10, 31));
	// celesi i ndare ne rreshta nga email-i
	std::string wrapped = kKeyOk;
	wrapped.insert (40, "\r\n ");
	CHECK (License::Parse (wrapped).signatureOk);
	// celes i ndryshuar
	std::string bad = kKeyOk;
	bad[12] = bad[12] == 'A' ? 'B' : 'A';
	CHECK (!License::Parse (bad).signatureOk);
	CHECK (!License::Parse ("ARBS-abc.def").signatureOk);
	CHECK (!License::Parse ("").signatureOk);

	const Date first (2026, 11, 21);
	LicenseStatus st = License::Evaluate ("", first, Date (2026, 11, 21));
	CHECK (st.state == LicenseStatus::Trial && st.usable && st.daysLeft == 14);
	st = License::Evaluate ("", first, Date (2026, 12, 4));
	CHECK (st.state == LicenseStatus::Trial && st.daysLeft == 1);
	st = License::Evaluate ("", first, Date (2026, 12, 5));
	CHECK (st.state == LicenseStatus::TrialOver && !st.usable);
	st = License::Evaluate (kKeyOk, first, Date (2027, 1, 10));
	CHECK (st.state == LicenseStatus::Active && st.usable && !st.warn);
	st = License::Evaluate (kKeyOk, first, Date (2027, 10, 31));
	CHECK (st.state == LicenseStatus::Active && st.warn && st.daysLeft == 1);
	st = License::Evaluate (kKeyOk, first, Date (2027, 11, 1));
	CHECK (st.state == LicenseStatus::Expired && !st.usable);
	st = License::Evaluate (kKeyOld, first, Date (2026, 11, 25));	// celes i skaduar gjate proves
	CHECK (st.state == LicenseStatus::Expired && !st.usable);
	st = License::Evaluate (bad, first, Date (2026, 11, 25));		// celes i gabuar: prova vazhdon
	CHECK (st.state == LicenseStatus::Trial && !st.keyError.empty ());
}

int main (int argc, char** argv)
{
	const std::string dataDir = argc > 1 ? argv[1] : "Data";
	Catalog cat;
	std::string err;
	if (!cat.LoadFromDirectory (dataDir, &err)) {
		std::printf ("Nuk u ngarkuan te dhenat: %s\n", err.c_str ());
		return 2;
	}
	// mjet per testet e paletes: katalogu si ne CatalogForUi (Src/AC/Commands.cpp)
	if (argc > 3 && std::string (argv[2]) == "--ui-catalog") {
		Json::Value c = Json::Value::MakeObject ();
		c.Set ("phases", cat.Phases ()["phases"]);
		c.Set ("naming", cat.Phases ()["naming"]);
		c.Set ("disciplines", cat.Phases ()["disciplines"]);
		c.Set ("layers", cat.Layers ()["layers"]);
		Json::Value combos = Json::Value::MakeArray ();
		for (const Json::Value& cb : cat.Layers ()["combinations"].AsArray ()) combos.Push (Json::Value (cb.GetString ("name")));
		c.Set ("combinations", combos);
		c.Set ("composites", cat.CompositeSummary ());
		c.Set ("umaxSource", cat.UMaxSource ());
		c.Set ("menu", cat.Menu ()["groups"]);
		c.Set ("i18n", cat.I18n ());
		Json::Value cities = Json::Value::MakeArray ();
		for (const City& city : cat.Cities ()) {
			Json::Value o = Json::Value::MakeObject ();
			o.Set ("id", city.id);
			o.Set ("name", city.name);
			cities.Push (o);
		}
		c.Set ("cities", cities);
		c.Set ("projectFields", cat.Documents ()["projectFields"]);
		c.Set ("law", cat.Holidays ().GetString ("law"));
		c.Set ("prices", BillOfQuantities::PriceList (cat));
		c.Set ("destinations", cat.Destinations ());
		FILE* f = std::fopen (argv[3], "wb");
		if (f == nullptr) return 3;
		const std::string out = c.Dump ();
		std::fwrite (out.data (), 1, out.size (), f);
		std::fclose (f);
		return 0;
	}
	std::printf ("Katalogu: %zu materiale, %zu kompozita, %zu qytete\n", cat.Materials ().size (), cat.Composites ().size (), cat.Cities ().size ());
	TestJson ();
	TestDates ();
	TestCalendar (cat);
	TestPlan (cat);
	TestPhysics (cat);
	TestSolar (cat);
	TestBoq (cat);
	TestStructure (cat);
	TestLicense ();
	TestRevision ();
	TestMenu (cat);
	TestModelBased (cat);
	TestI18n (cat);
	TestV07 (cat);
	TestV08 (cat);
	TestV09 (cat);
	TestV10 (cat);
	TestV11 (cat);
	std::printf ("\n%d kontrolle, %d deshtime\n", checks, failures);
	return failures == 0 ? 0 : 1;
}
