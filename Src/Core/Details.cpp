// =============================================================================
// ARBS Studio - Core : Details.cpp
// =============================================================================
#include "Details.hpp"

#include <algorithm>
#include <cmath>
#include <sstream>

namespace ARBS {

namespace {

const char* Fill (const Material* m)
{
	if (m == nullptr) return "#ffffff";
	const std::string& g = m->group;
	if (g == "Konstruksion") return "#b9bfc6";
	if (g == "Murature") return "#d99a73";
	if (g == "Termoizolim") return "#f4e27a";
	if (g == "Membrana") return "#3b4a5a";
	if (g == "Suva" || g == "Fasad\xC3\xAB") return "#ece7dc";
	if (g == "Dysheme") return "#c8b28c";
	if (g == "Dru") return "#b8875a";
	if (g == "Dheu") return "#a59a83";
	if (g == "Mbules\xC3\xAB") return "#8a6d5a";
	if (m->air) return "#ffffff";
	return "#dddddd";
}

std::string N (double v) { std::ostringstream o; o.setf (std::ios::fixed); o.precision (1); o << v; return o.str (); }

// vizatimi: koordinatat ne mm, y poshte; shkalla px/mm
struct Draw {
	double s = 0.45, ox = 40, oy = 40;
	std::ostringstream o;
	std::vector<std::string> legend;
	std::vector<const Material*> legendMat;
	int Mark (const Layer& l) {
		const std::string t = Html::Num (l.thickness * 1000.0, 0) + " mm " + (l.material ? l.material->name : std::string ("?"));
		for (size_t i = 0; i < legend.size (); ++i) if (legend[i] == t) return static_cast<int> (i) + 1;
		legend.push_back (t);
		legendMat.push_back (l.material);
		return static_cast<int> (legend.size ());
	}
	void Rect (double x, double y, double w, double h, const char* fill, const char* stroke = "#333", double sw = 0.6) {
		if (w < 0) { x += w; w = -w; }
		if (h < 0) { y += h; h = -h; }
		o << "<rect x=\"" << N (ox + x * s) << "\" y=\"" << N (oy + y * s) << "\" width=\"" << N (w * s) << "\" height=\"" << N (h * s) << "\" fill=\"" << fill << "\" stroke=\"" << stroke << "\" stroke-width=\"" << sw << "\"/>";
	}
	void Poly (const std::vector<std::pair<double, double>>& p, const char* fill, const char* stroke = "#333", double sw = 0.6) {
		o << "<polygon points=\"";
		for (const auto& q : p) o << N (ox + q.first * s) << "," << N (oy + q.second * s) << " ";
		o << "\" fill=\"" << fill << "\" stroke=\"" << stroke << "\" stroke-width=\"" << sw << "\"/>";
	}
	void Line (double x1, double y1, double x2, double y2, const char* stroke = "#333", double sw = 0.8, bool dash = false) {
		o << "<line x1=\"" << N (ox + x1 * s) << "\" y1=\"" << N (oy + y1 * s) << "\" x2=\"" << N (ox + x2 * s) << "\" y2=\"" << N (oy + y2 * s) << "\" stroke=\"" << stroke << "\" stroke-width=\"" << sw << "\"" << (dash ? " stroke-dasharray=\"6 4\"" : "") << "/>";
	}
	void Text (double x, double y, const std::string& t, int size = 10, const char* anchor = "middle", const char* fill = "#1d2733") {
		o << "<text x=\"" << N (ox + x * s) << "\" y=\"" << N (oy + y * s) << "\" font-size=\"" << size << "\" text-anchor=\"" << anchor << "\" fill=\"" << fill << "\" font-family=\"Segoe UI, Arial\">" << Html::Esc (t) << "</text>";
	}
	void Tag (double x, double y, int n) {
		o << "<circle cx=\"" << N (ox + x * s) << "\" cy=\"" << N (oy + y * s) << "\" r=\"7\" fill=\"#fff\" stroke=\"#135027\"/>";
		o << "<text x=\"" << N (ox + x * s) << "\" y=\"" << N (oy + y * s + 3.5) << "\" font-size=\"9\" text-anchor=\"middle\" fill=\"#135027\" font-family=\"Arial\">" << n << "</text>";
	}
	// muri vertikal: shtresat nga jashte (x0) -> brenda; kthen x te faqes se brendshme dhe x-et e berthames
	double Wall (const Composite& w, double x0, double y0, double y1, double* coreA = nullptr, double* coreB = nullptr, bool tags = true) {
		double x = x0;
		for (const Layer& l : w.layers) {
			const double t = l.thickness * 1000.0;
			Rect (x, y0, t, y1 - y0, Fill (l.material));
			if (l.core) { if (coreA) *coreA = x; if (coreB) *coreB = x + t; }
			if (tags) Tag (x + t / 2.0, y0 + 25 + 18 * (Mark (l) % 3), Mark (l));
			x += t;
		}
		return x;
	}
	// pllaka horizontale: shtresat nga lart (y0) -> poshte; kthen y te faqes se poshtme dhe y-et e berthames
	double Slab (const Composite& c, double x0, double x1, double y0, double* coreA = nullptr, double* coreB = nullptr, bool tags = true) {
		double y = y0;
		for (const Layer& l : c.layers) {
			const double t = l.thickness * 1000.0;
			Rect (x0, y, x1 - x0, t, Fill (l.material));
			if (l.core) { if (coreA) *coreA = y; if (coreB) *coreB = y + t; }
			if (tags) Tag (x1 - 40 - 30 * (Mark (l) % 3), y + t / 2.0, Mark (l));
			y += t;
		}
		return y;
	}
};


bool Matches (const std::string& code, const std::string& pattern)
{
	std::istringstream in (pattern);
	std::string p;
	while (std::getline (in, p, '|')) {
		if (p.empty ()) continue;
		if (p.size () == 2 ? code.rfind (p + "-", 0) == 0 : code == p) return true;
	}
	return false;
}

}	// namespace

const Composite* Details::PickComposite (const Catalog& cat, const Json::Value& model, const std::string& pattern)
{
	const Composite* best = nullptr;
	double area = 0.0;
	for (const Json::Value& c : model["composites"].AsArray ()) {
		const std::string code = c.GetString ("code");
		if (!Matches (code, pattern) || c.GetNumber ("area") <= area) continue;
		if (const Composite* comp = cat.FindComposite (code)) { best = comp; area = c.GetNumber ("area"); }
	}
	return best;
}

Json::Value Details::Available (const Catalog& cat, const Json::Value& model, const std::string& group)
{
	Json::Value out = Json::Value::MakeArray ();
	for (const Json::Value& d : cat.Details ()["details"].AsArray ()) {
		if (!group.empty () && d.GetString ("group") != group) continue;
		const Composite* w = PickComposite (cat, model, d.GetString ("wall"));
		if (w == nullptr) continue;
		const Composite* sl = d.Has ("slab") ? PickComposite (cat, model, d.GetString ("slab")) : nullptr;
		const Composite* rf = d.Has ("roof") ? PickComposite (cat, model, d.GetString ("roof")) : nullptr;
		if (d.Has ("slab") && sl == nullptr) continue;
		if (d.Has ("roof") && rf == nullptr) continue;
		Json::Value o = d;
		o.Set ("wallCode", w->code);
		if (sl) o.Set ("slabCode", sl->code);
		if (rf) o.Set ("roofCode", rf->code);
		out.Push (o);
	}
	return out;
}

std::string Details::Svg (const Catalog& cat, const Json::Value& d, const Json::Value& model)
{
	const Composite* w = cat.FindComposite (d.GetString ("wallCode"));
	const Composite* sl = d.Has ("slabCode") ? cat.FindComposite (d.GetString ("slabCode")) : nullptr;
	const Composite* rf = d.Has ("roofCode") ? cat.FindComposite (d.GetString ("roofCode")) : nullptr;
	if (w == nullptr) return std::string ();
	(void) model;
	Draw g;
	const std::string kind = d.GetString ("kind");
	double W = 1400, H = 1000;
	if (kind == "wall-slab" || kind == "balcony") {
		double ca = 0, cb = 0;
		const double xi = g.Wall (*w, 300, 0, 1000, &ca, &cb);
		// pllaka nga faqja e brendshme; berthama e pllakes mbeshtetet ne berthamen e murit
		double sa = 0, sb = 0;
		const double y0 = 420;
		g.Slab (*sl, xi, 1300, y0, &sa, &sb);
		for (const Layer& l : sl->layers) if (l.core) g.Rect (ca, sa, xi - ca, sb - sa, Fill (l.material));
		if (kind == "balcony") {
			// konzola kalon neper izolim: ura termike
			const double bt = sb - sa;
			g.Rect (0, sa, ca, bt, "#b9bfc6", "#b3261e", 1.6);
			g.Text (120, sa - 12, "ura termike", 10, "middle", "#b3261e");
		}
		g.Text (150, 990, "jasht\xC3\xAB", 10);
		g.Text (900, 990, "brenda", 10);
	} else if (kind == "wall-ground") {
		double ca = 0, cb = 0;
		g.Wall (*w, 300, 0, 620, &ca, &cb);
		double sa = 0, sb = 0;
		const double y0 = 560;
		const double yb = g.Slab (*sl, cb, 1350, y0, &sa, &sb);
		// themeli shirit nen berthamen e murit
		const double fw = std::max (500.0, (cb - ca) * 2.0);
		const double fx = (ca + cb) / 2.0 - fw / 2.0;
		g.Rect (fx, std::max (yb, 620.0), fw, 380, "#b9bfc6");
		g.Rect (ca, 620, cb - ca, std::max (yb, 620.0) - 620, "#b9bfc6");
		// izolimi perimetral (XPS) jashte themelit kur muri ka izolim
		for (const Layer& l : w->layers) if (l.material && l.material->group == "Termoizolim") { g.Rect (fx - 60, 560, 60, 440, "#9ecf8e"); break; }
		g.Line (0, 600, fx - 60, 600, "#5c4a2f", 1.4);
		g.Text (120, 590, "terreni", 10);
		g.Text (900, 540, "brenda", 10);
	} else if (kind == "wall-flatroof") {
		double ca = 0, cb = 0;
		g.Wall (*w, 300, 0, 1000, &ca, &cb);
		double sa = 0;
		const double y0 = 300;
		g.Slab (*rf, cb, 1350, y0, &sa);
		// atika: berthama vazhdon lart, izolimi e mbeshtjell, kapaku i llamarines
		g.Rect (ca, 0, cb - ca, y0, "#b9bfc6");
		g.Line (280, -6, cb + 40, -6, "#3b4a5a", 2.2);
		g.Text (120, 990, "jasht\xC3\xAB", 10);
		g.Text (900, 990, "brenda", 10);
	} else if (kind == "wall-pitched") {
		double ca = 0, cb = 0;
		g.Wall (*w, 500, 300, 1000, &ca, &cb);
		// kulmi i pjerret 30 grade mbi murin, streha 500 mm
		const double ang = 30.0 * 3.14159265 / 180.0;
		double off = 0.0;
		for (const Layer& l : rf->layers) {
			const double t = l.thickness * 1000.0;
			const double dy = t / std::cos (ang);
			auto Y = [&] (double x, double k) { return 300.0 - (x - 0.0) * std::tan (ang) + k; };
			g.Poly ({ { 0, Y (0, off) }, { 1400, Y (1400, off) }, { 1400, Y (1400, off + dy) }, { 0, Y (0, off + dy) } }, Fill (l.material));
			g.Tag (1200 - 40 * (g.Mark (l) % 3), Y (1200, off + dy / 2.0), g.Mark (l));
			off += dy;
		}
		g.oy += 300 * g.s;
		H = 1300;
		g.Text (200, 690, "jasht\xC3\xAB", 10);
		g.Text (1100, 690, "brenda", 10);
	} else if (kind == "window-reveal" || kind == "window-sill") {
		// prerje: muri me hapjen; korniza 70 mm ne kufirin izolim/berthame, izolimi kthehet 30 mm mbi kornize
		double ca = 0, cb = 0;
		g.Wall (*w, 300, 0, 420, &ca, &cb);
		g.Wall (*w, 300, 620, 1000, nullptr, nullptr, false);
		g.Rect (ca, 420, 70, 200, "#ffffff", "#002142", 1.4);
		g.Line (ca + 35, 420, ca + 35, 620, "#7aa7d8", 1.0);
		g.Rect (ca - 30, 400, 30, 240, "#f4e27a");
		g.Text (ca + 35, 525, kind == "window-sill" ? "dritarja" : "korniza", 9);
		if (kind == "window-sill") g.Line (220, 640, ca, 620, "#3b4a5a", 2.0);
		g.Text (150, 990, "jasht\xC3\xAB", 10);
		g.Text (900, 990, "brenda", 10);
	} else if (kind == "corner") {
		// kendi: dy mure ne plan; izolimi i vazhdueshem rreth kendit
		double x = 300, y = 300;
		g.Wall (*w, 300, 300, 1000);
		for (const Layer& l : w->layers) {
			const double t = l.thickness * 1000.0;
			g.Rect (x, y, 1350 - x, t, Fill (l.material));
			x += t; y += t;
		}
		g.Text (150, 200, "jasht\xC3\xAB", 10);
		g.Text (900, 900, "brenda", 10);
	} else {
		return std::string ();
	}
	std::ostringstream svg;
	const int pw = static_cast<int> (W * g.s + 80), ph = static_cast<int> (H * g.s + 80);
	svg << "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"" << pw << "\" height=\"" << ph << "\" viewBox=\"0 0 " << pw << " " << ph << "\">" << g.o.str ();
	svg << "<text x=\"" << pw - 8 << "\" y=\"" << ph - 8 << "\" font-size=\"9\" text-anchor=\"end\" fill=\"#5c6b79\" font-family=\"Arial\">pa shkall\xC3\xAB \xC2\xB7 " << Html::Esc (w->code)
		<< (sl ? " / " + Html::Esc (sl->code) : std::string ()) << (rf ? " / " + Html::Esc (rf->code) : std::string ()) << "</text></svg>";
	std::ostringstream leg;
	leg << "<ol class=\"legend-list\">";
	for (size_t i = 0; i < g.legend.size (); ++i)
		leg << "<li><i style=\"display:inline-block;width:10px;height:10px;background:" << Fill (g.legendMat[i]) << ";border:1px solid #333;margin-right:5px\"></i>" << Html::Esc (g.legend[i]) << "</li>";
	leg << "</ol>";
	return svg.str () + leg.str ();
}

std::vector<ReportOutput> Details::Library (const Catalog& cat, const Json::Value& project, const Json::Value& office, const Json::Value& model, const std::string& group)
{
	const Json::Value list = Available (cat, model, group);
	std::ostringstream b;
	b << "<p>Detaje skematike t\xC3\xAB lidhjeve kryesore, t\xC3\xAB vizatuara nga kompozitat ARBS t\xC3\xAB p\xC3\xABrdorura n\xC3\xAB model (shtresat dhe trash\xC3\xABsit\xC3\xAB reale). Jan\xC3\xAB pa shkall\xC3\xAB; p\xC3\xABr PZ detajohen n\xC3\xAB Archicad. \xCF\x88 = vlera orientuese sipas EN ISO 14683.</p>";
	if (list.Size () == 0) b << "<p class=\"note\">Modeli nuk ka kompozitat ARBS t\xC3\xAB nevojshme p\xC3\xABr detajet e k\xC3\xABsaj kategorie (p.sh. MJ- p\xC3\xABr muret, DY-/TH- p\xC3\xABr dyshemet\xC3\xAB, KR-/KP- p\xC3\xABr kulmet).</p>";
	const Json::Value& tb = cat.ThermalBridges ();
	for (const Json::Value& d : list.AsArray ()) {
		double psi = 0.0;
		std::string psiName;
		for (const Json::Value& j : tb["junctions"].AsArray ()) if (j.GetString ("id") == d.GetString ("psi")) { psi = j.GetNumber ("psi"); psiName = j.GetString ("name"); }
		b << "<h2>" << Html::Esc (d.GetString ("id")) << " \xE2\x80\x93 " << Html::Esc (d.GetString ("name")) << "</h2>";
		b << "<div class=\"detail\">" << Svg (cat, d, model) << "</div>";
		if (!psiName.empty ()) b << "<p class=\"note\">Ura termike: " << Html::Esc (psiName) << ", \xCF\x88 = " << Html::Num (psi, 2) << " W/mK.</p>";
	}
	const std::string base = Html::Slug (project.GetString ("nr", "ARBS")) + "_" + Html::Slug (project.GetString ("faza_kodi", "PZ")) + "_A30_Detajet" + (group.empty () ? std::string () : "-" + group);
	return { { base + ".html", Reports::Document ("BIBLIOTEKA E DETAJEVE", b.str (), project, office, false), "text/html" } };
}

}	// namespace ARBS
