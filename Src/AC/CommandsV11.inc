// =============================================================================
// ARBS Studio - komandat e v1.1 (perfshihet ne Commands.cpp, brenda namespace-it anonim)
// Trashesia e shtresave me dore, formularet e lejeve, vendimi/deklaratat, tabela e fletes, profilet.
// =============================================================================

// ----------------------------------------------------------------------------- trashesia e shtresave (03.1)
// { code, d: [mm..] } ruan; { code, reset } kthen vlerat standarde; { fromArchicad } i merr nga kompozitat e projektit
Json::Value CmdCompositeThickness (const Json::Value& req)
{
	Json::Value project = ProjectStore::LoadProject ();
	Json::Value map = project["trashesite"].IsObject () ? project["trashesite"] : Json::Value::MakeObject ();
	int changed = 0;
	if (req.GetBool ("fromArchicad")) {
		const Json::Value now = CompositeBuilder::ThicknessInArchicad ();
		for (const auto& kv : now.AsObject ()) {
			const Composite* c = GetCatalog ().FindComposite (kv.first);
			if (c == nullptr || c->layers.size () != kv.second.Size ()) continue;
			bool diff = false;
			for (size_t i = 0; i < c->layers.size (); ++i) if (std::fabs (c->layers[i].thickness * 1000.0 - kv.second[i].AsNumber ()) > 0.05) diff = true;
			if (diff) { map.Set (kv.first, kv.second); ++changed; }
		}
	} else {
		const std::string code = req.GetString ("code");
		const Composite* c = GetCatalog ().FindComposite (code);
		if (c == nullptr) return Fail ("Kompozita e panjohur: " + code);
		if (req.GetBool ("reset")) {
			Json::Value rest = Json::Value::MakeObject ();
			for (const auto& kv : map.AsObject ()) if (kv.first != code) rest.Set (kv.first, kv.second);
			map = rest;
		} else {
			if (req["d"].Size () != c->layers.size ()) return Fail ("Numri i shtresave nuk p\xC3\xABrputhet: rihapni kompozitat.");
			map.Set (code, req["d"]);
		}
		changed = 1;
	}
	std::string err;
	if (changed > 0) {
		if (!SetProjectThickness (map, &err)) return Fail (err);
		project.Set ("trashesite", map);
		if (!ProjectStore::SaveProject (project, "Trash\xC3\xABsit\xC3\xAB e shtresave")) return Fail ("T\xC3\xAB dh\xC3\xABnat e projektit nuk u ruajt\xC3\xABn n\xC3\xAB skedarin e projektit.");
	}
	Json::Value r = Ok ();
	r.Set ("changed", changed);
	r.Set ("trashesite", map);
	r.Set ("composites", GetCatalog ().CompositeSummary ());
	return r;
}

// ----------------------------------------------------------------------------- formularet e lejeve (01.6)
Json::Value CmdPermitForm (const Json::Value& req)
{
	const std::string id = req.GetString ("form", "kushte");
	if (req["values"].IsObject ()) {
		Json::Value project = ProjectStore::LoadProject ();
		Json::Value forms = project["formularet"].IsObject () ? project["formularet"] : Json::Value::MakeObject ();
		forms.Set (id, req["values"]);
		project.Set ("formularet", forms);
		if (!ProjectStore::SaveProject (project, "Formulari i lejes")) return Fail ("T\xC3\xAB dh\xC3\xABnat e projektit nuk u ruajt\xC3\xABn n\xC3\xAB skedarin e projektit.");
	}
	const Json::Value project = ProjectForReports (), office = ProjectStore::OfficeForReports ();
	const Json::Value form = Permits::Form (GetCatalog (), id, project, office, ModelReader::Read (false));
	if (!form.IsObject ()) return Fail ("Formular i panjohur: " + id);
	Json::Value r = Ok ();
	if (req.GetBool ("export")) r = SaveAndOpen (project, Permits::FormReport (form, project, office), true);
	r.Set ("form", form);
	r.Set ("formularet", ProjectStore::LoadProject ()["formularet"]);
	return r;
}

// ----------------------------------------------------------------------------- vendimi dhe deklaratat (01.7)
Json::Value CmdDesigners (const Json::Value& req)
{
	if (req["values"].IsObject ()) {
		Json::Value project = ProjectStore::LoadProject ();
		project.Set ("projektuesit_roleve", req["values"]);
		if (!ProjectStore::SaveProject (project, "Projektuesit p\xC3\xABrgjegj\xC3\xABs")) return Fail ("T\xC3\xAB dh\xC3\xABnat e projektit nuk u ruajt\xC3\xABn n\xC3\xAB skedarin e projektit.");
	}
	const Json::Value project = ProjectForReports (), office = ProjectStore::OfficeForReports ();
	const Json::Value designers = Permits::Designers (GetCatalog (), project, office);
	Json::Value r = Ok ();
	const std::string kind = req.GetString ("export");
	if (!kind.empty ()) {
		const std::vector<ReportOutput> outs = Permits::DesignerDocs (designers, kind, project, office);
		if (outs.empty ()) return Fail ("Shkruani emrin e s\xC3\xAB paku nj\xC3\xAB projektuesi.");
		r = SaveAndOpen (project, outs, true);
	}
	r.Set ("designers", designers);
	r.Set ("projektuesit_roleve", ProjectStore::LoadProject ()["projektuesit_roleve"]);
	return r;
}

// ----------------------------------------------------------------------------- tabela e fletes (02.6)
std::string DecodePngDataUri (const std::string& uri)
{
	const std::string head = "data:image/png;base64,";
	if (uri.compare (0, head.size (), head) != 0) return "";
	std::string out;
	unsigned buf = 0;
	int bits = 0;
	for (size_t i = head.size (); i < uri.size (); ++i) {
		const char c = uri[i];
		int v = -1;
		if (c >= 'A' && c <= 'Z') v = c - 'A';
		else if (c >= 'a' && c <= 'z') v = c - 'a' + 26;
		else if (c >= '0' && c <= '9') v = c - '0' + 52;
		else if (c == '+') v = 62;
		else if (c == '/') v = 63;
		if (v < 0) continue;
		buf = (buf << 6) | static_cast<unsigned> (v);
		bits += 6;
		if (bits >= 8) { bits -= 8; out += static_cast<char> ((buf >> bits) & 0xFF); }
	}
	return out;
}

Json::Value CmdTitleBlock (const Json::Value& req)
{
	Json::Value r = Ok ();
	if (!req.GetBool ("confirmed")) { r.Set ("info", TemplateSetup::TitleBlockInfo ()); return r; }
	{ const std::string tw = Teamwork::Prepare (Teamwork::ForTemplate ()); if (!tw.empty ()) return Fail (tw); }
	const Json::Value office = ProjectStore::OfficeForReports ();
	ProjectStore::PushToProjectInfo (ProjectStore::LoadProject (), ProjectStore::LoadOffice ());	// autotext-i i merr vlerat nga Project Info
	r.Set ("report", TemplateSetup::CreateTitleBlocks (office, DecodePngDataUri (office.GetString ("logo"))));
	r.Set ("info", TemplateSetup::TitleBlockInfo ());
	return r;
}

// ----------------------------------------------------------------------------- profilet komplekse (03.7)
Json::Value CmdProfiles (const Json::Value& req)
{
	Json::Value r = Ok ();
	if (req.GetBool ("confirmed")) {
		{ const std::string tw = Teamwork::Prepare (Teamwork::ForComposites ()); if (!tw.empty ()) return Fail (tw); }
		std::vector<std::string> codes;
		for (const Json::Value& c : req["codes"].AsArray ()) codes.push_back (c.AsString ());
		r.Set ("report", CompositeBuilder::CreateProfiles (codes));
	}
	r.Set ("profiles", CompositeBuilder::ProfileList ());
	return r;
}
