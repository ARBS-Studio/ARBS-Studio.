// =============================================================================
// ARBS Studio - komandat e v1.0 (perfshihet ne Commands.cpp, brenda namespace-it anonim)
// QA/QC (12.1-12.5), eksporti PDF/DOCX (15.3, 15.4), regjistri i dokumenteve, pamja per AI (14.2).
// =============================================================================

std::string ProjectKey (const Json::Value& project)
{
	const std::string k = project.GetString ("nr") + "|" + project.GetString ("emri");
	return k == "|" ? std::string ("(pa emer)") : k;
}

// kodi i dokumentit nga emri i skedarit: "..._T01_Pershkrimi-teknik.html" -> "T01"
std::string DocCode (const std::string& fileName)
{
	for (size_t i = 0; i + 4 < fileName.size (); ++i)
		if (fileName[i] == '_' && std::isupper (static_cast<unsigned char> (fileName[i + 1])) && std::isdigit (static_cast<unsigned char> (fileName[i + 2])) &&
			std::isdigit (static_cast<unsigned char> (fileName[i + 3])) && fileName[i + 4] == '_')
			return fileName.substr (i + 1, 3);
	return std::string ();
}

// regjistri i dokumenteve te gjeneruara (profili i zyres): { projectKey: { kodi: { date, files: [..] } } }
void RegisterDocuments (const Json::Value& project, const std::vector<std::string>& paths)
{
	Json::Value office = ProjectStore::LoadOffice ();
	Json::Value reg = office["dokumentet"].IsObject () ? office["dokumentet"] : Json::Value::MakeObject ();
	const std::string key = ProjectKey (project);
	Json::Value mine = reg[key].IsObject () ? reg[key] : Json::Value::MakeObject ();
	const std::string now = StampNow ();
	for (const std::string& p : paths) {
		const std::string name = p.substr (p.find_last_of ("/\\") + 1);
		const std::string code = DocCode (name);
		if (code.empty ()) continue;
		Json::Value e = mine[code].IsObject () ? mine[code] : Json::Value::MakeObject ();
		Json::Value files = Json::Value::MakeArray ();
		for (const Json::Value& f : e["files"].AsArray ()) if (f.AsString () != p) files.Push (f);
		files.Push (Json::Value (p));
		e.Set ("date", now);
		e.Set ("files", files);
		mine.Set (code, e);
	}
	reg.Set (key, mine);
	office.Set ("dokumentet", reg);
	ProjectStore::SaveOffice (office);
}

Json::Value DocsRegistry (const Json::Value& project)
{
	Json::Value out = Json::Value::MakeObject ();
	const Json::Value& mine = ProjectStore::LoadOffice ()["dokumentet"][ProjectKey (project)];
	if (mine.IsObject ()) for (const auto& kv : mine.AsObject ()) out.Set (kv.first, kv.second.GetString ("date"));
	return out;
}

// PDF/DOCX prane cdo HTML-je (sipas cilesimit te zyres "eksporti" ose kerkeses)
std::vector<std::string> ConvertHtmlFiles (const std::vector<std::string>& htmlPaths, bool pdf, bool docx, Json::Value* errors)
{
	std::vector<std::string> out;
	for (const std::string& p : htmlPaths) {
		if (p.size () < 5 || p.compare (p.size () - 5, 5, ".html") != 0) continue;
		std::string html;
		if (!ReadFileBytes (p, &html)) { if (errors) errors->Push (Json::Value ("nuk u lexua: " + p)); continue; }
		const Export::Doc d = Export::Parse (html);
		const std::string stem = p.substr (0, p.size () - 5);
		if (pdf) { if (WriteFileBytes (stem + ".pdf", Export::ToPdf (d))) out.push_back (stem + ".pdf"); else if (errors) errors->Push (Json::Value ("nuk u shkrua: " + stem + ".pdf")); }
		if (docx) { if (WriteFileBytes (stem + ".docx", Export::ToDocx (d))) out.push_back (stem + ".docx"); else if (errors) errors->Push (Json::Value ("nuk u shkrua: " + stem + ".docx")); }
	}
	return out;
}

// thirret nga SaveAndOpen
void AfterSave (const Json::Value& project, std::vector<std::string>& paths)
{
	const Json::Value& ex = ProjectStore::LoadOffice ()["eksporti"];
	bool pdf = false, docx = false;
	for (const Json::Value& f : ex.AsArray ()) { if (f.AsString () == "pdf") pdf = true; if (f.AsString () == "docx") docx = true; }
	if (pdf || docx) {
		const std::vector<std::string> more = ConvertHtmlFiles (paths, pdf, docx, nullptr);
		paths.insert (paths.end (), more.begin (), more.end ());
	}
	RegisterDocuments (project, paths);
}

Json::Value CmdExportDocs (const Json::Value& req)
{
	const Json::Value project = ProjectForReports ();
	const std::string format = req.GetString ("format", "pdf");
	std::vector<std::string> html;
	const Json::Value& mine = ProjectStore::LoadOffice ()["dokumentet"][ProjectKey (project)];
	if (mine.IsObject ())
		for (const auto& kv : mine.AsObject ())
			for (const Json::Value& f : kv.second["files"].AsArray ())
				if (f.AsString ().size () > 5 && f.AsString ().compare (f.AsString ().size () - 5, 5, ".html") == 0) html.push_back (f.AsString ());
	if (html.empty ()) return Fail ("Ende nuk ka dokumente HTML t\xC3\xAB gjeneruara p\xC3\xABr k\xC3\xABt\xC3\xAB projekt. Gjeneroni s\xC3\xAB pari dokumentet.");
	Json::Value errors = Json::Value::MakeArray ();
	const std::vector<std::string> out = ConvertHtmlFiles (html, format == "pdf", format == "docx", &errors);
	Json::Value r = Ok ();
	Json::Value files = Json::Value::MakeArray ();
	for (const std::string& p : out) files.Push (Json::Value (p));
	r.Set ("files", files);
	r.Set ("errors", errors);
	r.Set ("folder", LocationToUtf8 (OutputFolder (project)));
	return r;
}

Json::Value CmdExportSettings (const Json::Value& req)
{
	Json::Value office = ProjectStore::LoadOffice ();
	Json::Value list = Json::Value::MakeArray ();
	for (const Json::Value& f : req["formats"].AsArray ()) if (f.AsString () == "pdf" || f.AsString () == "docx") list.Push (f);
	office.Set ("eksporti", list);
	if (!ProjectStore::SaveOffice (office)) return Fail ("Profili i zyr\xC3\xABs nuk u ruajt.");
	Json::Value r = Ok ();
	r.Set ("formats", list);
	return r;
}

// ----------------------------------------------------------------------------- QA/QC
Json::Value CmdQaQc (const Json::Value& req)
{
	const Json::Value model = ModelReader::Read (req.GetBool ("selectionOnly", false));
	const Json::Value project = ProjectStore::LoadProject ();
	const Json::Value issues = QaQc::Run (GetCatalog (), model, project, DocsRegistry (project), req.GetString ("category"));
	Json::Value r = Ok ();
	if (req.GetBool ("export")) {
		const Json::Value pr = ProjectForReports ();
		r = SaveAndOpen (pr, QaQc::Report (GetCatalog (), pr, ProjectStore::OfficeForReports (), issues), true);
	}
	r.Set ("issues", issues);
	return r;
}

// ----------------------------------------------------------------------------- pamja aktive per asistentin AI (14.2)
Json::Value CmdViewImage (const Json::Value&)
{
	const Json::Value project = ProjectStore::LoadProject ();
	IO::Location loc = OutputFolder (project);
	loc.AppendToLocal (IO::Name ("ARBS_pamja_AI.png"));
	API_FileSavePars fsp {};
	fsp.fileTypeID = APIFType_PNGFile;
	fsp.file = new IO::Location (loc);
	API_SavePars_Picture pp {};
	pp.colorDepth = APIColorDepth_TC24;
	pp.crop = true;
	const GSErrCode err = ACAPI_ProjectOperation_Save (&fsp, &pp);
	delete fsp.file; fsp.file = nullptr;
	if (err != NoError) return Fail ("Pamja aktive nuk u eksportua (kodi " + std::to_string (static_cast<long long> (err)) + "). Hapni nj\xC3\xAB plan, prerje ose fasad\xC3\xAB.");
	std::string png;
	if (!ReadFileBytes (LocationToUtf8 (loc), &png)) return Fail ("Pamja nuk u lexua.");
	if (png.size () > 3500000) return Fail ("Pamja \xC3\xABsht\xC3\xAB shum\xC3\xAB e madhe p\xC3\xABr asistentin (" + std::to_string (png.size () / 1024) + " KB). Zvog\xC3\xABloni zmadhimin ose dritaren.");
	Json::Value r = Ok ();
	r.Set ("png", Base64 (png));
	r.Set ("bytes", static_cast<int> (png.size ()));
	return r;
}

// ----------------------------------------------------------------------------- konteksti per asistentin AI (14.1, 14.3, 14.4)
// Permbledhje e modelit pa gjeometri te detajuar; me privatesine te ndezur hiqen te dhenat personale te projektit.
Json::Value CmdAiContext (const Json::Value& req)
{
	const Catalog& cat = GetCatalog ();
	const Json::Value model = ModelReader::Read (req.GetBool ("selectionOnly", false));
	const Json::Value project = ProjectStore::LoadProject ();
	const bool privacy = req.GetBool ("privacy", true);
	Json::Value c = Json::Value::MakeObject ();
	c.Set ("selectionOnly", req.GetBool ("selectionOnly", false));
	c.Set ("stories", model["stories"]);
	std::map<std::string, std::pair<int, double>> zones;
	for (const Json::Value& z : model["zones"].AsArray ()) {
		auto& v = zones[std::to_string (z.GetInt ("story")) + "|" + z.GetString ("name")];
		v.first++;
		v.second += z.GetNumber ("area");
	}
	Json::Value zl = Json::Value::MakeArray ();
	for (const auto& kv : zones) {
		Json::Value o = Json::Value::MakeObject ();
		o.Set ("story", std::atoi (kv.first.substr (0, kv.first.find ('|')).c_str ()));
		o.Set ("name", kv.first.substr (kv.first.find ('|') + 1));
		o.Set ("count", kv.second.first);
		o.Set ("area", std::round (kv.second.second * 10.0) / 10.0);
		zl.Push (o);
	}
	c.Set ("zones", zl);
	Json::Value comps = Json::Value::MakeArray ();
	for (const Json::Value& x : model["composites"].AsArray ()) {
		Json::Value o = x;
		if (const Composite* comp = cat.FindComposite (x.GetString ("code"))) {
			const UResult u = BuildingPhysics::ComputeU (*comp, cat.UMax (comp->umaxKey));
			o.Set ("name", comp->name);
			o.Set ("u", std::round (u.u * 1000.0) / 1000.0);
			if (u.umax > 0.0) o.Set ("umax", u.umax);
		}
		comps.Push (o);
	}
	c.Set ("composites", comps);
	c.Set ("unknownComposites", model["unknownComposites"]);
	std::map<std::string, int> op;
	for (const Json::Value& o : model["openings"].AsArray ())
		op[o.GetString ("kind") + " " + Html::Num (o.GetNumber ("width") * 100.0, 0) + "x" + Html::Num (o.GetNumber ("height") * 100.0, 0)]++;
	Json::Value ol = Json::Value::MakeObject ();
	for (const auto& kv : op) ol.Set (kv.first, kv.second);
	c.Set ("openings", ol);
	c.Set ("stairs", model["stairs"]);
	c.Set ("elements", model["elements"]);
	c.Set ("blocks", static_cast<int> (model["blocks"].Size ()));
	Json::Value issues = QaQc::Run (cat, model, project, DocsRegistry (project), "");
	Json::Value top = Json::Value::MakeArray ();
	for (const Json::Value& i : issues.AsArray ()) { if (top.Size () >= 40) break; top.Push (i); }
	c.Set ("qaIssues", top);
	c.Set ("qaIssueCount", static_cast<int> (issues.Size ()));
	Json::Value p = Json::Value::MakeObject ();
	static const char* personal[] = { "investitori", "adresa_investitorit", "adresa", "parcela", "telefoni", "email", "nr_personal" };
	if (project.IsObject ())
		for (const auto& kv : project.AsObject ()) {
			bool skip = false;
			if (privacy) for (const char* k : personal) if (kv.first == k) skip = true;
			if (kv.first == "ai_propozimet" || kv.first == "paramasa" || kv.first == "njesite_manual") skip = true;
			if (!skip && (kv.second.IsString () || kv.second.IsNumber ())) p.Set (kv.first, kv.second);
		}
	c.Set ("project", p);
	Json::Value r = Ok ();
	r.Set ("context", c);
	return r;
}
