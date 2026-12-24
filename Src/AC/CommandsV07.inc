// =============================================================================
// ARBS Studio - komandat e v0.7 (perfshihet ne Commands.cpp, brenda namespace-it anonim)
// Teamwork, projektet e ARBS, redaktori i kompozitave, kalkulatori i izolimit,
// rreziku i mykut dhe urat termike.
// =============================================================================

std::string StampNow ()
{
	const std::time_t t = std::time (nullptr);
	std::tm tmv {};
#if defined (_WIN32)
	localtime_s (&tmv, &t);
#else
	localtime_r (&t, &tmv);
#endif
	char buf[32];
	std::strftime (buf, sizeof (buf), "%Y-%m-%d %H:%M", &tmv);
	return buf;
}

// ----------------------------------------------------------------------------- Teamwork
Json::Value CmdTeamwork (const Json::Value&)
{
	Json::Value r = Ok ();
	r.Set ("teamwork", Teamwork::Status ());
	return r;
}

// ----------------------------------------------------------------------------- projektet e ARBS (01.2)
// Lista mbahet ne profilin e zyres ("projektet"), perditesohet kur hapet paleta ose ruhet projekti.
void RecordRecentProject ()
{
	API_ProjectInfo pi {};
	if (ACAPI_ProjectOperation_Project (&pi) != NoError) return;
	std::string path;
	if (!pi.untitled && pi.location != nullptr) path = LocationToUtf8 (*pi.location);
	const std::string name = pi.projectName != nullptr ? ToUtf8 (*pi.projectName) : std::string ();
	const bool tw = pi.teamwork;
	delete pi.location; pi.location = nullptr; delete pi.location_team; pi.location_team = nullptr;
	delete pi.projectPath; pi.projectPath = nullptr; delete pi.projectName; pi.projectName = nullptr;	// destruktori i API_ProjectInfo i fshin perseri
	if (path.empty () && !tw) return;
	const Json::Value p = ProjectStore::LoadProject ();
	Json::Value office = ProjectStore::LoadOffice ();
	Json::Value list = Json::Value::MakeArray ();
	Json::Value cur = Json::Value::MakeObject ();
	cur.Set ("path", path);
	cur.Set ("file", name);
	cur.Set ("teamwork", tw);
	cur.Set ("nr", p.GetString ("nr"));
	cur.Set ("emri", p.GetString ("emri"));
	cur.Set ("destinimi", p.GetString ("destinimi_emri"));
	cur.Set ("date", StampNow ());
	list.Push (cur);
	for (const Json::Value& x : office["projektet"].AsArray ()) {
		if (list.Size () >= 30) break;
		const bool same = !path.empty () ? x.GetString ("path") == path : x.GetString ("file") == name;
		if (!same) list.Push (x);
	}
	office.Set ("projektet", list);
	ProjectStore::SaveOffice (office);
}

Json::Value CmdProjects (const Json::Value&)
{
	RecordRecentProject ();
	Json::Value r = Ok ();
	r.Set ("projects", ProjectStore::LoadOffice ()["projektet"]);
	return r;
}

Json::Value CmdOpenProject (const Json::Value& req)
{
	const std::string path = req.GetString ("path");
	if (path.empty ()) return Fail ("Projekti nuk ka shteg skedari (projekt Teamwork ose i paruajtur).");
	if (!req.GetBool ("confirmed")) return Fail ("Hapja e projektit k\xC3\xABrkon konfirmimin e p\xC3\xABrdoruesit.");
	IO::Location loc (ToUni (path));
	API_FileOpenPars op {};
	op.fileTypeID = APIFType_PlanFile;
	op.libGiven = false;
	op.useStoredLib = true;
	op.file = new IO::Location (loc);
	const GSErrCode err = ACAPI_ProjectOperation_Open (&op);
	delete op.file; op.file = nullptr;
	if (err != NoError) return Fail ("Projekti nuk u hap (kodi " + std::to_string (static_cast<long long> (err)) + "): " + path);
	return Ok ();
}

// ----------------------------------------------------------------------------- redaktori i kompozitave (03.3, 03.4)
// Kompozitat e zyres ruhen ne profilin e zyres ("kompozitat_zyres") ne formatin e Data/composites.json.
bool ValidCompositeCode (const std::string& code)
{
	return code.size () == 6 && Catalog::NormalizeCode (code) == code;
}

Json::Value CompositeSummaryJson (const Catalog& cat, const Composite& c)
{
	Json::Value o = Json::Value::MakeObject ();
	const UResult u = BuildingPhysics::ComputeU (c, cat.UMax (c.umaxKey));
	o.Set ("code", c.code);
	o.Set ("u", u.u);
	o.Set ("umax", u.umax);
	o.Set ("compliant", u.compliant);
	o.Set ("thickness", c.TotalThickness () * 1000.0);
	o.Set ("arealMass", u.arealMass);
	if (!c.umaxKey.empty () && c.boundary != BoundaryType::Heated) {
		const GlaserResult g = BuildingPhysics::Glaser (c, cat.GlaserClimateFor (""));
		o.Set ("condensation", g.condensation);
		o.Set ("glaser", g.verdict);
		const MouldResult m = Insulation::Mould (c, 20.0, 0.5, cat.GlaserClimateFor ("").thetaE);
		o.Set ("fRsi", m.fRsi);
		o.Set ("mouldOk", m.ok);
	}
	return o;
}

Json::Value CmdOfficeComposites (const Json::Value&)
{
	const Catalog& cat = GetCatalog ();
	Json::Value r = Ok ();
	Json::Value list = Json::Value::MakeArray ();
	for (const Json::Value& e : ProjectStore::LoadOffice ()["kompozitat_zyres"].AsArray ()) {	// kodet e vjetra me dy shifra
		Json::Value c = e;
		const std::string code = Catalog::NormalizeCode (e.GetString ("code"));
		const std::string nm = e.GetString ("name");
		const size_t sp = nm.find (' ');
		if (!code.empty ()) c.Set ("code", code);
		if (sp != std::string::npos && !Catalog::NormalizeCode (nm.substr (0, sp)).empty ()) c.Set ("name", nm.substr (sp + 1));
		list.Push (c);
	}
	r.Set ("composites", list);
	Json::Value sum = Json::Value::MakeArray ();
	for (const Json::Value& c : list.AsArray ())
		if (const Composite* comp = cat.FindComposite (c.GetString ("code"))) sum.Push (CompositeSummaryJson (cat, *comp));
	r.Set ("summary", sum);
	// burimi per redaktorin: kompozitat e katalogut me shtresat (JSON) dhe materialet
	r.Set ("catalog", cat.CompositesJson ()["composites"]);
	Json::Value mats = Json::Value::MakeArray ();
	for (const Material& m : cat.Materials ()) {
		Json::Value o = Json::Value::MakeObject ();
		o.Set ("id", m.id);
		o.Set ("name", m.name);
		o.Set ("group", m.group);
		o.Set ("lambda", m.lambda);
		mats.Push (o);
	}
	r.Set ("materials", mats);
	return r;
}

// kontrolli i nje kompozite pa e ruajtur (U, Glaser, myku)
Json::Value CmdCheckComposite (const Json::Value& req)
{
	const Json::Value& c = req["composite"];
	if (!ValidCompositeCode (c.GetString ("code"))) return Fail ("Kodi i kompozit\xC3\xABs duhet t\xC3\xAB ket\xC3\xAB formatin XX-000 (p.sh. MJ-011).");
	Catalog tmp = GetCatalog ();
	Json::Value one = Json::Value::MakeArray ();
	one.Push (c);
	std::string err;
	if (!tmp.MergeComposites (one, &err)) return Fail (err);
	const Composite* comp = tmp.FindComposite (c.GetString ("code"));
	if (comp == nullptr) return Fail ("Kompozita nuk u nd\xC3\xABrtua.");
	Json::Value r = Ok ();
	r.Set ("summary", CompositeSummaryJson (tmp, *comp));
	return r;
}

Json::Value CmdSaveOfficeComposite (const Json::Value& req)
{
	Json::Value c = req["composite"];
	const std::string code = c.GetString ("code");
	if (!ValidCompositeCode (code)) return Fail ("Kodi i kompozit\xC3\xABs duhet t\xC3\xAB ket\xC3\xAB formatin XX-000 (p.sh. MJ-011).");
	if (c.GetString ("name").empty ()) return Fail ("Kompozita nuk ka em\xC3\xABr.");
	Json::Value office = ProjectStore::LoadOffice ();
	Json::Value list = Json::Value::MakeArray ();
	bool replaced = false;
	for (const Json::Value& x : office["kompozitat_zyres"].AsArray ()) {
		if (Catalog::NormalizeCode (x.GetString ("code")) == code) { list.Push (c); replaced = true; }
		else list.Push (x);
	}
	if (!replaced) list.Push (c);
	std::string err;
	if (!SetOfficeComposites (list, &err)) return Fail (err);
	office.Set ("kompozitat_zyres", list);
	if (!ProjectStore::SaveOffice (office)) return Fail ("Profili i zyr\xC3\xABs nuk u ruajt.");
	Log::Write ("kompozita e zyres u ruajt: " + code);
	return CmdOfficeComposites (req);
}

Json::Value CmdDeleteOfficeComposite (const Json::Value& req)
{
	const std::string code = req.GetString ("code");
	Json::Value office = ProjectStore::LoadOffice ();
	Json::Value list = Json::Value::MakeArray ();
	for (const Json::Value& x : office["kompozitat_zyres"].AsArray ())
		if (Catalog::NormalizeCode (x.GetString ("code")) != code) list.Push (x);
	std::string err;
	if (!SetOfficeComposites (list, &err)) return Fail (err);
	office.Set ("kompozitat_zyres", list);
	if (!ProjectStore::SaveOffice (office)) return Fail ("Profili i zyr\xC3\xABs nuk u ruajt.");
	return CmdOfficeComposites (req);
}

// ----------------------------------------------------------------------------- kalkulatori i izolimit (06)
Json::Value CmdInsulation (const Json::Value& req)
{
	const Catalog& cat = GetCatalog ();
	const Composite* c = cat.FindComposite (req.GetString ("code"));
	if (c == nullptr) return Fail ("Kompozita e panjohur: " + req.GetString ("code"));
	double area = req.GetNumber ("area");
	if (area <= 0.0 && req.GetBool ("fromModel", true)) {
		const Json::Value model = ModelReader::Read (false);
		for (const Json::Value& x : model["composites"].AsArray ()) if (x.GetString ("code") == c->code) area += x.GetNumber ("area");
	}
	double target = req.GetNumber ("targetU");
	if (target <= 0.0) target = cat.UMax (c->umaxKey);
	if (target <= 0.0) return Fail ("Kompozita nuk ka U<sub>max</sub>; vendosni U t\xC3\xAB k\xC3\xABrkuar.");
	std::vector<std::string> mats;
	for (const Json::Value& m : req["materials"].AsArray ()) mats.push_back (m.AsString ());
	const InsulationResult res = Insulation::Calculate (cat, *c, target, area, mats, req.GetNumber ("step", 1.0), cat.Prices (), ProjectStore::LoadOffice ()["cmimet"]);
	Json::Value r = Ok ();
	r.Set ("result", Insulation::ToJson (res));
	r.Set ("umax", cat.UMax (c->umaxKey));
	r.Set ("umaxLabel", cat.UMaxLabel (c->umaxKey));
	return r;
}

// ----------------------------------------------------------------------------- myku dhe urat termike (05.3, 05.4)
Json::Value CmdPhysicsExtras (const Json::Value& req)
{
	const Catalog& cat = GetCatalog ();
	const Json::Value model = ModelReader::Read (false);
	const Json::Value project = ProjectStore::LoadProject ();
	const GlaserClimate cl = cat.GlaserClimateFor (project.GetString ("komuna_id"));
	const double phi = req.GetNumber ("phi", project.GetNumber ("myku_phi", 0.50));
	Json::Value mould = Json::Value::MakeArray ();
	for (const std::string& code : Reports::PhysicsComposites (cat, model, {})) {
		const Composite* c = cat.FindComposite (code);
		if (c == nullptr || c->boundary == BoundaryType::Heated) continue;
		const MouldResult m = Insulation::Mould (*c, cl.thetaI, phi, cl.thetaE);
		Json::Value o = Json::Value::MakeObject ();
		o.Set ("code", code);
		o.Set ("name", c->name);
		o.Set ("u", m.u);
		o.Set ("fRsi", m.fRsi);
		o.Set ("fRsiMin", m.fRsiMin);
		o.Set ("thetaSi", m.thetaSi);
		o.Set ("ok", m.ok);
		mould.Push (o);
	}
	int above = 0;
	for (const Json::Value& s : model["stories"].AsArray ()) if (s.GetInt ("index") >= 0) ++above;
	bool flat = false;
	for (const Json::Value& x : model["composites"].AsArray ()) if (x.GetString ("code").rfind ("KR-", 0) == 0) flat = true;
	const Json::Value defaults = Insulation::DefaultLengths (cat.ThermalBridges (), model, project.GetNumber ("gjurma"), project.GetNumber ("lartesia"), std::max (1, above), flat);
	const Json::Value& saved = project["urat_termike"];
	const Json::Value lengths = req["lengths"].IsObject () ? req["lengths"] : (saved["lengths"].IsObject () ? saved["lengths"] : defaults);
	const Json::Value psi = req["psi"].IsObject () ? req["psi"] : saved["psi"];
	Json::Value r = Ok ();
	r.Set ("climate", Json::Value::Parse ("{\"thetaI\":" + std::to_string (cl.thetaI) + ",\"thetaE\":" + std::to_string (cl.thetaE) + "}"));
	r.Set ("phi", phi);
	r.Set ("mould", mould);
	r.Set ("junctions", cat.ThermalBridges ()["junctions"]);
	r.Set ("defaults", defaults);
	r.Set ("lengths", lengths);
	r.Set ("psi", psi.IsObject () ? psi : Json::Value::MakeObject ());
	r.Set ("bridges", Insulation::ThermalBridges (cat.ThermalBridges (), lengths, psi, Insulation::EnvelopeArea (cat, model)));
	return r;
}
