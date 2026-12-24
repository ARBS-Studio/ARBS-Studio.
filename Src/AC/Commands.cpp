// =============================================================================
// ARBS Studio - shtresa Archicad : Commands.cpp
// =============================================================================
#include "AC/Commands.hpp"

#include "AC/ArbsUtils.hpp"
#include "AC/CompositeBuilder.hpp"
#include "AC/LicenseStore.hpp"
#include "Core/Revision.hpp"
#include "AC/MenuLanguage.hpp"
#include "AC/ModelReader.hpp"
#include "AC/ProjectStore.hpp"
#include "AC/TemplateSetup.hpp"
#include "AC/Teamwork.hpp"
#include "Core/Checks.hpp"
#include "Core/Details.hpp"
#include "Core/Export.hpp"
#include "Core/Insulation.hpp"
#include "Core/Permits.hpp"
#include "Core/QaQc.hpp"

#include "Core/BillOfQuantities.hpp"
#include "Core/DynamicPlan.hpp"
#include "Core/KosovoCalendar.hpp"
#include "Core/Reports.hpp"
#include "Core/Solar.hpp"
#include "Core/Structure.hpp"

#include <algorithm>
#include <cmath>
#include <cctype>
#include <ctime>
#include <exception>
#include <functional>
#include <map>
#include <set>

#ifndef ADDON_VERSION
#define ADDON_VERSION "0.1.0"
#endif

namespace ARBS {
namespace AC {

namespace {

std::string g_pendingSection;
bool        g_pendingAuto = false;

Json::Value Ok ()
{
	Json::Value v = Json::Value::MakeObject ();
	v.Set ("ok", true);
	return v;
}

Json::Value Fail (const std::string& msg)
{
	Json::Value v = Json::Value::MakeObject ();
	v.Set ("ok", false);
	v.Set ("error", msg);
	return v;
}

// projekti + kodi i fazes per emrat e skedareve
void RecordRecentProject ();	// CommandsV07.inc
void AfterSave (const Json::Value& project, std::vector<std::string>& paths);	// CommandsV10.inc

Json::Value ProjectForReports ()
{
	Json::Value p = ProjectStore::LoadProject ();
	std::string phase = p.GetString ("faza_kodi");
	if (phase.empty ()) {
		const std::string f = p.GetString ("faza");
		for (const Json::Value& ph : GetCatalog ().Phases ()["phases"].AsArray ())
			if (ph.GetString ("name") == f || ph.GetString ("code") == f) phase = ph.GetString ("code");
		if (!phase.empty ()) p.Set ("faza_kodi", phase);
	}
	// destinimi sipas listes ligjore
	if (const Json::Value* d = GetCatalog ().FindDestination (p.GetString ("destinimi_kodi"))) {
		p.Set ("destinimi_emri", d->GetString ("name"));
		if (p.GetString ("destinimi").empty ()) {
			std::string t = d->GetString ("name");
			if (!p.GetString ("nen_destinimi").empty ()) t += " \xE2\x80\x93 " + p.GetString ("nen_destinimi");
			if (!p.GetString ("katet").empty ()) t += " " + p.GetString ("katet");
			p.Set ("destinimi", t);
		}
	}
	return p;
}

Json::Value SaveAndOpen (const Json::Value& project, const std::vector<ReportOutput>& outs, bool openFirst)
{
	GSErrCode err = NoError;
	std::vector<std::string> paths = SaveOutputs (project, outs, &err);
	if (err != NoError) return Fail ("Dokumentet nuk u ruajten (kontrolloni lejet e dosjes Dokumentet).");
	AfterSave (project, paths);	// PDF/DOCX sipas cilesimit dhe regjistri i dokumenteve (CommandsV10.inc)
	Json::Value r = Ok ();
	Json::Value files = Json::Value::MakeArray ();
	for (const std::string& p : paths) files.Push (Json::Value (p));
	r.Set ("files", files);
	r.Set ("folder", LocationToUtf8 (OutputFolder (project)));
	Log::Stage ("dokumentet u ruajten", static_cast<long long> (paths.size ()));
	// dokumenti hapet nga paleta pasi te merret pergjigja (jo brenda komandes)
	if (openFirst && !paths.empty ()) r.Set ("openFile", paths.front ());
	return r;
}

Json::Value CatalogForUi ()
{
	const Catalog& cat = GetCatalog ();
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
		o.Set ("lat", city.lat);
		o.Set ("lon", city.lon);
		o.Set ("alt", city.alt);
		cities.Push (o);
	}
	c.Set ("cities", cities);
	c.Set ("projectFields", cat.Documents ()["projectFields"]);
	c.Set ("law", cat.Holidays ().GetString ("law"));
	c.Set ("prices", BillOfQuantities::PriceList (cat));
	c.Set ("destinations", cat.Destinations ());
	return c;
}

Json::Value HolidaysJson (const KosovoCalendar& cal, const Date& from, const Date& to)
{
	Json::Value arr = Json::Value::MakeArray ();
	for (const Holiday& h : cal.HolidaysBetween (from, to)) {
		Json::Value o = Json::Value::MakeObject ();
		o.Set ("name", h.name);
		o.Set ("date", h.date.ToIso ());
		o.Set ("observed", h.observed.ToIso ());
		o.Set ("weekday", WeekdayNameAlb (h.observed.Weekday ()));
		o.Set ("shifted", h.shifted);
		o.Set ("estimated", h.estimated);
		arr.Push (o);
	}
	return arr;
}

// ----------------------------------------------------------------------------- komandat

Json::Value CmdInit (const Json::Value&)
{
	Json::Value r = Ok ();
	r.Set ("version", ADDON_VERSION);
	const std::string err = CatalogError ();
	if (!err.empty ()) r.Set ("catalogError", err);
	r.Set ("catalog", CatalogForUi ());
	r.Set ("office", ProjectStore::LoadOffice ());
	r.Set ("project", ProjectStore::LoadProject ());
	r.Set ("plan", ProjectStore::LoadPlan ());
	r.Set ("logo", LogoDataUri ());
	r.Set ("folder", LocationToUtf8 (OutputFolder (ProjectStore::LoadProject ())));
	r.Set ("license", LicenseStore::ToJson (LicenseStore::Current ()));
	r.Set ("teamwork", Teamwork::Status ());
	return r;
}

// Historia e versioneve (Pjesa 9): lista dhe rikthimi pas konfirmimit ne palete
Json::Value CmdHistory (const Json::Value& req)
{
	Json::Value r = Ok ();
	r.Set ("entries", Revision::List (ProjectStore::LoadHistory (), req.GetString ("kind")));
	return r;
}

Json::Value CmdRestoreRevision (const Json::Value& req)
{
	if (!req.GetBool ("confirmed")) return Fail ("Rikthimi k\xC3\xABrkon konfirmimin e p\xC3\xABrdoruesit.");
	std::string kind, err;
	if (!ProjectStore::RestoreRevision (req.GetInt ("id"), &kind, &err)) return Fail (err);
	Log::Write ("rikthim i versionit " + std::to_string (req.GetInt ("id")) + " (" + kind + ")");
	Json::Value r = Ok ();
	r.Set ("kind", kind);
	if (kind == "project") {
		const Json::Value p = ProjectStore::LoadProject ();
		r.Set ("project", p);
		r.Set ("projectInfo", ProjectStore::PushToProjectInfo (p, ProjectStore::LoadOffice ()));
	}
	r.Set ("entries", Revision::List (ProjectStore::LoadHistory ()));
	return r;
}

Json::Value CmdLicense (const Json::Value&)
{
	Json::Value r = Ok ();
	r.Set ("license", LicenseStore::ToJson (LicenseStore::Current ()));
	return r;
}

Json::Value CmdActivateLicense (const Json::Value& req)
{
	std::string err;
	const LicenseStatus st = LicenseStore::Activate (req.GetString ("key"), &err);
	Json::Value r = err.empty () ? Ok () : Fail (err);
	r.Set ("license", LicenseStore::ToJson (st));
	Log::Write (err.empty () ? "licenca u aktivizua: " + st.license.id + " deri " + st.license.to.ToIso () : "aktivizimi i licences deshtoi: " + err);
	return r;
}

Json::Value CmdSaveOffice (const Json::Value& req)
{
	// licenca ruhet ne te njejtat preferenca: nuk mbishkruhet nga profili i paletes
	Json::Value office = req["office"].IsObject () ? req["office"] : Json::Value::MakeObject ();
	const Json::Value lic = ProjectStore::LoadOffice ()[LicenseStore::OfficeKey ()];
	if (lic.IsObject ()) office.Set (LicenseStore::OfficeKey (), lic);
	if (!ProjectStore::SaveOffice (office)) return Fail ("Profili i zyr\xC3\xABs nuk u ruajt.");
	return Ok ();
}

Json::Value CmdSaveProject (const Json::Value& req)
{
	if (!ProjectStore::SaveProject (req["project"], req.GetString ("reason", "T\xC3\xAB dh\xC3\xABnat e projektit"))) return Fail ("T\xC3\xAB dh\xC3\xABnat e projektit nuk u ruajt\xC3\xABn n\xC3\xAB skedarin e projektit.");
	Json::Value r = Ok ();
	RecordRecentProject ();
	if (req.GetBool ("pushProjectInfo", true) && Teamwork::Prepare (Teamwork::ForProjectInfo ()).empty ())
		r.Set ("projectInfo", ProjectStore::PushToProjectInfo (req["project"], ProjectStore::LoadOffice ()));
	return r;
}

Json::Value CmdSetupTemplate (const Json::Value& req)
{
	SetupOptions opt;
	opt.layers = req.GetBool ("layers", true);
	opt.combinations = req.GetBool ("combinations", true);
	opt.viewMap = req.GetBool ("viewMap", true);
	opt.layoutBook = req.GetBool ("layoutBook", true);
	opt.perStoreySheets = req.GetBool ("perStorey", true);
	if (req["phases"].IsArray ()) {
		opt.phases.clear ();
		for (const Json::Value& p : req["phases"].AsArray ()) opt.phases.push_back (p.AsString ());
	}
	Json::Value r = Ok ();
	// Master Spec 3.0, Pjesa 8: preview dhe konfirmim para cdo ndryshimi ne projektin aktiv
	if (req.GetBool ("preview")) { r.Set ("preview", TemplateSetup::Preview (opt)); return r; }
	if (!req.GetBool ("confirmed")) return Fail ("Template-i k\xC3\xABrkon konfirmimin pas preview-t.");
	{ const std::string tw = Teamwork::Prepare (Teamwork::ForTemplate ()); if (!tw.empty ()) return Fail (tw); }
	Log::Write ("template i konfirmuar nga perdoruesi");
	r.Set ("report", TemplateSetup::Run (opt));
	return r;
}

Json::Value CmdCreateComposites (const Json::Value& req)
{
	std::vector<std::string> codes;
	for (const Json::Value& c : req["codes"].AsArray ()) codes.push_back (c.AsString ());
	Json::Value r = Ok ();
	if (req.GetBool ("preview")) { r.Set ("preview", CompositeBuilder::Preview (codes, req.GetBool ("update", false))); return r; }
	if (!req.GetBool ("confirmed")) return Fail ("Kompozitat k\xC3\xABrkojn\xC3\xAB konfirmimin pas preview-t.");
	{ const std::string tw = Teamwork::Prepare (Teamwork::ForComposites ()); if (!tw.empty ()) return Fail (tw); }
	Log::Write ("kompozitat te konfirmuara nga perdoruesi");
	r.Set ("report", CompositeBuilder::Create (codes, req.GetBool ("update", false)));
	return r;
}

Site SiteFromRequest (const Json::Value& req)
{
	Site s = GetCatalog ().SiteFor (req.GetString ("cityId", "prishtine"));
	if (req.GetNumber ("lat") != 0.0 && req.GetNumber ("lon") != 0.0) {
		s.latitude = req.GetNumber ("lat");
		s.longitude = req.GetNumber ("lon");
	}
	if (req.GetNumber ("alt") != 0.0) s.altitude = req.GetNumber ("alt");
	return s;
}

Json::Value CmdSetLocation (const Json::Value& req)
{
	{ const std::string tw = Teamwork::Prepare (Teamwork::ForLocation ()); if (!tw.empty ()) return Fail (tw); }
	const Site s = SiteFromRequest (req);
	API_PlaceInfo pi {};
	if (ACAPI_GeoLocation_GetPlaceSets (&pi) != NoError) return Fail ("Lokacioni i projektit nuk mund t\xC3\xAB lexohet.");
	pi.latitude = s.latitude;
	pi.longitude = s.longitude;
	pi.altitude = s.altitude;
	pi.timeZoneInMinutes = static_cast<short> (s.baseUtcOffset * 60.0);
	if (req.Has ("date")) {
		Date d;
		if (Date::Parse (req.GetString ("date"), d)) {
			pi.year = static_cast<unsigned short> (d.y);
			pi.month = static_cast<unsigned short> (d.m);
			pi.day = static_cast<unsigned short> (d.d);
			pi.hour = static_cast<unsigned short> (req.GetInt ("hour", 12));
			pi.minute = 0;
			pi.second = 0;
			pi.sumTime = Solar::IsEuDst (d, req.GetNumber ("hour", 12.0), s.baseUtcOffset);
		}
	}
	const GSErrCode err = TemplateSetup::RunCommand ("ARBS: Lokacioni", [&] () -> GSErrCode {
		API_PlaceInfo copy = pi;
		return ACAPI_GeoLocation_ChangePlaceSets (&copy);
	});
	if (err != NoError) return Fail ("Lokacioni nuk u ndryshua (kodi " + std::to_string (static_cast<long long> (err)) + ").");
	Json::Value r = Ok ();
	r.Set ("north", ModelReader::NorthDeg ());
	return r;
}

Json::Value CmdInsolation (const Json::Value& req)
{
	InsolationOptions opt;
	opt.cityId = req.GetString ("cityId", "prishtine");
	opt.latitude = req.GetNumber ("lat");
	opt.longitude = req.GetNumber ("lon");
	opt.altitude = req.GetNumber ("alt");
	opt.buildingHeight = req.GetNumber ("height", 9.0);
	opt.year = req.GetInt ("year", 2026);
	opt.minSunHours = req.GetNumber ("minSunHours", 2.0);
	opt.projectNorthDeg = req.Has ("north") ? req.GetNumber ("north") : ModelReader::NorthDeg ();
	const Json::Value project = ProjectForReports ();
	return SaveAndOpen (project, Reports::Insolation (GetCatalog (), project, ProjectStore::OfficeForReports (), opt), true);
}

Json::Value CmdSchedule (const Json::Value& req)
{
	const std::string kind = req.GetString ("kind", "door");
	const Json::Value model = ModelReader::Read (req.GetBool ("selectionOnly", false));
	const Json::Value project = ProjectForReports ();
	const Json::Value office = ProjectStore::OfficeForReports ();
	std::vector<ReportOutput> outs;
	if (kind == "door" || kind == "window") outs = Reports::OpeningSchedule (project, office, model, kind);
	else if (kind == "inventory")          outs = Reports::InventorySchedule (project, office, model);
	else if (kind == "zones")              outs = Reports::ZoneSchedule (project, office, model);
	else return Fail ("Lloj i panjohur skeme: " + kind);
	Json::Value r = SaveAndOpen (project, outs, true);
	r.Set ("count", static_cast<int> (kind == "inventory" ? model["objects"].Size () : kind == "zones" ? model["zones"].Size () : model["openings"].Size ()));
	return r;
}

Json::Value CmdTechnicalDescription (const Json::Value&)
{
	const Json::Value project = ProjectForReports ();
	const Json::Value model = ModelReader::Read (false);
	return SaveAndOpen (project, { Reports::TechnicalDescription (GetCatalog (), project, ProjectStore::OfficeForReports (), model) }, true);
}

Json::Value CmdBuildingPhysics (const Json::Value& req)
{
	std::vector<std::string> codes;
	for (const Json::Value& c : req["codes"].AsArray ()) codes.push_back (c.AsString ());
	const Json::Value project = ProjectForReports ();
	const Json::Value model = ModelReader::Read (false);
	if (Reports::PhysicsComposites (GetCatalog (), model, codes).empty ())
		return Fail ("N\xC3\xAB model nuk u gjet asnj\xC3\xAB kompozit\xC3\xAB ARBS e mb\xC3\xABshtjell\xC3\xABsit (MJ-, MT-, MB-, DY-, KR-, KP-, TH-) e p\xC3\xABrdorur n\xC3\xAB mure, pllaka ose kulme. "
					 "Elaborati i fizik\xC3\xABs p\xC3\xABrfshin vet\xC3\xABm kompozitat e modelit, prandaj nuk u gjenerua.");
	return SaveAndOpen (project, Reports::BuildingPhysics (GetCatalog (), project, ProjectStore::OfficeForReports (), model, codes), true);
}

// Gjuha e menyse ARBS Studio (paleta e ka ruajtur ne profilin e zyres)
Json::Value CmdSetLanguage (const Json::Value& req)
{
	std::string lang = req.GetString ("lang", "sq-AL");
	if (lang == "en-GB") lang = "en-US";
	if (lang != "sq-AL" && lang != "en-US" && lang != "de-DE") return Fail ("Gjuh\xC3\xAB e panjohur: " + lang);
	Json::Value r = Ok ();
	r.Set ("menuItems", ApplyMenuLanguage (lang));
	return r;
}

Json::Value CmdModelSummary (const Json::Value&)
{
	const Json::Value model = ModelReader::Read (false);
	double area = 0.0;
	for (const Json::Value& z : model["zones"].AsArray ()) area += z.GetNumber ("area");
	int doors = 0, windows = 0;
	for (const Json::Value& o : model["openings"].AsArray ()) (o.GetString ("kind") == "door" ? doors : windows)++;
	int above = 0, below = 0;
	for (const Json::Value& s : model["stories"].AsArray ()) (s.GetInt ("index") < 0 ? below : above)++;
	Json::Value r = Ok ();
	r.Set ("stories", model["stories"]);
	r.Set ("floorsAbove", above);
	r.Set ("floorsBelow", below);
	r.Set ("netArea", area);
	r.Set ("doors", doors);
	r.Set ("windows", windows);
	r.Set ("objects", static_cast<int> (model["objects"].Size ()));
	r.Set ("composites", model["composites"]);
	r.Set ("north", model["north"]);
	return r;
}

// cmimet e zyres (profili) + parametrat e kerkeses
BoqOptions BoqOptionsFrom (const Json::Value& req)
{
	BoqOptions opt = BillOfQuantities::OptionsFromJson (req, GetCatalog ());
	const Json::Value office = ProjectStore::LoadOffice ();
	Json::Value merged = Json::Value::MakeObject ();
	if (office["cmimet"].IsObject ())
		for (const auto& kv : office["cmimet"].AsObject ()) if (kv.second.IsNumber ()) merged.Set (kv.first, kv.second);
	if (req["overrides"].IsObject ())
		for (const auto& kv : req["overrides"].AsObject ()) if (kv.second.IsNumber ()) merged.Set (kv.first, kv.second);
	opt.overrides = merged;
	return opt;
}

// zgjedhjet e paramases se projektit: grupet e fikura, pozicionet {on,u,q,p,props}, pozicionet e shtuara
Json::Value CleanBoqSettings (const Json::Value& in)
{
	Json::Value s = Json::Value::MakeObject ();
	Json::Value off = Json::Value::MakeArray ();
	for (const Json::Value& g : in["off_groups"].AsArray ()) if (g.IsString ()) off.Push (g);
	s.Set ("off_groups", off);
	Json::Value items = Json::Value::MakeObject ();
	if (in["items"].IsObject ())
		for (const auto& kv : in["items"].AsObject ()) {
			const Json::Value& v = kv.second;
			Json::Value o = Json::Value::MakeObject ();
			if (v["on"].IsBool () && !v["on"].AsBool ()) o.Set ("on", false);
			if (v["u"].IsString () && !v["u"].AsString ().empty ()) o.Set ("u", v["u"]);
			if (v["q"].IsNumber () && v["q"].AsNumber () >= 0.0) o.Set ("q", v["q"]);
			if (v["p"].IsNumber () && v["p"].AsNumber () >= 0.0) o.Set ("p", v["p"]);
			if (v["props"].IsObject () && !v["props"].AsObject ().empty ()) {
				Json::Value pr = Json::Value::MakeObject ();
				for (const auto& p : v["props"].AsObject ()) if (p.second.IsString ()) pr.Set (p.first, p.second);
				o.Set ("props", pr);
			}
			if (!o.AsObject ().empty ()) items.Set (kv.first, o);
		}
	s.Set ("items", items);
	Json::Value custom = Json::Value::MakeArray ();
	for (const Json::Value& c : in["custom"].AsArray ()) {
		if (!c.IsObject () || c.GetString ("d").empty ()) continue;
		Json::Value o = Json::Value::MakeObject ();
		o.Set ("id", c.GetString ("id", "c" + std::to_string (custom.Size () + 1)));
		o.Set ("g", c.GetString ("g", "XX"));
		o.Set ("d", c.GetString ("d"));
		o.Set ("u", c.GetString ("u", "cop\xC3\xAB"));
		o.Set ("q", std::max (0.0, c.GetNumber ("q")));
		o.Set ("p", std::max (0.0, c.GetNumber ("p")));
		o.Set ("on", c.GetBool ("on", true));
		custom.Push (o);
	}
	s.Set ("custom", custom);
	return s;
}

bool StoreBoqSettings (const Json::Value& settings)
{
	Json::Value p = ProjectStore::LoadProject ();
	if (!p.IsObject ()) p = Json::Value::MakeObject ();
	p.Set ("paramasa", CleanBoqSettings (settings));
	return ProjectStore::SaveProject (p, "Zgjedhjet e paramas\xC3\xABs");
}

Json::Value CmdSaveBoqSettings (const Json::Value& req)
{
	if (!StoreBoqSettings (req["settings"])) return Fail ("Zgjedhjet e paramas\xC3\xABs nuk u ruajt\xC3\xABn n\xC3\xAB skedarin e projektit.");
	Json::Value r = Ok ();
	r.Set ("settings", ProjectStore::LoadProject ()["paramasa"]);
	return r;
}

Json::Value CmdBillOfQuantities (const Json::Value& req)
{
	// zgjedhjet nga redaktori ruhen para llogaritjes (nje thirrje e vetme nga paleta)
	if (req["settings"].IsObject () && !StoreBoqSettings (req["settings"]))
		return Fail ("Zgjedhjet e paramas\xC3\xABs nuk u ruajt\xC3\xABn n\xC3\xAB skedarin e projektit.");
	const Json::Value project = ProjectForReports ();
	const Json::Value model = ModelReader::Read (false);
	const BoqOptions opt = BoqOptionsFrom (req);
	if (opt.editor) {
		// redaktori: i gjithe modeli si nje liste, me pozicionet e fikura
		Json::Value r = Ok ();
		r.Set ("editor", BillOfQuantities::ToJson (BillOfQuantities::Compute (GetCatalog (), model, project, opt)));
		r.Set ("settings", project["paramasa"].IsObject () ? project["paramasa"] : Json::Value::MakeObject ());
		return r;
	}
	const auto parts = BillOfQuantities::ComputeParts (GetCatalog (), model, project, opt);
	const Json::Value pj = BillOfQuantities::PartsToJson (parts, model);
	Json::Value r = Ok ();
	if (req.GetBool ("export", true)) {
		std::vector<ReportOutput> outs = Reports::QuantitiesAndCost (GetCatalog (), project, ProjectStore::OfficeForReports (), model, opt);
		// "only": "tender" = vetem paramasa per ofertim (A31), "priced" = vetem parallogaria me cmime (A30)
		const std::string only = req.GetString ("only");
		if (!only.empty ()) {
			const std::string tag = only == "tender" ? "_A31" : "_A30";
			outs.erase (std::remove_if (outs.begin (), outs.end (), [&] (const ReportOutput& o) { return o.fileName.find (tag) == std::string::npos; }), outs.end ());
		}
		r = SaveAndOpen (project, outs, true);
	}
	if (!r.GetBool ("ok")) return r;
	// "boq" = totali (per projekt me nje objekt = rezultati i plote), "parts" = sipas blloqeve
	if (!pj.GetBool ("multi")) r.Set ("boq", pj["parts"][0]);
	else {
		Json::Value tot = pj["total"];
		tot.Set ("groups", Json::Value::MakeArray ());
		tot.Set ("notes", Json::Value::MakeArray ());
		r.Set ("boq", tot);
		r.Set ("parts", pj["parts"]);
	}
	return r;
}

Json::Value CmdSavePrices (const Json::Value& req)
{
	Json::Value office = ProjectStore::LoadOffice ();
	Json::Value prices = Json::Value::MakeObject ();
	if (req["prices"].IsObject ())
		for (const auto& kv : req["prices"].AsObject ()) if (kv.second.IsNumber () && kv.second.AsNumber () >= 0.0) prices.Set (kv.first, kv.second);
	office.Set ("cmimet", prices);
	if (!ProjectStore::SaveOffice (office)) return Fail ("\xC3\x87mimet e zyr\xC3\xABs nuk u ruajt\xC3\xABn.");
	Json::Value r = Ok ();
	r.Set ("count", static_cast<int> (prices.AsObject ().size ()));
	return r;
}

Json::Value CmdUnits (const Json::Value& req)
{
	const Json::Value project = ProjectForReports ();
	const Json::Value model = ModelReader::Read (false);
	const Json::Value units = Structure::Units (model, Structure::OptionsFromProject (project), project["njesite_manual"]);
	Json::Value r = req.GetBool ("export", true)
		? SaveAndOpen (project, Reports::UnitSchedule (project, ProjectStore::OfficeForReports (), model), true)
		: Ok ();
	if (!r.GetBool ("ok")) return r;
	r.Set ("units", units["units"]);
	r.Set ("source", units["source"]);
	return r;
}

// blloqet, hyrjet dhe zonat e njesive te gjetura ne model (per paleten)
Json::Value CmdStructureInfo (const Json::Value&)
{
	const Json::Value model = ModelReader::Read (false);
	const Json::Value project = ProjectStore::LoadProject ();
	Json::Value r = Ok ();
	Json::Value blocks = Json::Value::MakeArray ();
	const auto parts = Structure::SplitModel (model, Structure::OptionsFromProject (project));
	for (const auto& p : parts) {
		if (p.first.empty ()) continue;
		Json::Value b = Json::Value::MakeObject ();
		b.Set ("code", p.first);
		b.Set ("name", Structure::BlockName (model, p.first));
		double net = 0.0;
		for (const Json::Value& z : p.second["zones"].AsArray ()) net += z.GetNumber ("area");
		b.Set ("net", net);
		double foot = 0.0;
		for (const Json::Value& bl : p.second["blocks"].AsArray ()) foot += bl.GetNumber ("area");
		b.Set ("area", foot);
		b.Set ("stories", static_cast<int> (p.second["stories"].Size ()));
		blocks.Push (b);
	}
	r.Set ("blocks", blocks);
	r.Set ("entrances", static_cast<int> (model["entrances"].Size ()));
	r.Set ("unitZones", static_cast<int> (model["unitZones"].Size ()));
	r.Set ("rooms", static_cast<int> (model["zones"].Size ()));
	return r;
}

PlanParameters PlanParamsFrom (const Json::Value& req)
{
	PlanParameters p;
	if (!Date::Parse (req.GetString ("start"), p.start)) p.start = Date (2027, 3, 1);
	p.grossArea = req.GetNumber ("area", 300.0);
	p.floorsAbove = req.GetInt ("floorsAbove", 2);
	p.floorsBelow = req.GetInt ("floorsBelow", 0);
	p.saturdayWorking = req.GetBool ("saturday", false);
	p.winterStopForWeatherTasks = req.GetBool ("winter", true);
	for (const Json::Value& l : req["leave"].AsArray ()) {
		DateRange r;
		if (Date::Parse (l.GetString ("from"), r.from) && Date::Parse (l.GetString ("to"), r.to)) {
			r.name = l.GetString ("name", "Pushim kolektiv");
			p.collectiveLeave.push_back (r);
		}
	}
	return p;
}

Json::Value CmdDynamicPlan (const Json::Value& req)
{
	const Catalog& cat = GetCatalog ();
	PlanParameters p = PlanParamsFrom (req);
	KosovoCalendar cal;
	cal.LoadRules (cat.Holidays ());
	DynamicPlan::ConfigureCalendar (cal, p);

	const bool custom = req["tasks"].IsArray () && req["tasks"].Size () > 0;
	std::vector<PlanTask> tasks;
	std::vector<PlanBlock> blocks;
	PlanParameters pp = p;
	// vetem punimet qe i ka modeli arkitektonik (kulmi, fasada, shkallet, hapjet ...)
	const bool useModel = !custom && req.GetBool ("useModel", true);
	const Json::Value model = (useModel || (!custom && req.GetBool ("byBlocks", true))) ? ModelReader::Read (false) : Json::Value::MakeObject ();
	if (useModel) { p.model = ModelFeatures::FromModel (model); pp.model = p.model; }
	if (!custom && req.GetBool ("byBlocks", true)) {
		// kompleks me blloqe: blloqet nga zonat "Blloku ..." te modelit
		const Json::Value project = ProjectStore::LoadProject ();
		const StructureOptions so = Structure::OptionsFromProject (project);
		if (Structure::HasBlocks (model)) {
			int below = 0;
			for (const Json::Value& s : model["stories"].AsArray ()) if (s.GetInt ("index") < 0) ++below;
			double common = 0.0, foot = 0.0;
			for (const auto& part : Structure::SplitModel (model, so)) {
				double net = 0.0;
				std::set<int> st;
				for (const Json::Value& z : part.second["zones"].AsArray ()) { net += z.GetNumber ("area"); st.insert (z.GetInt ("story")); }
				if (part.first == Structure::CommonPart ()) { common = net * 1.10; continue; }
				PlanBlock b;
				b.code = part.first;
				b.name = Structure::BlockName (model, part.first);
				const Json::Value& given = project["blloqet_bts"][part.first];
				b.grossArea = given.IsNumber () && given.AsNumber () > 0 ? given.AsNumber () : std::max (50.0, net * 1.20);
				int above = 0;
				for (int x : st) if (x >= 0) ++above;
				b.floorsAbove = std::max (1, above);
				b.floorsBelow = below;
				if (useModel) {
					Json::Value pm = part.second;
					pm.Set ("unknownComposites", model["unknownComposites"]);
					b.model = ModelFeatures::FromModel (pm);
					b.hasModel = b.model.known;
				}
				for (const Json::Value& bl : part.second["blocks"].AsArray ()) foot += bl.GetNumber ("area");
				blocks.push_back (b);
			}
			pp.floorsBelow = below;
			pp.grossArea = std::max (common, foot);
			if (pp.grossArea <= 0.0) pp.grossArea = p.grossArea;
		}
	}
	const int offset = req.GetInt ("offset", 20);
	if (custom) tasks = DynamicPlan::FromJson (req["tasks"]);
	else if (!blocks.empty ()) tasks = DynamicPlan::FromTemplateMulti (cat.PlanTemplate (), pp, blocks, Structure::OptionsFromProject (ProjectStore::LoadProject ()).sharedBasement, offset);
	else tasks = DynamicPlan::FromTemplate (cat.PlanTemplate (), p);
	if (!custom) {
		p.excluded = DynamicPlan::Excluded (cat.PlanTemplate (), blocks.empty () ? p : pp);
		// per blloqet: perjashtimet qe vlejne per te gjitha blloqet
		if (!blocks.empty ()) {
			std::vector<PlanExclusion> common;
			for (const PlanExclusion& e : p.excluded) {
				bool all = true;
				for (const PlanBlock& b : blocks) {
					PlanParameters bp = pp;
					bp.floorsAbove = b.floorsAbove;
					if (b.hasModel) bp.model = b.model;
					bool found = false;
					for (const PlanExclusion& x : DynamicPlan::Excluded (cat.PlanTemplate (), bp)) if (x.id == e.id) found = true;
					all = all && found;
				}
				if (all) common.push_back (e);
			}
			p.excluded = common;
		}
	}
	const std::string err = DynamicPlan::Schedule (tasks, cal, p.start);
	if (!err.empty ()) return Fail (err);

	Json::Value stored = Json::Value::MakeObject ();
	stored.Set ("params", req);
	stored.Set ("tasks", DynamicPlan::ToJson (tasks));
	ProjectStore::SavePlan (stored, "Plani dinamik");

	Json::Value r = Ok ();
	if (req.GetBool ("export", true)) {
		const Json::Value project = ProjectForReports ();
		std::vector<ReportOutput> outs = Reports::DynamicPlanReport (project, ProjectStore::OfficeForReports (), tasks, cal, p);
		// plani i vecante per cdo bllok
		for (const PlanBlock& b : blocks) {
			std::vector<PlanTask> sub;
			for (const PlanTask& t : tasks) if (DynamicPlan::BlockOf (t) == b.code) sub.push_back (t);
			if (sub.empty ()) continue;
			for (const ReportOutput& o : Reports::DynamicPlanReport (project, ProjectStore::OfficeForReports (), sub, cal, p, "-" + Html::Slug (b.code), b.name))
				outs.push_back (o);
		}
		r = SaveAndOpen (project, outs, req.GetBool ("open", true));
	}
	const Date finish = DynamicPlan::ProjectFinish (tasks);
	r.Set ("tasks", DynamicPlan::ToJson (tasks));
	r.Set ("start", p.start.ToIso ());
	r.Set ("finish", finish.ToIso ());
	r.Set ("workingDays", cal.CountWorkingDays (p.start, finish));
	r.Set ("calendarDays", static_cast<int> (finish.ToDays () - p.start.ToDays () + 1));
	r.Set ("holidays", HolidaysJson (cal, p.start, finish));
	r.Set ("modelFeatures", p.model.ToJson ());
	Json::Value ex = Json::Value::MakeArray ();
	for (const PlanExclusion& e : p.excluded) {
		Json::Value o = Json::Value::MakeObject ();
		o.Set ("id", e.id);
		o.Set ("name", e.name);
		o.Set ("reason", e.reason);
		ex.Push (o);
	}
	r.Set ("excluded", ex);
	Json::Value bl = Json::Value::MakeArray ();
	for (const PlanBlock& b : blocks) {
		Date a, z;
		bool any = false;
		for (const PlanTask& t : tasks) {
			if (DynamicPlan::BlockOf (t) != b.code) continue;
			if (!any || t.es < a) a = t.es;
			if (!any || z < t.ef) z = t.ef;
			any = true;
		}
		if (!any) continue;
		Json::Value o = Json::Value::MakeObject ();
		o.Set ("code", b.code);
		o.Set ("name", b.name);
		o.Set ("start", a.ToIso ());
		o.Set ("finish", z.ToIso ());
		o.Set ("workingDays", cal.CountWorkingDays (a, z));
		bl.Push (o);
	}
	r.Set ("blocks", bl);
	return r;
}

Json::Value CmdHolidays (const Json::Value& req)
{
	KosovoCalendar cal;
	cal.LoadRules (GetCatalog ().Holidays ());
	const int year = req.GetInt ("year", 2026);
	Json::Value r = Ok ();
	r.Set ("holidays", HolidaysJson (cal, Date (year, 1, 1), Date (year, 12, 31)));
	r.Set ("workingDays", cal.CountWorkingDays (Date (year, 1, 1), Date (year, 12, 31)));
	return r;
}

Json::Value CmdLog (const Json::Value& req)
{
	Json::Value r = Ok ();
	r.Set ("path", Log::CurrentPath ());
	r.Set ("folder", Log::FolderPath ());
	if (req.GetBool ("open", false)) OpenWithSystem (Log::CurrentPath ());
	return r;
}

// shenime nga paleta (p.sh. kohe e tejkaluar, lirim manual)
Json::Value CmdClientLog (const Json::Value& req)
{
	Log::Write ("UI    " + req.GetString ("message"));
	return Ok ();
}

Json::Value CmdPending (const Json::Value&)
{
	Json::Value r = Ok ();
	r.Set ("section", g_pendingSection);
	r.Set ("auto", g_pendingAuto);
	g_pendingSection.clear ();
	g_pendingAuto = false;
	return r;
}

Json::Value CmdOpen (const Json::Value& req)
{
	std::string path = req.GetString ("path");
	if (path.empty ()) path = LocationToUtf8 (OutputFolder (ProjectStore::LoadProject ()));
	return OpenWithSystem (path) ? Ok () : Fail ("Skedari/dosja nuk u hap: " + path);
}

#include "AC/CommandsV07.inc"
#include "AC/CommandsV08.inc"
#include "AC/CommandsV09.inc"
#include "AC/CommandsV10.inc"
#include "AC/CommandsV11.inc"

}	// namespace

void Commands::SetPending (const std::string& section, bool autoRun)
{
	g_pendingSection = section;
	g_pendingAuto = autoRun;
}

std::string Commands::Handle (const std::string& request)
{
	static const std::map<std::string, std::function<Json::Value (const Json::Value&)>> handlers = {
		{ "init", CmdInit },
		{ "saveOffice", CmdSaveOffice },
		{ "saveProject", CmdSaveProject },
		{ "setupTemplate", CmdSetupTemplate },
		{ "createComposites", CmdCreateComposites },
		{ "setLocation", CmdSetLocation },
		{ "insolation", CmdInsolation },
		{ "schedule", CmdSchedule },
		{ "technicalDescription", CmdTechnicalDescription },
		{ "buildingPhysics", CmdBuildingPhysics },
		{ "billOfQuantities", CmdBillOfQuantities },
		{ "savePrices", CmdSavePrices },
		{ "saveBoqSettings", CmdSaveBoqSettings },
		{ "units", CmdUnits },
		{ "structureInfo", CmdStructureInfo },
		{ "modelSummary", CmdModelSummary },
		{ "dynamicPlan", CmdDynamicPlan },
		{ "holidays", CmdHolidays },
		{ "open", CmdOpen },
		{ "pending", CmdPending },
		{ "log", CmdLog },
		{ "clientLog", CmdClientLog },
		{ "history", CmdHistory },
		{ "setLanguage", CmdSetLanguage },
		{ "teamwork", CmdTeamwork },
		{ "projects", CmdProjects },
		{ "openProject", CmdOpenProject },
		{ "officeComposites", CmdOfficeComposites },
		{ "checkComposite", CmdCheckComposite },
		{ "saveOfficeComposite", CmdSaveOfficeComposite },
		{ "deleteOfficeComposite", CmdDeleteOfficeComposite },
		{ "insulation", CmdInsulation },
		{ "physicsExtras", CmdPhysicsExtras },
		{ "graphicStandard", CmdGraphicStandard },
		{ "favorites", CmdFavorites },
		{ "materialsSchedule", CmdMaterialsSchedule },
		{ "finishes", CmdFinishes },
		{ "progress", CmdProgress },
		{ "standards", CmdStandards },
		{ "compliance", CmdCompliance },
		{ "checks", CmdChecks },
		{ "details", CmdDetails },
		{ "qaqc", CmdQaQc },
		{ "exportDocs", CmdExportDocs },
		{ "exportSettings", CmdExportSettings },
		{ "viewImage", CmdViewImage },
		{ "aiContext", CmdAiContext },
		{ "compositeThickness", CmdCompositeThickness },
		{ "permitForm", CmdPermitForm },
		{ "designers", CmdDesigners },
		{ "titleBlock", CmdTitleBlock },
		{ "profiles", CmdProfiles },
		{ "restoreRevision", CmdRestoreRevision },
		{ "license", CmdLicense },
		{ "activateLicense", CmdActivateLicense },
	};
	// pa licence (ose pas skadimit te abonimit) lejohen vetem keto komanda
	static const std::set<std::string> freeCmds = { "init", "license", "activateLicense", "pending", "log", "clientLog", "open" };
	// Mbrojtje nga rihyrja: nje komande e vetme ne te njejten kohe.
	static bool        running = false;
	static std::string runningCmd;
	Json::Value result;
	std::string cmd;
	try {
		const Json::Value req = Json::Value::Parse (request);
		cmd = req.GetString ("cmd");
		const bool quiet = cmd == "clientLog" || cmd == "pending" || cmd == "log";
		if (running && !quiet) {
			Log::Write ("REFUZIM " + cmd + ": po punon ende " + runningCmd);
			result = Fail ("ARBS Studio po kryen ende: " + runningCmd + ". Prisni sa t\xC3\xAB p\xC3\xABrfundoj\xC3\xAB.");
			result.Set ("busy", true);
			return result.Dump ();
		}
		auto it = handlers.find (cmd);
		if (it != handlers.end () && freeCmds.count (cmd) == 0 && !LicenseStore::Current ().usable) {
			Log::Write ("REFUZIM " + cmd + ": licenca mungon ose ka skaduar");
			result = Fail ("Abonimi i ARBS Studio ka skaduar. P\xC3\xABr vazhdim: service@arbsstudio.com, Mob: +38345591070");
			result.Set ("licenseRequired", true);
			result.Set ("license", LicenseStore::ToJson (LicenseStore::Current ()));
			return result.Dump ();
		}
		if (it == handlers.end ()) {
			result = Fail ("Komand\xC3\xAB e panjohur: " + cmd);
		} else if (quiet) {
			result = it->second (req);
		} else {
			struct Guard {
				Guard (const std::string& c) { running = true; runningCmd = c; Log::Begin (c); }
				~Guard () { running = false; runningCmd.clear (); }
			} guard (cmd);
			try {
				{	// trashesite e projektit aktiv (projekti mund te kete ndryshuar qe nga komanda e fundit)
					std::string terr;
					if (!SetProjectThickness (ProjectStore::LoadProject ()["trashesite"], &terr)) {
						Log::Write ("trashesite e projektit nuk u zbatuan: " + terr);
						SetProjectThickness (Json::Value (), nullptr);
					}
				}
				result = it->second (req);
				Log::End (result.GetBool ("ok"), result.GetString ("error"));
			} catch (...) {
				Log::End (false, "p\xC3\xABrjashtim");
				throw;
			}
		}
	} catch (const Json::ParseError& e) {
		result = Fail (std::string ("K\xC3\xABrkes\xC3\xAB e pavlefshme: ") + e.what ());
	} catch (const std::exception& e) {
		result = Fail (std::string ("Gabim: ") + e.what ());
	} catch (...) {
		result = Fail ("Gabim i papritur n\xC3\xAB ARBS Studio.");
	}
	return result.Dump ();
}

}	// namespace AC
}	// namespace ARBS
