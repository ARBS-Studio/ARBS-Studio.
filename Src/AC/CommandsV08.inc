// =============================================================================
// ARBS Studio - komandat e v0.8 (perfshihet ne Commands.cpp, brenda namespace-it anonim)
// Standardi grafik, Favorites, skemat e materialeve dhe finimeve, specifikimi i materialeve,
// ndjekja e progresit, ligjet/standardet dhe raporti i perputhshmerise.
// =============================================================================

Json::Value ComplianceExtraChecks (const Json::Value& model, const Json::Value& project);	// CommandsV09.inc

// ----------------------------------------------------------------------------- standardi grafik (02.3)
Json::Value CmdGraphicStandard (const Json::Value& req)
{
	const Json::Value& gs = GetCatalog ().GraphicStandard ();
	Json::Value rows = Json::Value::MakeArray ();
	int changes = 0;
	for (const Json::Value& p : gs["pens"].AsArray ()) {
		API_Pen pen {};
		pen.index = static_cast<short> (p.GetInt ("index"));
		const bool ok = ACAPI_Attribute_GetPen (pen) == NoError;
		Json::Value o = Json::Value::MakeObject ();
		o.Set ("index", p.GetInt ("index"));
		o.Set ("use", p.GetString ("use"));
		o.Set ("now", ok ? pen.width : -1.0);
		o.Set ("new", p.GetNumber ("width"));
		const bool diff = ok && std::fabs (pen.width - p.GetNumber ("width")) > 1e-4;
		o.Set ("change", diff);
		if (diff) ++changes;
		rows.Push (o);
	}
	Json::Value r = Ok ();
	r.Set ("name", gs.GetString ("name"));
	r.Set ("pens", rows);
	r.Set ("changes", changes);
	if (!req.GetBool ("confirmed")) return r;
	{ const std::string tw = Teamwork::Prepare (Teamwork::ForPenSets ()); if (!tw.empty ()) return Fail (tw); }
	int done = 0;
	const GSErrCode err = TemplateSetup::RunCommand ("ARBS: standardi grafik", [&] () -> GSErrCode {
		for (const Json::Value& p : gs["pens"].AsArray ()) {
			API_Pen pen {};
			pen.index = static_cast<short> (p.GetInt ("index"));
			if (ACAPI_Attribute_GetPen (pen) != NoError) continue;
			if (std::fabs (pen.width - p.GetNumber ("width")) <= 1e-4) continue;
			pen.width = p.GetNumber ("width");
			if (ACAPI_Attribute_ModifyPen (pen) == NoError) ++done;
		}
		return NoError;
	});
	if (err != NoError) return Fail ("Lapsat nuk u ndryshuan (kodi " + std::to_string (static_cast<long long> (err)) + ").");
	Log::Write ("standardi grafik: " + std::to_string (done) + " lapsa");
	r.Set ("changed", done);
	return r;
}

// ----------------------------------------------------------------------------- Favorites (02.4)
Json::Value CmdFavorites (const Json::Value& req)
{
	const Catalog& cat = GetCatalog ();
	Json::Value list = Json::Value::MakeArray ();
	struct Item { const Composite* c; API_AttributeIndex idx; };
	std::vector<Item> items;
	for (const Composite& c : cat.Composites ()) {
		API_AttributeIndex idx;
		if (!CompositeBuilder::FindComposite (c.code, &idx)) continue;
		items.push_back ({ &c, idx });
		Json::Value o = Json::Value::MakeObject ();
		o.Set ("code", c.code);
		o.Set ("name", c.name);
		o.Set ("usage", c.usage);
		list.Push (o);
	}
	Json::Value r = Ok ();
	r.Set ("composites", list);
	if (!req.GetBool ("confirmed")) return r;
	{ const std::string tw = Teamwork::Prepare (Teamwork::ForFavorites ()); if (!tw.empty ()) return Fail (tw); }
	int created = 0;
	Json::Value errors = Json::Value::MakeArray ();
	for (const Item& it : items) {
		const Composite& c = *it.c;
		API_ElemTypeID type = c.usage == "slab" ? API_SlabID : (c.usage == "roof" ? API_RoofID : API_WallID);
		API_Favorite fav (ToUni (CompositeBuilder::CompositeAttributeName (c)));
		fav.element.header.type = API_ElemType (type);
		if (ACAPI_Element_GetDefaults (&fav.element, nullptr) != NoError) { errors.Push (Json::Value (c.code + ": parazgjedhjet e vegl\xC3\xABs")); continue; }
		const double t = c.TotalThickness ();
		if (type == API_WallID) {
			fav.element.wall.modelElemStructureType = API_CompositeStructure;
			fav.element.wall.composite = it.idx;
			fav.element.wall.thickness = t;
		} else if (type == API_SlabID) {
			fav.element.slab.modelElemStructureType = API_CompositeStructure;
			fav.element.slab.composite = it.idx;
			fav.element.slab.thickness = t;
		} else {
			fav.element.roof.shellBase.modelElemStructureType = API_CompositeStructure;
			fav.element.roof.shellBase.composite = it.idx;
			fav.element.roof.shellBase.thickness = t;
		}
		GS::Array<GS::UniString> folder;
		folder.Push (type == API_WallID ? ToUni ("Muret") : type == API_SlabID ? ToUni ("Pllakat dhe dyshemet\xC3\xAB") : ToUni ("Kulmet"));
		fav.folder = folder;
		const GSErrCode e = ACAPI_Favorite_Create (fav);
		if (e == NoError) ++created;
		else errors.Push (Json::Value (c.code + ": kodi " + std::to_string (static_cast<long long> (e)) + (e == APIERR_NAMEALREADYUSED ? " (ekziston)" : "")));
	}
	Log::Write ("favorites: " + std::to_string (created));
	r.Set ("created", created);
	r.Set ("errors", errors);
	return r;
}

// ----------------------------------------------------------------------------- skemat dhe specifikimi (04.5, 07.4, 07.5)
Json::Value CmdMaterialsSchedule (const Json::Value& req)
{
	const Json::Value project = ProjectForReports ();
	const Json::Value model = ModelReader::Read (req.GetBool ("selectionOnly", false));
	const std::string kind = req.GetString ("kind", "schedule");
	std::vector<ReportOutput> outs;
	if (kind == "spec") outs = Reports::MaterialsSpecification (GetCatalog (), project, ProjectStore::OfficeForReports (), model);
	else if (kind == "finishes") outs = Reports::FinishesSchedule (GetCatalog (), project, ProjectStore::OfficeForReports (), model);
	else outs = Reports::MaterialsSchedule (GetCatalog (), project, ProjectStore::OfficeForReports (), model);
	Json::Value r = SaveAndOpen (project, outs, req.GetBool ("open", true));
	r.Set ("rows", kind == "finishes" ? model["zones"] : Reports::MaterialTotals (GetCatalog (), model));
	return r;
}

// zonat e modelit me finimin e propozuar (per redaktimin ne palete)
Json::Value CmdFinishes (const Json::Value&)
{
	const Json::Value model = ModelReader::Read (false);
	const Json::Value project = ProjectStore::LoadProject ();
	Json::Value names = Json::Value::MakeArray ();
	std::set<std::string> seen;
	for (const Json::Value& z : model["zones"].AsArray ()) {
		const std::string n = z.GetString ("name");
		if (!seen.insert (n).second) continue;
		Json::Value o = Json::Value::MakeObject ();
		o.Set ("name", n);
		o.Set ("finish", Reports::FinishFor (GetCatalog (), n, project["finimet"]));
		o.Set ("custom", project["finimet"][n].IsObject ());
		names.Push (o);
	}
	Json::Value r = Ok ();
	r.Set ("zones", names);
	return r;
}

// ----------------------------------------------------------------------------- progresi (08.4)
bool LoadScheduledPlan (std::vector<PlanTask>& tasks, KosovoCalendar& cal, Json::Value& plan)
{
	plan = ProjectStore::LoadPlan ();
	if (!plan["tasks"].IsArray () || plan["tasks"].Size () == 0) return false;
	const PlanParameters p = PlanParamsFrom (plan["params"]);
	cal.LoadRules (GetCatalog ().Holidays ());
	DynamicPlan::ConfigureCalendar (cal, p);
	tasks = DynamicPlan::FromJson (plan["tasks"]);
	return DynamicPlan::Schedule (tasks, cal, p.start).empty ();
}

Json::Value CmdProgress (const Json::Value& req)
{
	std::vector<PlanTask> tasks;
	KosovoCalendar cal;
	Json::Value plan;
	if (!LoadScheduledPlan (tasks, cal, plan)) return Fail ("Projekti nuk ka plan dinamik t\xC3\xAB ruajtur. Llogaritni s\xC3\xAB pari planin dinamik.");
	Json::Value progress = req["progress"].IsObject () ? req["progress"] : plan["progress"];
	if (!progress.IsObject ()) progress = Json::Value::MakeObject ();
	Date status;
	if (!Date::Parse (req.GetString ("status", plan.GetString ("progressDate")), status)) {
		const std::time_t t = std::time (nullptr);
		std::tm tmv {};
#if defined (_WIN32)
		localtime_s (&tmv, &t);
#else
		localtime_r (&t, &tmv);
#endif
		status = Date (tmv.tm_year + 1900, tmv.tm_mon + 1, tmv.tm_mday);
	}
	if (req.GetBool ("save")) {
		plan.Set ("progress", progress);
		plan.Set ("progressDate", status.ToIso ());
		if (!ProjectStore::SavePlan (plan, "Progresi i punimeve")) return Fail ("Progresi nuk u ruajt n\xC3\xAB skedarin e projektit.");
	}
	Json::Value r = Ok ();
	r.Set ("summary", Reports::ProgressSummary (tasks, progress, status, cal));
	r.Set ("progress", progress);
	if (req.GetBool ("export")) {
		const Json::Value project = ProjectForReports ();
		const Json::Value saved = SaveAndOpen (project, Reports::ProgressReport (project, ProjectStore::OfficeForReports (), tasks, progress, status, cal), true);
		r.Set ("files", saved["files"]);
	}
	return r;
}

// ----------------------------------------------------------------------------- ligjet, standardet, perputhshmeria (13)
Json::Value CmdStandards (const Json::Value& req)
{
	const Json::Value project = ProjectForReports ();
	Json::Value r = Ok ();
	if (req.GetBool ("export", true))
		r = SaveAndOpen (project, Reports::StandardsList (GetCatalog (), project, ProjectStore::OfficeForReports (), req.GetString ("kind")), true);
	r.Set ("items", GetCatalog ().Standards ()["items"]);
	r.Set ("verify", GetCatalog ().Standards ().GetString ("verify"));
	return r;
}

Json::Value CmdCompliance (const Json::Value&)
{
	const Json::Value project = ProjectForReports ();
	const Json::Value model = ModelReader::Read (false);
	return SaveAndOpen (project, Reports::ComplianceReport (GetCatalog (), project, ProjectStore::OfficeForReports (), model, ComplianceExtraChecks (model, project)), true);
}
