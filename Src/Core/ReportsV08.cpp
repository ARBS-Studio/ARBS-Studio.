// =============================================================================
// ARBS Studio - Core : ReportsV08.cpp
// v0.8: skema e materialeve (07.4), specifikimi i materialeve (04.5), skema e finimeve (07.5),
// ndjekja e progresit (08.4), ligjet/standardet (13.1-13.4) dhe raporti i perputhshmerise (13.5).
// =============================================================================
#include "Reports.hpp"
#include "Insulation.hpp"

#include <algorithm>
#include <cmath>
#include <map>
#include <set>
#include <sstream>

namespace ARBS {

namespace {

std::string Lower (std::string s)
{
	// shkronjat e medha shqipe E/C (UTF-8) -> te vogla, pastaj ASCII
	for (size_t i = 0; i + 1 < s.size (); ++i)
		if (static_cast<unsigned char> (s[i]) == 0xC3 && (static_cast<unsigned char> (s[i + 1]) == 0x8B || static_cast<unsigned char> (s[i + 1]) == 0x87))
			s[i + 1] = static_cast<char> (static_cast<unsigned char> (s[i + 1]) + 0x20);
	for (char& c : s) if (static_cast<unsigned char> (c) < 0x80) c = static_cast<char> (std::tolower (static_cast<unsigned char> (c)));
	return s;
}

std::string Base (const Json::Value& project, const char* phase, const char* code, const char* name)
{
	return Html::Slug (project.GetString ("nr", "ARBS")) + "_" + Html::Slug (project.GetString ("faza_kodi", phase)) + "_" + code + "_" + name;
}

std::string StoryNameOf (const Json::Value& model, int story)
{
	for (const Json::Value& s : model["stories"].AsArray ())
		if (s.GetInt ("index") == story) return s.GetString ("name");
	if (story == 0) return "P\xC3\xABrdhesa";
	if (story < 0) return "Bodrumi " + std::to_string (-story);
	return "Kati " + std::to_string (story);
}

std::string StandardFor (const Material& m)
{
	const std::string id = m.id;
	if (id.rfind ("EPS", 0) == 0) return "EN 13163";
	if (id.rfind ("XPS", 0) == 0) return "EN 13164";
	if (id.rfind ("MW", 0) == 0) return "EN 13162";
	if (id.rfind ("PIR", 0) == 0) return "EN 13165";
	if (m.group == "Murature") return "EN 771-1 / EN 771-4";
	if (m.group == "Konstruksion") return "EN 206 (betoni), EN 10080 (armatura)";
	if (m.group == "Suva" || m.group == "Fasad\xC3\xAB") return "EN 998-1 / EN 13914";
	if (m.group == "Membrana") return "EN 13967 / EN 13707";
	if (m.group == "Dysheme") return "EN 13813 (estrihu), EN 14411 (pllakat)";
	if (m.group == "Dru") return "EN 14081 / EN 13986";
	return "\xE2\x80\x93";
}

}	// namespace

std::string Reports::Csv (const std::vector<std::vector<std::string>>& rows)
{
	std::string out = "\xEF\xBB\xBF";	// BOM per Excel
	for (const auto& r : rows) {
		for (size_t i = 0; i < r.size (); ++i) {
			if (i) out += ';';
			std::string v = r[i];
			const bool q = v.find_first_of (";\"\n") != std::string::npos;
			std::string e;
			for (char c : v) { if (c == '"') e += "\"\""; else e += c; }
			out += q ? "\"" + e + "\"" : e;
		}
		out += "\r\n";
	}
	return out;
}

// ----------------------------------------------------------------------------- materialet nga modeli
Json::Value Reports::MaterialTotals (const Catalog& cat, const Json::Value& model)
{
	struct Acc { double area = 0.0, volume = 0.0; std::set<std::string> codes; };
	std::map<std::string, Acc> acc;
	for (const Json::Value& c : model["composites"].AsArray ()) {
		const Composite* comp = cat.FindComposite (c.GetString ("code"));
		const double a = c.GetNumber ("area");
		if (comp == nullptr || a <= 0.0) continue;
		for (const Layer& l : comp->layers) {
			if (l.material == nullptr) continue;
			Acc& x = acc[l.material->id];
			x.area += a;
			x.volume += a * l.thickness;
			x.codes.insert (comp->code);
		}
	}
	Json::Value rows = Json::Value::MakeArray ();
	for (const auto& kv : acc) {
		const Material* m = cat.FindMaterial (kv.first);
		if (m == nullptr) continue;
		Json::Value o = Json::Value::MakeObject ();
		o.Set ("id", m->id);
		o.Set ("name", m->name);
		o.Set ("group", m->group);
		o.Set ("area", kv.second.area);
		o.Set ("volume", kv.second.volume);
		o.Set ("mass", m->air ? 0.0 : kv.second.volume * m->density);
		o.Set ("lambda", m->lambda);
		o.Set ("density", m->density);
		o.Set ("mu", m->mu);
		o.Set ("standard", StandardFor (*m));
		std::string codes;
		for (const std::string& k : kv.second.codes) codes += (codes.empty () ? "" : ", ") + k;
		o.Set ("composites", codes);
		rows.Push (o);
	}
	// elementet bazike te modelit (pa kompozita ARBS): betoni dhe murature
	const Json::Value& e = model["elements"];
	double conc = 0.0, mas = 0.0;
	if (e.IsObject ())
		for (const auto& kv : e.AsObject ()) {
			if (!kv.second.IsNumber ()) continue;
			const std::string& k = kv.first;
			const bool vol = k.size () > 2 && k.compare (k.size () - 2, 2, ":v") == 0;
			if (!vol) continue;
			if (k.find (":conc") != std::string::npos || k == "E:column:v" || k == "E:beam:v") {
				if (k.find (":ground:") == std::string::npos && k.find (":mid:") == std::string::npos && k.find (":roof:") == std::string::npos) conc += kv.second.AsNumber ();
			} else if (k.find (":mas") != std::string::npos) mas += kv.second.AsNumber ();
		}
	if (conc > 0.0 || mas > 0.0) {
		Json::Value o = Json::Value::MakeObject ();
		o.Set ("id", "E:conc");
		o.Set ("name", "Beton i armuar (elemente bazike t\xC3\xAB modelit)");
		o.Set ("group", "Konstruksion");
		o.Set ("volume", conc);
		o.Set ("basic", true);
		o.Set ("standard", "EN 206 (betoni), EN 10080 (armatura)");
		if (conc > 0.0) rows.Push (o);
		if (mas > 0.0) {
			Json::Value m = Json::Value::MakeObject ();
			m.Set ("id", "E:mas");
			m.Set ("name", "Murature (elemente bazike t\xC3\xAB modelit)");
			m.Set ("group", "Murature");
			m.Set ("volume", mas);
			m.Set ("basic", true);
			m.Set ("standard", "EN 771-1 / EN 771-4");
			rows.Push (m);
		}
	}
	return rows;
}

std::vector<ReportOutput> Reports::MaterialsSchedule (const Catalog& cat, const Json::Value& project, const Json::Value& office, const Json::Value& model)
{
	const Json::Value rows = MaterialTotals (cat, model);
	std::ostringstream b;
	std::vector<std::vector<std::string>> csv = { { "Nr.", "Materiali", "Grupi", "Kompozitat", "Sip\xC3\xABrfaqja (m\xC2\xB2)", "V\xC3\xABllimi (m\xC2\xB3)", "Masa (t)" } };
	b << "<p>Sasit\xC3\xAB e materialeve nga kompozitat ARBS t\xC3\xAB p\xC3\xABrdorura n\xC3\xAB model (sip\xC3\xABrfaqja e elementeve \xC3\x97 trash\xC3\xABsia e shtres\xC3\xABs) dhe nga elementet bazike.</p>";
	if (rows.Size () == 0) b << "<p class=\"note\">N\xC3\xAB model nuk u gjet\xC3\xABn kompozita ARBS ose elemente bazike.</p>";
	else {
		b << "<table><tr><th class=\"c\">Nr.</th><th>Materiali</th><th>Kompozitat</th><th class=\"n\">m\xC2\xB2</th><th class=\"n\">m\xC2\xB3</th><th class=\"n\">t</th></tr>";
		int n = 0;
		double tv = 0.0, tm = 0.0;
		for (const Json::Value& r : rows.AsArray ()) {
			++n;
			const bool basic = r.GetBool ("basic");
			tv += r.GetNumber ("volume");
			tm += r.GetNumber ("mass") / 1000.0;
			b << "<tr><td class=\"c\">" << n << "</td><td>" << Html::Esc (r.GetString ("name")) << "</td><td>" << Html::Esc (r.GetString ("composites", "\xE2\x80\x93")) << "</td><td class=\"n\">"
			  << (basic ? "\xE2\x80\x93" : Html::Num (r.GetNumber ("area"), 1)) << "</td><td class=\"n\">" << Html::Num (r.GetNumber ("volume"), 2) << "</td><td class=\"n\">" << (basic ? "\xE2\x80\x93" : Html::Num (r.GetNumber ("mass") / 1000.0, 2)) << "</td></tr>";
			csv.push_back ({ std::to_string (n), r.GetString ("name"), r.GetString ("group"), r.GetString ("composites"), basic ? "" : Html::Num (r.GetNumber ("area"), 2), Html::Num (r.GetNumber ("volume"), 3), basic ? "" : Html::Num (r.GetNumber ("mass") / 1000.0, 3) });
		}
		b << "<tr class=\"sum\"><td></td><td colspan=\"3\">GJITHSEJ</td><td class=\"n\">" << Html::Num (tv, 2) << "</td><td class=\"n\">" << Html::Num (tm, 2) << "</td></tr></table>";
	}
	const std::string base = Base (project, "PZ", "A24", "Skema-e-materialeve");
	return { { base + ".html", Document ("SKEMA E MATERIALEVE", b.str (), project, office, false), "text/html" }, { base + ".csv", Csv (csv), "text/csv" } };
}

std::vector<ReportOutput> Reports::MaterialsSpecification (const Catalog& cat, const Json::Value& project, const Json::Value& office, const Json::Value& model)
{
	const Json::Value rows = MaterialTotals (cat, model);
	const Json::Value& makers = office["prodhuesit"];
	std::ostringstream b;
	b << "<p>Specifikimi i materialeve t\xC3\xAB p\xC3\xABrdorura n\xC3\xAB model, me vetit\xC3\xAB fizike sipas katalogut ARBS dhe standardin e produktit. Prodhuesi plot\xC3\xABsohet nga zyra; ARBS nuk propozon prodhues.</p>";
	if (rows.Size () == 0) b << "<p class=\"note\">N\xC3\xAB model nuk u gjet\xC3\xABn kompozita ARBS.</p>";
	else {
		b << "<table><tr><th>Materiali</th><th class=\"n\">\xCE\xBB (W/mK)</th><th class=\"n\">\xCF\x81 (kg/m\xC2\xB3)</th><th class=\"n\">\xCE\xBC</th><th>Standardi i produktit</th><th>Prodhuesi / produkti</th><th class=\"n\">m\xC2\xB3</th></tr>";
		for (const Json::Value& r : rows.AsArray ()) {
			const bool basic = r.GetBool ("basic");
			const std::string maker = makers.GetString (r.GetString ("id"));
			b << "<tr><td>" << Html::Esc (r.GetString ("name")) << "</td><td class=\"n\">" << (basic ? "\xE2\x80\x93" : Html::Num (r.GetNumber ("lambda"), 3)) << "</td><td class=\"n\">" << (basic ? "\xE2\x80\x93" : Html::Num (r.GetNumber ("density"), 0))
			  << "</td><td class=\"n\">" << (basic ? "\xE2\x80\x93" : Html::Num (r.GetNumber ("mu"), 0)) << "</td><td>" << Html::Esc (r.GetString ("standard")) << "</td><td>" << (maker.empty () ? std::string ("<span class=\"note\">sipas ofert\xC3\xABs</span>") : Html::Esc (maker))
			  << "</td><td class=\"n\">" << Html::Num (r.GetNumber ("volume"), 2) << "</td></tr>";
		}
		b << "</table>";
	}
	const std::string base = Base (project, "PKR", "T07", "Specifikimi-i-materialeve");
	return { { base + ".html", Document ("SPECIFIKIMI I MATERIALEVE", b.str (), project, office, false), "text/html" },
			 { base + ".doc", Document ("SPECIFIKIMI I MATERIALEVE", b.str (), project, office, true), "application/msword" } };
}

// ----------------------------------------------------------------------------- finimet
Json::Value Reports::FinishFor (const Catalog& cat, const std::string& zoneName, const Json::Value& overrides)
{
	if (overrides[zoneName].IsObject ()) return overrides[zoneName];
	const std::string n = Lower (zoneName);
	for (const Json::Value& r : cat.Finishes ()["rules"].AsArray ())
		for (const Json::Value& m : r["match"].AsArray ())
			if (n.find (Lower (m.AsString ())) != std::string::npos) return r;
	return cat.Finishes ()["default"];
}

std::vector<ReportOutput> Reports::FinishesSchedule (const Catalog& cat, const Json::Value& project, const Json::Value& office, const Json::Value& model)
{
	const Json::Value& ov = project["finimet"];
	std::ostringstream b;
	std::vector<std::vector<std::string>> csv = { { "Kati", "Nr.", "Hap\xC3\xABsira", "Dyshemeja", "m\xC2\xB2", "Muret", "m\xC2\xB2", "Tavani", "m\xC2\xB2" } };
	std::map<int, std::vector<const Json::Value*>> byStory;
	for (const Json::Value& z : model["zones"].AsArray ()) byStory[z.GetInt ("story")].push_back (&z);
	b << "<p>Finimet sipas hap\xC3\xABsirave (zonave) t\xC3\xAB modelit. Rregullat e zyr\xC3\xABs caktojn\xC3\xAB finimin sipas emrit t\xC3\xAB hap\xC3\xABsir\xC3\xABs; ndryshimet b\xC3\xABhen te paleta dhe ruhen n\xC3\xAB projekt. Sip\xC3\xABrfaqja e mureve merret nga zona (sip\xC3\xABrfaqja e mureve rrethuese) ose perimetri \xC3\x97 lart\xC3\xABsia.</p>";
	if (byStory.empty ()) b << "<p class=\"note\">N\xC3\xAB model nuk ka zona (hap\xC3\xABsira).</p>";
	std::map<std::string, double> totals;
	for (const auto& st : byStory) {
		b << "<h3>" << Html::Esc (StoryNameOf (model, st.first)) << "</h3><table><tr><th style=\"width:7%\">Nr.</th><th>Hap\xC3\xABsira</th><th>Dyshemeja</th><th>Muret</th><th>Tavani</th><th class=\"n\">m\xC2\xB2 dysh.</th><th class=\"n\">m\xC2\xB2 mure</th></tr>";
		for (const Json::Value* z : st.second) {
			const Json::Value f = FinishFor (cat, z->GetString ("name"), ov);
			const double a = z->GetNumber ("area");
			double w = z->GetNumber ("wallsSurf");
			if (w <= 0.0) w = z->GetNumber ("perimeter") * z->GetNumber ("height");
			totals["D: " + f.GetString ("floor")] += a;
			totals["M: " + f.GetString ("wall")] += w;
			totals["T: " + f.GetString ("ceiling")] += a;
			b << "<tr><td>" << Html::Esc (z->GetString ("number")) << "</td><td>" << Html::Esc (z->GetString ("name")) << "</td><td>" << Html::Esc (f.GetString ("floor")) << "</td><td>" << Html::Esc (f.GetString ("wall"))
			  << "</td><td>" << Html::Esc (f.GetString ("ceiling")) << "</td><td class=\"n\">" << Html::Num (a, 2) << "</td><td class=\"n\">" << (w > 0.0 ? Html::Num (w, 2) : "\xE2\x80\x93") << "</td></tr>";
			csv.push_back ({ StoryNameOf (model, st.first), z->GetString ("number"), z->GetString ("name"), f.GetString ("floor"), Html::Num (a, 2), f.GetString ("wall"), w > 0.0 ? Html::Num (w, 2) : "", f.GetString ("ceiling"), Html::Num (a, 2) });
		}
		b << "</table>";
	}
	if (!totals.empty ()) {
		b << "<h3>P\xC3\xABrmbledhja e finimeve</h3><table><tr><th>Finimi</th><th class=\"n\">m\xC2\xB2</th></tr>";
		for (const auto& kv : totals) {
			const std::string where = kv.first.substr (0, 1) == "D" ? "Dysheme" : (kv.first.substr (0, 1) == "M" ? "Mure" : "Tavan");
			b << "<tr><td>" << where << " \xE2\x80\x93 " << Html::Esc (kv.first.substr (3)) << "</td><td class=\"n\">" << Html::Num (kv.second, 2) << "</td></tr>";
		}
		b << "</table>";
	}
	const std::string base = Base (project, "PZ", "A25", "Skema-e-finimeve");
	return { { base + ".html", Document ("SKEMA E FINIMEVE", b.str (), project, office, false), "text/html" }, { base + ".csv", Csv (csv), "text/csv" } };
}

// ----------------------------------------------------------------------------- progresi
Json::Value Reports::ProgressSummary (const std::vector<PlanTask>& tasks, const Json::Value& progress, const Date& status, const KosovoCalendar& cal)
{
	Json::Value rows = Json::Value::MakeArray ();
	double wPlan = 0.0, wAct = 0.0, wSum = 0.0;
	int late = 0;
	for (const PlanTask& t : tasks) {
		double planned = 0.0;
		if (t.duration <= 0) planned = (t.ef <= status) ? 100.0 : 0.0;
		else if (status < t.es) planned = 0.0;
		else if (t.ef <= status) planned = 100.0;
		else planned = 100.0 * cal.CountWorkingDays (t.es, status, t.weatherSensitive) / std::max (1, t.duration);
		const Json::Value& p = progress[t.id];
		const double actual = std::max (0.0, std::min (100.0, p.GetNumber ("pct")));
		Date af;
		const bool finished = Date::Parse (p.GetString ("finish"), af);
		int delay = 0;
		if (finished) delay = (t.ef < af) ? cal.CountWorkingDays (t.ef, af) - 1 : 0;
		else if (t.ef < status && actual < 100.0) delay = cal.CountWorkingDays (t.ef, status) - 1;
		if (delay > 0) ++late;
		const double w = std::max (1, t.duration);
		wPlan += w * planned;
		wAct += w * actual;
		wSum += w;
		Json::Value o = Json::Value::MakeObject ();
		o.Set ("id", t.id);
		o.Set ("wbs", t.wbs);
		o.Set ("name", t.name);
		o.Set ("start", t.es.ToIso ());
		o.Set ("finish", t.ef.ToIso ());
		o.Set ("planned", std::round (planned));
		o.Set ("actual", actual);
		o.Set ("delay", delay);
		o.Set ("critical", t.critical);
		if (p["start"].IsString ()) o.Set ("actualStart", p.GetString ("start"));
		if (finished) o.Set ("actualFinish", af.ToIso ());
		rows.Push (o);
	}
	Json::Value r = Json::Value::MakeObject ();
	r.Set ("status", status.ToIso ());
	r.Set ("planned", wSum > 0.0 ? wPlan / wSum : 0.0);
	r.Set ("actual", wSum > 0.0 ? wAct / wSum : 0.0);
	r.Set ("late", late);
	r.Set ("rows", rows);
	return r;
}

std::vector<ReportOutput> Reports::ProgressReport (const Json::Value& project, const Json::Value& office, const std::vector<PlanTask>& tasks,
												   const Json::Value& progress, const Date& status, const KosovoCalendar& cal)
{
	const Json::Value s = ProgressSummary (tasks, progress, status, cal);
	std::ostringstream b;
	b << "<table><tr><th>Data e gjendjes</th><th class=\"n\">Planifikuar</th><th class=\"n\">Realizuar</th><th class=\"n\">Pozicione me vones\xC3\xAB</th></tr><tr><td>" << status.ToAlb ()
	  << "</td><td class=\"n\">" << Html::Num (s.GetNumber ("planned"), 1) << " %</td><td class=\"n\">" << Html::Num (s.GetNumber ("actual"), 1) << " %</td><td class=\"n\">" << s.GetInt ("late") << "</td></tr></table>";
	b << "<p class=\"note\">P\xC3\xABrqindja e planifikuar = dit\xC3\xABt e pun\xC3\xABs t\xC3\xAB kaluara / koh\xC3\xABzgjatja; mesatarja peshohet me koh\xC3\xABzgjatjen. Vonesa = dit\xC3\xAB pune pas mbarimit t\xC3\xAB planifikuar.</p>";
	b << "<table><tr><th>WBS</th><th>Pozicioni</th><th>Plani</th><th class=\"n\">Plan. %</th><th class=\"n\">Real. %</th><th style=\"width:18%\">Progresi</th><th class=\"n\">Vonesa</th></tr>";
	std::vector<std::vector<std::string>> csv = { { "WBS", "Pozicioni", "Fillimi", "Mbarimi", "Planifikuar %", "Realizuar %", "Fillimi real", "Mbarimi real", "Vonesa (dit\xC3\xAB pune)" } };
	for (const Json::Value& r : s["rows"].AsArray ()) {
		Date a, z;
		Date::Parse (r.GetString ("start"), a);
		Date::Parse (r.GetString ("finish"), z);
		const double pl = r.GetNumber ("planned"), ac = r.GetNumber ("actual");
		b << "<tr" << (r.GetBool ("critical") ? " style=\"color:#b3261e\"" : "") << "><td>" << Html::Esc (r.GetString ("wbs")) << "</td><td>" << Html::Esc (r.GetString ("name")) << "</td><td>" << a.ToAlb () << " \xE2\x80\x93 " << z.ToAlb ()
		  << "</td><td class=\"n\">" << Html::Num (pl, 0) << "</td><td class=\"n\">" << Html::Num (ac, 0) << "</td><td><div style=\"position:relative;height:9px;background:#e6efe8\"><div style=\"position:absolute;left:0;top:0;bottom:0;width:"
		  << Html::Num (pl, 0) << "%;border-right:2px solid #002142\"></div><div style=\"height:9px;width:" << Html::Num (ac, 0) << "%;background:#135027\"></div></div></td><td class=\"n\">" << (r.GetInt ("delay") > 0 ? std::to_string (r.GetInt ("delay")) : "\xE2\x80\x93") << "</td></tr>";
		csv.push_back ({ r.GetString ("wbs"), r.GetString ("name"), r.GetString ("start"), r.GetString ("finish"), Html::Num (pl, 0), Html::Num (ac, 0), r.GetString ("actualStart"), r.GetString ("actualFinish"), std::to_string (r.GetInt ("delay")) });
	}
	b << "</table>";
	const std::string base = Base (project, "PZ", "T06", "Ndjekja-e-progresit");
	return { { base + ".html", Document ("NDJEKJA E PROGRESIT \xE2\x80\x93 PLANIFIKUAR / REALIZUAR", b.str (), project, office, false, true), "text/html" }, { base + ".csv", Csv (csv), "text/csv" } };
}

// ----------------------------------------------------------------------------- ligjet, standardet, perputhshmeria
std::vector<ReportOutput> Reports::StandardsList (const Catalog& cat, const Json::Value& project, const Json::Value& office, const std::string& kind)
{
	static const std::map<std::string, std::string> titles = { { "law", "Ligjet" }, { "ai", "Udh\xC3\xABzimet administrative" }, { "regulation", "Rregulloret" },
		{ "en", "Standardet EN / EN ISO" }, { "sken", "Standardet SK EN" }, { "eurocode", "Eurokodet (SK EN 1990\xE2\x80\x93" "1998)" } };
	std::ostringstream b;
	b << "<p class=\"note\">" << Html::Esc (cat.Standards ().GetString ("verify")) << "</p>";
	for (const char* k : { "law", "ai", "regulation", "en", "sken", "eurocode" }) {
		if (!kind.empty () && kind != k && !(kind == "kosovo" && (std::string (k) == "law" || std::string (k) == "ai" || std::string (k) == "regulation"))) continue;
		b << "<h3>" << Html::Esc (titles.at (k)) << "</h3><table><tr><th style=\"width:26%\">Akti / standardi</th><th>Titulli</th><th style=\"width:30%\">P\xC3\xABrdorimi n\xC3\xAB ARBS</th></tr>";
		for (const Json::Value& it : cat.Standards ()["items"].AsArray ())
			if (it.GetString ("kind") == k)
				b << "<tr><td><b>" << Html::Esc (it.GetString ("code")) << "</b></td><td>" << Html::Esc (it.GetString ("title")) << "</td><td>" << Html::Esc (it.GetString ("use")) << "</td></tr>";
		b << "</table>";
	}
	const std::string base = Base (project, "PKR", "T08", "Ligjet-dhe-standardet");
	return { { base + ".html", Document ("LIGJET, AKTET N\xC3\x8BNLIGJORE DHE STANDARDET", b.str (), project, office, false), "text/html" } };
}

std::vector<ReportOutput> Reports::ComplianceReport (const Catalog& cat, const Json::Value& project, const Json::Value& office, const Json::Value& model, const Json::Value& extraChecks)
{
	struct Row { std::string area, req, source, value, result; };
	std::vector<Row> rows;
	const GlaserClimate cl = cat.GlaserClimateFor (project.GetString ("komuna_id"));
	const double phi = project.GetNumber ("myku_phi", 0.50);
	for (const std::string& code : PhysicsComposites (cat, model, {})) {
		const Composite* c = cat.FindComposite (code);
		if (c == nullptr) continue;
		const UResult u = BuildingPhysics::ComputeU (*c, cat.UMax (c->umaxKey));
		if (u.umax > 0.0)
			rows.push_back ({ "Fizika", code + " \xE2\x80\x93 U \xE2\x89\xA4 U<sub>max</sub> (" + cat.UMaxLabel (c->umaxKey) + ")", cat.UMaxSource (),
							  "U = " + Html::Num (u.u, 3) + " / " + Html::Num (u.umax, 2) + " W/m\xC2\xB2K", u.compliant ? "ok" : "ko" });
		if (c->boundary == BoundaryType::Heated) continue;
		const GlaserResult g = BuildingPhysics::Glaser (*c, cl);
		if (!g.points.empty ())
			rows.push_back ({ "Fizika", code + " \xE2\x80\x93 kondensimi i brendsh\xC3\xABm (Glaser)", "EN ISO 13788", g.verdict, g.ok ? "ok" : "ko" });
		const MouldResult m = Insulation::Mould (*c, cl.thetaI, phi, cl.thetaE);
		rows.push_back ({ "Fizika", code + " \xE2\x80\x93 rreziku i mykut (f<sub>Rsi</sub> \xE2\x89\xA5 f<sub>Rsi,min</sub>)", "EN ISO 13788", Html::Num (m.fRsi, 3) + " / " + Html::Num (m.fRsiMin, 3), m.ok ? "ok" : "ko" });
	}
	for (const Json::Value& x : extraChecks.AsArray ())
		rows.push_back ({ x.GetString ("area"), Html::Esc (x.GetString ("req")), x.GetString ("source"), Html::Esc (x.GetString ("value")), x.GetString ("result", "na") });
	std::ostringstream b;
	b << "<p>Raporti p\xC3\xABrmban vet\xC3\xABm kontrolle q\xC3\xAB ARBS i llogarit nga modeli, me vler\xC3\xABn dhe burimin e kriterit. K\xC3\xABrkesat q\xC3\xAB nuk mund t\xC3\xAB verifikohen nga modeli nuk sh\xC3\xABnohen si t\xC3\xAB plot\xC3\xABsuara.</p>";
	int ok = 0, ko = 0, na = 0;
	b << "<table><tr><th style=\"width:11%\">Fusha</th><th>K\xC3\xABrkesa</th><th style=\"width:22%\">Burimi i kriterit</th><th style=\"width:20%\">Vlera</th><th class=\"c\" style=\"width:12%\">Rezultati</th></tr>";
	for (const Row& r : rows) {
		(r.result == "ok" ? ok : (r.result == "ko" ? ko : na))++;
		b << "<tr><td>" << Html::Esc (r.area) << "</td><td>" << r.req << "</td><td>" << Html::Esc (r.source) << "</td><td>" << r.value << "</td><td class=\"c\">"
		  << (r.result == "ok" ? "<span class=\"ok\">Plot\xC3\xABson</span>" : (r.result == "ko" ? "<span class=\"ko\">Nuk plot\xC3\xABson</span>" : "<span class=\"note\">Pa t\xC3\xAB dh\xC3\xABna</span>")) << "</td></tr>";
	}
	if (rows.empty ()) b << "<tr><td colspan=\"5\" class=\"note\">Nuk ka kontrolle: modeli nuk ka kompozita ARBS t\xC3\xAB mb\xC3\xABshtjell\xC3\xABsit.</td></tr>";
	b << "</table><p><b>Plot\xC3\xABson:</b> " << ok << " \xC2\xB7 <b>Nuk plot\xC3\xABson:</b> " << ko << " \xC2\xB7 <b>Pa t\xC3\xAB dh\xC3\xABna:</b> " << na << "</p>";
	const std::string base = Base (project, "PKR", "T09", "Raporti-i-perputhshmerise");
	return { { base + ".html", Document ("RAPORTI I P\xC3\x8BRPUTHSHM\xC3\x8BRIS\xC3\x8B", b.str (), project, office, false), "text/html" },
			 { base + ".doc", Document ("RAPORTI I P\xC3\x8BRPUTHSHM\xC3\x8BRIS\xC3\x8B", b.str (), project, office, true), "application/msword" } };
}

}	// namespace ARBS
