// =============================================================================
// ARBS Studio - komandat e v0.9 (perfshihet ne Commands.cpp, brenda namespace-it anonim)
// Dimensionimi (09.1-09.3), qasshmeria (09.4) dhe biblioteka e detajeve (10.1-10.5).
// =============================================================================

// kontrollet e dimensionimit dhe te qasshmerise per raportin e perputhshmerise
Json::Value ComplianceExtraChecks (const Json::Value& model, const Json::Value& project)
{
	return Checks::ComplianceRows (GetCatalog ().Checks (), model, project);
}

Json::Value CmdChecks (const Json::Value& req)
{
	const Catalog& cat = GetCatalog ();
	const Json::Value model = ModelReader::Read (req.GetBool ("selectionOnly", false));
	Json::Value project = ProjectStore::LoadProject ();
	if (req["ramps"].IsArray ()) project.Set ("rampat", req["ramps"]);
	const std::string kind = req.GetString ("kind");
	Json::Value r = Ok ();
	if (req.GetBool ("export")) {
		const Json::Value pr = ProjectForReports ();
		Json::Value p2 = pr;
		if (req["ramps"].IsArray ()) p2.Set ("rampat", req["ramps"]);
		r = SaveAndOpen (pr, Checks::Report (cat, p2, ProjectStore::OfficeForReports (), model, kind), true);
	}
	const Json::Value& cr = cat.Checks ();
	if (kind.empty () || kind == "rooms") r.Set ("rooms", Checks::Rooms (cr, model));
	if (kind.empty () || kind == "stairs") r.Set ("stairs", Checks::Stairs (cr, model, Checks::IsCollective (project)));
	if (kind.empty () || kind == "ramps") r.Set ("ramps", Checks::Ramps (cr, project["rampat"]));
	if (kind.empty () || kind == "access") r.Set ("access", Checks::Accessibility (cr, model, project));
	r.Set ("criteria", cr);
	r.Set ("rampInput", project["rampat"].IsArray () ? project["rampat"] : Json::Value::MakeArray ());
	return r;
}

Json::Value CmdDetails (const Json::Value& req)
{
	const Catalog& cat = GetCatalog ();
	const Json::Value model = ModelReader::Read (false);
	const std::string group = req.GetString ("group");
	Json::Value r = Ok ();
	if (req.GetBool ("export")) {
		const Json::Value project = ProjectForReports ();
		r = SaveAndOpen (project, Details::Library (cat, project, ProjectStore::OfficeForReports (), model, group), true);
	}
	const Json::Value list = Details::Available (cat, model, group);
	Json::Value out = Json::Value::MakeArray ();
	for (const Json::Value& d : list.AsArray ()) {
		Json::Value o = d;
		if (req.GetBool ("svg", true)) o.Set ("svg", Details::Svg (cat, d, model));
		out.Push (o);
	}
	r.Set ("details", out);
	r.Set ("all", static_cast<int> (cat.Details ()["details"].Size ()));
	return r;
}
