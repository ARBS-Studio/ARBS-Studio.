// =============================================================================
// ARBS Studio - Core : Checks.cpp
// =============================================================================
#include "Checks.hpp"

#include <algorithm>
#include <cmath>
#include <sstream>

namespace ARBS {

namespace {

std::string Lower (std::string s)
{
	for (size_t i = 0; i + 1 < s.size (); ++i)
		if (static_cast<unsigned char> (s[i]) == 0xC3 && (static_cast<unsigned char> (s[i + 1]) == 0x8B || static_cast<unsigned char> (s[i + 1]) == 0x87))
			s[i + 1] = static_cast<char> (static_cast<unsigned char> (s[i + 1]) + 0x20);
	for (char& c : s) if (static_cast<unsigned char> (c) < 0x80) c = static_cast<char> (std::tolower (static_cast<unsigned char> (c)));
	return s;
}

Json::Value Row (const std::string& item, int story, const std::string& value, const std::string& limit, bool ok, const std::string& note = std::string ())
{
	Json::Value r = Json::Value::MakeObject ();
	r.Set ("item", item);
	r.Set ("story", story);
	r.Set ("value", value);
	r.Set ("limit", limit);
	r.Set ("ok", ok);
	if (!note.empty ()) r.Set ("note", note);
	return r;
}

std::string Cm (double m) { return Html::Num (m * 100.0, 1) + " cm"; }

}	// namespace

bool Checks::IsCollective (const Json::Value& project)
{
	const std::string d = project.GetString ("destinimi_kodi");
	return !(d.empty () || d == "BI");
}

Json::Value Checks::Rooms (const Json::Value& criteria, const Json::Value& model)
{
	Json::Value rows = Json::Value::MakeArray ();
	for (const Json::Value& z : model["zones"].AsArray ()) {
		const std::string n = Lower (z.GetString ("name"));
		for (const Json::Value& r : criteria["rooms"]["rules"].AsArray ()) {
			bool hit = false;
			for (const Json::Value& m : r["match"].AsArray ()) if (n.find (Lower (m.AsString ())) != std::string::npos) hit = true;
			if (!hit) continue;
			const double a = z.GetNumber ("area"), min = r.GetNumber ("minArea");
			rows.Push (Row (z.GetString ("number") + " " + z.GetString ("name"), z.GetInt ("story"), Html::Num (a, 2) + " m\xC2\xB2", "\xE2\x89\xA5 " + Html::Num (min, 1) + " m\xC2\xB2", a + 1e-9 >= min));
			break;
		}
	}
	return rows;
}

Json::Value Checks::Stairs (const Json::Value& criteria, const Json::Value& model, bool collective)
{
	const Json::Value& c = criteria["stairs"];
	Json::Value rows = Json::Value::MakeArray ();
	for (const Json::Value& s : model["stairs"].AsArray ()) {
		const std::string id = s.GetString ("id").empty () ? std::string ("Shkalla") : s.GetString ("id");
		const double h = s.GetNumber ("riser"), b = s.GetNumber ("tread"), w = s.GetNumber ("width");
		const int st = s.GetInt ("story");
		if (h > 0.0) rows.Push (Row (id + " \xE2\x80\x93 lart\xC3\xABsia e shkall\xC3\xABs h", st, Cm (h), "\xE2\x89\xA4 " + Cm (c.GetNumber ("maxRiser")), h <= c.GetNumber ("maxRiser") + 1e-9));
		if (b > 0.0) rows.Push (Row (id + " \xE2\x80\x93 thell\xC3\xABsia e shkel\xC3\xABs b", st, Cm (b), "\xE2\x89\xA5 " + Cm (c.GetNumber ("minTread")), b + 1e-9 >= c.GetNumber ("minTread")));
		if (h > 0.0 && b > 0.0) {
			const double bl = 2.0 * h + b;
			rows.Push (Row (id + " \xE2\x80\x93 2h + b (Blondel)", st, Cm (bl), Cm (c.GetNumber ("blondelMin")) + " \xE2\x80\x93 " + Cm (c.GetNumber ("blondelMax")),
							bl + 1e-9 >= c.GetNumber ("blondelMin") && bl <= c.GetNumber ("blondelMax") + 1e-9));
		}
		if (w > 0.0) {
			const double mw = collective ? c.GetNumber ("minWidthCollective") : c.GetNumber ("minWidth");
			rows.Push (Row (id + " \xE2\x80\x93 gjer\xC3\xABsia e krahut", st, Cm (w), "\xE2\x89\xA5 " + Cm (mw), w + 1e-9 >= mw));
		}
	}
	return rows;
}

Json::Value Checks::Ramps (const Json::Value& criteria, const Json::Value& ramps)
{
	const Json::Value& c = criteria["ramps"];
	Json::Value rows = Json::Value::MakeArray ();
	for (const Json::Value& r : ramps.AsArray ()) {
		const double l = r.GetNumber ("length"), h = r.GetNumber ("height");
		if (l <= 0.0) continue;
		const bool vehicle = r.GetString ("kind") == "vehicle";
		const double slope = 100.0 * h / l;
		const double max = vehicle ? c.GetNumber ("maxSlopeVehicle") : c.GetNumber ("maxSlopePedestrian");
		const std::string name = r.GetString ("name", "Rampa");
		rows.Push (Row (name + " \xE2\x80\x93 pjerr\xC3\xABsia", 0, Html::Num (slope, 2) + " %", "\xE2\x89\xA4 " + Html::Num (max, 2) + " %", slope <= max + 1e-9));
		if (!vehicle) rows.Push (Row (name + " \xE2\x80\x93 gjat\xC3\xABsia pa pushimore", 0, Html::Num (l, 2) + " m", "\xE2\x89\xA4 " + Html::Num (c.GetNumber ("maxRunPedestrian"), 1) + " m", l <= c.GetNumber ("maxRunPedestrian") + 1e-9));
	}
	return rows;
}

Json::Value Checks::Accessibility (const Json::Value& criteria, const Json::Value& model, const Json::Value& project)
{
	const Json::Value& c = criteria["access"];
	Json::Value rows = Json::Value::MakeArray ();
	// dyert: hyrjet (emri i tipit permban "hyrj"/"entrance" ose dera ne perdhese me gjeresi me te madhe) dhe te brendshmet
	double maxGround = 0.0;
	for (const Json::Value& o : model["openings"].AsArray ())
		if (o.GetString ("kind") == "door" && o.GetInt ("story") == 0) maxGround = std::max (maxGround, o.GetNumber ("width"));
	int narrow = 0, doors = 0;
	std::string narrowList;
	for (const Json::Value& o : model["openings"].AsArray ()) {
		if (o.GetString ("kind") != "door") continue;
		++doors;
		const double w = o.GetNumber ("width");
		if (w + 1e-9 < c.GetNumber ("minInteriorDoor")) {
			++narrow;
			if (narrow <= 8) narrowList += (narrowList.empty () ? "" : ", ") + (o.GetString ("id").empty () ? std::string ("pa ID") : o.GetString ("id")) + " (" + Cm (w) + ")";
		}
	}
	if (maxGround > 0.0)
		rows.Push (Row ("Dera e hyrjes kryesore (m\xC3\xAB e gjera n\xC3\xAB p\xC3\xABrdhes\xC3\xAB)", 0, Cm (maxGround), "\xE2\x89\xA5 " + Cm (c.GetNumber ("minEntranceDoor")), maxGround + 1e-9 >= c.GetNumber ("minEntranceDoor"), "gjer\xC3\xABsia nominale e hapjes"));
	if (doors > 0)
		rows.Push (Row ("Dyert e brendshme (" + std::to_string (doors) + ")", 0, narrow == 0 ? std::string ("t\xC3\xAB gjitha \xE2\x89\xA5 ") + Cm (c.GetNumber ("minInteriorDoor")) : std::to_string (narrow) + " m\xC3\xAB t\xC3\xAB ngushta: " + narrowList,
						"\xE2\x89\xA5 " + Cm (c.GetNumber ("minInteriorDoor")), narrow == 0, "gjer\xC3\xABsia nominale e hapjes"));
	const int parking = project.GetInt ("parkingu", 0) > 0 ? project.GetInt ("parkingu") : std::atoi (project.GetString ("parkingu").c_str ());
	if (parking > 0) {
		const int need = std::max (c.GetInt ("accessibleParkingMin", 1), static_cast<int> (std::ceil (parking * c.GetNumber ("accessibleParkingShare") - 1e-9)));
		const int have = project.GetInt ("parkingu_pak", 0) > 0 ? project.GetInt ("parkingu_pak") : std::atoi (project.GetString ("parkingu_pak").c_str ());
		rows.Push (Row ("Vendparkingje p\xC3\xABr persona me aft\xC3\xABsi t\xC3\xAB kufizuara", 0, std::to_string (have) + " nga " + std::to_string (parking), "\xE2\x89\xA5 " + std::to_string (need), have >= need));
	}
	return rows;
}

Json::Value Checks::ComplianceRows (const Json::Value& criteria, const Json::Value& model, const Json::Value& project)
{
	Json::Value out = Json::Value::MakeArray ();
	auto add = [&] (const char* area, const Json::Value& rows, const std::string& source) {
		for (const Json::Value& r : rows.AsArray ()) {
			Json::Value o = Json::Value::MakeObject ();
			o.Set ("area", area);
			o.Set ("req", r.GetString ("item") + " " + r.GetString ("limit"));
			o.Set ("source", source);
			o.Set ("value", r.GetString ("value"));
			o.Set ("result", r.GetBool ("ok") ? "ok" : "ko");
			out.Push (o);
		}
	};
	add ("Hap\xC3\xABsirat", Rooms (criteria, model), criteria["rooms"].GetString ("source"));
	add ("Shkall\xC3\xABt", Stairs (criteria, model, IsCollective (project)), criteria["stairs"].GetString ("source"));
	add ("Rampat", Ramps (criteria, project["rampat"]), criteria["ramps"].GetString ("source"));
	add ("Qasshm\xC3\xABria", Accessibility (criteria, model, project), criteria["access"].GetString ("source"));
	return out;
}

std::vector<ReportOutput> Checks::Report (const Catalog& cat, const Json::Value& project, const Json::Value& office, const Json::Value& model, const std::string& kind)
{
	const Json::Value& cr = cat.Checks ();
	struct Part { const char* key; const char* title; Json::Value rows; std::string source; };
	std::vector<Part> parts;
	if (kind.empty () || kind == "rooms") parts.push_back ({ "rooms", "Dimensionet e hap\xC3\xABsirave", Rooms (cr, model), cr["rooms"].GetString ("source") });
	if (kind.empty () || kind == "stairs") parts.push_back ({ "stairs", "Verifikimi i shkall\xC3\xABve", Stairs (cr, model, IsCollective (project)), cr["stairs"].GetString ("source") });
	if (kind.empty () || kind == "ramps") parts.push_back ({ "ramps", "Verifikimi i rampave", Ramps (cr, project["rampat"]), cr["ramps"].GetString ("source") });
	if (kind.empty () || kind == "access") parts.push_back ({ "access", "Qasshm\xC3\xABria", Accessibility (cr, model, project), cr["access"].GetString ("source") });
	std::ostringstream b;
	int ok = 0, ko = 0;
	for (const Part& p : parts) {
		b << "<h2>" << Html::Esc (p.title) << "</h2><p class=\"note\">Kriteri: " << Html::Esc (p.source) << ".</p>";
		if (p.rows.Size () == 0) { b << "<p class=\"note\">Nuk ka elemente p\xC3\xABr k\xC3\xABt\xC3\xAB kontroll n\xC3\xAB model.</p>"; continue; }
		b << "<table><tr><th>Elementi</th><th class=\"n\">Vlera</th><th class=\"n\">Kriteri</th><th class=\"c\">Rezultati</th></tr>";
		for (const Json::Value& r : p.rows.AsArray ()) {
			(r.GetBool ("ok") ? ok : ko)++;
			b << "<tr><td>" << Html::Esc (r.GetString ("item")) << (r.GetString ("note").empty () ? "" : "<br><span class=\"note\">" + Html::Esc (r.GetString ("note")) + "</span>")
			  << "</td><td class=\"n\">" << Html::Esc (r.GetString ("value")) << "</td><td class=\"n\">" << Html::Esc (r.GetString ("limit")) << "</td><td class=\"c\">"
			  << (r.GetBool ("ok") ? "<span class=\"ok\">Plot\xC3\xABson</span>" : "<span class=\"ko\">Nuk plot\xC3\xABson</span>") << "</td></tr>";
		}
		b << "</table>";
	}
	b << "<p><b>Plot\xC3\xABson:</b> " << ok << " \xC2\xB7 <b>Nuk plot\xC3\xABson:</b> " << ko << "</p>";
	const std::string base = Html::Slug (project.GetString ("nr", "ARBS")) + "_" + Html::Slug (project.GetString ("faza_kodi", "PKR")) + "_T10_Dimensionimi";
	return { { base + ".html", Reports::Document ("DIMENSIONIMI DHE QASSHM\xC3\x8BRIA", b.str (), project, office, false), "text/html" } };
}

}	// namespace ARBS
