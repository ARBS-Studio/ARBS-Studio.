// =============================================================================
// ARBS Studio - Core : QaQc.cpp
// =============================================================================
#include "QaQc.hpp"
#include "Insulation.hpp"
#include "Structure.hpp"

#include <algorithm>
#include <cmath>
#include <map>
#include <sstream>

namespace ARBS {

namespace {

struct Adder {
	Json::Value list = Json::Value::MakeArray ();
	int n = 0;
	void Add (const char* cat, const char* sev, const std::string& element, int story, const std::string& loc, const std::string& msg, const std::string& fix) {
		Json::Value o = Json::Value::MakeObject ();
		char id[16];
		std::snprintf (id, sizeof (id), "Q%03d", ++n);
		o.Set ("id", id);
		o.Set ("category", cat);
		o.Set ("severity", sev);
		o.Set ("element", element);
		o.Set ("story", story);
		o.Set ("location", loc);
		o.Set ("message", msg);
		o.Set ("fix", fix);
		list.Push (o);
	}
};

std::string Xy (double x, double y)
{
	return "x = " + Html::Num (x, 2) + ", y = " + Html::Num (y, 2) + " m";
}

bool Near (double a, double b, double tol) { return std::fabs (a - b) <= tol; }

std::string StoryLabel (const Json::Value& model, int s)
{
	for (const Json::Value& st : model["stories"].AsArray ()) if (st.GetInt ("index") == s) return st.GetString ("name");
	return s == 0 ? std::string ("P\xC3\xABrdhesa") : (s < 0 ? "Bodrumi " + std::to_string (-s) : "Kati " + std::to_string (s));
}

}	// namespace

std::vector<std::string> QaQc::RequiredFields ()
{
	return { "emri", "nr", "investitori", "komuna", "vendi", "parcela", "zona_kadastrale", "sip_parceles", "bts", "kategoria", "destinimi_kodi", "faza_kodi" };
}

Json::Value QaQc::Run (const Catalog& cat, const Json::Value& model, const Json::Value& project, const Json::Value& docs, const std::string& category)
{
	Adder a;
	const bool all = category.empty ();
	// ---- 12.1 validimi BIM
	if (all || category == "bim") {
		std::map<std::string, int> numbers;
		for (const Json::Value& z : model["zones"].AsArray ()) {
			const std::string loc = StoryLabel (model, z.GetInt ("story")) + ", " + Xy (z.GetNumber ("x"), z.GetNumber ("y"));
			if (z.GetString ("name").empty ())
				a.Add ("bim", "warning", "Zona " + z.GetString ("number"), z.GetInt ("story"), loc, "Zona nuk ka em\xC3\xABr: nuk hyn n\xC3\xAB tabelat sipas hap\xC3\xABsirave dhe finimeve.", "Jepini emrin e hap\xC3\xABsir\xC3\xABs (p.sh. \xC2\xAB" "Dhoma e gjumit\xC2\xBB).");
			if (z.GetString ("number").empty ())
				a.Add ("bim", "warning", "Zona " + z.GetString ("name"), z.GetInt ("story"), loc, "Zona nuk ka num\xC3\xABr.", "Num\xC3\xABrojini zonat (Zone \xE2\x80\xBA Numri).");
			else if (++numbers[Structure::BlockAt (model["blocks"], z.GetNumber ("x"), z.GetNumber ("y")) + "|" + std::to_string (z.GetInt ("story")) + "|" + z.GetString ("number")] == 2)
				a.Add ("bim", "warning", "Zona " + z.GetString ("number"), z.GetInt ("story"), loc, "Numri i zon\xC3\xABs p\xC3\xABrs\xC3\xABritet n\xC3\xAB t\xC3\xAB nj\xC3\xABjtin kat.", "Jepini numra unik\xC3\xAB zonave.");
			if (z.GetNumber ("area") < 0.5)
				a.Add ("bim", "warning", "Zona " + z.GetString ("number") + " " + z.GetString ("name"), z.GetInt ("story"), loc, "Zona ka sip\xC3\xABrfaqe pothuajse zero (" + Html::Num (z.GetNumber ("area"), 2) + " m\xC2\xB2).", "Kontrolloni kufijt\xC3\xAB e zon\xC3\xABs ose fshijeni.");
		}
		if (model["zones"].Size () == 0)
			a.Add ("bim", "warning", "Modeli", 0, "\xE2\x80\x93", "Modeli nuk ka zona: tabelat e sip\xC3\xABrfaqeve, finimet dhe kontrollet e hap\xC3\xABsirave mbeten bosh.", "Vendosni zonat me vegl\xC3\xABn Zone.");
		for (const Json::Value& u : model["unknownComposites"].AsArray ())
			a.Add ("bim", "info", u.GetString ("name"), 0, Html::Num (u.GetNumber ("area"), 1) + " m\xC2\xB2", "Kompozit\xC3\xAB pa kod ARBS: nuk merret n\xC3\xAB fizik\xC3\xAB, n\xC3\xAB paramas\xC3\xAB sipas shtresave dhe n\xC3\xAB detaje.", "P\xC3\xABrdorni nj\xC3\xAB kompozit\xC3\xAB ARBS ose krijoni nj\xC3\xAB kompozit\xC3\xAB t\xC3\xAB zyr\xC3\xABs me kod (XX-000).");
		for (const Json::Value& m : model["misc"].AsArray ())
			a.Add ("bim", "info", m.GetString ("name"), 0, m.GetString ("kind"), "Element me material/profil pa pozicion n\xC3\xAB paramas\xC3\xAB (" + Html::Num (m.GetNumber ("area"), 1) + " m\xC2\xB2).", "P\xC3\xABrdorni kompozita ARBS ose caktoni \xC3\xA7mimin te \xC2\xABPun\xC3\xAB t\xC3\xAB ndryshme\xC2\xBB.");
	}
	// ---- 12.2 gjeometria
	if (all || category == "geometry") {
		const Json::Value& w = model["walls"];
		for (size_t i = 0; i < w.Size (); ++i) {
			const Json::Value& p = w[i];
			const double len = std::hypot (p.GetNumber ("x2") - p.GetNumber ("x1"), p.GetNumber ("y2") - p.GetNumber ("y1"));
			const std::string loc = StoryLabel (model, p.GetInt ("story")) + ", " + Xy (p.GetNumber ("x1"), p.GetNumber ("y1"));
			if (len < 0.05)
				a.Add ("geometry", "warning", "Mur " + p.GetString ("id"), p.GetInt ("story"), loc, "Mur shum\xC3\xAB i shkurt\xC3\xABr (" + Html::Num (len * 100.0, 1) + " cm).", "Fshijeni ose bashkojeni me murin fqinj.");
			for (size_t j = i + 1; j < w.Size (); ++j) {
				const Json::Value& q = w[j];
				if (p.GetInt ("story") != q.GetInt ("story")) continue;
				const double t = 0.01;
				const bool same = (Near (p.GetNumber ("x1"), q.GetNumber ("x1"), t) && Near (p.GetNumber ("y1"), q.GetNumber ("y1"), t) && Near (p.GetNumber ("x2"), q.GetNumber ("x2"), t) && Near (p.GetNumber ("y2"), q.GetNumber ("y2"), t)) ||
								  (Near (p.GetNumber ("x1"), q.GetNumber ("x2"), t) && Near (p.GetNumber ("y1"), q.GetNumber ("y2"), t) && Near (p.GetNumber ("x2"), q.GetNumber ("x1"), t) && Near (p.GetNumber ("y2"), q.GetNumber ("y1"), t));
				if (same)
					a.Add ("geometry", "error", "Mur " + p.GetString ("id") + " / " + q.GetString ("id"), p.GetInt ("story"), loc, "Mure t\xC3\xAB dyfishta n\xC3\xAB t\xC3\xAB nj\xC3\xABjtin vend: sasit\xC3\xAB dhe kostot dyfishohen.", "Fshini nj\xC3\xABrin nga muret.");
			}
		}
		const Json::Value& o = model["openings"];
		for (size_t i = 0; i < o.Size (); ++i)
			for (size_t j = i + 1; j < o.Size (); ++j) {
				const Json::Value& p = o[i];
				const Json::Value& q = o[j];
				if (p.GetString ("kind") != q.GetString ("kind") || p.GetInt ("story") != q.GetInt ("story")) continue;
				if (!p.Has ("x") || !q.Has ("x")) continue;
				if (Near (p.GetNumber ("x"), q.GetNumber ("x"), 0.01) && Near (p.GetNumber ("y"), q.GetNumber ("y"), 0.01))
					a.Add ("geometry", "error", (p.GetString ("kind") == "door" ? "Der\xC3\xAB " : "Dritare ") + p.GetString ("id") + " / " + q.GetString ("id"), p.GetInt ("story"),
						   StoryLabel (model, p.GetInt ("story")) + ", " + Xy (p.GetNumber ("x"), p.GetNumber ("y")), "Hapje t\xC3\xAB dyfishta n\xC3\xAB t\xC3\xAB nj\xC3\xABjtin vend: skemat dhe paramasa i num\xC3\xABrojn\xC3\xAB dy her\xC3\xAB.", "Fshini nj\xC3\xABr\xC3\xABn hapje.");
			}
		for (const Json::Value& p : o.AsArray ()) {
			const double wdt = p.GetNumber ("width"), hgt = p.GetNumber ("height");
			if (wdt <= 0.0 || hgt <= 0.0 || wdt > 8.0 || hgt > 6.0)
				a.Add ("geometry", "warning", (p.GetString ("kind") == "door" ? "Der\xC3\xAB " : "Dritare ") + p.GetString ("id"), p.GetInt ("story"), StoryLabel (model, p.GetInt ("story")),
					   "Dimensione t\xC3\xAB pazakonta: " + Html::Num (wdt * 100.0, 0) + " \xC3\x97 " + Html::Num (hgt * 100.0, 0) + " cm.", "Kontrolloni dimensionet e hapjes.");
		}
	}
	// ---- 12.3 materialet
	if (all || category == "materials") {
		for (const Json::Value& c : model["composites"].AsArray ()) {
			const Composite* comp = cat.FindComposite (c.GetString ("code"));
			if (comp == nullptr) continue;
			const UResult u = BuildingPhysics::ComputeU (*comp, cat.UMax (comp->umaxKey));
			if (u.umax > 0.0 && !u.compliant)
				a.Add ("materials", "error", comp->code + " " + comp->name, 0, Html::Num (c.GetNumber ("area"), 1) + " m\xC2\xB2", "U = " + Html::Num (u.u, 3) + " > U<sub>max</sub> = " + Html::Num (u.umax, 2) + " W/m\xC2\xB2K.",
					   "Rrisni izolimin (kalkulatori i izolimit) ose zgjidhni nj\xC3\xAB kompozit\xC3\xAB tjet\xC3\xABr.");
			if (!comp->umaxKey.empty () && comp->boundary != BoundaryType::Heated) {
				const MouldResult m = Insulation::Mould (*comp, 20.0, project.GetNumber ("myku_phi", 0.5), cat.GlaserClimateFor (project.GetString ("komuna_id")).thetaE);
				if (!m.ok) a.Add ("materials", "warning", comp->code + " " + comp->name, 0, "\xE2\x80\x93", "Rrezik myku n\xC3\xAB sip\xC3\xABrfaqe (f<sub>Rsi</sub> = " + Html::Num (m.fRsi, 3) + " < " + Html::Num (m.fRsiMin, 3) + ").", "Shtoni termoizolim.");
			}
		}
		bool hasEnvelope = false;
		for (const Json::Value& c : model["composites"].AsArray ()) if (const Composite* comp = cat.FindComposite (c.GetString ("code"))) if (!comp->umaxKey.empty ()) hasEnvelope = true;
		if (!hasEnvelope)
			a.Add ("materials", "warning", "Modeli", 0, "\xE2\x80\x93", "Asnj\xC3\xAB kompozit\xC3\xAB ARBS e mb\xC3\xABshtjell\xC3\xABsit n\xC3\xAB model: fizika nd\xC3\xABrtimore nuk mund t\xC3\xAB llogaritet.", "Krijoni kompozitat ARBS dhe p\xC3\xABrdorini n\xC3\xAB muret e jashtme, pllakat dhe kulmet.");
	}
	// ---- 12.4 dokumentacioni i fazes
	if (all || category == "docs") {
		for (const std::string& f : RequiredFields ())
			if (project.GetString (f).empty () && !project[f].IsNumber ())
				a.Add ("docs", "warning", "Projekti", 0, f, "Fusha e projektit \xC2\xAB" + f + "\xC2\xBB \xC3\xABsht\xC3\xAB bosh: del e verdh\xC3\xAB n\xC3\xAB dokumente.", "Plot\xC3\xABsojeni te Projekti \xE2\x80\xBA T\xC3\xAB dh\xC3\xABnat e projektit.");
		const std::string phase = project.GetString ("faza_kodi");
		struct Doc { const char* key; const char* code; const char* name; };
		static const Doc gen[] = { { "P\xC3\xABrshkrimi teknik", "T01", "P\xC3\xABrshkrimi teknik" }, { "fizik\xC3\xABs", "F01", "Elaborati i fizik\xC3\xABs nd\xC3\xABrtimore" },
								   { "paramasa", "A30", "Paramasa dhe parallogaria" }, { "Plani dinamik", "T05", "Plani dinamik" } };
		for (const Json::Value& ph : cat.Phases ()["phases"].AsArray ()) {
			if (ph.GetString ("code") != phase) continue;
			for (const Json::Value& d : ph["documents"].AsArray ()) {
				const std::string doc = d.AsString ();
				bool arbs = false;
				for (const Doc& g : gen)
					if (doc.find (g.key) != std::string::npos) {
						arbs = true;
						if (!docs[g.code].IsString ())
							a.Add ("docs", "warning", g.name, 0, phase, "Dokumenti i faz\xC3\xABs " + phase + " ende nuk \xC3\xABsht\xC3\xAB gjeneruar me ARBS: " + doc + ".", "Gjenerojeni nga moduli p\xC3\xABrkat\xC3\xABs.");
					}
				if (!arbs) a.Add ("docs", "info", doc, 0, phase, "Dokument i faz\xC3\xABs q\xC3\xAB p\xC3\xABrgatitet jasht\xC3\xAB ARBS.", "Shtojeni n\xC3\xAB dosjen e dor\xC3\xABzimit.");
			}
		}
		if (phase.empty ()) a.Add ("docs", "warning", "Projekti", 0, "faza_kodi", "Faza e projektit nuk \xC3\xABsht\xC3\xAB zgjedhur: dokumentet e faz\xC3\xABs nuk mund t\xC3\xAB kontrollohen.", "Zgjidhni faz\xC3\xABn te Projekti.");
	}
	return a.list;
}

std::vector<ReportOutput> QaQc::Report (const Catalog& cat, const Json::Value& project, const Json::Value& office, const Json::Value& issues)
{
	(void) cat;
	static const std::map<std::string, std::string> cats = { { "bim", "Validimi BIM" }, { "geometry", "Gjeometria" }, { "materials", "Materialet" }, { "docs", "Dokumentacioni" } };
	static const std::map<std::string, std::string> sev = { { "error", "Gabim" }, { "warning", "Paralajm\xC3\xABrim" }, { "info", "Info" } };
	int ne = 0, nw = 0, ni = 0;
	for (const Json::Value& i : issues.AsArray ()) { const std::string s = i.GetString ("severity"); (s == "error" ? ne : (s == "warning" ? nw : ni))++; }
	std::ostringstream b;
	b << "<table><tr><th class=\"n\">Gabime</th><th class=\"n\">Paralajm\xC3\xABrime</th><th class=\"n\">Info</th></tr><tr><td class=\"n\">" << ne << "</td><td class=\"n\">" << nw << "</td><td class=\"n\">" << ni << "</td></tr></table>";
	std::vector<std::vector<std::string>> csv = { { "ID", "Kategoria", "Ashp\xC3\xABrsia", "Elementi", "Vendi", "P\xC3\xABrshkrimi", "Korrigjimi" } };
	for (const auto& c : cats) {
		bool any = false;
		for (const Json::Value& i : issues.AsArray ()) if (i.GetString ("category") == c.first) any = true;
		if (!any) continue;
		b << "<h2>" << Html::Esc (c.second) << "</h2><table><tr><th style=\"width:6%\">ID</th><th style=\"width:11%\">Ashp\xC3\xABrsia</th><th style=\"width:20%\">Elementi</th><th style=\"width:16%\">Vendi</th><th>P\xC3\xABrshkrimi</th><th style=\"width:24%\">Korrigjimi</th></tr>";
		for (const Json::Value& i : issues.AsArray ()) {
			if (i.GetString ("category") != c.first) continue;
			const std::string s = i.GetString ("severity");
			b << "<tr><td>" << Html::Esc (i.GetString ("id")) << "</td><td>" << (s == "error" ? "<span class=\"ko\">" : (s == "warning" ? "<span class=\"warn\">" : "<span class=\"note\">")) << sev.at (s) << "</span></td><td>"
			  << Html::Esc (i.GetString ("element")) << "</td><td>" << Html::Esc (i.GetString ("location")) << "</td><td>" << i.GetString ("message") << "</td><td>" << Html::Esc (i.GetString ("fix")) << "</td></tr>";
			csv.push_back ({ i.GetString ("id"), c.second, sev.at (s), i.GetString ("element"), i.GetString ("location"), i.GetString ("message"), i.GetString ("fix") });
		}
		b << "</table>";
	}
	if (issues.Size () == 0) b << "<p class=\"ok\">Nuk u gjet\xC3\xABn gabime.</p>";
	const std::string base = Html::Slug (project.GetString ("nr", "ARBS")) + "_" + Html::Slug (project.GetString ("faza_kodi", "PKR")) + "_Q01_Raporti-i-gabimeve";
	return { { base + ".html", Reports::Document ("RAPORTI I GABIMEVE (QA/QC)", b.str (), project, office, false, true), "text/html" }, { base + ".csv", Reports::Csv (csv), "text/csv" } };
}

}	// namespace ARBS
