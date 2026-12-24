// =============================================================================
// ARBS Studio - shtresa Archicad : TitleBlock.cpp
// Tabela e fletes ne masterat ARBS (A4-A0): korniza, te dhenat e projektit si autotext, zyra dhe logoja.
// =============================================================================
#include "AC/TemplateSetup.hpp"

#include "AC/ProjectStore.hpp"

#include <algorithm>
#include <vector>

namespace ARBS {
namespace AC {

namespace {

const char* kStore = "ARBS_TitleBlock";		// GUID-et e elementeve te krijuara, qe rikrijimi te fshije vetem ato

struct Master { API_DatabaseInfo info; std::string name; double w, h; };

std::vector<Master> ArbsMasters ()
{
	std::vector<Master> out;
	GS::Array<API_DatabaseUnId> ids;
	ACAPI_Database_GetMasterLayoutDatabases (nullptr, &ids);
	for (const API_DatabaseUnId& id : ids) {
		Master m {};
		m.info.databaseUnId = id;
		m.info.typeID = APIWind_MasterLayoutID;
		if (ACAPI_Window_GetDatabaseInfo (&m.info) != NoError) continue;
		m.name = ToUtf8 (GS::UniString (m.info.name));
		std::string n = m.name.compare (0, 5, "ARBS ") == 0 ? m.name.substr (5) : m.name;
		if (n.size () < 4 || n[0] != 'A' || n[1] < '0' || n[1] > '4' || n.substr (2) != " horizontale") continue;
		API_LayoutInfo li {};
		API_DatabaseUnId uid = id;
		if (ACAPI_Navigator_GetLayoutSets (&li, &uid) != NoError) continue;
		m.w = li.sizeX;
		m.h = li.sizeY;
		if (li.customData != nullptr) { delete li.customData; li.customData = nullptr; }
		out.push_back (m);
	}
	return out;
}

struct Drawer {
	Json::Value guids = Json::Value::MakeArray ();
	int errors = 0;
	GSErrCode lastError = NoError;

	void Done (GSErrCode err, const API_Element& e)
	{
		if (err == NoError) guids.Push (Json::Value (ToUtf8 (APIGuidToString (e.header.guid))));
		else { ++errors; lastError = err; }
	}
	// koordinatat ne mm
	void Line (double x1, double y1, double x2, double y2, short pen)
	{
		API_Element e {};
		e.header.type = API_LineID;
		if (ACAPI_Element_GetDefaults (&e, nullptr) != NoError) { ++errors; return; }
		e.line.begC.x = x1 / 1000.0; e.line.begC.y = y1 / 1000.0;
		e.line.endC.x = x2 / 1000.0; e.line.endC.y = y2 / 1000.0;
		e.line.linePen.penIndex = pen;
		Done (ACAPI_Element_Create (&e, nullptr), e);
	}
	void Box (double x1, double y1, double x2, double y2, short pen)
	{
		Line (x1, y1, x2, y1, pen); Line (x2, y1, x2, y2, pen); Line (x2, y2, x1, y2, pen); Line (x1, y2, x1, y1, pen);
	}
	void Text (double x, double y, double size, const std::string& text, bool bold = false)
	{
		if (text.empty ()) return;
		API_Element e {};
		API_ElementMemo memo {};
		e.header.type = API_TextID;
		if (ACAPI_Element_GetDefaults (&e, nullptr) != NoError) { ++errors; return; }
		e.text.loc.x = x / 1000.0;
		e.text.loc.y = y / 1000.0;
		e.text.anchor = APIAnc_LB;
		e.text.just = APIJust_Left;
		e.text.size = size;
		e.text.angle = 0.0;
		e.text.pen = 1;
		e.text.faceBits = bold ? APIFace_Bold : APIFace_Plain;
		e.text.multiStyle = false;
		e.text.nonBreaking = true;
		e.text.usedContour = false;
		e.text.usedFill = false;
		memo.textContent = new GS::UniString (ToUni (text));
		const GSErrCode err = ACAPI_Element_Create (&e, &memo);
		ACAPI_DisposeElemMemoHdls (&memo);
		Done (err, e);
	}
	void Cell (double x, double y, const std::string& label, const std::string& value, double size = 2.5, bool bold = false)
	{
		Text (x + 1.5, y + 5.2, 1.6, label);
		Text (x + 1.5, y + 1.4, size, value, bold);
	}
	// logoja PNG brenda kutise, me permasat e ruajtura
	void Picture (double x1, double y1, double x2, double y2, const std::string& png)
	{
		if (png.size () < 24) return;
		auto be = [&] (size_t o) { return (static_cast<unsigned char> (png[o]) << 24) | (static_cast<unsigned char> (png[o + 1]) << 16) | (static_cast<unsigned char> (png[o + 2]) << 8) | static_cast<unsigned char> (png[o + 3]); };
		const int pw = be (16), ph = be (20);
		if (pw <= 0 || ph <= 0 || pw > 32000 || ph > 32000) return;
		double w = x2 - x1, h = w * ph / pw;
		if (h > y2 - y1) { h = y2 - y1; w = h * pw / ph; }
		const double x = x1 + (x2 - x1 - w) / 2.0, y = y1 + (y2 - y1 - h) / 2.0;
		API_Element e {};
		API_ElementMemo memo {};
		e.header.type = API_PictureID;
		if (ACAPI_Element_GetDefaults (&e, nullptr) != NoError) { ++errors; return; }
		e.picture.usePixelSize = false;
		e.picture.mirrored = false;
		e.picture.transparent = false;
		e.picture.rotAngle = 0.0;
		e.picture.destBox.xMin = x / 1000.0; e.picture.destBox.yMin = y / 1000.0;
		e.picture.destBox.xMax = (x + w) / 1000.0; e.picture.destBox.yMax = (y + h) / 1000.0;
		e.picture.pixelSizeX = static_cast<short> (pw);
		e.picture.pixelSizeY = static_cast<short> (ph);
		e.picture.anchorPoint = APIAnc_LB;
		e.picture.storageFormat = APIPictForm_PNG;
		e.picture.colorDepth = APIColorDepth_TC32;
		CopyToUChar (ToUni ("Logo"), e.picture.pictName, API_UniLongNameLen);
		CHTruncate ("image/png", e.picture.mime, sizeof (e.picture.mime));
		memo.pictHdl = BMAllocateHandle (static_cast<GSSize> (png.size ()), ALLOCATE_CLEAR, 0);
		if (memo.pictHdl == nullptr) { ++errors; return; }
		std::copy (png.begin (), png.end (), *memo.pictHdl);
		const GSErrCode err = ACAPI_Element_Create (&e, &memo);
		ACAPI_DisposeElemMemoHdls (&memo);
		Done (err, e);
	}
};

void DrawBlock (Drawer& d, const Master& m, const Json::Value& office, const std::string& png)
{
	const double L = 20.0, M = 10.0, R = m.w - M;
	d.Box (L, M, R, m.h - M, 5);						// korniza e fletes: 20 mm majtas per lidhje, 10 mm anet e tjera
	const double W = 180.0, X = R - W, Y = M, r = 9.0;	// tabela 180 x 54 mm poshte djathtas
	const double H = 6 * r, C1 = X + 50.0, C2 = X + 115.0, C3 = X + 148.0;
	d.Box (X, Y, R, Y + H, 4);
	d.Line (C1, Y, C1, Y + H, 3);
	for (int i = 1; i < 6; ++i) d.Line (C1, Y + i * r, R, Y + i * r, 2);
	d.Line (X, Y + 2 * r, C1, Y + 2 * r, 2);
	// zyra
	d.Picture (X + 3, Y + 2 * r + 3, C1 - 3, Y + H - 3, png);
	d.Text (X + 1.5, Y + 13.5, 2.2, office.GetString ("kompania"), true);
	d.Text (X + 1.5, Y + 9.6, 1.6, office.GetString ("adresa"));
	d.Text (X + 1.5, Y + 5.8, 1.6, office.GetString ("telefoni"));
	d.Text (X + 1.5, Y + 2.0, 1.6, office.GetString ("email"));
	// projekti
	d.Cell (C1, Y + 5 * r, "Objekti", "<PROJECTNAME>", 3.0, true);
	d.Cell (C1, Y + 4 * r, "Investitori", "<CLIENT>");
	d.Cell (C1, Y + 3 * r, "Lokacioni", "<SITEFULLADDRESS>");
	std::string arch = office.GetString ("titulli");
	if (!arch.empty ()) arch += " ";
	arch += office.GetString ("arkitekti");
	d.Cell (C1, Y + 2 * r, "Projektuesi p\xC3\xABrgjegj\xC3\xABs", arch);
	d.Cell (C2, Y + 2 * r, "Nr. i licenc\xC3\xABs", office.GetString ("licenca"));
	d.Cell (C3, Y + 2 * r, "Faza", "<PROJECTSTATUS>");
	d.Cell (C1, Y + r, "P\xC3\xABrmbajtja e flet\xC3\xABs", "<LAYOUTNAME>", 3.0, true);
	d.Cell (C1, Y, "Nr. i projektit", "<PROJECTNUMBER>");
	d.Cell (C2, Y, "Data", "<SHORTDATE>");
	d.Cell (C3, Y, "Fleta", "<LAYOUTID>", 3.0, true);
	d.Line (C2, Y, C2, Y + r, 2);
	d.Line (C3, Y, C3, Y + r, 2);
	d.Line (C2, Y + 2 * r, C2, Y + 3 * r, 2);
	d.Line (C3, Y + 2 * r, C3, Y + 3 * r, 2);
}

}	// namespace

GSErrCode TemplateSetup::RunUndoable (const char* name, const std::function<GSErrCode ()>& fn)
{
	const GSErrCode err = ACAPI_CallUndoableCommand (ToUni (name), fn);
	Log::Stage (std::string ("komanda u krye: ") + name + " (kodi " + std::to_string (static_cast<long long> (err)) + ")");
	return err;
}

Json::Value TemplateSetup::TitleBlockInfo ()
{
	const Json::Value store = ProjectStore::LoadModulData (kStore);
	Json::Value list = Json::Value::MakeArray ();
	for (const Master& m : ArbsMasters ()) {
		Json::Value o = Json::Value::MakeObject ();
		o.Set ("name", m.name);
		o.Set ("w", m.w);
		o.Set ("h", m.h);
		o.Set ("exists", store[m.name].IsArray () && store[m.name].Size () > 0);
		list.Push (o);
	}
	return list;
}

Json::Value TemplateSetup::CreateTitleBlocks (const Json::Value& office, const std::string& png)
{
	Json::Value report = Json::Value::MakeObject (), errors = Json::Value::MakeArray ();
	Json::Value store = ProjectStore::LoadModulData (kStore);
	if (!store.IsObject ()) store = Json::Value::MakeObject ();
	int done = 0;
	API_DatabaseInfo original {};
	if (ACAPI_Database_GetCurrentDatabase (&original) != NoError) { errors.Push (Json::Value ("Hapni nj\xC3\xAB plan dhe provoni p\xC3\xABrs\xC3\xABri.")); report.Set ("errors", errors); report.Set ("masters", 0); return report; }
	for (Master& m : ArbsMasters ()) {
		// margjinat zero: korniza vizatohet nga ARBS dhe koordinatat maten nga kendi i letres
		RunCommand ("ARBS: Margjinat e masterit", [&] () -> GSErrCode {
			API_LayoutInfo li {};
			GSErrCode e = ACAPI_Navigator_GetLayoutSets (&li, &m.info.databaseUnId);
			if (e == NoError) {
				li.leftMargin = li.rightMargin = li.topMargin = li.bottomMargin = 0.0;
				e = ACAPI_Navigator_ChangeLayoutSets (&li, &m.info.databaseUnId);
			}
			if (li.customData != nullptr) { delete li.customData; li.customData = nullptr; }
			return e;
		});
		GSErrCode err = ACAPI_Database_ChangeCurrentDatabase (&m.info);
		if (err != NoError) { errors.Push (Json::Value (m.name + " (kodi " + std::to_string (static_cast<long long> (err)) + ")")); continue; }
		Drawer d;
		err = RunUndoable ("ARBS: Tabela e flet\xC3\xABs", [&] () -> GSErrCode {
			GS::Array<API_Guid> old;
			for (const Json::Value& g : store[m.name].AsArray ()) {
				API_Element e {};
				e.header.guid = APIGuidFromString (g.AsString ().c_str ());
				if (ACAPI_Element_GetHeader (&e.header) == NoError) old.Push (e.header.guid);
			}
			if (!old.IsEmpty ()) ACAPI_Element_Delete (old);
			DrawBlock (d, m, office, png);
			return NoError;
		});
		if (err != NoError || d.guids.Size () == 0) errors.Push (Json::Value (m.name + " (kodi " + std::to_string (static_cast<long long> (err != NoError ? err : d.lastError)) + ")"));
		else {
			++done;
			store.Set (m.name, d.guids);
			if (d.errors > 0) errors.Push (Json::Value (m.name + ": " + std::to_string (d.errors) + " elemente nuk u krijuan (kodi " + std::to_string (static_cast<long long> (d.lastError)) + ")"));
		}
	}
	ACAPI_Database_ChangeCurrentDatabase (&original);
	ProjectStore::SaveModulData (kStore, store);
	report.Set ("masters", done);
	report.Set ("errors", errors);
	return report;
}

}	// namespace AC
}	// namespace ARBS
