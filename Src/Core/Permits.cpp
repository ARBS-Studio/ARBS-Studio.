// =============================================================================
// ARBS Studio - Core : Permits.cpp
// =============================================================================
#include "Permits.hpp"
#include "Export.hpp"

#include <cmath>
#include <sstream>

namespace ARBS {

namespace {

std::string Text (const Json::Value& v)
{
	if (v.IsString ()) return v.AsString ();
	if (v.IsNumber ()) return Html::Num (v.AsNumber (), std::fabs (v.AsNumber () - std::round (v.AsNumber ())) < 1e-9 ? 0 : 2);
	return "";
}

double Number (const Json::Value& v)
{
	if (v.IsNumber ()) return v.AsNumber ();
	if (!v.IsString ()) return 0.0;
	std::string s = v.AsString ();
	for (char& c : s) if (c == ',') c = '.';
	return std::atof (s.c_str ());
}

std::string DesignerLine (const Json::Value& d)
{
	std::string s = d.GetString ("emri");
	if (s.empty ()) return s;
	if (!d.GetString ("titulli").empty ()) s = d.GetString ("titulli") + " " + s;
	if (!d.GetString ("licenca").empty ()) s += ", licenca nr. " + d.GetString ("licenca");
	return s;
}

std::string Prefill (const std::string& src, const Json::Value& project, const Json::Value& office, const Json::Value& model)
{
	if (src.rfind ("project:", 0) == 0) return Text (project[src.substr (8)]);
	if (src.rfind ("office:", 0) == 0) return Text (office[src.substr (7)]);
	if (src == "model:net") {
		double a = 0.0;
		for (const Json::Value& z : model["zones"].AsArray ()) a += z.GetNumber ("area");
		return a > 0.0 ? Html::Num (a, 2) : "";
	}
	const double plot = Number (project["sip_parceles"]);
	if (src == "calc:ishpk" && plot > 0.0 && Number (project["gjurma"]) > 0.0) return Html::Num (Number (project["gjurma"]) / plot * 100.0, 1);
	if (src == "calc:isn" && plot > 0.0 && Number (project["bts"]) > 0.0) return Html::Num (Number (project["bts"]) / plot, 2);
	return "";
}

std::string BaseName (const Json::Value& project, const std::string& code, const std::string& name)
{
	return Html::Slug (project.GetString ("nr", "ARBS")) + "_" + Html::Slug (project.GetString ("faza_kodi", "PK")) + "_" + code + "_" + name;
}

std::vector<ReportOutput> Both (const std::string& base, const std::string& html)
{
	return { { base + ".docx", Export::HtmlToDocx (html), "application/vnd.openxmlformats-officedocument.wordprocessingml.document" }, { base + ".html", html, "text/html" } };
}

std::string Missing () { return "<span class=\"miss\">____________________</span>"; }

std::string Or (const std::string& s) { return s.empty () ? Missing () : Html::Esc (s); }

}	// namespace

Json::Value Permits::Form (const Catalog& cat, const std::string& id, const Json::Value& project, const Json::Value& office, const Json::Value& model)
{
	const Json::Value& all = cat.Permits ();
	Json::Value form;
	for (const Json::Value& f : all["forms"].AsArray ()) if (f.GetString ("id") == id) form = f;
	if (!form.IsObject ()) return form;

	Json::Value sections = Json::Value::MakeArray ();
	auto section = [] (const std::string& title) {
		Json::Value s = Json::Value::MakeObject ();
		s.Set ("title", title);
		return s;
	};
	auto field = [] (const char* key, const std::string& label, const char* type) {
		Json::Value f = Json::Value::MakeObject ();
		f.Set ("key", key);
		f.Set ("label", label);
		f.Set ("type", type);
		return f;
	};
	if (form.GetString ("include") == "leje") {
		for (const Json::Value& s : all["leje"]["before"].AsArray ()) sections.Push (s);
		Json::Value des = section ("3. Hartuesit e projektit"), df = Json::Value::MakeArray ();
		const Json::Value designers = Designers (cat, project, office);
		for (const Json::Value& d : form["designers"].AsArray ()) {
			Json::Value f = d;
			for (const Json::Value& x : designers.AsArray ()) if (x.GetString ("id") == d.GetString ("role")) f.Set ("auto", DesignerLine (x));
			df.Push (f);
		}
		df.Push (field ("p_tj", "T\xC3\xAB tjer\xC3\xAB", "text"));
		des.Set ("fields", df);
		sections.Push (des);
		Json::Value det = section ("4. Detajet e nd\xC3\xABrtimit"), tf = Json::Value::MakeArray ();
		Json::Value kind = field ("lloji", "Lloji i nd\xC3\xABrtimit", "choice"), opts = Json::Value::MakeArray ();
		for (const char* o : { "Nd\xC3\xABrtim i ri", "Rind\xC3\xABrtim", "Riparim" }) opts.Push (Json::Value (o));
		kind.Set ("options", opts);
		Json::Value use = field ("perdorimi", "P\xC3\xABrdorimi", "choice");
		use.Set ("options", form["uses"]);
		tf.Push (kind);
		tf.Push (use);
		tf.Push (field ("ndryshim", "Ndryshim i destinimit", "yn"));
		det.Set ("fields", tf);
		sections.Push (det);
		for (const Json::Value& s : all["leje"]["after"].AsArray ()) sections.Push (s);
		Json::Value docs = section ("8.2 Dokumentet nga aplikuesi");
		docs.Set ("fields", form["docs"]);
		sections.Push (docs);
	} else {
		sections = form["sections"];
	}

	const Json::Value& saved = project["formularet"][id];
	for (Json::Value& s : sections.AsArray ()) {
		Json::Value fields = s["fields"];
		for (Json::Value& f : fields.AsArray ()) {
			const std::string key = f.GetString ("key");
			const std::string automatic = f.GetString ("auto").empty () ? Prefill (f.GetString ("src"), project, office, model) : f.GetString ("auto");
			f.Set ("auto", automatic);
			f.Set ("value", saved.IsObject () && saved[key].IsString () && !saved[key].AsString ().empty () ? saved[key].AsString () : automatic);
			if (f.GetString ("type").empty ()) f.Set ("type", "text");
		}
		s.Set ("fields", fields);
	}
	form.Set ("sections", sections);
	if (form.GetString ("note").empty ()) form.Set ("note", all.GetString ("note"));
	return form;
}

std::vector<ReportOutput> Permits::FormReport (const Json::Value& form, const Json::Value& project, const Json::Value& office)
{
	std::ostringstream b;
	b << "<p><b>Komuna: " << Or (project.GetString ("komuna")) << "</b><br>" << Html::Esc (form.GetString ("ref")) << "</p>";
	b << "<p class=\"note\">" << Html::Esc (form.GetString ("note")) << "</p>";
	for (const Json::Value& s : form["sections"].AsArray ()) {
		b << "<h3>" << Html::Esc (s.GetString ("title")) << "</h3><table>";
		for (const Json::Value& f : s["fields"].AsArray ()) {
			const std::string type = f.GetString ("type"), v = f.GetString ("value");
			b << "<tr><td style=\"width:52%\">" << Html::Esc (f.GetString ("label")) << "</td><td>";
			if (type == "yn" || type == "yna" || type == "choice") {
				std::vector<std::string> opts;
				if (type == "choice") for (const Json::Value& o : f["options"].AsArray ()) opts.push_back (o.AsString ());
				else { opts = { "Po", "Jo" }; if (type == "yna") opts.push_back ("NA"); }
				for (size_t i = 0; i < opts.size (); ++i)
					b << (i ? " &nbsp; " : "") << (opts[i] == v ? "<b>[X] " : "[&nbsp;&nbsp;] ") << Html::Esc (opts[i]) << (opts[i] == v ? "</b>" : "");
			} else {
				b << (v.empty () ? Missing () : Html::Esc (v));
			}
			b << "</td></tr>";
		}
		b << "</table>";
	}
	b << "<h3>Deklarata e aplikuesit</h3><p>Deklaroj se t\xC3\xAB dh\xC3\xABnat e m\xC3\xABsip\xC3\xABrme jan\xC3\xAB t\xC3\xAB sakta dhe t\xC3\xAB plota.</p>";
	b << "<table><tr><td>Data: " << Missing () << "</td><td>N\xC3\xABnshkrimi i aplikuesit: " << Missing () << "</td></tr></table>";
	return Both (BaseName (project, form.GetString ("code"), form.GetString ("file")), Reports::Document (form.GetString ("title"), b.str (), project, office, false));
}

Json::Value Permits::Designers (const Catalog& cat, const Json::Value& project, const Json::Value& office)
{
	Json::Value out = Json::Value::MakeArray ();
	const Json::Value& saved = project["projektuesit_roleve"];
	for (const Json::Value& r : cat.Permits ()["roles"].AsArray ()) {
		Json::Value d = r;
		const std::string id = r.GetString ("id");
		const bool has = saved.IsObject () && saved[id].IsObject ();
		for (const char* k : { "emri", "titulli", "licenca" }) d.Set (k, has ? saved[id].GetString (k) : std::string ());
		if (id == "arkitekt" && !has) {
			d.Set ("emri", office.GetString ("arkitekti"));
			d.Set ("titulli", office.GetString ("titulli"));
			d.Set ("licenca", office.GetString ("licenca"));
		}
		out.Push (d);
	}
	return out;
}

std::vector<ReportOutput> Permits::DesignerDocs (const Json::Value& designers, const std::string& kind, const Json::Value& project, const Json::Value& office)
{
	std::vector<const Json::Value*> list;
	for (const Json::Value& d : designers.AsArray ()) if (!d.GetString ("emri").empty ()) list.push_back (&d);
	if (list.empty ()) return {};

	std::ostringstream obj;
	obj << "<table><tr><td style=\"width:30%\">Objekti</td><td><b>" << Or (project.GetString ("emri")) << "</b> " << Html::Esc (project.GetString ("destinimi")) << "</td></tr>"
		<< "<tr><td>Investitori</td><td>" << Or (project.GetString ("investitori")) << "</td></tr>"
		<< "<tr><td>Lokacioni</td><td>" << Or (project.GetString ("vendi", project.GetString ("adresa"))) << ", Komuna " << Or (project.GetString ("komuna")) << ", ZK " << Or (project.GetString ("zona_kadastrale")) << ", parcela nr. " << Or (project.GetString ("parcela")) << "</td></tr>"
		<< "<tr><td>Faza</td><td>" << Or (project.GetString ("faza")) << "</td></tr></table>";
	const std::string date = project.GetString ("data"), company = office.GetString ("kompania");
	std::ostringstream sign;
	sign << "<table><tr><td>Vendi dhe data: " << (date.empty () ? Missing () : Html::Esc (date)) << "</td><td>";

	if (kind == "vendimi") {
		std::ostringstream b;
		b << "<p>N\xC3\xAB baz\xC3\xAB t\xC3\xAB Ligjit Nr. 04/L-110 p\xC3\xABr Nd\xC3\xABrtim, " << Html::Esc (company) << " merr k\xC3\xABt\xC3\xAB:</p><h2>VENDIM</h2><p>p\xC3\xABr caktimin e projektuesve p\xC3\xABrgjegj\xC3\xABs p\xC3\xABr hartimin e dokumentacionit teknik.</p>" << obj.str ();
		b << "<h3>1. Projektuesit p\xC3\xABrgjegj\xC3\xABs</h3><table><tr><th>Fusha</th><th>Emri dhe mbiemri</th><th>Titulli</th><th>Nr. i licenc\xC3\xABs</th></tr>";
		for (const Json::Value* d : list)
			b << "<tr><td>" << Html::Esc (d->GetString ("name")) << "</td><td><b>" << Html::Esc (d->GetString ("emri")) << "</b></td><td>" << Html::Esc (d->GetString ("titulli")) << "</td><td>" << Or (d->GetString ("licenca")) << "</td></tr>";
		b << "</table><h3>2. Detyrat</h3><p>Secili projektues p\xC3\xABrgjigjet p\xC3\xABr sakt\xC3\xABsin\xC3\xAB e pjes\xC3\xABs s\xC3\xAB vet t\xC3\xAB dokumentacionit, p\xC3\xABr harmonizimin e saj me pjes\xC3\xABt e tjera dhe p\xC3\xABr p\xC3\xABrputhjen me kushtet nd\xC3\xABrtimore.</p>";
		b << "<h3>3. Hyrja n\xC3\xAB fuqi</h3><p>Vendimi hyn n\xC3\xAB fuqi dit\xC3\xABn e n\xC3\xABnshkrimit dhe i bashk\xC3\xABngjitet dokumentacionit teknik.</p>";
		b << sign.str () << "P\xC3\xABr " << Html::Esc (company) << " (n\xC3\xABnshkrimi dhe vula): " << Missing () << "</td></tr></table>";
		return Both (BaseName (project, "L10", "Vendimi-per-projektuesit"), Reports::Document ("VENDIMI P\xC3\x8BR PROJEKTUESIT P\xC3\x8BRGJEGJ\xC3\x8BS", b.str (), project, office, false));
	}
	std::vector<ReportOutput> out;
	for (const Json::Value* d : list) {
		std::ostringstream b;
		b << "<p>Un\xC3\xAB, <b>" << Html::Esc (d->GetString ("titulli") + (d->GetString ("titulli").empty () ? "" : " ") + d->GetString ("emri")) << "</b>, me licenc\xC3\xAB profesionale nr. " << Or (d->GetString ("licenca"))
		  << ", si projektues p\xC3\xABrgjegj\xC3\xABs p\xC3\xABr " << Html::Esc (d->GetString ("part")) << " t\xC3\xAB objektit:</p>" << obj.str ();
		b << "<h3>Deklaroj</h3><ol><li>Pjesa e dokumentacionit p\xC3\xABr t\xC3\xAB cil\xC3\xABn p\xC3\xABrgjigjem \xC3\xABsht\xC3\xAB hartuar sipas kushteve nd\xC3\xABrtimore, legjislacionit dhe standardeve teknike n\xC3\xAB fuqi.</li>"
		  << "<li>Pjesa ime \xC3\xABsht\xC3\xAB e harmonizuar me pjes\xC3\xABt e tjera t\xC3\xAB dokumentacionit teknik.</li><li>Mbaj p\xC3\xABrgjegj\xC3\xABsi profesionale p\xC3\xABr sakt\xC3\xABsin\xC3\xAB e saj.</li></ol>";
		b << sign.str () << "N\xC3\xABnshkrimi dhe vula: " << Missing () << "</td></tr></table>";
		for (ReportOutput& o : Both (BaseName (project, "L11", "Deklarata-" + Html::Slug (d->GetString ("id"))), Reports::Document ("DEKLARAT\xC3\x8B E PROJEKTUESIT P\xC3\x8BRGJEGJ\xC3\x8BS", b.str (), project, office, false)))
			out.push_back (std::move (o));
	}
	return out;
}

}	// namespace ARBS
